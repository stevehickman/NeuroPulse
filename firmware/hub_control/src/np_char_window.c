/*
 * NeurOne Hub Control Program — whether this helmet's characterisation window has ended (REQ-FWHUB-99)
 * See np_char_window.h.
 */
#include "np_char_window.h"

#include "../../common/include/np_app_wire_constants.h"   /* the relative form the hub headers use: the target build has no common/include on its path */
#include "np_sw02_platform_hal.h"   /* np_config_read_char_enrolment */

_Static_assert(NP_GATT_CHAR_WINDOW_LEN == 3U, "wire length is the generated constant: a uint16 programme id and a byte");
_Static_assert(NP_ACCEL_CHAR_PROGRAMME_ID <= 0xFFFFU, "the programme id travels as a uint16");

np_hub_status_t np_char_window_encode(const np_accel_char_enrolment_t *enr, uint8_t *buf, size_t cap, size_t *len_out)
{
    if (buf == NULL || len_out == NULL || cap < NP_GATT_CHAR_WINDOW_LEN) {
        return NP_HUB_ERR_INVALID_ARG;
    }
    /* The programme is the hub's own, never the record's: a record from another programme reports that THIS
     * programme's window has not ended on this helmet, and the app ends only an enrolment in the programme named. */
    buf[0] = (uint8_t)(NP_ACCEL_CHAR_PROGRAMME_ID & 0xFFU);
    buf[1] = (uint8_t)((NP_ACCEL_CHAR_PROGRAMME_ID >> 8) & 0xFFU);
    buf[2] = np_accel_char_window_ended(enr) ? (uint8_t)NP_GATT_CHAR_WINDOW_ENDED
                                             : (uint8_t)NP_GATT_CHAR_WINDOW_NOT_ENDED;
    *len_out = NP_GATT_CHAR_WINDOW_LEN;
    return NP_HUB_OK;
}

np_hub_status_t np_char_window_read(uint8_t *buf, size_t cap, size_t *len_out)
{
    np_accel_char_enrolment_t enr = {0};
    const bool have = (np_config_read_char_enrolment(&enr) == NP_ACCEL_OK);
    return np_char_window_encode(have ? &enr : NULL, buf, cap, len_out);
}
