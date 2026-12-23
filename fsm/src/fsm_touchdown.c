/* OWNER: 張庭瑜 (Tingyu) */
#include "fsm/fsm_handlers.h"

fsm_state_t fsm_touchdown_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * TODO(student): Verify TOUCHDOWN terminal-state behavior (spec 6.8):
     * - Terminal state: never transition out (always return FSM_STATE_TOUCHDOWN).
     * - Ignore all ground commands (dispatcher keeps FSM_CMD_REJECTED_ILLEGAL_STATE).
     * - Logging rate drop and storage flush are handled by the upper-layer logger module
     *   upon observing FSM_STATE_TOUCHDOWN.
     */
    return FSM_STATE_TOUCHDOWN;
}
