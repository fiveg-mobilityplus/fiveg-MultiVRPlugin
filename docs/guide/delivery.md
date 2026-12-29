# 打包與場地驗收

[← 返回文件首頁](../../README.md#目錄)

## Android 打包注意事項

### 打包步驟

左欄是裝在頭盔上的 Android APK，右欄是由場館後台啟動的 Win64 Content Server。各欄由上往下閱讀，編號對應下方操作步驟。兩端打包完成後，依[場地驗收](#場地驗收)一起測試。

[![Android APK 與 Win64 Content Server 的打包流程：從平台設定、選擇建置目標，到安裝與交付。](../images/multivr/packaging-flow.svg)](../images/multivr/packaging-flow.svg)

**頭盔 APK**

1. `Edit → Project Settings → Platforms → Android`：
   - 出現紅色提示時按 **Configure Now**；**Accept SDK License** 按得下去時也要按，並接受授權；
   - 填 **Android Package Name**（例如 `com.YourCompany.example`）。**這個名稱要告訴系統方**，後台要用它讓 Lobby 啟動開發者交付的遊戲 APK（`connectData.packageName`）；
   - Package for Meta Quest devices 勾選；Build 只勾 arm64；
   - 勾選 **Package game data inside .apk?**，把場景、模型等遊戲資料一起包進 APK。這樣打包出來只有一個 APK 檔，安裝和交付都只要這個檔案。
2. `Edit → Project Settings → Platforms → Android SDK`：填 SDK、NDK（版本見下方）、JDK 17 路徑。接著從上方選單執行 `Platforms → SDK Management → Android → Install Sdk (Full Platform Installer)`，安裝打包需要的元件。沒做這一步時，`Package Project` 裡的 Android 會有 ⚠ 符號，也選不到 ASTC。
3. Meta XR 建議設定可用 Meta XR 插件的 **Project Setup Tool**（工具列 Meta XR 選單）一鍵套用。
4. 打包並安裝：
   - 選 `Platforms → Package Project → Android → Android (ASTC)`。這裡只是選擇平台與格式，還不會開始打包；
   - 再打開 `Platforms → Package Project`，確認 **Package For** 在 Android、**Build Target** 在 `<專案>`（不是 `<專案>Server`），按最上面的 **Package Project** 並選輸出資料夾；
   - 用輸出資料夾內的 `Install_*.bat` 或 `adb install -r <apk>` 裝到頭盔。

> **輸出資料夾裡有 `.obb` 檔**，代表遊戲資料沒有包進 APK，另外放在這個檔案裡，少了它遊戲無法執行。請勾選第 1 點的 **Package game data inside .apk?**，再打包到空的資料夾。
>
> 遊戲資料超過 2 GB 時沒辦法包進 APK，才需要保留 `.obb`：用 `Install_*.bat` 安裝（`adb install` 只會裝 APK），交付時給整個輸出資料夾。

**Content Server（Win64）**

1. 確認已有 `<專案>Server.Target.cs`（安裝步驟 4），並跑過一次步驟 6 的編輯器建置。
2. 選 `Platforms → Package Project → Windows`，再打開一次 `Platforms → Package Project`，把 **Build Target** 選成 `<專案>Server`。確認 **Package For** 在 Windows、**Build Target** 在 `<專案>Server` 後，按最上面的 **Package Project** 並選輸出資料夾。Build Target 選錯會出現 `Missing precompiled manifest`。
3. 輸出資料夾裡的 `<專案>Server.exe` 交給系統方，由後台啟動（啟動參數見 [Content Server 端](multiplayer.md#content-server-的-gamemode)）。執行伺服器的電腦要先允許防火牆：手動開啟一次這個 exe，跳出 Windows 防火牆視窗時按 **允許**，私人與公用網路都要勾選。防火牆是依 exe 的路徑設定的，**換了資料夾就要重新允許**，否則頭盔會連不上。

> 編輯器會記住平台與 Build Target 的選擇。打包完其中一端、要換另一端時，兩項都要記得改。

### 插件自動處理的部分

打包時插件會自動加入以下設定，**不需要手動加**：

- Android 權限：`CAMERA`、`horizonos.permission.HEADSET_CAMERA`、`RECORD_AUDIO`、`MANAGE_EXTERNAL_STORAGE`
- 頭盔相機存取與 WebRTC 串流需要的函式庫

其他：

- 只支援 **arm64-v8a**，Texture 格式建議 ASTC。
- NDK 使用 r27c。
- 執行期會先請求 Android 權限，權限未過前連線會先擱置，取得後自動續連。
- 標定檔與地圖檔每次啟動時由插件自動從後台下載，不需要放進專案。
- 若用 `-CookAll` 打包，可在 `DefaultGame.ini` 的 `[/Script/UnrealEd.ProjectPackagingSettings]` 加入 `+DirectoriesToNeverCook=(Path="/MultiVR/EUW")`，排除編輯器工具 Widget。

---

## 場地驗收

交付頭盔 APK（有 `.obb` 檔時給整個輸出資料夾）、Android package name、Win64 Server 打包目錄及伺服器啟動地圖。與系統方用同一房間、兩台頭盔依序走一次下表。

| 現場操作 | 成功時看得到什麼 | 若卡住，先查 |
|---|---|---|
| 建立房間並選擇兩台頭盔 | Content Server 啟動，兩台 Lobby 各自開啟指定 APK | Server 的地圖與區網 IP、APK 的 package name |
| 等待玩家進入多人關卡 | 後台收到兩台頭盔的 `contentServer = connected` | `-serverip` 是否包含遊戲連接埠、UDP 7777 是否可達 |
| 讓兩位玩家各自面向牆面 marker 站穩 | 兩端都觸發 `OnSystemReady`，場景方向與實體場地一致 | `MapName`、標定檔與 `[first-init]` log |
| 讓兩位玩家靠近並移動 | `OnDetectNearbyUsers` 回傳對方位置，遊戲的角色或提示跟著移動 | 事件綁定、房間代號與 UDP 7000 |
| 從操作頁面開始、暫停，再結束遊戲 | Server 收到開始與暫停事件，兩台 Content 結束後回到 Lobby | GameMode 的事件綁定、Pawn 的 `WSMessage_CloseGame → Quit Game` |

[← 返回文件首頁](../../README.md#目錄)
