# FARCX FSM 規格待確認問題清單（SPEC QUESTIONS）

本文件整理對照 `docs/fsm_spec.md` 建立程式碼骨架時，發現的所有規格疑問、矛盾點、`[TBD]` 參數，以及骨架額外新增的設計。
**原則：請勿在程式碼中私自決定答案**；待維護者與學長確認後，先更新 `docs/fsm_spec.md`，再同步修改對應程式碼與 `fsm_config.h`。

---

## 一、已知待確認問題（核心項目）

### Q1. T7 垂直速度條件符號疑似寫反（`vel_z_cmps >= 0`）
- **規格位置**：第 3 節（轉換 T7）、第 4 節（`nav.vel_z_cmps`）
- **問題說明**：第 4 節定義垂直速度 `vel_z_cmps` 為「向上為正」。但第 3 節 T7 寫 `高度 >= 3100m, or 垂直速度 >= 0`。在無動力滑行上升階段（`COASTING`），火箭正在往上飛、`vel_z_cmps` 本來就是正的，若寫 `>= 0` 會在剛燃盡進入 `COASTING` 的第一個 loop 就立刻誤判到達頂點。
- **待確認**：T7 原本意思是否應為 `vel_z_cmps <= 0`？另外是否需要搭配 debounce（連續多筆取樣成立）？

### Q2. `command.id` 與 `command.generation` 命名不一致
- **規格位置**：第 4 節（`fsm_input_t.command` 結構與規則）、第 5 節（`fsm_output_t.cmd_generation`）
- **問題說明**：`fsm_input_t.command` 裡的欄位名稱是 `uint32_t id`，但第 4 節下方規則文字寫的是 `command.generation` 與 `last_consumed_generation`，而 `fsm_output_t` 裡的回報欄位名稱又叫 `uint32_t cmd_generation`。
- **骨架目前保守做法**：完全照規格書原封不動保留結構欄位（輸入用 `in->command.id`，輸出用 `out->cmd_generation`），分派器在消費新指令時把 `in->command.id` 抄進 `out->cmd_generation`。
- **待確認**：未來協議與規格書要統一採用 `id` 還是 `generation`？

### Q3. T8 缺乏備援方案與「下降中」判定定義
- **規格位置**：第 3 節（轉換 T8）
- **問題說明**：T8 寫 `alt_agl_cm <= 30000`（300 m，下降中）並標註「需要備援方案 ?」，但未定義備援條件（例如開引導傘後經過固定秒數的計時器備援、或氣壓計失效時如何處理），也未明訂「下降中」是否要同時檢查 `vel_z_cmps < 0`。
- **待確認**：T8 的備援方案與下降方向檢查條件為何？

### Q4. Log 記錄頻率（Hz）尚未定義
- **規格位置**：第 5 節（`fsm_log_rate_t`）
- **問題說明**：規格只定義了 `FSM_LOG_RATE_LOW`（地面狀態）與 `FSM_LOG_RATE_HIGH`（飛行狀態），尚未定義兩者實際對應的記錄頻率（Hz）。
- **待確認**：LOW 與 HIGH 分別對應幾 Hz？（由規格書定義，或交由 logger 層自行決定？）

### Q5. 骨架新增了 `enter` hook（`fsm_<state>_enter`）
- **規格位置**：第 6 節（各狀態進入動作）、第 8 節（code style）
- **問題說明**：第 8 節只定義了 `fsm_<state>_step()`。為了讓第 6 節的「進入動作」（例如切換 `log_rate`、單次觸發請求）有清楚且只執行一次的位置，骨架額外新增了 `void fsm_<state>_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out)`，由 `fsm_update()` 在狀態剛切換完成的那一圈自動呼叫一次。
- **待確認**：是否將 `fsm_<state>_enter()` 正式補寫進 `docs/fsm_spec.md` 第 8 節？

---

## 二、細讀規格書後額外發現的疑問與 `[TBD]` 項目

### Q6. `TOUCHDOWN` 要求「請求 log flush」，但 `fsm_output_t.actions` 沒有對應欄位
- **規格位置**：第 5 節（`fsm_output_t.actions`）、第 6.8 節（TOUCHDOWN）
- **問題說明**：第 6.8 節寫 TOUCHDOWN 的進入動作是「`log_rate = LOW`，並請求將 log flush 到儲存媒體」，但第 5 節的 `fsm_output_t.actions` 結構內並沒有 `request_log_flush` 欄位。
- **骨架目前保守做法**：不私自修改 `fsm_output_t` 結構；`fsm_touchdown.c` 目前只設定 `ctx->log_rate = FSM_LOG_RATE_LOW`，並留下 `TODO(spec)` 註解。
- **待確認**：是否要在 `fsm_output_t.actions` 新增 `bool request_log_flush;`？

### Q7. 第 7 節所有 `[TBD]` / `[提案]` 參數尚未定案，且 T9 缺少對應常數
- **規格位置**：第 3 節（T5、T6、T9）、第 7 節（設定參數）
- **問題說明**：以下 5 個參數尚未有最終定案數值：
  - `ASCENT_DEBOUNCE_SAMPLES`（`[提案]`，建議 5 至 10 個取樣）
  - `BURNOUT_ACC_MG`（`[TBD]`）
  - `BURNOUT_HOLD_MS`（`[TBD]`）
  - `LANDING_STILL_MS`（`[TBD]`）
  - `LANDING_VEL_THRESH_CMPS`（`[TBD]`）
  - 另外，T9 條件描述為「高度變化量與加速度長時間幾近靜止」，但第 7 節目前只列出時間與速度門檻，尚未列出高度變化量門檻與加速度靜止門檻常數。
- **骨架目前保守做法**：在 `fsm_config.h` 先將 `[TBD]` 參數以 `0` / `0U` 佔位並標註 `TODO(spec)`，確保能編譯且不私自捏造飛行數值。

### Q8. T6 時間制（`BURNOUT_HOLD_MS`）與取樣次數制（`fsm_debounce_t`）的對應方式
- **規格位置**：第 3 節（T6）、第 7 節（`BURNOUT_HOLD_MS`）
- **問題說明**：T6 規格使用毫秒（持續 `BURNOUT_HOLD_MS`），但 `fsm_context_t` 預留的去彈跳工具 `fsm_debounce_t` 是以「連續取樣次數」計數，且第 7 節沒有定義主迴圈週期（例如 `FSM_LOOP_PERIOD_MS`）。
- **待確認**：T6 未來是要改用 `in->timestamp_ms` 計算經過毫秒數、改定義 `BURNOUT_DEBOUNCE_SAMPLES`，還是新增主迴圈週期常數來換算？

### Q9. T7 / T8 / T9 是否也需要去彈跳（debounce）計數器
- **規格位置**：第 1 節原則 5、第 3 節（T7、T8、T9）
- **問題說明**：第 1 節原則 5 提到「任何由感測器觸發的自動轉換，必須連續 N 個取樣成立才算」，但目前 `fsm_context_t` 只配置了 T5 與 T6 兩個 `fsm_debounce_t`，第 7 節也尚未定義 T7 / T8 / T9 的取樣次數常數。
- **待確認**：T7、T8、T9 是否也要在 `fsm_context_t` 新增各自的 `fsm_debounce_t` 並在 `fsm_config.h` 補上對應取樣數？

### Q10. 規格內文與 enum 的指令名稱前綴不統一（文件細節）
- **規格位置**：第 3 節（`CMD_TO_*`）、第 4 節（`FSM_CMD_*`）、第 6 節（`TO_*`、`CALIBRATE`、`DEBUG_*`）
- **問題說明**：第 4 節 C enum 全部都有 `FSM_CMD_` 前綴，但第 3、6 節表格使用了省略前綴的簡稱。實作一律以第 4 節 `FSM_CMD_*` 為準，建議簽核前順手統一文件名稱。

### Q11. 收到 `command.valid == true` 但 `command.cmd == FSM_CMD_NONE` 時的行為
- **規格位置**：第 4 節（`fsm_cmd_t`、`fsm_input_t.command`）
- **問題說明**：規格未說明當 `valid == true` 且 `id` 是新的，但 `cmd` 卻是 `FSM_CMD_NONE` 時該忽略還是拒絕。
- **骨架目前保守做法**：只要 `valid == true` 且 `id` 未消費過，分派器一律視為新指令消費掉 `id`，並預設回報 `FSM_CMD_REJECTED_ILLEGAL_STATE`。

### Q12. `FSM_CMD_REJECTED_PRECONDITION` 的具體觸發情境未定義
- **規格位置**：第 5 節（`fsm_cmd_result_t`）、第 6.2 節（PREFLIGHT）
- **問題說明**：輸出結果有定義 `FSM_CMD_REJECTED_PRECONDITION`（前置條件不滿足），但第 6 節目前寫到的前置條件只用於自動轉換 T5，並未說明哪些「指令」應該回傳 `FSM_CMD_REJECTED_PRECONDITION`（例如：`nav.valid == false` 時送 `FSM_CMD_CALIBRATE`？）。
- **待確認**：哪些手動指令在什麼條件下需要回傳 `FSM_CMD_REJECTED_PRECONDITION`？

### Q13. 初始化後首次呼叫 `fsm_update()` 的 `state_entry_ms` 基準點
- **規格位置**：第 4 節（`timestamp_ms`）、第 5 節（`time_in_state_ms`）
- **問題說明**：`fsm_init()` 會把 `state_entry_ms` 清為 `0`。如果上層在開機一段時間後才第一次呼叫 `fsm_update()`（此時 `in->timestamp_ms > 0`），則在首次轉狀態前，`STANDBY` 的 `time_in_state_ms` 會等於 `in->timestamp_ms - 0`。
- **待確認**：這樣是否可接受，或是希望在第一次呼叫 `fsm_update()` 時把 `state_entry_ms` 對齊成當下的 `timestamp_ms`？

### Q14. 非開傘動作請求的 one-shot（單次觸發）範圍
- **規格位置**：第 5 節（輸出規則）
- **問題說明**：第 5 節規則只明確點名 `request_deploy_*` 是 one-shot，沒有明寫 `request_calibration`、`request_hil_start`、`request_hil_stop`、`request_set_payload`、`request_debug_demo_*` 是否也為 one-shot。
- **骨架目前保守做法**：分派器每圈開始一律將所有 `out->actions.request_*` 歸零（全部視為 one-shot），只有 `out->actions.log_rate` 會透過 `ctx->log_rate` 持續保留。

### Q15. 狀態沒有切換時（`state_changed == false`），`out->prev_state` 的值
- **規格位置**：第 5 節（`fsm_output_t`）
- **問題說明**：規格未明寫本圈沒有發生狀態切換時，`out->prev_state` 應填入什麼。
- **骨架目前保守做法**：每圈開頭預設將 `out->prev_state` 設為當前狀態 `ctx->state`，確保永遠不會出現未初始化的垃圾值（有切換時則為切換前的狀態）。
