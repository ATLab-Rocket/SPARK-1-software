# FARCX Rocket Flight FSM（C99 狀態機骨架）

純 C99、可在 PC 上獨立編譯的 FARCX 火箭飛行有限狀態機（FSM）骨架。
不依賴任何硬體、HAL、RTOS 或動態記憶體；所有介面與轉換規則以 `docs/fsm_spec.md` 為唯一依據，規格待確認項目集中記錄於 `docs/SPEC_QUESTIONS.md`。

---

## 一、這個專案怎麼運作？（架構與資料流）

整個 FSM 的核心原則是 **「純函式、單一寫入者、只請求不執行」**：

```text
  上層主迴圈 (感測器 / 地面站指令)
               │  fsm_input_t (唯讀輸入)
               ▼
         fsm_update(&ctx, &in, &out)          ← src/fsm.c（分派器，唯一能改 state 的地方）
               │
               ├── 1. 清空 out（所有 one-shot 請求旗標歸零）
               ├── 2. 檢查並去重消費指令（in->command.id）
               ├── 3. 檢查感測器是否有效（out->sensor_invalid = !in->nav.valid）
               ├── 4. 呼叫目前狀態的 fsm_<state>_step()，取得建議的 next 狀態
               ├── 5. 用 T1~T9 合法轉換表把關（不在表內的轉換一律擋下）
               ├── 6. 若狀態真的改變：更新 ctx->state 與時間，並呼叫新狀態的 fsm_<state>_enter() 一次
               └── 7. 填入 out->state、out->time_in_state_ms、out->actions.log_rate
               │
               ▼  fsm_output_t (輸出狀態 + 動作請求)
  上層致動器 / Logger（負責真正執行開傘、校正、寫 log）
```

### 為什麼每個狀態拆成兩個函式：`step` 和 `enter`？

每個狀態獨立一個 `.c` 檔（例如 `src/fsm_standby.c`），裡面固定只有兩個函式：

```c
fsm_state_t fsm_<state>_step (fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
void        fsm_<state>_enter(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
```

- **`fsm_<state>_step()`**：在這個狀態時，**每一圈主迴圈**都會被呼叫。
  - 負責檢查條件（收到什麼指令、感測器數值是否達標）。
  - **絕對不要自己改 `ctx->state`**！只要用 `return` 回傳「下一個狀態」就好；如果沒有要切換，就回傳自己（例如 `return FSM_STATE_STANDBY;`）。
- **`fsm_<state>_enter()`**：**只有在剛切進這個狀態的那一圈**，會被分派器自動呼叫一次。
  - 負責執行規格書第 6 節的「進入動作」（例如切換 `ctx->log_rate`、重置該狀態的 debounce 計數器等）。

### 上層呼叫 FSM 的標準寫法

```c
#include "fsm/fsm.h"

fsm_context_t ctx;
fsm_init(&ctx);  /* 初始為 STANDBY，log_rate = LOW */

/* 主迴圈內每個 tick 呼叫一次 */
fsm_input_t  in  = /* 填入 timestamp_ms, nav, preflight, command */;
fsm_output_t out;
fsm_update(&ctx, &in, &out);

/* 根據 out.state 與 out.actions 執行對應外部動作 */
```

---

## 二、狀態 Handler 怎麼寫？（給接手同學的寫法範例）

每個同學只需要修改自己負責的那一兩個 `src/fsm_<state>.c`，**完全不需要改 `fsm.c` 或其他狀態檔**。以下列出寫 handler 時常用的 4 種寫法模式：

### 1. 處理地面手動指令（例：T1、T2、T3、`FSM_CMD_CALIBRATE`）
分派器已經幫你處理好「相同 `command.id` 不重複消費」，而且只要本圈有新指令，分派器預設會把 `out->cmd_result` 設成 `FSM_CMD_REJECTED_ILLEGAL_STATE`。
所以你在 `step` 裡只要看 `ctx->new_command` 與 `ctx->cmd`：

```c
if (ctx->new_command) {
    if (ctx->cmd == FSM_CMD_TO_PREFLIGHT) {
        out->cmd_result = FSM_CMD_ACCEPTED;
        return FSM_STATE_PREFLIGHT;
    }
    /* 其他不支援的指令不用處理，分派器已經填好 REJECTED_ILLEGAL_STATE */
}
```

### 2. 發出單次動作請求（one-shot）與設定紀錄速率（persistent）
- **one-shot 動作請求（`out->actions.request_*`）**：例如收到 `FSM_CMD_CALIBRATE` 時設 `out->actions.request_calibration = true;`。下一圈 `fsm_update()` 開頭會自動幫你歸零，不用手動清。
- **紀錄速率（`ctx->log_rate`）**：這是持續性的設定，放在 `enter` 裡改 `ctx->log_rate = FSM_LOG_RATE_HIGH;`（或 `LOW`），分派器每圈都會自動同步到 `out->actions.log_rate`。

### 3. 感測器自動轉換與去彈跳（`fsm_debounce_t`）
依據規格書第 1 節與第 4 節，**感測器無效時（`!in->nav.valid`）不可觸發自動轉換**，且數值門檻必須從 `fsm/fsm_config.h` 讀取、不可寫死數字：

```c
/* 1. 感測器無效時暫停自動判定（可視需要 reset debounce） */
if (!in->nav.valid) {
    fsm_debounce_reset(&ctx->ascent_debounce);
    return FSM_STATE_PREFLIGHT;
}

/* 2. 檢查前置條件與感測器條件（門檻一律用 fsm_config.h 的巨集） */
bool cond = in->preflight.rbf_removed &&
            in->preflight.calibrated &&
            in->preflight.selfcheck_ok &&
            (in->nav.acc_axial_mg > ASCENT_ACC_THRESH_MG) &&
            (in->nav.alt_agl_cm > ASCENT_ALT_THRESH_CM);

/* 3. 必須連續達標 N 次才真的切換（避免單點雜訊誤觸發） */
if (fsm_debounce_update(&ctx->ascent_debounce, cond, ASCENT_DEBOUNCE_SAMPLES)) {
    return FSM_STATE_ASCENT;
}
```

> **提醒**：在 `fsm_preflight_enter()` / `fsm_ascent_enter()` 進入狀態時，記得呼叫 `fsm_debounce_reset(...)` 清空上次可能殘留的計數。

### 4. 沒有用到參數時如何避免編譯報錯
因為本專案開了 `-Wall -Wextra -Wpedantic -Werror`，函式參數如果沒用到會直接編譯失敗，請在函式開頭用 `(void)參數名;` 明確標記：

```c
(void)in;
(void)out;
```

---

## 三、硬性開發規範（踩到會編不過或被打回）

1. **只改自己負責的 `.c` 檔**：不要動其他人的狀態檔、`fsm.c` 或 `fsm_types.h`。
2. **純 C99 與允許標頭檔**：
   - 只能使用 `<stdint.h>`、`<stdbool.h>`、`<stddef.h>`、`<string.h>`。
   - **禁止** `float` / `double`（全部使用整數與固定單位：cm、cm/s、mg、ms）。
   - **禁止** `malloc` / `calloc` / `realloc` / `free`。
   - **禁止** 全域可變變數（不要在函式外宣告會被修改的變數；狀態資料統一放 `fsm_context_t`）。
   - **禁止** HAL / 晶片廠商標頭檔與 `printf`。
3. **禁止 magic number**：所有門檻數值統一集中於 `include/fsm/fsm_config.h`。
4. **安全關鍵狀態勿動**：標示 `SAFETY-CRITICAL` 的 4 個狀態（`DEBUG`、`COASTING`、`APOGEE`、`DESCEND`）涉及開傘與實體動作，未經 Tingyu 審核請勿實作。
5. **規格有疑問先看檔案**：遇到 `[TBD]` 或不確定的地方，請先查 `docs/fsm_spec.md` 與 `docs/SPEC_QUESTIONS.md`，不要自己猜數字。

---

## 四、編譯指令

### Windows（MinGW GCC）

本專案強制開啟 `-Wall -Wextra -Wpedantic -Werror -std=c99`。在 Windows MinGW 環境請指定 `-G "MinGW Makefiles"`：

```powershell
cmake -S fsm -B build -G "MinGW Makefiles"
cmake --build build
```

### Linux / macOS

```bash
cmake -S fsm -B build
cmake --build build
```

編譯成功後會在 `build/` 產生靜態函式庫 `libfarcx_fsm.a` 與 `compile_commands.json`。

> **關於單元測試（`test/`）**：目前尚未建立測試目錄與測試框架（待後續決定測試框架後再補上）。核心分派器已預留無全域狀態的 `fsm_update_with_tables()` 介面，方便日後直接接入測試。

---

## 五、檔案與負責人對照表（Ownership）

| 檔案路徑 | 負責人（Owner） | 說明 |
| --- | --- | --- |
| `docs/fsm_spec.md` | Tingyu | 規格書（唯讀契約，請勿直接修改） |
| `docs/SPEC_QUESTIONS.md` | Tingyu | 規格書待確認疑問與 `[TBD]` 紀錄（中文） |
| `CMakeLists.txt` | Tingyu | CMake 建置設定（C99 + 嚴格警告 + `compile_commands.json`） |
| `README.md` | Tingyu | 架構說明、寫法教學、編譯指令與分工表 |
| `include/fsm/fsm.h` | Tingyu | 公開 API：`fsm_init()`、`fsm_update()` |
| `include/fsm/fsm_types.h` | Tingyu | 規格書型別定義與 `fsm_context_t` |
| `include/fsm/fsm_config.h` | Tingyu | 第 7 節所有門檻常數（禁止 magic number） |
| `include/fsm/fsm_handlers.h` | Tingyu | 各狀態 `step` / `enter` 函式宣告 |
| `include/fsm/fsm_util.h` | Tingyu | 去彈跳工具 `fsm_debounce_t` 宣告 |
| `src/fsm.c` | Tingyu | 分派器核心（指令消費、T1–T9 轉換表檢查、one-shot 清除） |
| `src/fsm_util.c` | Tingyu | 去彈跳工具實作 |
| `src/fsm_standby.c` | **Student A** | `STANDBY` 狀態 handler（T1，spec §6.1） |
| `src/fsm_preflight.c` | **Student A** | `PREFLIGHT` 狀態 handler（T2、T3、T5、`CALIBRATE`，spec §6.2） |
| `src/fsm_ascent.c` | **Student B** | `ASCENT` 狀態 handler（T6，spec §6.4） |
| `src/fsm_touchdown.c` | **Student B** | `TOUCHDOWN` 狀態 handler（終態，spec §6.8） |
| `src/fsm_debug.c` | **Tingyu** | **SAFETY-CRITICAL**（未經維護者核准勿修改） |
| `src/fsm_coasting.c` | **Tingyu** | **SAFETY-CRITICAL**（未經維護者核准勿修改） |
| `src/fsm_apogee.c` | **Tingyu** | **SAFETY-CRITICAL**（未經維護者核准勿修改） |
| `src/fsm_descend.c` | **Tingyu** | **SAFETY-CRITICAL**（未經維護者核准勿修改） |
| `test/sim/flight_profile.[ch]` | **Student C** | *（待後續建立測試目錄時新增）* 合成飛行曲線產生器 |
