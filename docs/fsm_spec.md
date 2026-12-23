# SPARK-1 FSM Spec v0.2

**狀態：Draft，待學長簽核** · 作者：Tingyu · 來源：學長的「火箭概念設計與功能需求確認」投影片（p.14）

> 這份 spec 是整個 FSM 的契約。簽核之後，state enum、轉換表、`fsm_input_t`、`fsm_output_t` 只能由 Tingyu 修改，其他人有疑問請開 issue。標記 **\[給定\]** 的數值來自投影片；標記 **\[提案\]** 是我補上的設計決定，需要學長確認；標記 **\[TBD\]** 是投影片沒有寫、必須有人決定的值。
>
> **v0.2 變更摘要**：將 `actions`（`request_*` 與 `log_rate`）移出 FSM。FSM 專責狀態管理與指令合法性守門；開傘、校正、記錄速率、log flush 與 Debug 實體動作改由上層各子系統（例如 `deploy_parachute_update(&fsm_out, ...)`、`logger_update(&fsm_out)`）依 `fsm_output_t` 自行判斷並加上自身 interlock。

---

## 1. 設計原則

1. **FSM 是純邏輯**：吃一份 input，吐一份 output，不碰硬體、不碰全域變數、不呼叫 HAL。
2. **FSM 只管狀態與指令守門，不執行也不直接發出實體動作請求**：FSM 只輸出目前狀態（`state`）、切換事件（`state_changed` / `prev_state`）、停留時間與指令是否被接受（`cmd_result`）。開傘、校正、logger 記錄速率與 flush 等動作皆由上層各子系統模組讀取 `fsm_output_t` 並搭配自身 interlock（defense in depth）決定。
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
| APOGEE | 到達頂點，上層航電模組據此作動引導傘（drogue） | 飛行 · 自動 |
| DESCEND | 主傘開啟階段下降 | 飛行 · 自動 |
| TOUCHDOWN | 著陸 | 飛行 · 自動（終態） |

---

## 3. 轉換表

| # | From | To | 類型 | 條件 |
| --- | --- | --- | --- | --- |
| T1 | STANDBY | PREFLIGHT | 手動 | 收到 `CMD_TO_PREFLIGHT` |
| T2 | PREFLIGHT | STANDBY | 手動 | 收到 `CMD_TO_STANDBY` |
| T3 | PREFLIGHT | DEBUG | 手動 | 收到 `CMD_TO_DEBUG` |
| T4 | DEBUG | PREFLIGHT | 手動 | 收到 `CMD_TO_PREFLIGHT` |
| T5 | PREFLIGHT | ASCENT | 自動 | `加速度 > 3g` **且** `高度 > 50m` **\[給定\]**，連續 `ASCENT_DEBOUNCE_SAMPLES`（7 個取樣）**\[已定案\]**，且 preflight 前置條件滿足（見 §6.2）**\[提案\]** |
| T6 | ASCENT | COASTING | 自動 | 燃盡：`加速度變化率 < 0` 連續 `BURNOUT_DEBOUNCE_SAMPLES`（5 筆資料）**或** 發射後飛行時間 `≥ BURNOUT_FLIGHT_TIME_MS`（7.6 s）**\[給定\]** |
| T7 | COASTING | APOGEE | 自動 | `alt_agl_cm ≥ APOGEE_ALT_CM`（3100 m）**或** `vel_z_cmps < APOGEE_VEL_THRESH_CMPS`（25 m/s）**或** 發射後飛行時間 `≥ APOGEE_FLIGHT_TIME_MS`（26.1 s）**\[給定\]** |
| T8 | APOGEE | DESCEND | 自動 | `alt_agl_cm ≤ 30000`（300 m，下降中）**\[給定\] 需要備援方案 ?** |
| T9 | DESCEND | TOUCHDOWN | 自動 | 著陸判定：高度變化量與加速度長時間幾近靜止 **\[TBD\]** |

**沒有列出的轉換一律禁止。** 例如 STANDBY 不能直接進 ASCENT；DEBUG 不能直接進 ASCENT。

---

## 4. 輸入：`fsm_input_t`

所有數值使用整數與固定單位，不用 float，避免跨平台差異。**\[提案\] (寫入 protocol)**

```c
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
        uint32_t    id;           // 單調遞增的指令身份，用來避免重複消費
        fsm_cmd_t   cmd;
    } command;
} fsm_input_t;
```

**規則：**

- `command.generation` 與 FSM 內部保存的 `last_consumed_generation` 不同，才算新指令，消費後立即更新。
- `nav.valid == false` 時，所有依賴感測器的自動轉換暫停，並在 output 回報 `sensor_invalid`。

---

## 5. 輸出：`fsm_output_t`

```c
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

    // 指令回報（FSM 只當守門員回報合法與否，實體動作由上層子系統執行）
    uint32_t          cmd_generation;    // 對應的指令 generation
    fsm_cmd_result_t  cmd_result;

    // 診斷
    bool sensor_invalid;
} fsm_output_t;
```

**規則：**
- `state_changed` 只在狀態切換發生的那一圈 loop 為 `true`，下一圈自動回到 `false`；上層子系統（例如開傘模組、logger 模組）可依 `state` 與 `state_changed` 搭配自身鎖存狀態決定是否作動。
- 非狀態切換指令（例如 `FSM_CMD_CALIBRATE`、`FSM_CMD_DEBUG_*`）由 FSM 依當前狀態決定是否回報 `FSM_CMD_ACCEPTED`；上層對應模組僅在收到 `FSM_CMD_ACCEPTED` 時執行動作。

---

## 6. 各狀態規格

### 6.1 STANDBY

- **接受指令**：`TO_PREFLIGHT`
- **離開**：T1
- **上層子系統行為（非 FSM 實作）**：Logger 採地面低速記錄。

### 6.2 PREFLIGHT

- **接受指令**：`TO_STANDBY`、`TO_DEBUG`、`CALIBRATE`（收到 `CALIBRATE` 回報 `FSM_CMD_ACCEPTED` 且維持在 `PREFLIGHT`）
- **前置條件**（T5 自動起飛判定生效的先決條件）**\[提案\]**：`rbf_removed == true` 且 `calibrated == true` 且 `selfcheck_ok == true`。不滿足時，即使加速度與高度達標也**不得**進入 ASCENT。
- **離開**：T2、T3、T5
- **上層子系統行為（非 FSM 實作）**：Logger 採地面低速記錄；校正模組於 `FSM_CMD_CALIBRATE` 獲 `FSM_CMD_ACCEPTED` 時執行感測器校正。

### 6.3 DEBUG

- **接受指令**：`TO_PREFLIGHT`、`DEBUG_SET_PAYLOAD`、`DEBUG_DEMO_DROGUE`、`DEBUG_DEMO_MAIN`、`DEBUG_START_HIL`、`DEBUG_STOP_HIL`
- **安全規則 \[提案\]**：示範降落傘會觸發實體動作，上層致動器層必須另設雙重確認（armed 旗標加上獨立指令），FSM 僅負責狀態閘道檢查並回報 `cmd_result`。
- **不可自動離開**，只能 T4。
- **上層子系統行為（非 FSM 實作）**：Logger 採地面低速記錄；Debug / 致動器模組依 `state == DEBUG` 與 `cmd_result == FSM_CMD_ACCEPTED` 執行對應動作。

### 6.4 ASCENT

- **接受指令**：無（飛行中忽略所有地面指令，並回報 `REJECTED_ILLEGAL_STATE`）
- **離開**：T6
- **上層子系統行為（非 FSM 實作）**：Logger 切換為飛行高速記錄。

### 6.5 COASTING

- **接受指令**：無
- **離開**：T7

### 6.6 APOGEE

- **接受指令**：無
- **離開**：T8
- **上層子系統行為（非 FSM 實作）**：開傘模組偵測進入 `APOGEE`（搭配自身鎖存與 interlock）後作動引導傘（drogue）。

### 6.7 DESCEND

- **接受指令**：無
- **離開**：T9
- **上層子系統行為（非 FSM 實作）**：開傘模組偵測進入 `DESCEND`（搭配自身鎖存與 interlock）後作動主傘（main）。

### 6.8 TOUCHDOWN

- **接受指令**：無
- **終態**，不再離開（要重啟才能回到 STANDBY）。
- **上層子系統行為（非 FSM 實作）**：Logger 切回低速記錄並將資料 flush 到儲存媒體。

---

## 7. 設定參數

| 參數 | 值 | 來源 |
| --- | --- | --- |
| `ASCENT_ACC_THRESH_MG` | 3000（3 g） | **\[給定\]**（p.14） |
| `ASCENT_ALT_THRESH_CM` | 5000（50 m） | **\[給定\]**（p.14） |
| `ASCENT_DEBOUNCE_SAMPLES` | 7（連續 7 個取樣） | **\[已定案\]** |
| `BURNOUT_DEBOUNCE_SAMPLES` | 5（連續 5 筆 `加速度變化率 < 0`） | **\[給定\]**（p.14） |
| `BURNOUT_FLIGHT_TIME_MS` | 7600（7.6 s） | **\[給定\]**（p.2、p.10、p.14、p.16） |
| `APOGEE_ALT_CM` | 310000（3100 m） | **\[給定\]**（p.14） |
| `APOGEE_VEL_THRESH_CMPS` | 2500（25 m/s） | **\[給定\]**（p.14） |
| `APOGEE_FLIGHT_TIME_MS` | 26100（26.1 s） | **\[給定\]**（p.2、p.9、p.10、p.14、p.16） |
| `MAIN_DEPLOY_ALT_CM` | 30000（300 m） | **\[給定\]**（p.2、p.10、p.14、p.16） |
| `LANDING_STILL_MS` | TBD | **\[TBD\]** |
| `LANDING_VEL_THRESH_CMPS` | TBD（參考：主傘下降速率 7.48 m/s，落海後需考慮海浪晃動） | **\[TBD\]** |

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

回傳值是「下一個狀態」，沒有轉換就回傳自己。狀態切換時的去彈跳計數器重置由 `fsm_update()` 統一處理。
