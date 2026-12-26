/*
 * np_port_auth_double.c — a double of np_port_auth_note() (REQ-FWHUB-142) for tests that link np_session_log.c but not
 * the Config store.  np_log_shdr_zone_auth() notes each verdict here; the real store is tested in np_shdr_record_tests.
 */

#include "np_port_auth.h"

unsigned g_port_auth_double_notes;

void np_port_auth_note(uint8_t slot, bool pass)
{
    (void)slot;
    (void)pass;
    g_port_auth_double_notes++;
}
