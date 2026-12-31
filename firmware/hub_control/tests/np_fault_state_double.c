/*
 * np_fault_state_double.c — a double of the fault table (REQ-FWHUB-149) for tests that link np_session_log.c but not the
 * Config store.  It records what the logger noted and how often it asked for a write; the real table is tested in
 * np_shdr_record_tests.
 */

#include "np_fault_state.h"

unsigned g_fault_state_double_notes;
uint8_t  g_fault_state_double_type;
uint8_t  g_fault_state_double_code;
unsigned g_fault_state_double_syncs;

void np_fault_state_note(uint8_t mod_type, uint8_t code)
{
    g_fault_state_double_notes++;
    g_fault_state_double_type = mod_type;
    g_fault_state_double_code = code;
}

np_hub_status_t np_fault_state_sync(void)
{
    g_fault_state_double_syncs++;
    return NP_HUB_OK;
}
