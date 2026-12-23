/* OWNER: 江承澔 */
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
     * - Pause sensor-based transition when in->nav.valid == false.
     * - Burnout condition (T6, presentation p.14):
     *   (d(acc_axial_mg)/dt < 0 for BURNOUT_DEBOUNCE_SAMPLES consecutive samples
     *    using ctx->burnout_debounce) OR (flight_time_ms >= BURNOUT_FLIGHT_TIME_MS).
     * - When burnout is confirmed, return FSM_STATE_COASTING.
     * TODO(spec): Needs liftoff_ms & prev_acc_axial_mg in fsm_context_t (see SPEC_QUESTIONS.md Q8).
     */
    return FSM_STATE_ASCENT;
}
