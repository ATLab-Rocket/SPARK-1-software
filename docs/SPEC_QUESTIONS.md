# SPARK-1 FSM 規格待確認問題清單（SPEC QUESTIONS）

本文件追蹤對照 `docs/fsm_spec.md` 建立與演進程式碼骨架時，發現的所有規格疑問、矛盾點與 `[TBD]` 參數。
**原則**：尚未解決的問題請勿在程式碼中私自猜測答案；已解決的問題保留紀錄並標註 `[已解決]` 與解法，方便團隊追溯設計脈絡。

---

## 一、核心項目（Q1–Q5）

### Q1. `[已解決]` T7 垂直速度條件符號疑似寫反（`vel_z_cmps >= 0`）
- **原問題說明**：v0.1 第 3 節 T7 寫成 `垂直速度 >= 0`，與第 4 節「向上為正」矛盾，會在剛進入 `COASTING` 時立即誤觸發。
- **解法（對照投影片 p.14）**：投影片明確定義 T7 為 **`高度達到 3100m` 或 `速度 < 25 m/s` 或 `到達 26.1 秒飛行時間`**。已將規格與 `fsm_config.h` 更新為 `APOGEE_ALT_CM = 310000`、`APOGEE_VEL_THRESH_CMPS = 2500`（`vel_z_cmps < 2500`）、`APOGEE_FLIGHT_TIME_MS = 26100U`。
- **後續提醒**：實作 T7 時需確認 `APOGEE_FLIGHT_TIME_MS` 的計時起點（進入 `ASCENT` 的 `liftoff_ms`），並評估 `vel_z_cmps < 2500` 是否需搭配 debounce 避免雜訊。

### Q2. `[待確認]` `command.id` 與 `command.generation` 命名不一致
- **規格位置**：第 4 節（`fsm_input_t.command` 結構與規則）、第 5 節（`fsm_output_t.cmd_generation`）
- **問題說明**：`fsm_input_t.command` 裡的欄位名稱是 `uint32_t id`，但第 4 節下方規則文字寫的是 `command.generation` 與 `last_consumed_generation`，而 `fsm_output_t` 裡的回報欄位名稱又叫 `uint32_t cmd_generation`。
- **骨架目前保守做法**：完全照規格書原封不動保留結構欄位（輸入用 `in->command.id`，輸出用 `out->cmd_generation`），分派器在消費新指令時把 `in->command.id` 抄進 `out->cmd_generation`。
- **待確認**：未來協議與規格書要統一採用 `id` 還是 `generation`？

### Q3. `[待確認]` T8 缺乏備援方案與「下降中」判定定義
- **規格位置**：第 3 節（轉換 T8）
- **問題說明**：T8 寫 `alt_agl_cm <= 30000`（300 m，下降中）並標註「需要備援方案 ?」，但未定義備援條件（例如開引導傘後經過固定秒數的計時器備援、或氣壓計失效時如何處理），也未明訂「下降中」是否要同時檢查 `vel_z_cmps < 0`。
- **投影片參考數據**：p.16 模擬圖顯示主傘約於 `t ≈ 92 s` 展開、著陸於 `t ≈ 127 s`；p.8 需求 `AV-2` 亦要求航電回收啟動需有額外獨立或冗餘設計。
- **待確認**：T8 的備援方案與下降方向檢查條件為何？

### Q4. `[已解決]` Log 記錄頻率（Hz）尚未定義
- **原問題說明**：v0.1 規格定義了 `FSM_LOG_RATE_LOW` 與 `FSM_LOG_RATE_HIGH`，但未定義實際對應的記錄頻率（Hz）。
- **解法（v0.2 架構重構）**：已將 `fsm_log_rate_t` 與 `actions` 整體移出 FSM。記錄速率與具體 Hz 設定改由上層 `logger` 模組自行依據 `fsm_output_t.state` 決定，不再屬於 FSM 介面責任。

### Q5. `[已解決]` 骨架新增了 `enter` hook（`fsm_<state>_enter`）
- **原問題說明**：v0.1 規格第 8 節僅定義 `fsm_<state>_step()`，初版骨架額外新增 `fsm_<state>_enter()` 來放第 6 節進入動作。
- **解法（v0.2 架構重構）**：移出 `actions` 與 `log_rate` 後已移除全部 `fsm_<state>_enter()` 與 `enter_table`，改由 `fsm_update()` 在狀態切換時統一呼叫 `fsm_debounce_reset()` 重置去彈跳計數器。現在完全符合規格書第 8 節「每個狀態只有一個 `fsm_<state>_step()`」。

---

## 二、細讀規格書後額外發現的疑問與 `[TBD]` 項目（Q6–Q15）

### Q6. `[已解決]` `TOUCHDOWN` 要求「請求 log flush」，但 `fsm_output_t.actions` 沒有對應欄位
- **原問題說明**：v0.1 第 6.8 節寫 TOUCHDOWN 進入動作要請求將 log flush 到儲存媒體，但第 5 節 `fsm_output_t.actions` 沒有對應欄位。
- **解法（v0.2 架構重構）**：已將整個 `actions` 結構移出 FSM；log flush 與降速改由上層 `logger` 模組在偵測到 `out.state == FSM_STATE_TOUCHDOWN`（與 `out.state_changed`）時自行執行。

### Q7. `[部分解決]` 第 7 節 `[TBD]` / `[提案]` 參數尚未完全定案，且 T9 缺少對應常數
- **規格位置**：第 3 節（T5、T6、T9）、第 7 節（設定參數）
- **已定案並更新至 `fsm_config.h`**：
  - `ASCENT_DEBOUNCE_SAMPLES = 7U`（連續 7 個取樣）
  - `BURNOUT_DEBOUNCE_SAMPLES = 5U`（連續 5 筆 `加速度變化率 < 0`，取代原 `BURNOUT_ACC_MG`）
  - `BURNOUT_FLIGHT_TIME_MS = 7600U`（發射後 7.6 秒，取代原 `BURNOUT_HOLD_MS`）
  - `APOGEE_VEL_THRESH_CMPS = 2500`（25 m/s）
  - `APOGEE_FLIGHT_TIME_MS = 26100U`（26.1 秒飛行時間）
- **待水面感測器模擬測試後定案、目前維持 `[TBD]` 的 2 個參數**：
  - `LANDING_STILL_MS`（`[TBD]`）
  - `LANDING_VEL_THRESH_CMPS`（`[TBD]`；投影片 p.2/10/16 僅給出主傘穩定下降／觸水速率 `7.48 m/s = 748 cm/s`，且火箭降落於海面漂浮，訂定門檻時需考量海浪上下晃動）
  - 另外，T9 條件描述為「高度變化量與加速度長時間幾近靜止」，第 7 節目前仍未列出高度變化量門檻與加速度靜止門檻常數（可於水面實測後一併確認是否納入）。
- **骨架目前保守做法**：尚未定案的 2 個參數在 `fsm_config.h` 維持 `0` / `0U` 佔位並標註 `TODO(spec)`。

### Q8. `[已解決]` T6 時間制（`BURNOUT_HOLD_MS`）與取樣次數制（`fsm_debounce_t`）的對應方式
- **原問題說明**：v0.1 第 3/7 節使用毫秒（`BURNOUT_HOLD_MS`），但 `fsm_context_t` 的 `fsm_debounce_t` 是以取樣次數計數。
- **解法（對照投影片 p.14）**：投影片明確採用**雙條件 OR**：
  1. `加速度變化率 < 0 連續 5 筆資料`（取樣次數制 → `BURNOUT_DEBOUNCE_SAMPLES = 5U`，直接對應 `ctx->burnout_debounce`）；
  2. **或** `發射後達到 7.6 秒`（飛行時間超時 → `BURNOUT_FLIGHT_TIME_MS = 7600U`）。
- **實作待補項目**：開始實作 T6 / T7 邏輯前，`fsm_context_t` 需新增 `liftoff_ms`（進入 `ASCENT` 時記錄，供 7.6 s 與 26.1 s 計算飛行時間）以及 `prev_acc_axial_mg` / `has_prev_acc`（供 T6 計算加速度變化率 `< 0`）。另建議確認固態引擎推力曲線在燃盡前若短暫下降，是否需搭配最低飛行時間或加速度上限避免過早進入 `COASTING`。

### Q9. `[待確認]` T7 / T8 / T9 是否也需要去彈跳（debounce）計數器
- **規格位置**：第 1 節原則 5、第 3 節（T7、T8、T9）
- **問題說明**：第 1 節原則 5 提到「任何由感測器觸發的自動轉換，必須連續 N 個取樣成立才算」，但目前 `fsm_context_t` 只配置了 T5 與 T6 兩個 `fsm_debounce_t`，第 7 節也尚未定義 T7 / T8 / T9 的取樣次數常數。
- **待確認**：T7、T8、T9 是否也要在 `fsm_context_t` 新增各自的 `fsm_debounce_t` 並在 `fsm_config.h` 補上對應取樣數？

### Q10. `[待確認]` 規格內文與 enum 的指令名稱前綴不統一（文件細節）
- **規格位置**：第 3 節（`CMD_TO_*`）、第 4 節（`FSM_CMD_*`）、第 6 節（`TO_*`、`CALIBRATE`、`DEBUG_*`）
- **問題說明**：第 4 節 C enum 全部都有 `FSM_CMD_` 前綴，但第 3、6 節表格使用了省略前綴的簡稱。實作一律以第 4 節 `FSM_CMD_*` 為準，建議簽核前順手統一文件名稱。

### Q11. `[待確認]` 收到 `command.valid == true` 但 `command.cmd == FSM_CMD_NONE` 時的行為
- **規格位置**：第 4 節（`fsm_cmd_t`、`fsm_input_t.command`）
- **問題說明**：規格未說明當 `valid == true` 且 `id` 是新的，但 `cmd` 卻是 `FSM_CMD_NONE` 時該忽略還是拒絕。
- **骨架目前保守做法**：只要 `valid == true` 且 `id` 未消費過，分派器一律視為新指令消費掉 `id`，並預設回報 `FSM_CMD_REJECTED_ILLEGAL_STATE`。

### Q12. `[待確認]` `FSM_CMD_REJECTED_PRECONDITION` 的具體觸發情境未定義
- **規格位置**：第 5 節（`fsm_cmd_result_t`）、第 6.2 節（PREFLIGHT）
- **問題說明**：輸出結果有定義 `FSM_CMD_REJECTED_PRECONDITION`（前置條件不滿足），但第 6 節目前寫到的前置條件只用於自動轉換 T5，並未說明哪些「指令」應該回傳 `FSM_CMD_REJECTED_PRECONDITION`（例如：`nav.valid == false` 時送 `FSM_CMD_CALIBRATE`？）。
- **待確認**：哪些手動指令在什麼條件下需要回傳 `FSM_CMD_REJECTED_PRECONDITION`？

### Q13. `[待確認]` 初始化後首次呼叫 `fsm_update()` 的 `state_entry_ms` 基準點
- **規格位置**：第 4 節（`timestamp_ms`）、第 5 節（`time_in_state_ms`）
- **問題說明**：`fsm_init()` 會把 `state_entry_ms` 清為 `0`。如果上層在開機一段時間後才第一次呼叫 `fsm_update()`（此時 `in->timestamp_ms > 0`），則在首次轉狀態前，`STANDBY` 的 `time_in_state_ms` 會等於 `in->timestamp_ms - 0`。
- **待確認**：這樣是否可接受，或是希望在第一次呼叫 `fsm_update()` 時把 `state_entry_ms` 對齊成當下的 `timestamp_ms`？

### Q14. `[已解決]` 非開傘動作請求的 one-shot（單次觸發）範圍
- **原問題說明**：v0.1 第 5 節只點名 `request_deploy_*` 是 one-shot，未明寫其他 `request_*` 旗標是否也為 one-shot。
- **解法（v0.2 架構重構）**：已將整個 `actions`（含所有 `request_*`）移出 FSM。現在 FSM 輸出的邊緣觸發事件只有 `out->state_changed`（每圈由 `fsm_update()` 清為 `false`，僅在切換當下為 `true`）與 `out->cmd_result`（本圈指令是否獲准），不再存在 `request_*` 鎖存或清除範圍的歧義。

### Q15. `[待確認]` 狀態沒有切換時（`state_changed == false`），`out->prev_state` 的值
- **規格位置**：第 5 節（`fsm_output_t`）
- **問題說明**：規格未明寫本圈沒有發生狀態切換時，`out->prev_state` 應填入什麼。
- **骨架目前保守做法**：每圈開頭預設將 `out->prev_state` 設為當前狀態 `ctx->state`，確保永遠不會出現未初始化的垃圾值（有切換時則為切換前的狀態）。
