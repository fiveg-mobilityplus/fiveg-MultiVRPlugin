# MultiVR Plugin

**FreeRoam Studio** 是 Moonshine FreeRoam 多人自由走動式 VR 平台中，負責內容與開發整合的模組。**MultiVR Plugin 是 FreeRoam Studio 在 Unreal Engine 5 上的核心插件**，讓開發者能將 UE 遊戲接入場館後台，把虛擬場景對齊實體場地，取得同場玩家的位置，並整合頭盔的透視與追蹤功能。

使用 Unity 開發？請改看 [MultiVR Unity SDK](https://github.com/fiveg-mobilityplus/multivr-unity-sdk)。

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

> **引擎必須是自行編譯的原始碼版 UE 5.8.4（source build）。** Epic Games Launcher 安裝的 UE、或其他版本的引擎都無法載入本插件：插件是預先編譯好的，只能在 BuildId 相同的 5.8.4 原始碼版引擎上使用。沒有裝過原始碼版的話，先照 [取得 UE 5.8.4 原始碼版引擎](docs/guide/installation.md#取得-ue-584-原始碼版引擎) 下載並編譯。

> **開遊戲前，每台頭盔都必須先安裝 Lobby，並且開著 Lobby。** 遊戲是由 Lobby 啟動的，沒開 Lobby，後台就叫不起遊戲。安裝方式見 [Lobby 安裝與使用](docs/guide/lobby.md)。

## 目錄

| 想找的內容 | 章節 |
|---|---|
| 系統怎麼運作 | [整合路線](docs/guide/system.md#第一次整合從這裡開始) · [系統架構](docs/guide/system.md#先認識這個系統) · [一場遊戲的時序](docs/guide/system.md#一場遊戲怎麼開始與結束) · [執行時程式與功能](docs/guide/system.md#執行時程式與功能) |
| 安裝交付包 | [環境需求](docs/guide/installation.md#環境需求) · [安裝步驟](docs/guide/installation.md#安裝步驟) · [插件目錄結構](docs/guide/installation.md#目錄結構) |
| 在 UE 專案接線 | [範例專案對照](docs/guide/headset.md#範例專案對照) · [單台頭盔快速開始](docs/guide/headset.md#快速開始) · [Lobby 與多人遊戲](docs/guide/multiplayer.md#multiplayer) · [Content Server 的 GameMode](docs/guide/multiplayer.md#content-server-的-gamemode) |
| 打包與場測 | [Android APK 與 Win64 Server 打包](docs/guide/delivery.md#android-打包注意事項) · [場地驗收](docs/guide/delivery.md#場地驗收) · [Log](docs/guide/troubleshooting.md#log-說明) · [疑難排解](docs/guide/troubleshooting.md#疑難排解) |
| 查功能與參數 | [API](docs/guide/api.md#api-參考) · [事件](docs/guide/events.md#events) · [通訊協定](docs/guide/protocol.md#通訊協定) · [SLAM 定位](docs/guide/slam.md#slam-定位流程) · [效能設定](docs/guide/xr-performance.md#效能設定) · [Meta XR](docs/guide/xr-performance.md#meta-xr-功能) · [Galaxy 素材庫](docs/guide/galaxy.md#galaxy-素材庫) |
| Lobby（頭盔待機程式） | [下載與安裝](docs/guide/lobby.md#安裝) · [更換背景圖](docs/guide/lobby.md#更換背景圖) · [疑難排解](docs/guide/lobby.md#疑難排解) |
| 範例專案與 AI agent 安裝 | [下載範例專案](docs/guide/example.md#範例專案) · [請 AI agent 代為安裝](docs/guide/example.md#請-ai-agent-代為安裝) · [手動安裝](docs/guide/example.md#手動安裝) · [給 AI agent 的藍圖節點說明](Plugins/MultiVR/AGENT_NODES.md) |
| 版本與維護 | [文件維護規範](docs/CONTRIBUTING.md) |
