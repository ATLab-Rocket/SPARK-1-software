/* OWNER: Student A */
#include "fsm/fsm_handlers.h"
#include "fsm/fsm_types.h"

#include <stddef.h>

fsm_state_t fsm_standby_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * TODO(student): Implement STANDBY handler (T1, spec 6.1):
     * - Check ctx->new_command && ctx->cmd == FSM_CMD_TO_PREFLIGHT.
     * - If received, set out->cmd_result = FSM_CMD_ACCEPTED and return FSM_STATE_PREFLIGHT.
     * - All other commands remain FSM_CMD_REJECTED_ILLEGAL_STATE (set by dispatcher).
     */
    return FSM_STATE_STANDBY;
}

void fsm_standby_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)in;
    (void)out;

    if (ctx != NULL) {
        ctx->log_rate = FSM_LOG_RATE_LOW;
    }
}
