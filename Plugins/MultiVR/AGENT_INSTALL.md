# MultiVR 預編譯外掛安裝指示（給 AI agent）

你要在使用者的電腦上安裝 MultiVR 預編譯外掛（UE 5.8.4）。照下面步驟逐一執行，每一步都做「檢查」，檢查沒過就停下來回報使用者，不要自行變通。人看的說明在同資料夾的 `README.md`。

## 固定值

| 名稱 | 值 |
| --- | --- |
| 引擎版本 | 5.8.4（原始碼版） |
| BuildId | `multivr-120581da-8ea8-4a88-89b3-55684445a9e2` |
| 外掛資料夾 | 本檔所在的 `MultiVR` 資料夾，以及與它並列的 `MetaXR` 資料夾（Meta XR 1.207.0，插件名稱 `OculusXR`） |

## 先向使用者確認

1. `ENGINE_ROOT`：原始碼版 UE 5.8.4 的根目錄（底下有 `Engine\Build\Build.version`）。
2. `PROJECT`：目標專案的 `.uproject` 完整路徑。
3. 是否需要打包 content server（決定要不要改 Server Target）。
4. 是否需要打包 Android APK（決定要不要補 markerless 相依檔，見步驟 3）。

## 步驟

### 1. 檢查引擎

- 讀 `ENGINE_ROOT\Engine\Build\Build.version`，`MajorVersion.MinorVersion.PatchVersion` 必須是 `5.8.4`。
- `ENGINE_ROOT\Engine\Source` 與 `ENGINE_ROOT\Engine\Binaries\Win64\UnrealEditor.exe` 都必須存在（原始碼版且已編譯）。
- 任一項不符：停止，告訴使用者本包只能用於已編譯的原始碼版 5.8.4。

### 2. 設定 BuildId

- 先備份 `Build.version`（例如複製成 `Build.version.bak`）。
- 用 JSON 方式讀寫，加入或改成 `"BuildId": "multivr-120581da-8ea8-4a88-89b3-55684445a9e2"`，其他欄位保持不變，存成 UTF-8（無 BOM）。
- 原本已有**不同**的 BuildId：先問使用者再改。它可能是別的外掛需要的值，改了那個外掛就會失效。
- 檢查：重新讀檔，`BuildId` 等於 `multivr-120581da-8ea8-4a88-89b3-55684445a9e2`。
- 引擎程式碼不用改；步驟 5 會先建一次引擎 `UnrealEditor` 目標來寫入新 BuildId。

### 3. 放入外掛

- 目標：`<PROJECT 所在資料夾>\Plugins\MultiVR`。
- 已存在：整個資料夾改名備份（例如 `MultiVR.bak_<日期>`，放到 `Plugins` 以外的地方，避免被當成第二份外掛載入），再複製新的。不要覆蓋合併。
- 用同樣方式把並列的 `MetaXR` 複製到 `Plugins\MetaXR`。專案已有其他版本的 Meta XR 時，先問使用者再替換。
- 要打包 Android 時，確認 `Plugins\MultiVR\Include\Android\include` 底下有 `rtabmap`、`pcl`、`boost` 三個資料夾，且 `Plugins\MultiVR\Library\Android\libs\arm64-v8a\librtabmap_core.a` 存在。缺少時停下，請使用者照 repo 的 `docs/guide/installation.md`「安裝步驟」3 下載並解壓（約 3.2 GB），不要用其他來源的函式庫代替。
- 檢查：以下檔案都存在
  - `Plugins\MetaXR\OculusXR.uplugin`
  - `Plugins\MultiVR\MultiVR.uplugin`
  - `Plugins\MultiVR\Binaries\Win64\UnrealEditor.modules`（內容的 BuildId 是 `multivr-120581da-8ea8-4a88-89b3-55684445a9e2`）
  - `Plugins\MultiVR\Intermediate\Build\Win64\x64\UnrealServer\Development\MultiVR\Module.MultiVR.cpp.obj`
  - `Plugins\MultiVR\Intermediate\Build\Android\a\UnrealGame\Shipping\MultiVR\Module.MultiVR.cpp.o`

### 4. 啟用插件並修改 Target

- 用 JSON 方式讀寫 `PROJECT`，在 `Plugins` 陣列加入 `{ "Name": "MultiVR", "Enabled": true }` 與 `{ "Name": "OculusXR", "Enabled": true }`。已有同名項目時只把 `Enabled` 改成 `true`，其他內容保持不變。沒啟用 `OculusXR` 會建置失敗。
- 在 `<專案>\Source\<專案>.Target.cs` 的建構式內加入 `BuildEnvironment = TargetBuildEnvironment.Shared;`（已有就跳過）。
- 需要 content server 時，`<專案>\Source\<專案>Server.Target.cs` 也加同一行。沒有這個檔案就告訴使用者：要打包 content server 必須先建立 Server Target。
- 不要改 Target 的其他設定。

### 5. 建置編輯器

依序執行這兩行（請替換路徑，`<專案>` 是 `.uproject` 的檔名）。第一行不能省：只建專案時 UBT 不會重寫引擎的 `UnrealEditor.modules`，引擎會留著舊 BuildId。

```
"ENGINE_ROOT\Engine\Build\BatchFiles\Build.bat" UnrealEditor Win64 Development -WaitMutex
"ENGINE_ROOT\Engine\Build\BatchFiles\Build.bat" <專案>Editor Win64 Development -Project="PROJECT" -WaitMutex
```

- 執行前先確認沒有開著這個專案的 Unreal Editor（Live Coding 會擋住建置）。不要自己關掉使用者的編輯器，請使用者關。
- 建置可能要很久（第一次可能數十分鐘以上），在背景執行並等它結束。
- 檢查：兩行結束碼都為 0；`ENGINE_ROOT\Engine\Binaries\Win64\UnrealEditor.modules` 的 BuildId 等於 `multivr-120581da-8ea8-4a88-89b3-55684445a9e2`。
- 建置錯誤提到 MultiVR 的原始碼找不到：代表 UBT 想重新編譯外掛，通常是 BuildId 沒對上。回到步驟 2、3 檢查，不要嘗試補原始碼。

### 6. 驗收

請使用者開啟專案，確認：

- 沒有出現「模組遺失／由不同引擎版本建置」的對話框。若出現，請使用者按「否」，回報給你，回到步驟 5 的檢查。
- Edit → Plugins 裡 MultiVR 與 Meta XR 都是啟用狀態。

## 禁止事項

- 不要刪除或清理 `Plugins\MultiVR\Intermediate`（預編譯物件檔，刪了無法打包）。
- 不要修改 `Plugins\MultiVR` 裡的任何檔案，包括 `.modules` 的 BuildId 和 `.Build.cs`。
- 不要對 MultiVR 執行 Rebuild 或 Clean。
- 不要改引擎 `Build.version` 的 BuildId 以外的欄位。
- 不要自行下載或安裝其他引擎版本。

## 完成後回報使用者

- 已設定的 BuildId、`Build.version` 備份位置。
- 舊外掛的備份位置（如有）。
- `.uproject` 啟用了哪些插件、修改了哪些 Target 檔。
- 是否缺少 markerless 相依檔（缺少時無法打包 APK）。
- 步驟 5 的建置結果，以及步驟 6 是否需要使用者確認。
