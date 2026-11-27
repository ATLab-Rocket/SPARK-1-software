/* OWNER: Tingyu */
/*
 * SAFETY-CRITICAL: do not implement without maintainer approval.
 * Triggers parachute deployment or physical actions.
 */
#include "fsm/fsm_handlers.h"

#include <stddef.h>

fsm_state_t fsm_debug_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * SAFETY-CRITICAL: do not implement without maintainer approval.
     * Triggers parachute deployment or physical actions.
     * Maintainer stub for T4 and debug command forwarding (spec 6.3).
     */
    return FSM_STATE_DEBUG;
}

void fsm_debug_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)in;
    (void)out;

    /*
     * SAFETY-CRITICAL: do not implement without maintainer approval.
     * Triggers parachute deployment or physical actions.
     */
    if (ctx != NULL) {
        ctx->log_rate = FSM_LOG_RATE_LOW;
    }
}
