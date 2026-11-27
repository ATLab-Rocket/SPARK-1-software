/* OWNER: Tingyu */
/*
 * SAFETY-CRITICAL: do not implement without maintainer approval.
 * Triggers parachute deployment or physical actions.
 */
#include "fsm/fsm_handlers.h"

fsm_state_t fsm_descend_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * SAFETY-CRITICAL: do not implement without maintainer approval.
     * Triggers parachute deployment or physical actions.
     * Maintainer stub for T9 landing detection (spec 6.7).
     * TODO(spec): Landing thresholds are TBD in docs/SPEC_QUESTIONS.md (Q7).
     */
    return FSM_STATE_DESCEND;
}

void fsm_descend_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * SAFETY-CRITICAL: do not implement without maintainer approval.
     * Triggers parachute deployment or physical actions.
     * Maintainer-owned main parachute deployment entry action (spec 6.7).
     */
}
