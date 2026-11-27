/* OWNER: Tingyu */
#ifndef FSM_TYPES_H
#define FSM_TYPES_H

#include <stdbool.h>
#include <stdint.h>

#include "fsm/fsm_util.h"

/* ---- Verbatim from docs/fsm_spec.md Section 2 ---- */
typedef enum {
    FSM_STATE_STANDBY = 0,
    FSM_STATE_PREFLIGHT,
    FSM_STATE_DEBUG,
    FSM_STATE_ASCENT,
    FSM_STATE_COASTING,
    FSM_STATE_APOGEE,
    FSM_STATE_DESCEND,
    FSM_STATE_TOUCHDOWN,
    FSM_STATE_COUNT
} fsm_state_t;

/* ---- Verbatim from docs/fsm_spec.md Section 4 ---- */
typedef enum {
    FSM_CMD_NONE = 0,
    FSM_CMD_TO_STANDBY,
    FSM_CMD_TO_PREFLIGHT,
    FSM_CMD_TO_DEBUG,
    FSM_CMD_CALIBRATE,          // 僅 PREFLIGHT 有效
    FSM_CMD_DEBUG_SET_PAYLOAD,  // 僅 DEBUG 有效
    FSM_CMD_DEBUG_DEMO_DROGUE,  // 僅 DEBUG 有效
    FSM_CMD_DEBUG_DEMO_MAIN,    // 僅 DEBUG 有效
    FSM_CMD_DEBUG_START_HIL,    // 僅 DEBUG 有效
    FSM_CMD_DEBUG_STOP_HIL      // 僅 DEBUG 有效
} fsm_cmd_t;

typedef struct {
    uint32_t timestamp_ms;

    struct {
        bool     valid;           // false = 感測器資料不可信
        int32_t  alt_agl_cm;      // 相對地面高度，單位 cm
        int32_t  vel_z_cmps;      // 垂直速度，向上為正，單位 cm/s
        int32_t  acc_axial_mg;    // 沿火箭軸向加速度，單位 mg（3 G = 3000）
    } nav;

    struct {
        bool rbf_removed;         // RBF 已拔除
        bool calibrated;          // 感測器校正完成
        bool selfcheck_ok;        // 自我檢查通過
    } preflight;

    struct {
        bool        valid;        // 本 loop 是否有新指令
        uint32_t    id;   // 單調遞增的指令身份，用來避免重複消費
        fsm_cmd_t   cmd;
    } command;
} fsm_input_t;

/* ---- Verbatim from docs/fsm_spec.md Section 5 ---- */
typedef enum {
    FSM_LOG_RATE_LOW = 0,   // 地面狀態
    FSM_LOG_RATE_HIGH       // 飛行狀態
} fsm_log_rate_t; // (logger 的紀錄 rate)

typedef enum {
    FSM_CMD_ACCEPTED = 0,
    FSM_CMD_REJECTED_ILLEGAL_STATE,   // 此狀態不接受該指令
    FSM_CMD_REJECTED_PRECONDITION,    // 前置條件不滿足
    FSM_CMD_REJECTED_NONE             // 本 loop 沒有指令
} fsm_cmd_result_t;

typedef struct {
    fsm_state_t      state;
    fsm_state_t      prev_state;
    bool             state_changed;      // 本 loop 是否剛轉換
    uint32_t         time_in_state_ms;

    // 動作請求（FSM 只請求，不執行）
    struct {
        bool request_calibration;
        bool request_deploy_drogue;      // 只在 APOGEE 進入的那一個 loop 為 true
        bool request_deploy_main;        // 只在 DESCEND 進入的那一個 loop 為 true
        bool request_debug_demo_drogue;
        bool request_debug_demo_main;
        bool request_hil_start;
        bool request_hil_stop;
        bool request_set_payload;
        fsm_log_rate_t log_rate;
    } actions;

    // 指令回報
    uint32_t          cmd_generation;    // 對應的指令 generation
    fsm_cmd_result_t  cmd_result;

    // 診斷
    bool sensor_invalid;
} fsm_output_t;

/* ---- Internal FSM Context (POD) ---- */
/* TODO(spec): docs/fsm_spec.md Q2 (command.id vs command.generation),
 *             Q8 (BURNOUT_HOLD_MS vs sample-based debounce), Q9 (T7-T9 debounce). */
typedef struct {
    fsm_state_t    state;
    uint32_t       state_entry_ms;
    bool           has_consumed;
    uint32_t       last_consumed_id;
    bool           new_command;
    fsm_cmd_t      cmd;               /* Valid only when new_command == true */
    fsm_log_rate_t log_rate;          /* Persistent across loops */
    fsm_debounce_t ascent_debounce;   /* T5: PREFLIGHT -> ASCENT */
    fsm_debounce_t burnout_debounce;  /* T6: ASCENT -> COASTING */
} fsm_context_t;

#endif /* FSM_TYPES_H */
