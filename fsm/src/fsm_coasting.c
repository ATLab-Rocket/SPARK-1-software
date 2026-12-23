/* OWNER: 張庭瑜 (Tingyu) */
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
     * Maintainer stub for T7 apogee detection (spec 6.5 & 7, presentation p.14):
     *   alt_agl_cm >= APOGEE_ALT_CM || vel_z_cmps < APOGEE_VEL_THRESH_CMPS ||
     *   flight_time_ms >= APOGEE_FLIGHT_TIME_MS.
     * TODO(spec): Needs liftoff_ms in fsm_context_t (see SPEC_QUESTIONS.md Q1, Q8).
     */
    return FSM_STATE_COASTING;
}
