/* OWNER: Student B */
#include "fsm/fsm_config.h"
#include "fsm/fsm_handlers.h"

fsm_state_t fsm_ascent_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * TODO(student): Implement ASCENT handler (T6, spec 6.4 & 7):
     * - Ignore all ground commands (dispatcher already sets FSM_CMD_REJECTED_ILLEGAL_STATE).
     * - Pause automatic transition when in->nav.valid == false.
     * - Burnout condition (T6): in->nav.acc_axial_mg < BURNOUT_ACC_MG sustained for
     *   BURNOUT_HOLD_MS (using ctx->burnout_debounce once spec Q8 clarifies ms vs samples).
     * - When burnout is confirmed, return FSM_STATE_COASTING.
     * TODO(spec): BURNOUT_ACC_MG and BURNOUT_HOLD_MS are TBD in docs/fsm_spec.md Section 7 (Q7, Q8).
     */
    return FSM_STATE_ASCENT;
}
