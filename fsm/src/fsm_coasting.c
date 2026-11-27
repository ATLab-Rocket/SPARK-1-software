/* OWNER: Tingyu */
/*
 * SAFETY-CRITICAL: do not implement without maintainer approval.
 * Triggers parachute deployment or physical actions.
 */
#include "fsm/fsm_handlers.h"

fsm_state_t fsm_coasting_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * SAFETY-CRITICAL: do not implement without maintainer approval.
     * Triggers parachute deployment or physical actions.
     * Maintainer stub for T7 apogee detection (spec 6.5).
     * TODO(spec): T7 velocity sign (>= 0 vs <= 0) is logged in docs/SPEC_QUESTIONS.md (Q1).
     */
    return FSM_STATE_COASTING;
}

void fsm_coasting_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * SAFETY-CRITICAL: do not implement without maintainer approval.
     * Triggers parachute deployment or physical actions.
     */
}
