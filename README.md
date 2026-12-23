# SPARK-1 Rocket Flight FSM（C99 純狀態機骨架）

純 C99、同時可在 PC 與 STM32CubeIDE 上編譯的 SPARK-1 火箭飛行有限狀態機（FSM）骨架。
不依賴任何硬體、HAL、RTOS 或動態記憶體；所有介面與轉換規則以 `docs/fsm_spec.md`（v0.2 Draft）為唯一依據，規格疑問與解決紀錄集中於 `docs/SPEC_QUESTIONS.md`。

---

## 一、這個專案怎麼運作？（架構與資料流）

整個 FSM 的核心原則是 **「純狀態管理、單一寫入者、指令守門、不插手實體動作」**：

- **FSM 本體**只負責回答四件事：現在在哪個狀態（`state`）、這圈有沒有剛切換（`state_changed` / `prev_state`）、在這個狀態待了多久（`time_in_state_ms`）、這筆指令在目前狀態合不合法（`cmd_result`）。
- **上層各子系統模組**（例如開傘模組 `deploy_parachute_update()`、記錄模組 `logger_update()`、校正／Debug 模組）各自讀取 `const fsm_output_t *out`，再結合自身的安全鎖存（interlock）決定是否執行實體動作。

```text
  上層主迴圈 (感測器 / 地面站指令)
               │  fsm_input_t (唯讀輸入)
               ▼
         fsm_update(&ctx, &in, &out)          ← src/fsm.c（分派器，唯一能改 state 的地方）
               │
               ├── 1. 清空 out（重設 state_changed 與 cmd_result）
               ├── 2. 檢查並去重消費指令（in->command.id）
               ├── 3. 檢查感測器是否有效（out->sensor_invalid = !in->nav.valid）
               ├── 4. 呼叫目前狀態的 fsm_<state>_step()，取得建議的 next 狀態
               ├── 5. 用 T1~T9 合法轉換表把關（不在表內的轉換一律擋下）
               ├── 6. 若狀態真的改變：更新 ctx->state 與時間，並統一重設 debounce 計數器
               └── 7. 填入 out->state 與 out->time_in_state_ms
               │
               ▼  const fsm_output_t out（狀態、切換事件、指令核准結果、診斷）
       ┌───────┴───────────────────┬────────────────────┐
       ▼                           ▼                    ▼
  deploy_parachute_update(&out)  logger_update(&out)  calibration / debug 模組
  (看 APOGEE/DESCEND + interlock) (看 state 決定高低速  (看 state 與 cmd_result
                                   與 TOUCHDOWN flush)   == FSM_CMD_ACCEPTED)
```

### 上層主迴圈呼叫範例

建議上層子系統一律傳入唯讀的 **`const fsm_output_t *out`**（而不是把 `fsm_context_t *ctx` 傳出去），確保只有 `fsm_update()` 能寫入 FSM 內部狀態：

```c
#include "fsm/fsm.h"

fsm_context_t ctx;
fsm_init(&ctx);  /* 初始為 STANDBY */

/* 主迴圈內每個 tick 呼叫一次 */
fsm_input_t  in  = /* 填入 timestamp_ms, nav, preflight, command */;
fsm_output_t out;
fsm_update(&ctx, &in, &out);

/* 上層子系統各自依 out 判斷動作 */
deploy_parachute_update(&out, &in);
logger_update(&out);
if (out.cmd_result == FSM_CMD_ACCEPTED && in.command.cmd == FSM_CMD_CALIBRATE) {
    sensor_start_calibration();
}
```

> 例如在開傘模組內部，透過 `out->state == FSM_STATE_APOGEE && out->state_changed` 即可精準偵測「剛進入頂點」的單次邊緣事件，再搭配模組自己的鎖存旗標（已開傘就不重複點火）與硬體 interlock 執行動作。

---

## 二、狀態 Handler 怎麼寫？（給接手同學的寫法範例）

每個狀態獨立成一個 `.c` 檔（例如 `src/fsm_standby.c`），裡面**只有一個函式**：

```c
fsm_state_t fsm_<state>_step(fsm_context_t *ctx, const fsm_input_t *in, fsm_output_t *out);
```

- **絕對不要自己改 `ctx->state`**！只要用 `return` 回傳「下一個狀態」就好；沒有要切換就回傳自己（例如 `return FSM_STATE_STANDBY;`）。
- 狀態切換時，分派器會自動幫你把 `ctx->ascent_debounce` 與 `ctx->burnout_debounce` 歸零。
- 每位同學只需要改自己負責的那一兩個 `.c` 檔，**完全不用動 `fsm.c` 或其他狀態檔**。

### 1. 處理地面手動指令（切換狀態 or 狀態閘道放行）
分派器已經幫你處理好「相同 `command.id` 不重複消費」，而且只要本圈有新指令，分派器預設會把 `out->cmd_result` 設成 `FSM_CMD_REJECTED_ILLEGAL_STATE`。你在 `step` 裡只要判斷 `ctx->new_command` 與 `ctx->cmd`：

```c
if (ctx->new_command) {
    if (ctx->cmd == FSM_CMD_TO_STANDBY) {
        out->cmd_result = FSM_CMD_ACCEPTED;
        return FSM_STATE_STANDBY;
    }
    if (ctx->cmd == FSM_CMD_CALIBRATE) {
        /* 核准校正指令但維持在 PREFLIGHT，由上層校正模組看到 ACCEPTED 後執行 */
        out->cmd_result = FSM_CMD_ACCEPTED;
        return FSM_STATE_PREFLIGHT;
    }
    /* 其他不支援的指令不用處理，分派器已預設 REJECTED_ILLEGAL_STATE */
}
```

### 2. 感測器自動轉換與去彈跳（`fsm_debounce_t`）
依據規格書第 1 節與第 4 節，**感測器無效時（`!in->nav.valid`）不可觸發自動轉換**，且數值門檻必須從 `fsm/fsm_config.h` 讀取、不可寫死數字：

```c
/* 1. 感測器無效時暫停自動判定 */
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

### 3. 沒有用到參數時如何避免編譯報錯
因為本專案開了 `-Wall -Wextra -Wpedantic -Werror`，函式參數若沒用到會直接編譯失敗，請在函式開頭加上 `(void)參數名;`：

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
   - **禁止** 全域可變變數（狀態資料統一放 `fsm_context_t`）。
   - **禁止** HAL / 晶片廠商標頭檔與 `printf`。
3. **禁止 magic number**：所有門檻數值統一集中於 `include/fsm/fsm_config.h`。
4. **安全關鍵狀態須經審核**：標示 `SAFETY-CRITICAL` 的 4 個狀態（`DEBUG`、`COASTING`、`APOGEE`、`DESCEND`）涉及開傘與實體動作邏輯，負責同學實作或修改前／合併前須經張庭瑜（Tingyu）審核。
5. **規格有疑問先查文件**：遇到 `[TBD]` 或不確定的地方，請先看 `docs/fsm_spec.md` 與 `docs/SPEC_QUESTIONS.md`，不要自己猜數字。

---

## 四、編譯與整合方式

### 1. PC 端編譯（Windows MinGW GCC）

本專案強制開啟 `-Wall -Wextra -Wpedantic -Werror -std=c99`。在 Windows MinGW 環境請指定 `-G "MinGW Makefiles"`：

```powershell
cmake -S fsm -B build -G "MinGW Makefiles"
cmake --build build
```

### 2. PC 端編譯（Linux / macOS）

```bash
cmake -S fsm -B build
cmake --build build
```

編譯成功後會在 `build/` 產生靜態函式庫 `libSPARK-1_fsm.a` 與 `compile_commands.json`。

> **關於單元測試（`test/`）**：目前尚未建立測試目錄與測試框架（待後續決定測試框架後再補上）。核心分派器已預留無全域狀態的 `fsm_update_with_table()` 介面，方便日後直接接入測試。

### 3. 在 STM32CubeIDE 中編譯與整合

因為整個 `fsm/` 是純 C99 且零硬體相依，**一行程式碼都不用改即可在 STM32CubeIDE（`arm-none-eabi-gcc`）中編譯**。依 CubeIDE 專案類型分兩種接法：

#### 情況 A：一般 STM32CubeIDE 專案（預設 Managed Build，最常見）
這種專案**不會**讀取 `CMakeLists.txt`，直接加入原始檔與標頭路徑即可：
1. 將 `fsm/` 資料夾放進 CubeIDE 專案中，確認 `fsm/src` 已加入 `Project Properties → C/C++ General → Paths and Symbols → Source Location`（且沒有被勾選 *Exclude from build*）。
2. 到 `Project Properties → C/C++ General → Paths and Symbols → Includes → GNU C`，新增路徑 `fsm/include`。
3. *(選用)* 到 `Project Properties → C/C++ Build → Settings → MCU GCC Compiler` 確認語言標準為 `ISO C99`（或 `GNU99` / `GNU11`），建議開啟 `-Wall -Wextra`。
4. 在 STM32 程式碼中直接 `#include "fsm/fsm.h"` 呼叫 `fsm_init()` 與 `fsm_update()`。

#### 情況 B：STM32CubeIDE 的 CMake 專案（CubeMX 選 CMake 產生，CubeIDE 1.13+）
可直接沿用 `fsm/CMakeLists.txt`，在 STM32 主專案的 `CMakeLists.txt` 加上兩行：

```cmake
add_subdirectory(fsm)
target_link_libraries(${CMAKE_PROJECT_NAME} PRIVATE SPARK-1_fsm)
```

- `arm-none-eabi-gcc` 會自動繼承主專案的 MCU 編譯參數（如 `-mcpu=cortex-m4 -mthumb`），將 `SPARK-1_fsm` 編成 ARM 靜態函式庫。
- `fsm/CMakeLists.txt` 內的嚴格警告旗標（`-Wall -Wextra -Wpedantic -Werror -std=c99`）僅以 `PRIVATE` 套用在 `SPARK-1_fsm`，不會影響 ST HAL 程式碼。

#### STM32 整合注意事項
- **不要把 PC 編出的 `build/libSPARK-1_fsm.a` 拿給 STM32 連結**：PC 產出的是 x86_64 機器碼，STM32 必須由 `arm-none-eabi-gcc` 從 `.c` 重新編譯。
- **未來加入單元測試時**：請在 `fsm/CMakeLists.txt` 用 CMake 選項（如 `option(FSM_BUILD_TESTS ... OFF)`）包住 PC 測試目標，避免交叉編譯給 STM32 時把 PC 測試一起編入。

---

## 五、檔案與負責人對照表（Ownership）

| 檔案路徑 / 模組 | 負責人（Owner） | 說明 |
| --- | --- | --- |
| `docs/fsm_spec.md` | **張庭瑜（Tingyu）** | 規格書 v0.2 Draft（契約文件） |
| `docs/SPEC_QUESTIONS.md` | **張庭瑜（Tingyu）** | 規格書待確認疑問與已解決紀錄 |
| `README.md` | **張庭瑜（Tingyu）** | 架構說明、寫法教學、PC/CubeIDE 編譯與分工表 |
| `fsm/CMakeLists.txt` | **張庭瑜（Tingyu）** | CMake 建置設定（C99 + 嚴格警告 + `compile_commands.json`） |
| `fsm/include/fsm/fsm.h` | **張庭瑜（Tingyu）** | FSM 主架構公開 API：`fsm_init()`、`fsm_update()` |
| `fsm/include/fsm/fsm_types.h` | **張庭瑜（Tingyu）** | FSM 主架構型別定義與 `fsm_context_t` |
| `fsm/include/fsm/fsm_config.h` | **張庭瑜（Tingyu）** | 第 7 節所有門檻常數（禁止 magic number） |
| `fsm/include/fsm/fsm_handlers.h` | **張庭瑜（Tingyu）** | 8 個狀態 `step` 函式宣告與測試注入介面 |
| `fsm/include/fsm/fsm_util.h` | **張庭瑜（Tingyu）** | 去彈跳工具 `fsm_debounce_t` 宣告 |
| `fsm/src/fsm.c` | **張庭瑜（Tingyu）** | FSM 主架構核心框架、狀態轉移邏輯（T1–T9）與事件觸發機制 |
| `fsm/src/fsm_util.c` | **張庭瑜（Tingyu）** | 去彈跳工具實作 |
| `fsm/src/fsm_standby.c` | **江承澔** | `STANDBY`：系統待機狀態，初始化檢查與等待發射指令（T1，spec §6.1） |
| `fsm/src/fsm_preflight.c` | **江承澔** | `PREFLIGHT`：飛行前檢查、感測器校正與發射前準備狀態（T2、T3、T5、`CALIBRATE`，spec §6.2） |
| `fsm/src/fsm_ascent.c` | **江承澔** | `ASCENT`：火箭點火升空、推力爬升階段與燃盡偵測（T6，spec §6.4） |
| `fsm/src/fsm_coasting.c` | **張庭瑜（Tingyu）** | `COASTING`：引擎熄火後慣性滑行上升階段與頂點偵測邏輯（T7，spec §6.5，**SAFETY-CRITICAL**） |
| `fsm/src/fsm_apogee.c` | **李彥慶** | `APOGEE`：到達最高點狀態與下降切換，供上層觸發開小傘（T8，spec §6.6，**SAFETY-CRITICAL，須經維護者審核**） |
| `fsm/src/fsm_descend.c` | **李彥慶** | `DESCEND`：降落傘展開後下降階段追蹤與著陸偵測，供上層觸發開大傘（T9，spec §6.7，**SAFETY-CRITICAL，須經維護者審核**） |
| `fsm/src/fsm_touchdown.c` | **張庭瑜（Tingyu）** | `TOUCHDOWN`：著陸終態管理，供上層停止高頻紀錄並切換至低功耗回收模式（spec §6.8） |
| `fsm/src/fsm_debug.c` | **陳依彤** | `DEBUG`：除錯與測試專用狀態，允許手動覆寫與診斷輸出（T4，spec §6.3，**SAFETY-CRITICAL，須經維護者審核**） |
| HIL（未來 `test/` / HIL 模組） | **陳依彤** | 硬體在環測試（Hardware-in-the-Loop）介面與模擬訊號注入 |
