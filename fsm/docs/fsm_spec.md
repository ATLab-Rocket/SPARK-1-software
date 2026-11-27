# FARCX FSM Spec v0.1

**狀態：Draft，待學長簽核** · 作者：Tingyu · 來源：學長的「火箭概念設計與功能需求確認」投影片（p.14）

> 這份 spec 是整個 FSM 的契約。簽核之後，state enum、轉換表、`fsm_input_t`、`fsm_output_t` 只能由 Tingyu 修改，其他人有疑問請開 issue。 標記 **\[給定\]** 的數值來自投影片；標記 **\[提案\]** 是我補上的設計決定，需要學長確認；標記 **\[TBD\]** 是投影片沒有寫、必須有人決定的值。

---

## 1. 設計原則

1. **FSM 是純邏輯**：吃一份 input，吐一份 output，不碰硬體、不碰全域變數、不呼叫 HAL。
2. **FSM 只「請求」動作**：開傘、記錄速率等都是 `fsm_output_t` 裡的 request，真正執行前由 actuator 層再做自己的 interlock（defense in depth）。
3. **單一寫入者**：只有 `fsm_update()` 能改變 `state`。
4. **飛行中只能前進**：進入 `ASCENT` 之後，不允許回到 `STANDBY` / `PREFLIGHT` / `DEBUG`。
5. **轉換條件要 debounce**：任何由感測器觸發的自動轉換，必須連續 N 個取樣成立才算 **\[提案\]**，避免單點雜訊造成誤觸發。

---

## 2. 狀態定義（State enum）

```c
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
```

| 狀態 | 意義 | 類型 |
| --- | --- | --- |
| STANDBY | 待機，未準備飛行 | 地面 · 手動進出 |
| PREFLIGHT | 飛行前準備：拔出 RBF（Remove Before Flight）、校正感測器 | 地面 · 手動進出 |
| DEBUG | 設定酬載、示範降落傘、示範飛行邏輯 HIL | 地面 · 僅手動，僅限 PREFLIGHT 進入 |
| ASCENT | 動力飛行（推力階段） | 飛行 · 自動 |
| COASTING | 無動力滑行上升 | 飛行 · 自動 |
| APOGEE | 到達頂點，航電作動降落傘（引導傘 / drogue） | 飛行 · 自動 |
| DESCEND | 主傘開啟後下降 | 飛行 · 自動 |
| TOUCHDOWN | 著陸 | 飛行 · 自動（終態） |

---

## 3. 轉換表

| # | From | To | 類型 | 條件 |
| --- | --- | --- | --- | --- |
| T1 | STANDBY | PREFLIGHT | 手動 | 收到 `CMD_TO_PREFLIGHT` |
| T2 | PREFLIGHT | STANDBY | 手動 | 收到 `CMD_TO_STANDBY` |
| T3 | PREFLIGHT | DEBUG | 手動 | 收到 `CMD_TO_DEBUG` |
| T4 | DEBUG | PREFLIGHT | 手動 | 收到 `CMD_TO_PREFLIGHT` |
| T5 | PREFLIGHT | ASCENT | 自動 | `加速度`` ``>`` ``3g`**且** `高度`` ``>`` ``50``m` **\[給定\]**，連續 N 個取樣 **\[提案\]**，且 preflight 前置條件滿足（見 §6.2）**\[提案\]** |
| T6 | ASCENT | COASTING | 自動 | 推力加速度下降（燃盡）：`acc_axial_mg < BURNOUT_ACC_MG` 持續 `BURNOUT_HOLD_MS` **\[TBD\]** |
| T7 | COASTING | APOGEE | 自動 | `高度` `≥ 31``00m`**\[給定\] , or **`垂直速度 >= 0` |
| T8 | APOGEE | DESCEND | 自動 | `alt_agl_cm ≤ 30000`（300 m，下降中）**\[給定\] 需要備援方案 ****?** |
| T9 | DESCEND | TOUCHDOWN | 自動 | 著陸判定：高度變化量與加速度長時間幾近靜止 **\[TBD\]** |

**沒有列出的轉換一律禁止。** 例如 STANDBY 不能直接進 ASCENT；DEBUG 不能直接進 ASCENT。

---

## 4. 輸入：`fsm_input_t`

所有數值使用整數與固定單位，不用 float，避免跨平台差異。**\[提案\] ****(寫入 protocol)**** **

```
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
```

**規則：**

- `command.generation` 與 FSM 內部保存的 `last_consumed_generation` 不同，才算新指令，消費後立即更新。
- `nav.valid == false` 時，所有依賴感測器的自動轉換暫停，並在 output 回報 `sensor_invalid`。

---

## 5. 輸出：`fsm_output_t`

```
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
```

**規則：** `request_deploy_*` 是 **one-shot**，只在轉換發生的那個 loop 為 true，下一個 loop 必須清為 false；actuator 層負責鎖存並執行。

---

## 6. 各狀態規格

### 6.1 STANDBY

- **進入動作**：`log_rate = LOW`
- **接受指令**：`TO_PREFLIGHT`
- **離開**：T1

### 6.2 PREFLIGHT

- **進入動作**：`log_rate = LOW`
- **接受指令**：`TO_STANDBY`、`TO_DEBUG`、`CALIBRATE`
- **前置條件**（T5 自動起飛判定生效的先決條件）**\[提案\]**：`rbf_removed == true` 且 `calibrated == true` 且 `selfcheck_ok == true`。不滿足時，即使加速度與高度達標也**不得**進入 ASCENT。
- **離開**：T2、T3、T5

### 6.3 DEBUG

- **進入動作**：`log_rate = LOW`
- **接受指令**：`TO_PREFLIGHT`、`DEBUG_SET_PAYLOAD`、`DEBUG_DEMO_DROGUE`、`DEBUG_DEMO_MAIN`、`DEBUG_START_HIL`、`DEBUG_STOP_HIL`
- **安全規則 \[提案\]**：示範降落傘會觸發實體動作，必須在 actuator 層另設雙重確認（armed 旗標加上獨立指令），FSM 只轉發 request。
- **不可自動離開**，只能 T4。

### 6.4 ASCENT

- **進入動作**：`log_rate = HIGH`
- **接受指令**：無（飛行中忽略所有地面指令，並回報 `REJECTED_ILLEGAL_STATE`）
- **離開**：T6

### 6.5 COASTING

- **進入動作**：無
- **離開**：T7

### 6.6 APOGEE

- **進入動作**：`request_deploy_drogue = true`（one-shot）
- **離開**：T8

### 6.7 DESCEND

- **進入動作**：`request_deploy_main = true`（one-shot）
- **離開**：T9

### 6.8 TOUCHDOWN

- **進入動作**：`log_rate = LOW`，並請求將 log flush 到儲存媒體
- **終態**，不再離開（要重啟才能回到 STANDBY）。

---

## 7. 設定參數

| 參數 | 值 | 來源 |
| --- | --- | --- |
| `ASCENT_ACC_THRESH_MG` | 3000 | **\[給定\]** |
| `ASCENT_ALT_THRESH_CM` | 5000 | **\[給定\]** |
| `ASCENT_DEBOUNCE_SAMPLES` | TBD（建議 5 至 10 個取樣） | **\[提案\]** |
| `BURNOUT_ACC_MG` | TBD | **\[TBD\]** |
| `BURNOUT_HOLD_MS` | TBD | **\[TBD\]** |
| `APOGEE_ALT_CM` | 310000 | **\[給定\]** |
| `MAIN_DEPLOY_ALT_CM` | 30000 | **\[給定\]** |
| `LANDING_STILL_MS` | TBD | **\[TBD\]** |
| `LANDING_VEL_THRESH_CMPS` | TBD | **\[TBD\]** |

所有參數集中在 `fsm_config.h`，handler 內不得出現 magic number。

---

## 8. code style

**介面一律是純函式：**

```c
void fsm_update(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
```

每個 state handler 的簽名統一為：

```c
fsm_state_t fsm_<state>_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
```

回傳值是「下一個狀態」，沒有轉換就回傳自己。
