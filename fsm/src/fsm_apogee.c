/* OWNER: Tingyu */
/*
 * SAFETY-CRITICAL: do not implement without maintainer approval.
 * Triggers parachute deployment or physical actions.
 */
#include "fsm/fsm_handlers.h"

fsm_state_t fsm_apogee_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * SAFETY-CRITICAL: do not implement without maintainer approval.
     * Triggers parachute deployment or physical actions.
     * Maintainer stub for T8 descent transition (spec 6.6).
     * Drogue deployment is decided by the upper-layer parachute module upon
     * observing FSM_STATE_APOGEE (with its own interlock).
     * TODO(spec): T8 fallback/backup is undefined in docs/SPEC_QUESTIONS.md (Q3).
     */
    return FSM_STATE_APOGEE;
}
