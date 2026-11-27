/* OWNER: Tingyu */
#include "fsm/fsm.h"
#include "fsm/fsm_handlers.h"

#include <stddef.h>
#include <string.h>

static const fsm_step_fn_t k_default_step_table[FSM_STATE_COUNT] = {
    [FSM_STATE_STANDBY]   = fsm_standby_step,
    [FSM_STATE_PREFLIGHT] = fsm_preflight_step,
    [FSM_STATE_DEBUG]     = fsm_debug_step,
    [FSM_STATE_ASCENT]    = fsm_ascent_step,
    [FSM_STATE_COASTING]  = fsm_coasting_step,
    [FSM_STATE_APOGEE]    = fsm_apogee_step,
    [FSM_STATE_DESCEND]   = fsm_descend_step,
    [FSM_STATE_TOUCHDOWN] = fsm_touchdown_step
};

static const fsm_enter_fn_t k_default_enter_table[FSM_STATE_COUNT] = {
    [FSM_STATE_STANDBY]   = fsm_standby_enter,
    [FSM_STATE_PREFLIGHT] = fsm_preflight_enter,
    [FSM_STATE_DEBUG]     = fsm_debug_enter,
    [FSM_STATE_ASCENT]    = fsm_ascent_enter,
    [FSM_STATE_COASTING]  = fsm_coasting_enter,
    [FSM_STATE_APOGEE]    = fsm_apogee_enter,
    [FSM_STATE_DESCEND]   = fsm_descend_enter,
    [FSM_STATE_TOUCHDOWN] = fsm_touchdown_enter
};

/*
 * Allowed transition matrix built from docs/fsm_spec.md Section 3 (T1-T9 only,
 * plus self-transitions). Unlisted transitions are unconditionally blocked.
 */
static const bool k_allowed_transitions[FSM_STATE_COUNT][FSM_STATE_COUNT] = {
    [FSM_STATE_STANDBY] = {
        [FSM_STATE_STANDBY]   = true,
        [FSM_STATE_PREFLIGHT] = true  /* T1 */
    },
    [FSM_STATE_PREFLIGHT] = {
        [FSM_STATE_STANDBY]   = true, /* T2 */
        [FSM_STATE_PREFLIGHT] = true,
        [FSM_STATE_DEBUG]     = true, /* T3 */
        [FSM_STATE_ASCENT]    = true  /* T5 */
    },
    [FSM_STATE_DEBUG] = {
        [FSM_STATE_PREFLIGHT] = true, /* T4 */
        [FSM_STATE_DEBUG]     = true
    },
    [FSM_STATE_ASCENT] = {
        [FSM_STATE_ASCENT]    = true,
        [FSM_STATE_COASTING]  = true  /* T6 */
    },
    [FSM_STATE_COASTING] = {
        [FSM_STATE_COASTING]  = true,
        [FSM_STATE_APOGEE]    = true  /* T7 */
    },
    [FSM_STATE_APOGEE] = {
        [FSM_STATE_APOGEE]    = true,
        [FSM_STATE_DESCEND]   = true  /* T8 */
    },
    [FSM_STATE_DESCEND] = {
        [FSM_STATE_DESCEND]   = true,
        [FSM_STATE_TOUCHDOWN] = true  /* T9 */
    },
    [FSM_STATE_TOUCHDOWN] = {
        [FSM_STATE_TOUCHDOWN] = true
    }
};

void fsm_init(fsm_context_t *ctx)
{
    if (ctx == NULL) {
        return;
    }

    memset(ctx, 0, sizeof(*ctx));
    ctx->state = FSM_STATE_STANDBY;
    ctx->log_rate = FSM_LOG_RATE_LOW;
}

void fsm_update_with_tables(fsm_context_t *ctx,
                            const fsm_input_t *in,
                            fsm_output_t *out,
                            const fsm_step_fn_t step_table[FSM_STATE_COUNT],
                            const fsm_enter_fn_t enter_table[FSM_STATE_COUNT])
{
    fsm_state_t next;

    if ((ctx == NULL) || (in == NULL) || (out == NULL) ||
        (step_table == NULL) || (enter_table == NULL)) {
        return;
    }

    if ((unsigned int)ctx->state >= (unsigned int)FSM_STATE_COUNT) {
        return;
    }

    /*
     * 1. Reset output and all one-shot action requests.
     * TODO(spec): Conservative choices for Q14 (all request_* one-shot) and
     *             Q15 (prev_state initialized to ctx->state).
     */
    memset(out, 0, sizeof(*out));
    out->prev_state = ctx->state;
    out->actions.log_rate = ctx->log_rate;
    out->cmd_result = FSM_CMD_REJECTED_NONE;
    out->cmd_generation = 0U;
    out->state_changed = false;

    /*
     * 2. Command consumption.
     * TODO(spec): Q2 (in->command.id vs out->cmd_generation), Q11 (FSM_CMD_NONE).
     */
    if (in->command.valid &&
        (!ctx->has_consumed || (in->command.id != ctx->last_consumed_id))) {
        ctx->new_command = true;
        ctx->cmd = in->command.cmd;
        ctx->last_consumed_id = in->command.id;
        ctx->has_consumed = true;
        out->cmd_generation = in->command.id;
        out->cmd_result = FSM_CMD_REJECTED_ILLEGAL_STATE;
    } else {
        ctx->new_command = false;
        ctx->cmd = FSM_CMD_NONE;
    }

    /* 3. Sensor validity diagnostic. */
    out->sensor_invalid = !in->nav.valid;

    /* 4. Dispatch current state's step handler. */
    next = ctx->state;
    if (step_table[ctx->state] != NULL) {
        next = step_table[ctx->state](ctx, in, out);
    }

    /* 5. Validate (ctx->state -> next) against allowed T1-T9 matrix. */
    if (((unsigned int)next >= (unsigned int)FSM_STATE_COUNT) ||
        !k_allowed_transitions[ctx->state][next]) {
        next = ctx->state;
    }

    /* 6. Apply state transition and invoke new state's enter hook once. */
    if (next != ctx->state) {
        out->prev_state = ctx->state;
        ctx->state = next;
        ctx->state_entry_ms = in->timestamp_ms;
        out->state_changed = true;

        if (enter_table[ctx->state] != NULL) {
            enter_table[ctx->state](ctx, in, out);
        }
    }

    /* 7. Populate final state, elapsed time in state, and persistent log rate. */
    out->state = ctx->state;
    out->time_in_state_ms = in->timestamp_ms - ctx->state_entry_ms;
    out->actions.log_rate = ctx->log_rate;
}

void fsm_update(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)
{
    fsm_update_with_tables(ctx, in, out, k_default_step_table, k_default_enter_table);
}
