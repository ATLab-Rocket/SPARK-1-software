/* OWNER: Tingyu */
#ifndef FSM_HANDLERS_H
#define FSM_HANDLERS_H

#include "fsm/fsm_types.h"

/*
 * Per-state handler signatures.
 * TODO(spec): Entry hooks (fsm_<state>_enter) are a skeleton addition beyond
 * docs/fsm_spec.md Section 8; see docs/SPEC_QUESTIONS.md (Q5).
 */
typedef fsm_state_t (*fsm_step_fn_t)(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
typedef void (*fsm_enter_fn_t)(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

/* STANDBY (OWNER: Student A) */
fsm_state_t fsm_standby_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
void        fsm_standby_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

/* PREFLIGHT (OWNER: Student A) */
fsm_state_t fsm_preflight_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
void        fsm_preflight_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

/* DEBUG (OWNER: Tingyu) */
fsm_state_t fsm_debug_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
void        fsm_debug_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

/* ASCENT (OWNER: Student B) */
fsm_state_t fsm_ascent_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
void        fsm_ascent_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

/* COASTING (OWNER: Tingyu) */
fsm_state_t fsm_coasting_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
void        fsm_coasting_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

/* APOGEE (OWNER: Tingyu) */
fsm_state_t fsm_apogee_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
void        fsm_apogee_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

/* DESCEND (OWNER: Tingyu) */
fsm_state_t fsm_descend_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
void        fsm_descend_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

/* TOUCHDOWN (OWNER: Student B) */
fsm_state_t fsm_touchdown_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
void        fsm_touchdown_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);

/* Pure table-injection hook for future dispatcher testing without global mutable state. */
void fsm_update_with_tables(fsm_context_t *ctx,
                            const fsm_input_t *in,
                            fsm_output_t *out,
                            const fsm_step_fn_t step_table[FSM_STATE_COUNT],
                            const fsm_enter_fn_t enter_table[FSM_STATE_COUNT]);

#endif /* FSM_HANDLERS_H */
