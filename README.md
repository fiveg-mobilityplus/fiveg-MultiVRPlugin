# MultiVR Plugin

**FreeRoam Studio** 是 Moonshine FreeRoam 多人自由走動式 VR 平台中，負責內容與開發整合的模組。**MultiVR Plugin 是 FreeRoam Studio 在 Unreal Engine 5 上的核心插件**，讓開發者能將 UE 遊戲接入場館後台，把虛擬場景對齊實體場地，取得同場玩家的位置，並整合頭盔的透視與追蹤功能。

![FreeRoam Studio 內容與開發整合工具。把內容帶進大型多人自由走動 VR。以 Unreal／Unity Plugin、SDK、自研定位與場域工具鏈，串起內容製作、多人連線與現場部署。內容團隊專注創作，其餘交給平台。](docs/images/multivr/freeroam-studio.webp)

## 主要能力

<table>
  <thead>
    <tr><th width="22%">能力</th><th>用途</th></tr>
  </thead>
  <tbody>
    <tr>
      <td>場地定位</td>
      <td>利用頭盔相機辨識 ArUco 標記，或透過無標記定位（Markerless SLAM）估算位置與朝向，讓虛擬場景對齊實體場地。</td>
    </tr>
    <tr>
      <td>場館連線</td>
      <td>透過 WebSocket 與 UDP 交換房間資訊、玩家位置、遊戲狀態及緊急警報。</td>
    </tr>
    <tr>
      <td>鄰近玩家同步</td>
      <td>取得附近玩家的位置與朝向，供開發者顯示虛擬角色或接近提示。</td>
    </tr>
    <tr>
      <td>Meta XR 整合</td>
      <td>玩家靠近場地牆面或柱子時自動調整透視透明度，並可在支援的裝置上取得眼動與臉部追蹤資料。</td>
    </tr>
    <tr>
      <td>效能控制</td>
      <td>開發者可透過 Blueprint 調整定位頻率、網路收送頻率與日誌等級。</td>
    </tr>
    <tr>
      <td>WebRTC 串流信令</td>
      <td>在頭盔與營運端之間交換建立畫面串流所需的 offer、answer 與 ICE candidate。</td>
    </tr>
    <tr>
      <td>Galaxy 素材庫</td>
      <td>開發者可從 UE 編輯器存取 FreeRoam Studio 的 Galaxy 素材庫，瀏覽、下載模型並匯入遊戲專案。</td>
    </tr>
  </tbody>
</table>

開發者負責交付頭盔上的 Android 遊戲 APK（Content）與場地電腦上的 Win64 遊戲伺服器（Content Server）。操作頁面、場館後台（Local Server）與頭盔待機程式（Lobby）由系統方提供。

## 目錄

| 想找的內容 | 章節 |
|---|---|
| 系統怎麼運作 | [整合路線](docs/guide/system.md#第一次整合從這裡開始) · [系統架構](docs/guide/system.md#先認識這個系統) · [一場遊戲的時序](docs/guide/system.md#一場遊戲怎麼開始與結束) · [執行時程式與功能](docs/guide/system.md#執行時程式與功能) |
| 安裝交付包 | [環境需求](docs/guide/installation.md#環境需求) · [安裝步驟](docs/guide/installation.md#安裝步驟) · [插件目錄結構](docs/guide/installation.md#目錄結構) |
| 在 UE 專案接線 | [範例專案對照](docs/guide/headset.md#範例專案對照) · [單台頭盔快速開始](docs/guide/headset.md#快速開始) · [Lobby 與多人遊戲](docs/guide/multiplayer.md#multiplayer) · [Content Server 的 GameMode](docs/guide/multiplayer.md#content-server-的-gamemode) |
| 打包與場測 | [Android APK 與 Win64 Server 打包](docs/guide/delivery.md#android-打包注意事項) · [場地驗收](docs/guide/delivery.md#場地驗收) · [Log](docs/guide/troubleshooting.md#log-說明) · [疑難排解](docs/guide/troubleshooting.md#疑難排解) |
| 查功能與參數 | [API](docs/guide/api.md#api-參考) · [事件](docs/guide/events.md#events) · [通訊協定](docs/guide/protocol.md#通訊協定) · [SLAM 定位](docs/guide/slam.md#slam-定位流程) · [效能設定](docs/guide/xr-performance.md#效能設定) · [Meta XR](docs/guide/xr-performance.md#meta-xr-功能) · [Galaxy 素材庫](docs/guide/galaxy.md#galaxy-素材庫) |
| 範例專案與 AI agent 安裝 | [下載範例專案](#範例專案) · [請 AI agent 代為安裝](#請-ai-agent-代為安裝) · [手動安裝](#手動安裝) |

## 範例專案

範例專案（example，UE 5.8.4）示範如何在遊戲裡接入 MultiVR：ArUco 定位、多人連線、Content Server、遊戲流程控制、語系切換、緊急警報。藍圖都在專案裡，裝好之後可以直接打包到頭盔。

- 下載：[MultiVR_Example_UE5.8.4.zip](https://drive.google.com/file/d/1wdecwfus1IgNC5ZNYjOAZMp5GZh0EF3W/view?usp=sharing)（Google Drive）
- zip 不含 MultiVR 插件與 Meta XR 插件，安裝時會從本 repo 複製 `Plugins/MultiVR`，Meta XR 請自行從 Meta 取得。

安裝有兩種方式，擇一即可。

### 請 AI agent 代為安裝

本 repo 附了兩份給 AI agent 看的指示：

| 檔案 | 用途 |
|---|---|
| `skills/multivr-example-setup/SKILL.md` | 架設範例專案：解壓 zip → 安裝插件 → 放入 markerless 依賴與 Meta XR → 建置 → 打包 APK 與 Content Server → 裝到頭盔 |
| `Plugins/MultiVR/AGENT_INSTALL.md` | 只把 MultiVR 插件裝進**你自己的專案**（不含範例專案、不含打包） |

**1. 先準備好這些（agent 不會幫你下載）**

- 已編譯的 UE 5.8.4 原始碼版引擎
- 本 repo（clone 或下載 ZIP 後解壓）
- 範例專案 zip
- markerless 依賴的 Include 包與 Library 包（下載連結在[安裝步驟](docs/guide/installation.md#安裝步驟)）
- Meta XR 插件（UE 5.8 對應版本）
- Android SDK、NDK r27c、JDK 17
- 要裝到頭盔的話：用 USB 接上頭盔，並在頭盔上允許 USB 偵錯

**2. 讓 agent 讀到 SKILL.md**

使用 Claude Code：

- 方法 A：在任意資料夾啟動 Claude Code，直接說：

  ```
  請照 <repo 路徑>\skills\multivr-example-setup\SKILL.md 幫我架設 MultiVR 範例專案
  ```

- 方法 B（之後重複使用比較方便）：把 `skills\multivr-example-setup` 整個資料夾複製到 `%USERPROFILE%\.claude\skills\`，重新啟動 Claude Code 後，輸入 `/multivr-example-setup`，或直接說「幫我架設 MultiVR 範例專案」。

使用 Codex、Cursor 等其他 agent：用它開啟本 repo 的資料夾，說：

```
請讀 skills/multivr-example-setup/SKILL.md，照裡面的步驟幫我架設 MultiVR 範例專案
```

**3. 回答 agent 的問題**

agent 開始前會一次問完下列資訊，依你的電腦回答：

| agent 會問 | 範例 |
|---|---|
| 引擎根目錄 | `D:\UE_5.8.4` |
| 範例專案 zip 的位置、要解壓到哪裡 | `D:\Downloads\MultiVR_Example_UE5.8.4.zip`、`D:\Projects` |
| 本 repo 的位置 | `D:\git\fiveg-MultiVRPlugin` |
| Include 包、Library 包的位置 | `D:\Downloads\include.zip`、`D:\Downloads\libs.zip` |
| Meta XR 插件資料夾 | `D:\MetaXR` |
| Android SDK、NDK r27c、JDK 17 的路徑 | agent 會先自己找，再請你確認 |
| 要不要打包 Content Server | 要 / 不要 |
| 要不要裝到頭盔、頭盔序號 | `adb devices` 列出的序號 |

**4. 等待並確認結果**

- 建置與打包很久（第一次可能一小時以上），agent 會在背景執行。
- agent 執行指令、修改檔案前，會依你的 agent 設定詢問權限，請允許。它只會修改引擎的 `Build.version`（加入 BuildId，改之前會先備份）與範例專案資料夾，不會改系統環境變數。
- 任何一步檢查沒過，agent 會停下來告訴你原因，不會自行變通。
- 完成後 agent 會回報範例專案、APK 與 `exampleServer.exe` 的位置，以及改過哪些設定與備份位置。

### 手動安裝

照範例專案 zip 裡 `README.md` 的「1. 安裝」做，步驟依序為：設定引擎 BuildId → 放入 MultiVR 插件 → 放入 markerless 依賴 → 放入 Meta XR → 開啟專案 → 設定 Android 環境。完成後照同一份 README 打包、裝到頭盔與執行。
