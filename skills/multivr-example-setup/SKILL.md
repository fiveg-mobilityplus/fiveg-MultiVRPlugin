---
name: multivr-example-setup
description: 在使用者電腦上架設 MultiVR 範例專案（example，UE 5.8.4）：解壓範例 zip、安裝 MultiVR 預編譯插件與 markerless 依賴、放入 Meta XR、建置編輯器、打包 Android APK 與 Win64 Content Server，並安裝到頭盔。使用者提到 MultiVR 範例專案、example 專案、MultiVR_Example zip 的安裝或打包時使用。
---

# MultiVR 範例專案架設（給 AI agent）

你要在使用者的電腦上把 MultiVR 範例專案（example，UE 5.8.4）架到「可以打包、可以裝到頭盔」。照下面步驟逐一執行，每一步都做「檢查」。**檢查沒過就停下來回報使用者，不要自行變通。**

本檔放在 fiveg-MultiVRPlugin repo 的 `skills/multivr-example-setup/`。下文的 `REPO` 指這個 repo 的根目錄。

## 固定值

| 名稱 | 值 |
| --- | --- |
| 引擎版本 | 5.8.4（原始碼版，已編譯） |
| 專案檔 | `example.uproject` |
| Android 套件名稱 | `com.YourCompany.example` |
| 主要地圖 | `/Game/XRFramework/Levels/L_XRTemplate` |
| NDK | r27c（資料夾名稱通常是 `27.2.12479018`） |
| JDK | 17 |

## 先向使用者確認

一次問完，全部拿到再開始：

1. `ENGINE_ROOT`：原始碼版 UE 5.8.4 的根目錄（底下有 `Engine\Build\Build.version`）。
2. `EXAMPLE_ZIP`：範例專案 zip（`MultiVR_Example_UE5.8.4.zip`）的路徑。還沒下載的話，下載連結在 `REPO\README.md` 的「範例專案」一節。
3. `WORK_DIR`：要把範例專案解壓到哪個資料夾。
4. `REPO`：fiveg-MultiVRPlugin repo 在本機的路徑（要用裡面的 `Plugins\MultiVR`）。
5. markerless 依賴的兩個壓縮檔路徑：`INCLUDE_PACK`、`LIBRARY_PACK`。
   - **由使用者自己下載，你不要下載。** 下載連結在 `REPO\docs\guide\installation.md` 的「安裝步驟」（Google Drive 的 Include 包與 Library 包）。使用者還沒下載的話，把那兩個連結給他，等他下載好再繼續。
6. `METAXR_DIR`：Meta XR 外掛資料夾（UE 5.8 對應版本，裡面有 `OculusXR.uplugin`）。由使用者自行從 Meta 取得。
7. Android 環境：`ANDROID_HOME`（Android SDK）、`NDKROOT`（NDK r27c 資料夾）、`JAVA_HOME`（JDK 17）。不知道的話，可以先在常見位置找（例如 `%LOCALAPPDATA%\Android\Sdk\ndk\`），找到後**請使用者確認**再用。
8. 要不要打包 Content Server（exampleServer）。
9. 要不要裝到頭盔；要的話，頭盔的 adb 序號（`adb devices` 查）。

以下用 `EXAMPLE` 代表解壓後的 `WORK_DIR\example` 資料夾。

## 步驟

### 1. 解壓範例專案

- 把 `EXAMPLE_ZIP` 解壓到 `WORK_DIR`。zip 的根目錄是 `example\`。
- `EXAMPLE` 已存在：停下來問使用者，不要覆蓋。
- 檢查：`EXAMPLE\example.uproject`、`EXAMPLE\Content`、`EXAMPLE\Source\example.Target.cs` 都存在。

### 2. 安裝 MultiVR 插件（照 AGENT_INSTALL.md）

讀 `REPO\Plugins\MultiVR\AGENT_INSTALL.md`，用下面的對應值執行它的**步驟 1～3**：

- `ENGINE_ROOT` = 上面確認的值
- `PROJECT` = `EXAMPLE\example.uproject`
- 外掛來源 = `REPO\Plugins\MultiVR`（整個資料夾複製到 `EXAMPLE\Plugins\MultiVR`）

它的**步驟 4（修改 Target）在範例專案已經做好**，只需檢查：`EXAMPLE\Source\example.Target.cs` 與 `EXAMPLE\Source\exampleServer.Target.cs` 都有 `BuildEnvironment = TargetBuildEnvironment.Shared;`。沒有的話停下來回報，不要自己加。

步驟 5、6 先不要做，等本檔的步驟 5 再做。

### 3. 放入 markerless 依賴

這些是 Android 打包連結時需要的大型函式庫（RTAB-Map、PCL、Boost 等），不在 repo 裡。少了它們，Android 打包會在連結時缺符號失敗。

- 先列出兩個壓縮檔的內容，看清楚最上層是不是還有一層資料夾，再決定解壓位置，讓結果符合下面的檢查。
- `INCLUDE_PACK` → 解壓到 `EXAMPLE\Plugins\MultiVR\Include\Android\include`
- `LIBRARY_PACK` → 解壓到 `EXAMPLE\Plugins\MultiVR\Library\Android\libs`，同名檔案覆蓋。
- 檢查以下都存在：
  - `EXAMPLE\Plugins\MultiVR\Include\Android\include\rtabmap`（資料夾）
  - `EXAMPLE\Plugins\MultiVR\Include\Android\include\pcl`（或 `pcl-` 開頭的資料夾）
  - `EXAMPLE\Plugins\MultiVR\Library\Android\libs\arm64-v8a\librtabmap_core.a`
- 解壓後多了一層資料夾（例如 `include\include\rtabmap`）：把內容往上移一層，再檢查一次。

### 4. 放入 Meta XR

- 把 `METAXR_DIR` 整個複製成 `EXAMPLE\Plugins\MetaXR`。
- 檢查：`EXAMPLE\Plugins\MetaXR\OculusXR.uplugin` 存在，且裡面的 `EngineVersion` 以 `5.8` 開頭。不是 5.8 版就停下來回報。
- `EXAMPLE\Plugins` 底下現在應該只有 `MultiVR` 和 `MetaXR` 兩個資料夾。

### 5. 建置編輯器

照 `REPO\Plugins\MultiVR\AGENT_INSTALL.md` 的**步驟 5**執行，`<專案>` 是 `example`，`PROJECT` 是 `EXAMPLE\example.uproject`：

```
"ENGINE_ROOT\Engine\Build\BatchFiles\Build.bat" UnrealEditor Win64 Development -WaitMutex
"ENGINE_ROOT\Engine\Build\BatchFiles\Build.bat" exampleEditor Win64 Development -Project="EXAMPLE\example.uproject" -WaitMutex
```

- 執行前確認沒有開著這個專案的 Unreal Editor。開著的話請使用者關，不要自己關。
- 檢查：兩行結束碼都是 0，以及 AGENT_INSTALL.md 步驟 5 列的 BuildId 檢查。

### 6. 打包

打包前在**同一個命令列程序**裡設定環境變數，不要改系統的永久環境變數（使用者可能還有其他版本的引擎要用別的 NDK）：

```bat
set "ANDROID_HOME=<ANDROID_HOME>"
set "NDKROOT=<NDKROOT>"
set "NDK_ROOT=<NDKROOT>"
set "JAVA_HOME=<JAVA_HOME>"
```

**Android APK：**

```bat
"ENGINE_ROOT\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="EXAMPLE\example.uproject" -target=example -noP4 -utf8output -platform=Android -cookflavor=ASTC -clientconfig=Development -build -cook -stage -pak -iostore -compressed -package -archive -archivedirectory="EXAMPLE\Build\Android"
```

- 檢查：結束碼 0、輸出有 `BUILD SUCCESSFUL`，且 `EXAMPLE\Build\Android\example-arm64.apk` 與 `EXAMPLE\Build\Android\Install_example-arm64.bat` 都存在。

**Content Server（使用者需要時）：**

```bat
"ENGINE_ROOT\Engine\Build\BatchFiles\RunUAT.bat" BuildCookRun -project="EXAMPLE\example.uproject" -target=exampleServer -noP4 -utf8output -platform=Win64 -server -noclient -serverconfig=Development -build -cook -stage -pak -iostore -compressed -package -archive -archivedirectory="EXAMPLE\Build\Server"
```

- 檢查：結束碼 0，且 `EXAMPLE\Build\Server\WindowsServer\exampleServer.exe` 存在。
- 一定要用 `exampleServer` target，用一般的 `example` 打包 Server 會失敗（Missing precompiled manifest）。

打包很久（第一次可能一小時以上），在背景執行並等它結束。

**已知錯誤：**

| 輸出裡出現 | 原因 | 處理 |
| --- | --- | --- |
| `Platform Android is not a valid platform to build. SDK validation failed: ... required version r27c` | NDK 不是 r27c | 確認 `NDKROOT` 指向 r27c，且跟 RunUAT 在同一個程序裡設定 |
| `NullReferenceException` 且堆疊有 `GitSourceFileWorkingSet` | 引擎資料夾是 git repo，UBT 檢查 git 狀態時當掉 | **先問使用者**，同意後在 `ENGINE_ROOT\Engine\Saved\UnrealBuildTool\BuildConfiguration.xml` 的 `<Configuration>` 裡加 `<SourceFileWorkingSet><Provider>None</Provider></SourceFileWorkingSet>`（改之前先備份），再重跑 |
| 連結錯誤，缺 `rtabmap`、`pcl`、`boost` 相關符號 | markerless 依賴沒放好 | 回到步驟 3 檢查 |
| 錯誤提到 MultiVR 的原始碼找不到 | BuildId 沒對上，UBT 想重編插件 | 回到步驟 2 與 5 的 BuildId 檢查，不要補原始碼 |
| `:app:...` Gradle 失敗 | 多半是 JDK 版本不對 | 確認 `JAVA_HOME` 是 JDK 17 |

其他錯誤：把錯誤訊息前後幾行回報給使用者，不要猜著改設定。

### 7. 裝到頭盔（使用者需要時）

- 先跟使用者確認：安裝會先解除安裝頭盔上舊的 example，舊的遊戲資料會被清掉。
- 執行 `EXAMPLE\Build\Android\Install_example-arm64.bat <序號>`（工作目錄設為 `EXAMPLE\Build\Android`）。只接一台頭盔時序號可省略；接兩台以上一定要帶。
- 授權相機權限（不授權的話，第一次啟動會跳權限視窗，MultiVR 會停在等權限）：

```bat
adb -s <序號> shell pm grant com.YourCompany.example android.permission.CAMERA
adb -s <序號> shell pm grant com.YourCompany.example horizonos.permission.HEADSET_CAMERA
```

- 檢查：`adb -s <序號> shell pm list packages com.YourCompany.example` 有結果；`adb -s <序號> shell dumpsys package com.YourCompany.example` 裡 `android.permission.CAMERA: granted=true`。

執行流程（Local Server、Content Server 啟動參數、操作頁面）照 `EXAMPLE\README.md` 第 6 節，由使用者自己操作。

## 禁止事項

- 不要自行下載 markerless 依賴、Meta XR 或任何引擎版本，請使用者提供。
- 不要修改 `EXAMPLE\Plugins\MultiVR` 裡的任何檔案（解壓 markerless 依賴除外），也不要刪除它的 `Intermediate`、不要對 MultiVR 執行 Rebuild 或 Clean。
- 不要修改 `EXAMPLE\Content`、`EXAMPLE\Config` 與 `Source` 裡的檔案。
- 不要永久修改系統環境變數。
- 不要關掉使用者開著的 Unreal Editor 或其他程式。
- 引擎設定檔（`Build.version`、`BuildConfiguration.xml`）只改上面寫明的欄位，改之前先備份並告訴使用者。

## 完成後回報使用者

- 範例專案位置（`EXAMPLE`）。
- 設定的 BuildId、`Build.version` 備份位置。
- markerless 依賴與 Meta XR 是否放好（步驟 3、4 的檢查結果）。
- 打包結果：APK 與 exampleServer.exe 的位置；失敗的話附上錯誤訊息。
- 是否已裝到頭盔、權限是否已授權。
- 動過哪些引擎設定檔與備份位置（如有）。
