/* OWNER: Tingyu */
/*
 * SAFETY-CRITICAL: do not implement without maintainer approval.
 * Triggers parachute deployment or physical actions.
 */
#include "fsm/fsm_handlers.h"

fsm_state_t fsm_debug_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * SAFETY-CRITICAL: do not implement without maintainer approval.
     * Triggers parachute deployment or physical actions.
     * Maintainer stub for T4 and DEBUG command gatekeeping (spec 6.3).
     * Physical demo/HIL/payload actions are executed by upper-layer subsystems
     * after verifying FSM state and out->cmd_result == FSM_CMD_ACCEPTED.
     */
    return FSM_STATE_DEBUG;
}
