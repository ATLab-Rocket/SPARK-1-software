/* OWNER: Student A */
#include "fsm/fsm_config.h"
#include "fsm/fsm_handlers.h"

fsm_state_t fsm_preflight_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    (void)ctx;
    (void)in;
    (void)out;

    /*
     * TODO(student): Implement PREFLIGHT handler (T2, T3, T5, spec 6.2 & 7):
     * - Manual commands (check ctx->new_command):
     *   - FSM_CMD_TO_STANDBY (T2): set out->cmd_result = FSM_CMD_ACCEPTED, return FSM_STATE_STANDBY.
     *   - FSM_CMD_TO_DEBUG (T3): set out->cmd_result = FSM_CMD_ACCEPTED, return FSM_STATE_DEBUG.
     *   - FSM_CMD_CALIBRATE: set out->cmd_result = FSM_CMD_ACCEPTED and stay in FSM_STATE_PREFLIGHT
     *     (upper-layer calibration module executes calibration when out->cmd_result == FSM_CMD_ACCEPTED).
     * - Automatic liftoff detection (T5):
     *   - Only evaluate when in->nav.valid == true and preflight preconditions hold
     *     (in->preflight.rbf_removed && in->preflight.calibrated && in->preflight.selfcheck_ok).
     *   - Condition: in->nav.acc_axial_mg > ASCENT_ACC_THRESH_MG &&
     *                in->nav.alt_agl_cm > ASCENT_ALT_THRESH_CM.
     *   - Debounce with fsm_debounce_update(&ctx->ascent_debounce, cond, ASCENT_DEBOUNCE_SAMPLES).
     *   - When debounced true, return FSM_STATE_ASCENT.
     * TODO(spec): ASCENT_DEBOUNCE_SAMPLES is TBD in docs/fsm_spec.md Section 7 (Q7).
     */
    return FSM_STATE_PREFLIGHT;
}
