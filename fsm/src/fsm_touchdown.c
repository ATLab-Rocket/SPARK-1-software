/* OWNER: Student B */
#include "fsm/fsm_handlers.h"

#include <stddef.h>

fsm_state_t fsm_touchdown_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * TODO(student): Verify TOUCHDOWN terminal-state behavior (spec 6.8):
     * - Terminal state: never transition out (always return FSM_STATE_TOUCHDOWN).
     * - Ignore all ground commands (dispatcher keeps FSM_CMD_REJECTED_ILLEGAL_STATE).
     */
    return FSM_STATE_TOUCHDOWN;
}

void fsm_touchdown_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)in;
    (void)out;

    if (ctx != NULL) {
        ctx->log_rate = FSM_LOG_RATE_LOW;
    }

    /*
     * TODO(spec): docs/fsm_spec.md Section 6.8 specifies requesting a log flush
     * to storage on TOUCHDOWN entry, but fsm_output_t.actions has no
     * request_log_flush field yet. See docs/SPEC_QUESTIONS.md (Q6).
     */
}
