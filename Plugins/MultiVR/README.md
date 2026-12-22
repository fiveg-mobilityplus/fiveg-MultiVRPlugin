# MultiVR 外掛 — UE 5.8.4 預編譯版

本包是不含原始碼的預編譯外掛（沒有 `Source/MultiVR/Private`、`Source/ThirdParty/Private`）。
可在 Windows 編輯器中使用，可打包 Android（Quest）APK，也可建置 Win64 content server。

## 需求

| 項目 | 要求 |
| --- | --- |
| 引擎 | **原始碼版 UE 5.8.4**（不支援 Epic Launcher 版） |
| 引擎 BuildId | `Engine\Build\Build.version` 必須加上 `"BuildId": "multivr-120581da-8ea8-4a88-89b3-55684445a9e2"`（見下方步驟 1） |
| 專案 | C++ 專案（打包 content server 需要 Server Target） |
| Android | SDK、NDK r27c、JDK 17 |

**為什麼要設定 BuildId**：原始碼版引擎每台電腦編譯都會產生不同的 BuildId，外掛的編輯器 DLL 只能在 BuildId 相同的引擎上載入。把 BuildId 固定成本包的值，你自己編的引擎就能直接載入本外掛，不需要外掛原始碼。

## 安裝步驟

1. **設定引擎 BuildId**
   打開 `<引擎>\Engine\Build\Build.version`，在最後一個欄位後面加上一行（注意前一行要補逗號）：

   ```json
   	"BuildId": "multivr-120581da-8ea8-4a88-89b3-55684445a9e2"
   ```

   每台要開這個專案的電腦都要做。改完後在步驟 4 建置一次引擎的 `UnrealEditor` 目標，讓引擎寫入新的 BuildId（程式碼沒變，只會更新清單檔，約數十秒）。

2. **放入外掛**
   把整個 `MultiVR` 資料夾複製到 `<專案>\Plugins\MultiVR`，並把 repo 內並列的 `MetaXR` 資料夾複製到 `<專案>\Plugins\MetaXR`。已有舊版時，先整個刪除再放入，不要混用新舊檔案。

   從 repo 取得插件時，Android 需要的 RTAB-Map／PCL／Boost 要另外下載，否則打包 APK 會失敗。下載位置見 repo 的 `docs/guide/installation.md`「安裝步驟」3。從範例專案 zip 複製的插件已經包含，不用下載。

3. **啟用插件並修改 Target**
   在 `.uproject` 的 `Plugins` 啟用 `MultiVR` 與 `OculusXR`，兩個都必須啟用：

   ```json
   "Plugins": [
     { "Name": "MultiVR", "Enabled": true },
     { "Name": "OculusXR", "Enabled": true }
   ]
   ```

   在專案的 Game Target（`<專案>.Target.cs`）與 Server Target（`<專案>Server.Target.cs`）建構式內都加上：

   ```csharp
   BuildEnvironment = TargetBuildEnvironment.Shared;
   ```

   沒加的話，打包 APK 或 content server 時會出現 `Missing precompiled manifest`。

4. **建置一次編輯器**
   依序執行（先引擎、再專案；只建專案的話，引擎的 BuildId 不會更新）：

   ```
   <引擎>\Engine\Build\BatchFiles\Build.bat UnrealEditor Win64 Development -WaitMutex
   <引擎>\Engine\Build\BatchFiles\Build.bat <專案>Editor Win64 Development -Project="<專案>.uproject" -WaitMutex
   ```

   建置完成後，`<引擎>\Engine\Binaries\Win64\UnrealEditor.modules` 的 BuildId 應該變成 `multivr-120581da-8ea8-4a88-89b3-55684445a9e2`。

5. **開啟專案**，確認沒有出現「模組遺失或由不同引擎版本建置」的對話框。

## 打包

- **Android**：Project Settings → Platforms → Android SDK 設定 SDK / NDK（r27c）/ JDK 後，打包 Android（ASTC）。
- **content server**（只支援 Win64）：建置 `Development Server / Win64`，再 Cook 與封裝。

若用 `-CookAll` 打包，可在 `DefaultGame.ini` 的 `[/Script/UnrealEd.ProjectPackagingSettings]` 加入 `+DirectoriesToNeverCook=(Path="/MultiVR/EUW")`，排除編輯器工具 Widget。

## 不要做的事

- **不要刪除 `Plugins\MultiVR\Intermediate`**：裡面是 Android 與 Server 的預編譯物件檔，刪了就無法打包。清理專案時只刪專案自己的 `Intermediate`、`Binaries`。
- 不要對 MultiVR 執行 Rebuild，也不要在出現「是否重新編譯 MultiVR」時按「是」：本包沒有原始碼，重新編譯一定失敗。
- 不要手動修改 `Plugins\MultiVR\Binaries\Win64\UnrealEditor.modules`。

## 疑難排解

| 症狀 | 原因與處理 |
| --- | --- |
| 開專案時說 MultiVR 模組遺失、要求重新編譯 | 引擎 BuildId 不是 `multivr-120581da-8ea8-4a88-89b3-55684445a9e2`。檢查步驟 1，再做一次步驟 4（兩行都要跑），確認引擎的 `UnrealEditor.modules` 已更新。 |
| 打包時 `Missing precompiled manifest` | 步驟 3 沒做，或 `Plugins\MultiVR\Intermediate` 被刪除。 |
| Server 連結時 `LNK2011` / `LNK1120` | 用到舊版交付包，請改用本包。 |
| 引擎版本不是 5.8.4 | 本包只能用於 5.8.4，請索取對應版本。 |

本包 Editor BuildId：`multivr-120581da-8ea8-4a88-89b3-55684445a9e2`
