/*
 * The kit's Bluetooth service, over the documented interface of ST's LE host library ("STM32WBA BLE Stack User Manual" and "Wireless
 * Interface", in the package): one service, one characteristic the app writes, one the kit notifies, one connection
 * (REQ-FWEEG-10; include/np_kit_radio.h says what may pass here and under what licence the library is).
 *
 * NEVER RUN ON A CHIP. The tests run this file against a pretend library (tests/radio.rs); how ST's own behaves is known from its
 * manual only.
 *
 * No function of the library may be called while BleStack_Process() runs, so BLECB_Indication(), which it calls, only takes notes and
 * np_kit_radio_run() acts on them.
 */
#include <stdbool.h>
#include <string.h>

#include "ble_core.h"
#include "bleplat.h"
#include "blestack.h"
#include "np_kit_radio.h"
#include "port.h"

/* The largest the library takes (its manual, Table 4). The app asks for 517, and the smaller of the two holds. */
#define MTU          512
#define MESSAGE      (MTU - 3)
#define DEFAULT_MTU  23
/* What one command carries: 255 bytes of parameters, 12 of them other than the value. */
#define PIECE        243
#define NOBODY       0xFFFF

/* 4E455550-xxxx-1000-8000-00805F9B34FB, last byte first (common/npps/constants.json: SERVICE_ID, EEG_KIT_WRITE_ID, EEG_KIT_NOTIFY_ID). */
#define UUID(id) 0xFB, 0x34, 0x9B, 0x5F, 0x80, 0x00, 0x00, 0x80, 0x00, 0x10, (id), 0x00, 0x50, 0x55, 0x45, 0x4E
#define SERVICE_ID   1
#define WRITE_ID     38
#define NOTIFY_ID    39

/* The same for every kit. Nothing in the advertisement or the name tells one kit, or one wearer, from another. */
static const char NAME[] = "Kit";
#define NAME_LEN     (sizeof NAME - 1)

/* ---- The library's memory, by its own sums (ble_bufsize.h) ---- */

#define OPTIONS      (BLE_OPTIONS_NO_SVC_CHANGE_DESC | BLE_OPTIONS_DEV_NAME_READ_ONLY)
#define LINKS        1
/* One for the advertising, one for the connection. */
#define STATES       2
/* Notifications that can wait inside the library, beside the one its own sum counts (UC-495). */
#define WAITING      3
#define BLOCKS       (BLE_MBLOCKS_CALC(0, MTU, LINKS) + WAITING * BLE_MEM_BLOCK_X_TX(MTU))
/* Our five, and one because the manual counts 9 of the library's own where its header counts 8. */
#define SERVICES     (BLE_DEFAULT_NUM_GATT_SERVICES + 1)
#define ATTRIBUTES   (BLE_DEFAULT_NUM_GATT_ATTRIBUTES(OPTIONS, 1) + 5 + 1)
/* Two values of our own, each with 19 bytes for its UUID, and the subscription. The rest is a margin: too little shows only on a chip. */
#define VALUES       (BLE_DEFAULT_ATT_VALUE_ARRAY_SIZE(OPTIONS, LINKS, NAME_LEN) + 2 * (MESSAGE + 19) + 2 * LINKS + 64)
#define WORDS(bytes) (((bytes) + 3) / 4)

static uint32_t host_memory[WORDS(BLE_TOTAL_BUFFER_SIZE(LINKS, BLOCKS, 0))];
static uint32_t gatt_memory[WORDS(BLE_TOTAL_BUFFER_SIZE_GATT(ATTRIBUTES, SERVICES, VALUES))];
static uint32_t link_memory[WORDS(BLE_LL_BUFFER_SIZE(STATES, OPTIONS, 0))];
/* The least its manual advises. */
static uint16_t event_memory[512];
/* Nothing is bonded, so nothing is ever kept. The library wants a place all the same. */
static uint64_t nvm_memory[2];

/* ---- What is known of the link ---- */

/* A stopped or refused step is tried again after so long, and given up after so long (UC-495). */
#define AGAIN        10
#define PATIENCE     1000

static struct {
    uint16_t service, write, notify;
    bool started, wanted, advertising, host_work;
    uint32_t advert_tried;

    uint16_t connection, mtu;
    bool listening, drop;
    uint8_t step;
    uint32_t step_since, step_tried;

    bool up, down;
    uint8_t in[MESSAGE];
    uint16_t in_length;
    bool in_whole;

    uint8_t out[MESSAGE];
    uint16_t out_length;
    bool out_stuck;
    uint32_t out_tried;
} radio = { .connection = NOBODY };

static bool passed(uint32_t since, uint32_t wait)
{
    return np_kit_millis() - since >= wait;
}

static bool connected(void)
{
    return radio.connection != NOBODY;
}

/* Everything about one connection goes with it. */
static void forget_link(void)
{
    radio.connection = NOBODY;
    radio.mtu = DEFAULT_MTU;
    radio.listening = radio.drop = radio.in_whole = radio.out_stuck = radio.up = false;
    radio.in_length = radio.out_length = 0;
    radio.step = 0;
    memset(radio.in, 0, sizeof radio.in);
    memset(radio.out, 0, sizeof radio.out);
}

/* ---- Start ---- */

static bool write_config(uint8_t offset, uint8_t length, const uint8_t *value)
{
    return aci_hal_write_config_data(offset, length, value) == BLE_STATUS_SUCCESS;
}

static bool add_characteristic(uint8_t id, uint8_t properties, uint8_t events, uint16_t *handle)
{
    const Char_UUID_t uuid = { .Char_UUID_128 = { UUID(id) } };
    return aci_gatt_add_char(radio.service, 2, &uuid, MESSAGE, properties, 0, events, 16, 1, handle) == BLE_STATUS_SUCCESS;
}

int32_t np_kit_radio_start(void)
{
    if (radio.started || np_port_start() != 0) {
        return 1;
    }
    forget_link();

    BleStack_init_t init;
    memset(&init, 0, sizeof init);
    init.bleStartRamAddress = (uint8_t *)host_memory;
    init.total_buffer_size = sizeof host_memory;
    init.bleStartRamAddress_GATT = (uint8_t *)gatt_memory;
    init.total_buffer_size_GATT = sizeof gatt_memory;
    init.host_event_fifo_buffer = event_memory;
    init.host_event_fifo_buffer_size = sizeof event_memory / sizeof event_memory[0];
    init.nvm_cache_buffer = nvm_memory;
    init.nvm_cache_max_size = sizeof nvm_memory / sizeof nvm_memory[0];
    init.ll_buffer = (uint8_t *)link_memory;
    init.ll_buffer_size = sizeof link_memory;
    init.ll_sm_num = STATES;
    init.numAttrRecord = ATTRIBUTES;
    init.numAttrServ = SERVICES;
    init.attrValueArrSize = VALUES;
    init.numOfLinks = LINKS;
    init.mblockCount = BLOCKS;
    init.attMtu = MTU;
    init.max_coc_mps = DEFAULT_MTU;
    init.options = OPTIONS;
    if (BleStack_Init(&init) != BLE_STATUS_SUCCESS) {
        return 2;
    }

    /* The address on the air is a private one that the library changes every few minutes (Core v5.3 Vol 3 Part C 10.7). What it is made
     * from is random and new at each start, never the chip's number, and no phone is given the key that would see through it. */
    uint8_t secret[16], address[6];
    np_kit_random(secret, sizeof secret);
    bool good = write_config(CONFIG_DATA_IR_OFFSET, sizeof secret, secret);
    np_kit_random(secret, sizeof secret);
    good = good && write_config(CONFIG_DATA_ER_OFFSET, sizeof secret, secret);
    memset(secret, 0, sizeof secret);
    np_kit_random(address, sizeof address);
    address[5] |= 0xC0;
    /* The second in place of ST's fixed one, which would otherwise be the fallback. */
    good = good && write_config(CONFIG_DATA_RANDOM_ADDRESS_OFFSET, sizeof address, address);
    good = good && write_config(CONFIG_DATA_PUBLIC_ADDRESS_OFFSET, sizeof address, address);
    /* Bluetooth's own pairing: every way of doing it is forbidden. */
    const uint8_t no_pairing = 0xF0;
    good = good && write_config(CONFIG_DATA_SMP_MODE_OFFSET, 1, &no_pairing);
    if (!good) {
        return 3;
    }

    uint16_t gap, name, appearance;
    const Service_UUID_t uuid = { .Service_UUID_128 = { UUID(SERVICE_ID) } };
    if (aci_hal_set_tx_power_level(0, 0x19) != BLE_STATUS_SUCCESS /* about 0 dBm (UC-495) */
        || aci_gatt_init() != BLE_STATUS_SUCCESS
        || aci_gap_init(0x01, 0x02, NAME_LEN, &gap, &name, &appearance) != BLE_STATUS_SUCCESS
        || aci_gatt_update_char_value(gap, name, 0, NAME_LEN, (const uint8_t *)NAME) != BLE_STATUS_SUCCESS
        || aci_gatt_add_service(2, &uuid, 1, 6, &radio.service) != BLE_STATUS_SUCCESS
        || !add_characteristic(WRITE_ID, 0x08, 0x01, &radio.write)
        || !add_characteristic(NOTIFY_ID, 0x10, 0x01, &radio.notify)) {
        return 4;
    }
    /* The fast rate where the phone has it. A phone that has not keeps the slow one. */
    (void)hci_le_set_default_phy(0, 0x03, 0x03);
    radio.advert_tried = np_kit_millis() - PATIENCE;
    radio.host_work = radio.started = true;
    return 0;
}

/* ---- The library's events ---- */

static uint16_t two(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static void came_up(uint16_t handle)
{
    forget_link();
    radio.connection = handle;
    radio.advertising = false;
    radio.up = true;
    radio.step = 1;
    radio.step_since = np_kit_millis();
    radio.step_tried = radio.step_since - AGAIN;
}

/* A write of the app's, in one piece or several. False: the last message has not been fetched, so give me this one again. */
static bool written(const uint8_t *p, uint16_t length)
{
    const uint16_t handle = two(p + 2), offset = two(p + 4) & 0x7FFF, count = two(p + 6);
    const bool more = (two(p + 4) & 0x8000) != 0;
    if (count > length - 8) {
        return true;
    }
    if (handle == radio.notify + 2) {
        radio.listening = count > 0 && (p[8] & 1) != 0;
        return true;
    }
    if (handle != radio.write + 1) {
        return true;
    }
    if (radio.in_whole) {
        return false;
    }
    if (offset == 0) {
        radio.in_length = 0;
    }
    if (offset != radio.in_length || count > MESSAGE - radio.in_length) {
        /* A piece is missing. The whole message goes. */
        radio.in_length = 0;
        return true;
    }
    memcpy(radio.in + offset, p + 8, count);
    radio.in_length = (uint16_t)(offset + count);
    radio.in_whole = !more && radio.in_length > 0;
    return true;
}

/* One event, without the byte that says it is one. False: not now. */
static bool event(const uint8_t *e, uint16_t length)
{
    if (length < 2 || e[1] > length - 2) {
        return true;
    }
    const uint8_t *p = e + 2;
    const uint8_t n = e[1];
    if (e[0] == HCI_DISCONNECTION_COMPLETE_EVT_CODE && n >= 4) {
        if (p[0] == BLE_STATUS_SUCCESS && connected() && two(p + 1) == radio.connection) {
            forget_link();
            radio.down = true;
        }
    } else if (e[0] == HCI_LE_META_EVT_CODE && n >= 4) {
        if ((p[0] == HCI_LE_CONNECTION_COMPLETE_SUBEVT_CODE || p[0] == HCI_LE_ENHANCED_CONNECTION_COMPLETE_SUBEVT_CODE)
            && p[1] == BLE_STATUS_SUCCESS) {
            came_up(two(p + 2));
        }
    } else if (e[0] == HCI_HARDWARE_ERROR_EVT_CODE) {
        np_kit_restart();
    } else if (e[0] == HCI_VENDOR_SPECIFIC_EVT_CODE && n >= 4 && connected()) {
        const uint16_t code = two(p);
        if (code == ACI_GATT_TX_POOL_AVAILABLE_VSEVT_CODE) {
            radio.out_stuck = false;
        } else if (two(p + 2) != radio.connection) {
            return true;
        } else if (code == ACI_ATT_EXCHANGE_MTU_RESP_VSEVT_CODE && n >= 6) {
            const uint16_t theirs = two(p + 4);
            radio.mtu = theirs < DEFAULT_MTU ? DEFAULT_MTU : theirs > MTU ? MTU : theirs;
        } else if (code == ACI_GATT_ATTRIBUTE_MODIFIED_VSEVT_CODE && n >= 10) {
            return written(p + 2, n - 2);
        }
    }
    return true;
}

uint8_t BLECB_Indication(const uint8_t *data, uint16_t length, const uint8_t *ext_data, uint16_t ext_length)
{
    (void)ext_data;
    (void)ext_length;
    /* 4: an event. Nothing else is asked for. */
    return length < 1 || data[0] != 4 || event(data + 1, length - 1) ? 0 : 1;
}

/* ---- The library's own asks of us (bleplat.h) ---- */

/* 6 for each link and 5, by its manual. */
#define TIMERS (6 * LINKS + 5)
static struct {
    uint32_t from, wait;
    uint16_t id;
    bool runs;
} timers[TIMERS];

void BLEPLAT_Init(void)
{
    memset(timers, 0, sizeof timers);
}

void BLEPLAT_TimerStop(uint16_t id)
{
    for (int i = 0; i < TIMERS; i++) {
        if (timers[i].id == id) {
            timers[i].runs = false;
        }
    }
}

uint8_t BLEPLAT_TimerStart(uint16_t id, uint32_t timeout)
{
    BLEPLAT_TimerStop(id);
    for (int i = 0; i < TIMERS; i++) {
        if (!timers[i].runs) {
            timers[i].from = np_kit_millis();
            timers[i].wait = timeout;
            timers[i].id = id;
            timers[i].runs = true;
            return BLEPLAT_OK;
        }
    }
    return (uint8_t)BLEPLAT_FULL;
}

static void run_timers(void)
{
    for (int i = 0; i < TIMERS; i++) {
        if (timers[i].runs && passed(timers[i].from, timers[i].wait)) {
            timers[i].runs = false;
            BLEPLATCB_TimerExpiry(timers[i].id);
            radio.host_work = true;
        }
    }
}

void BLEPLAT_RngGet(uint8_t n, uint32_t *val)
{
    np_kit_random((uint8_t *)val, 4u * n);
}

/* The library gives and wants the last byte first. */
void BLEPLAT_AesEcbEncrypt(const uint8_t *key, const uint8_t *input, uint8_t *output)
{
    uint8_t k[16], in[16], out[16];
    for (int i = 0; i < 16; i++) {
        k[i] = key[15 - i];
        in[i] = input[15 - i];
    }
    np_kit_aes128(k, in, out);
    for (int i = 0; i < 16; i++) {
        output[i] = out[15 - i];
    }
    memset(k, 0, sizeof k);
}

/* The rest is for Bluetooth's own pairing and for what is kept of it. The kit has neither. */
void BLEPLAT_NvmStore(const uint64_t *ptr, uint16_t size)
{
    (void)ptr;
    (void)size;
}

int BLEPLAT_PkaStartP256Key(const uint32_t *local_private_key)
{
    (void)local_private_key;
    return BLEPLAT_ERROR;
}

void BLEPLAT_PkaReadP256Key(uint32_t *local_public_key)
{
    memset(local_public_key, 0, 64);
}

int BLEPLAT_PkaStartDhKey(const uint32_t *local_private_key, const uint32_t *remote_public_key)
{
    (void)local_private_key;
    (void)remote_public_key;
    return BLEPLAT_ERROR;
}

int BLEPLAT_PkaReadDhKey(uint32_t *dh_key)
{
    memset(dh_key, 0, 32);
    return BLEPLAT_ERROR;
}

void BLEPLAT_AesCmacSetKey(const uint8_t *key)
{
    (void)key;
}

/* It cannot say no, so it gives a tag nobody can guess. */
void BLEPLAT_AesCmacCompute(const uint8_t *input, uint32_t input_length, uint8_t *output_tag)
{
    (void)input;
    (void)input_length;
    if (output_tag != NULL) {
        np_kit_random(output_tag, 16);
    }
}

int BLEPLAT_AesCcmCrypt(uint8_t mode, const uint8_t *key, uint8_t iv_length, const uint8_t *iv, uint16_t add_length, const uint8_t *add,
                        uint32_t input_length, const uint8_t *input, uint8_t tag_length, uint8_t *tag, uint8_t *output)
{
    (void)mode, (void)key, (void)iv_length, (void)iv, (void)add_length, (void)add;
    (void)input_length, (void)input, (void)tag_length, (void)tag, (void)output;
    return BLEPLAT_ERROR;
}

/* The link layer has something for the host. */
void HostStack_Process(void)
{
    radio.host_work = true;
}

/* ---- The loop ---- */

/* Findable while the program wants it and nobody is connected. */
static void advertise(void)
{
    const bool should = radio.wanted && !connected();
    if (should == radio.advertising || connected() || !passed(radio.advert_tried, PATIENCE)) {
        return;
    }
    radio.host_work = true;
    if (!should) {
        radio.advertising = aci_gap_set_non_discoverable() != BLE_STATUS_SUCCESS;
    } else {
        /* 7: the whole list of 128-bit services, which the app looks for. The library adds its flags, and its power, which is taken out. */
        const uint8_t services[] = { 0x07, UUID(SERVICE_ID) };
        radio.advertising = aci_gap_set_discoverable(0, 0, 0, 0x02, 0, 0, NULL, sizeof services, services, 0, 0) == BLE_STATUS_SUCCESS;
        (void)aci_gap_delete_ad_type(0x0A);
    }
    if (radio.advertising != should) {
        radio.advert_tried = np_kit_millis();
    }
}

/* What to ask of a new link, one thing at a time. The phone may refuse each; the link then goes on as it is. */
static void improve_link(void)
{
    if (!connected() || radio.step == 0 || !passed(radio.step_tried, AGAIN)) {
        return;
    }
    tBleStatus status = BLE_STATUS_SUCCESS;
    switch (radio.step) {
    case 1:
        status = hci_le_set_phy(radio.connection, 0, 0x02, 0x02, 0);
        break;
    case 2:
        /* 251 bytes a packet, and the time they take at the slow rate. */
        status = hci_le_set_data_length(radio.connection, 251, 2120);
        break;
    case 3:
        status = aci_gatt_exchange_config(radio.connection);
        break;
    default:
        /* Every 15 to 30 ms, which iPhones also allow; 4 s of silence end the link (UC-495). */
        status = aci_l2cap_connection_parameter_update_req(radio.connection, 12, 24, 0, 400);
        break;
    }
    radio.host_work = true;
    radio.step_tried = np_kit_millis();
    if (status == BLE_STATUS_SUCCESS || passed(radio.step_since, PATIENCE)) {
        radio.step = radio.step < 4 ? radio.step + 1 : 0;
        radio.step_since = radio.step_tried;
    }
}

/* Give the waiting message to the library, whole or not at all: only its last piece makes the notification. */
static void send_waiting(void)
{
    if (radio.out_length == 0 || (radio.out_stuck && !passed(radio.out_tried, AGAIN))) {
        return;
    }
    tBleStatus status = BLE_STATUS_SUCCESS;
    for (uint16_t at = 0; at < radio.out_length && status == BLE_STATUS_SUCCESS; at += PIECE) {
        const uint16_t left = radio.out_length - at;
        const uint8_t count = left > PIECE ? PIECE : (uint8_t)left;
        status = aci_gatt_update_char_value_ext(radio.connection, radio.service, radio.notify, left > PIECE ? 0 : 1, radio.out_length, at,
                                                count, radio.out + at);
    }
    radio.host_work = true;
    if (status == BLE_STATUS_INSUFFICIENT_RESOURCES || status == BLE_STATUS_BUSY) {
        radio.out_stuck = true;
        radio.out_tried = np_kit_millis();
        return;
    }
    radio.out_length = 0;
    radio.out_stuck = false;
    memset(radio.out, 0, sizeof radio.out);
    if (status != BLE_STATUS_SUCCESS) {
        /* The app would wait for a message that never comes. End the link instead, and the session with it. */
        radio.drop = true;
        radio.step = 0;
    }
}

void np_kit_radio_run(void)
{
    if (!radio.started) {
        return;
    }
    np_port_run();
    run_timers();
    advertise();
    improve_link();
    send_waiting();
    if (radio.drop && connected() && passed(radio.step_tried, AGAIN)) {
        radio.step_tried = np_kit_millis();
        radio.drop = aci_gap_terminate(radio.connection, 0x13) != BLE_STATUS_SUCCESS;
        radio.listening = false;
        radio.host_work = true;
    }
    if (radio.host_work) {
        radio.host_work = BleStack_Process() == 0;
    }
}

void np_kit_radio_visible(uint8_t wanted)
{
    radio.wanted = wanted != 0;
}

/* Nothing is said of a new link before the program has heard that the last one is gone. */
uint16_t np_kit_radio_limit(void)
{
    return connected() && !radio.up && !radio.down ? radio.mtu - 3 : 0;
}

uint16_t np_kit_radio_room(void)
{
    return radio.listening && !radio.drop && radio.out_length == 0 ? np_kit_radio_limit() : 0;
}

int32_t np_kit_radio_send(const uint8_t *message, uint16_t length)
{
    if (length == 0 || length > np_kit_radio_room()) {
        return 1;
    }
    memcpy(radio.out, message, length);
    radio.out_length = length;
    send_waiting();
    return 0;
}

int32_t np_kit_radio_next(uint8_t *buffer, uint16_t capacity, uint16_t *length)
{
    *length = 0;
    if (radio.down) {
        radio.down = false;
        return NP_KIT_RADIO_DOWN;
    }
    if (radio.up) {
        radio.up = false;
        return NP_KIT_RADIO_UP;
    }
    if (!radio.in_whole) {
        return NP_KIT_RADIO_NOTHING;
    }
    const bool fits = radio.in_length <= capacity;
    if (fits) {
        memcpy(buffer, radio.in, radio.in_length);
        *length = radio.in_length;
    }
    memset(radio.in, 0, sizeof radio.in);
    radio.in_length = 0;
    radio.in_whole = false;
    /* One the library was told to hold can come now. */
    radio.host_work = true;
    return fits ? NP_KIT_RADIO_MESSAGE : NP_KIT_RADIO_NOTHING;
}
