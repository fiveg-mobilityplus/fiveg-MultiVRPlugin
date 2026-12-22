# 範例專案

[← 返回文件首頁](../../README.md#目錄)

範例專案（example，UE 5.8.4）示範如何在遊戲裡接入 MultiVR：ArUco 定位、多人連線、Content Server、遊戲流程控制、語系切換、緊急警報。藍圖都在專案裡，裝好之後可以直接打包到頭盔。

- 下載：[MultiVR_Example_UE5.8.4.zip](https://drive.google.com/file/d/1wdecwfus1IgNC5ZNYjOAZMp5GZh0EF3W/view?usp=sharing)（Google Drive）
- zip 已內含 MultiVR 插件（含 markerless 依賴）與 Meta XR 插件（1.207.0，UE 5.8 版），解壓後不需要再另外下載或複製任何插件。

安裝有兩種方式，擇一即可。

## 請 AI agent 代為安裝

給 AI agent 看的指示有兩份：

| 檔案 | 位置 | 用途 |
|---|---|---|
| `AGENT_SETUP.md` | 範例專案的根目錄（`example/`） | 架設範例專案環境：設定引擎 BuildId → 建置編輯器，做到能開啟專案為止。**打包與裝到頭盔由你自己照範例專案的 README 做** |
| `AGENT_INSTALL.md` | 本 repo 的 `Plugins/MultiVR/`（範例專案的 `Plugins/MultiVR/` 裡也有一份） | 只把 MultiVR 插件裝進**你自己的專案**（不含範例專案、不含打包）。`AGENT_SETUP.md` 設定 BuildId 與建置時也是照這份做 |

**1. 先準備好這些（agent 不會幫你下載）**

- 已編譯的 UE 5.8.4 原始碼版引擎（還沒有的話，先照 [取得 UE 5.8.4 原始碼版引擎](installation.md#取得-ue-584-原始碼版引擎) 安裝）
- 範例專案 zip，**先自己解壓**到一般資料夾。**路徑不能有中文**，也不要有空白，盡量短（例如 `D:\MultiVR\example`）

**2. 叫 agent 開始**

用你的 agent（Claude Code、Codex、Cursor 等）開啟解壓後的 `example` 資料夾（`example.uproject` 所在的資料夾），說：

```
請照 AGENT_SETUP.md 幫我架設這個範例專案
```

**3. 回答 agent 的問題**

agent 只會問一件事：**UE 5.8.4 引擎的根目錄**（例如 `D:\UE_5.8.4`）。

**4. 等待並確認結果**

- 建置編輯器很久（第一次可能數十分鐘以上），agent 會在背景執行。
- agent 執行指令、修改檔案前，會依你的 agent 設定詢問權限，請允許。它只會修改引擎的 `Build.version`（加入 BuildId，改之前會先備份）與範例專案資料夾，不會改系統環境變數。
- 任何一步檢查沒過，agent 會停下來告訴你原因，不會自行變通。
- 完成後 agent 會請你開啟專案確認，並回報改過哪些設定與備份位置。
- 之後照範例專案 README 的「1. 安裝」步驟 3 設定 Android 環境，再照第 3 節打包、第 4 節裝到頭盔。

## 手動安裝

照範例專案 zip 裡 `README.md` 的「1. 安裝」做，步驟依序為：設定引擎 BuildId → 開啟專案 → 設定 Android 環境。完成後照同一份 README 打包、裝到頭盔與執行。

[← 返回文件首頁](../../README.md#目錄)
