/*
 * What radio.c uses of the library, declared again by us for the tests, which have no copy of ST's (tests/radio.rs plays the library).
 * Only names, argument types and numbers of its documented interface: nothing here is ST's text.
 *
 * A build with the real package compiles agrees.c, which stops if a declaration or a number here is not the package's.
 */
#ifndef NP_STANDIN_H
#define NP_STANDIN_H

#include <stddef.h>
#include <stdint.h>

#ifdef NP_AGAINST_ST
#define IS(name, value) _Static_assert((name) == (value), "radio/standin/standin.h")
#else
#define IS(name, value) enum { name = (value) }

typedef uint8_t tBleStatus;
typedef union { uint8_t Service_UUID_128[16]; } Service_UUID_t;
typedef union { uint8_t Char_UUID_128[16]; } Char_UUID_t;

/* The fields radio.c fills. The library has more. */
typedef struct {
    uint8_t *bleStartRamAddress, *bleStartRamAddress_GATT, *ll_buffer;
    uint32_t total_buffer_size, total_buffer_size_GATT, ll_buffer_size, options;
    uint16_t *host_event_fifo_buffer;
    uint64_t *nvm_cache_buffer;
    uint16_t host_event_fifo_buffer_size, nvm_cache_max_size;
    uint16_t numAttrRecord, numAttrServ, attrValueArrSize, attMtu, mblockCount, max_coc_mps;
    uint8_t numOfLinks, ll_sm_num;
} BleStack_init_t;

/* The library's sums for its memory. Any size does here: the pretend library uses none of it. */
#define BLE_MBLOCKS_CALC(pw, mtu, n_link) 1
#define BLE_MEM_BLOCK_X_TX(mtu) 1
#define BLE_DEFAULT_NUM_GATT_SERVICES 2
#define BLE_DEFAULT_NUM_GATT_ATTRIBUTES(options, privacy) 8
#define BLE_DEFAULT_ATT_VALUE_ARRAY_SIZE(options, n_link, name_len) 1
#define BLE_TOTAL_BUFFER_SIZE(n_link, blocks, bearers) 4
#define BLE_TOTAL_BUFFER_SIZE_GATT(records, services, values) 4
#define BLE_LL_BUFFER_SIZE(states, options, extra) 4
#endif

IS(BLE_STATUS_SUCCESS, 0x00);
IS(BLE_STATUS_INSUFFICIENT_RESOURCES, 0x64);
IS(BLE_STATUS_BUSY, 0x93);
IS(BLEPLAT_OK, 0);
IS(BLEPLAT_FULL, -1);
IS(BLEPLAT_ERROR, -5);
IS(BLE_OPTIONS_NO_SVC_CHANGE_DESC, 2);
IS(BLE_OPTIONS_DEV_NAME_READ_ONLY, 4);
IS(CONFIG_DATA_PUBLIC_ADDRESS_OFFSET, 0x00);
IS(CONFIG_DATA_ER_OFFSET, 0x08);
IS(CONFIG_DATA_IR_OFFSET, 0x18);
IS(CONFIG_DATA_RANDOM_ADDRESS_OFFSET, 0x2E);
IS(CONFIG_DATA_SMP_MODE_OFFSET, 0xB0);
IS(HCI_DISCONNECTION_COMPLETE_EVT_CODE, 0x05);
IS(HCI_HARDWARE_ERROR_EVT_CODE, 0x10);
IS(HCI_LE_META_EVT_CODE, 0x3E);
IS(HCI_VENDOR_SPECIFIC_EVT_CODE, 0xFF);
IS(HCI_LE_CONNECTION_COMPLETE_SUBEVT_CODE, 0x01);
IS(HCI_LE_ENHANCED_CONNECTION_COMPLETE_SUBEVT_CODE, 0x0A);
IS(ACI_GATT_ATTRIBUTE_MODIFIED_VSEVT_CODE, 0x0C01);
IS(ACI_ATT_EXCHANGE_MTU_RESP_VSEVT_CODE, 0x0C03);
IS(ACI_GATT_TX_POOL_AVAILABLE_VSEVT_CODE, 0x0C16);

tBleStatus BleStack_Init(const BleStack_init_t *init);
uint8_t BleStack_Process(void);
uint8_t BLECB_Indication(const uint8_t *data, uint16_t length, const uint8_t *ext_data, uint16_t ext_length);
void BLEPLATCB_TimerExpiry(uint16_t id);

tBleStatus aci_hal_write_config_data(uint8_t offset, uint8_t length, const uint8_t *value);
tBleStatus aci_hal_set_tx_power_level(uint8_t high, uint8_t level);
tBleStatus aci_gap_init(uint8_t role, uint8_t privacy, uint8_t name_length, uint16_t *service, uint16_t *name, uint16_t *appearance);
tBleStatus aci_gap_set_discoverable(uint8_t type, uint16_t from, uint16_t to, uint8_t address, uint8_t filter, uint8_t name_length,
                                    const uint8_t *name, uint8_t list_length, const uint8_t *list, uint16_t slow, uint16_t fast);
tBleStatus aci_gap_set_non_discoverable(void);
tBleStatus aci_gap_delete_ad_type(uint8_t type);
tBleStatus aci_gap_terminate(uint16_t connection, uint8_t reason);
tBleStatus aci_gatt_init(void);
tBleStatus aci_gatt_add_service(uint8_t uuid_type, const Service_UUID_t *uuid, uint8_t type, uint8_t records, uint16_t *handle);
tBleStatus aci_gatt_add_char(uint16_t service, uint8_t uuid_type, const Char_UUID_t *uuid, uint16_t length, uint8_t properties,
                             uint8_t permissions, uint8_t events, uint8_t key_size, uint8_t variable, uint16_t *handle);
tBleStatus aci_gatt_update_char_value(uint16_t service, uint16_t handle, uint8_t offset, uint8_t length, const uint8_t *value);
tBleStatus aci_gatt_update_char_value_ext(uint16_t connection, uint16_t service, uint16_t handle, uint8_t type, uint16_t whole,
                                          uint16_t offset, uint8_t length, const uint8_t *value);
tBleStatus aci_gatt_exchange_config(uint16_t connection);
tBleStatus aci_l2cap_connection_parameter_update_req(uint16_t connection, uint16_t from, uint16_t to, uint16_t latency, uint16_t timeout);
tBleStatus hci_le_set_default_phy(uint8_t all, uint8_t tx, uint8_t rx);
tBleStatus hci_le_set_phy(uint16_t connection, uint8_t all, uint8_t tx, uint8_t rx, uint16_t options);
tBleStatus hci_le_set_data_length(uint16_t connection, uint16_t octets, uint16_t time);

void BLEPLAT_Init(void);
uint8_t BLEPLAT_TimerStart(uint16_t id, uint32_t timeout);
void BLEPLAT_TimerStop(uint16_t id);
void BLEPLAT_RngGet(uint8_t n, uint32_t *val);
void BLEPLAT_AesEcbEncrypt(const uint8_t *key, const uint8_t *input, uint8_t *output);
void BLEPLAT_AesCmacSetKey(const uint8_t *key);
void BLEPLAT_AesCmacCompute(const uint8_t *input, uint32_t input_length, uint8_t *output_tag);
int BLEPLAT_AesCcmCrypt(uint8_t mode, const uint8_t *key, uint8_t iv_length, const uint8_t *iv, uint16_t add_length, const uint8_t *add,
                        uint32_t input_length, const uint8_t *input, uint8_t tag_length, uint8_t *tag, uint8_t *output);
int BLEPLAT_PkaStartP256Key(const uint32_t *local_private_key);
void BLEPLAT_PkaReadP256Key(uint32_t *local_public_key);
int BLEPLAT_PkaStartDhKey(const uint32_t *local_private_key, const uint32_t *remote_public_key);
int BLEPLAT_PkaReadDhKey(uint32_t *dh_key);
void BLEPLAT_NvmStore(const uint64_t *ptr, uint16_t size);
void HostStack_Process(void);

#endif /* NP_STANDIN_H */
