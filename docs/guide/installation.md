# 環境與安裝

[← 返回文件首頁](../../README.md#目錄)

## 環境需求

| 項目 | 需求 |
|------|------|
| Unreal Engine | **原始碼版** UE 5.8.4：從 Epic 的 GitHub 取得 `5.8.4-release` 原始碼並自行編譯（見[取得 UE 5.8.4 原始碼版引擎](#取得-ue-584-原始碼版引擎)）。不支援 Epic Games Launcher 安裝的版本 |
| 引擎 BuildId | 引擎的 `Engine\Build\Build.version` 必須加上 [`Plugins/MultiVR/README.md`](../../Plugins/MultiVR/README.md) 指定的 BuildId（見[安裝步驟](#安裝步驟)） |
| 專案 | **C++ 專案**（純藍圖專案先在編輯器 `Tools → New C++ Class` 隨便加一個 class 就會變成 C++ 專案）；打包 content server 需要 Server Target（`<專案>Server.Target.cs`，見安裝步驟 4） |
| 目標平台 | Android（arm64-v8a）為主，Win64 可在編輯器內開發；content server 只支援 Win64 |
| HMD | Meta Quest 3 / 3S / Quest Pro；HTC 裝置走 LBS 模式（`IsHTCLBS`） |
| 相依插件 | **Meta XR 插件（`OculusXR` 1.207.0）必須放在專案的 `Plugins` 並啟用**，repo 已附在 `Plugins/MetaXR`，不需要另外向 Meta 下載；`AndroidPermission` 由 MultiVR 自動啟用 |
| Android | SDK、**NDK r27c**、JDK 17 |

---

## 取得 UE 5.8.4 原始碼版引擎

Epic Games Launcher 安裝的 UE 不能用，必須自己下載原始碼並編譯一次。每台電腦只要做一次；已經有編譯好的原始碼版 5.8.4，可以跳過這節。

1. **連結 Epic 與 GitHub 帳號**
   照 [Unreal Engine on GitHub](https://www.unrealengine.com/ue-on-github) 的說明，在 Epic 帳號的「應用程式與帳號」連結自己的 GitHub 帳號。之後 GitHub 會寄來加入 EpicGames 組織的邀請信，**一定要按接受**，否則開啟 https://github.com/EpicGames/UnrealEngine 會顯示 404，無法下載原始碼。

2. **安裝 Visual Studio**
   使用 VS 2026 或 VS 2022 17.14，並更新到最新版。安裝時勾選工作負載「使用 C++ 的桌面開發」、「使用 C++ 的遊戲開發」、「.NET 桌面開發」，並確認個別元件有 Windows 11 SDK（10.0.22621）。

3. **下載 5.8.4 原始碼**
   安裝 [Git](https://git-scm.com/) 後，在命令列執行（只下載 5.8.4 這個版本，不含完整歷史）：

   ```
   git clone --depth 1 -b 5.8.4-release https://github.com/EpicGames/UnrealEngine.git D:\UE_5.8.4
   ```

   引擎路徑要短，**不能有中文或空白**。編譯完約需數百 GB 空間，建議放在 SSD。

4. **下載相依檔並產生方案檔**
   在引擎資料夾依序雙擊 `Setup.bat`（會下載數十 GB 的相依檔，需要一段時間）、`GenerateProjectFiles.bat`。

5. **編譯引擎**
   用 Visual Studio 開啟引擎資料夾的 `UE5.sln`（VS 2026 可能是 `UE5.slnx`），上方的組態選 `Development Editor`、平台選 `Win64`，在方案總管的 `Engine` 資料夾對 `UE5` 按右鍵 →「建置」。第一次編譯依電腦效能需要數小時。

6. **確認完成**
   `<引擎>\Engine\Binaries\Win64\UnrealEditor.exe` 存在就代表編譯成功，接著照下方[安裝步驟](#安裝步驟)設定 BuildId。

更詳細的說明見 Epic 官方文件 [Building Unreal Engine from Source](https://dev.epicgames.com/documentation/en-us/unreal-engine/building-unreal-engine-from-source)。

---

## 安裝步驟

> **使用 AI Agent 協助安裝**
>
> 插件交付包內附 `Plugins/MultiVR/AGENT_INSTALL.md`。使用 AI Agent 協作的開發者，可將這份文件交給 Agent，並提供目標 UE 專案與引擎的路徑，請 Agent 依該版本的指引協助安裝插件及設定專案。安裝完成後要請 Agent 協助接藍圖時，再提供 `Plugins/MultiVR/AGENT_NODES.md`。

### 安裝流程一覽

[![插件安裝流程。依序設定 BuildId、複製插件、核對相依檔、設定 Target、啟用插件、建置與驗證。](../images/multivr/installation-flow.svg)](../images/multivr/installation-flow.svg)

圖中的編號對應下方七個操作步驟。插件若是從[範例專案](example.md) zip 複製的，裡面已包含 Android 相依檔。

BuildId 寫在 [`Plugins/MultiVR/README.md`](../../Plugins/MultiVR/README.md)。上頭盔測試前，另備妥可連線的後台 IP、連接埠、測試房間代號、場地地圖代號，以及與地圖相符的牆面 marker。

1. **設定引擎 BuildId**
   打開 `<引擎>\Engine\Build\Build.version`，在最後一個欄位後面加上一行（前一行要補逗號）：

   ```json
   {
     "MajorVersion": 5,
     ...（原本的欄位不動）...
     "BuildId": "<Plugins/MultiVR/README.md 內的 BuildId>"
   }
   ```

   每台要開這個專案的電腦都要做。插件只能在 BuildId 相同的引擎上載入，沒設定的話開專案會出現「模組遺失」並要求重新編譯。

2. **放入外掛**
   把 repo 裡的 `Plugins/MultiVR` 與 `Plugins/MetaXR` 兩個資料夾，整個複製到 `<專案>\Plugins\MultiVR` 與 `<專案>\Plugins\MetaXR`。已有舊版時，先整個刪除再放入，不要混用新舊檔案。

3. **補上 markerless 相依檔**
   markerless 定位需要的標頭與函式庫（含 `libomp.so`）太大（約 3.2 GB），**repo 沒有附，從 repo 取得插件時一定要另外下載**。沒補上的話 Android 打包會失敗。

   1. 下載 Include 包（`include.rar`）：https://drive.google.com/file/d/1QTqyZEEMALUr-rLC0KLCdpFL1AuSgw1J/view?usp=sharing
      解壓到 `<專案>\Plugins\MultiVR\Include\Android\include`
   2. 下載 Library 包（`arm64-v8a.rar`）：https://drive.google.com/file/d/1sBz7Is1bqi5pGB7Mha1HX-KHheI1jMv8/view?usp=sharing
      解壓到 `<專案>\Plugins\MultiVR\Library\Android\libs` 並覆蓋

   完成後應該有 `Include\Android\include\pcl`、`boost` 兩個資料夾，以及 `Library\Android\libs\arm64-v8a\libpcl_common.a`。解壓後若多出一層同名資料夾（例如 `include\include`），把裡面的內容移到上一層。
   （若插件是從[範例專案](example.md) zip 複製的，裡面已經包含，這步可略過。）

4. **修改 Target**
   在專案的 Game Target（`<專案>.Target.cs`）與 Server Target（`<專案>Server.Target.cs`）建構式內都加上：

   ```csharp
   BuildEnvironment = TargetBuildEnvironment.Shared;
   ```

   沒加的話，打包 APK 或 content server 時會出現 `Missing precompiled manifest`。

   專案還沒有 Server Target 時，複製 `Source\<專案>.Target.cs` 成 `Source\<專案>Server.Target.cs`，把裡面的 class 名稱改成 `<專案>ServerTarget`、`Type = TargetType.Game` 改成 `Type = TargetType.Server`。

5. **在 `.uproject` 啟用插件**（`MultiVR` 與 `OculusXR` 都**必須**啟用，沒啟用 OculusXR 會建置失敗）：

   ```json
   "Plugins": [
     { "Name": "MultiVR", "Enabled": true },
     { "Name": "OculusXR", "Enabled": true }
   ]
   ```

   Meta XR 插件在步驟 2 已經從 repo 複製進專案，第一次建置時會一併編譯。

6. **建置一次編輯器**
   依序執行（先引擎、再專案；只建專案的話，引擎的 BuildId 不會更新）：

   ```
   <引擎>\Engine\Build\BatchFiles\Build.bat UnrealEditor Win64 Development -WaitMutex
   <引擎>\Engine\Build\BatchFiles\Build.bat <專案>Editor Win64 Development -Project="<專案>.uproject" -WaitMutex
   ```

   第一行通常只會更新清單檔，約數十秒。完成後 `<引擎>\Engine\Binaries\Win64\UnrealEditor.modules` 的 BuildId 應該等於交付包的值。

7. **開啟專案**，確認沒有出現「模組遺失或由不同引擎版本建置」的對話框，而且在 Pawn 的 **Add** 面板搜尋得到 MultiVR。

### 不要做的事

- **不要刪除 `Plugins\MultiVR\Intermediate` 和 `Plugins\MultiVR\Binaries`**：插件打包要用到裡面的檔案，刪了就無法打包。清理專案時只刪專案自己的 `Intermediate`、`Binaries`。
- 不要對 MultiVR 執行 Rebuild，也不要在出現「是否重新編譯 MultiVR」時按「是」：插件是建置好的，重新編譯一定失敗。出現這個對話框代表 BuildId 沒設對，回頭檢查步驟 1 和步驟 6。
- 不要手動修改 `Plugins\MultiVR\Binaries\Win64\UnrealEditor.modules`。
- 不要用其他來源的函式庫（例如自己下載的 OpenCV、PCL、Boost）替換 `Include` / `Library`：只用 repo 內附的檔案與上面兩個下載包，版本不符會連結錯誤或閃退。

---

## 目錄結構

```
Plugins/MultiVR/
├─ MultiVR.uplugin
├─ README.md                      本版本的安裝說明（含 BuildId）
├─ AGENT_INSTALL.md               供 AI Agent 協助安裝插件與設定 UE 專案的指引
├─ AGENT_NODES.md                 供 AI Agent 協助接藍圖的節點說明
├─ Binaries/ , Intermediate/      建置好的插件檔案（不可刪、不可改）
├─ Config/                        打包設定（FilterPlugin.ini）
├─ Content/                       插件附帶的素材與編輯器工具（Galaxy 素材庫）
├─ Include/ , Library/            插件需要的函式庫（markerless 相依檔見安裝步驟 3）
├─ Resources/                     插件圖示
└─ Source/                        給專案引用的標頭檔（不需要修改）
```

`Plugins/MetaXR/` 是與它並列的 Meta XR 插件，兩個資料夾都要放進專案。照原樣放入即可，裡面的檔案都不需要手動修改。

開發者在 Blueprint 中會用到以下兩個插件入口：

| 名稱 | 在哪裡用 | 負責 |
|------|----------|------|
| **Multi VRGIS** | 任何藍圖搜尋「Multi VRGIS」取得 | 連線後台、定位、收發訊息、效能設定，所有函式與事件都在這裡 |
| **MultiVR Component** | 加在玩家 Pawn 上 | 把定位結果套用到玩家位置，並自動處理靠牆透視、眼動 / 表情追蹤 |

[← 返回文件首頁](../../README.md#目錄)
