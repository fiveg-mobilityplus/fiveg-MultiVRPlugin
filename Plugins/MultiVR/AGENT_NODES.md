# MultiVR 藍圖節點說明（給 AI agent）

你要協助開發者在 Unreal Engine 專案中串接 MultiVR 插件。本檔列出插件提供的每個藍圖節點、事件與資料型別，以及標準串接方式。插件安裝請看同資料夾的 `AGENT_INSTALL.md`，給人看的說明在 `README.md`。

## 串接前必讀

- 插件主要入口是 **Multi VRGIS**（`UMultiVRGIS`，GameInstanceSubsystem）。藍圖中搜尋「Multi VRGIS」取得 getter 節點，所有函式與事件都從它拉出。C++：`GetGameInstance()->GetSubsystem<UMultiVRGIS>()`。
- 玩家 Pawn 必須加上 **MultiVR Component**（`UMultiVRComponent`）。它會把定位結果套用到 Pawn，並自動每 0.05 秒上傳頭盔位置。
- 藍圖節點名稱是函式名加空格，例如 `StartSystem` → **Start System**、`WSSend_Progress` → **WSSend Progress**。
- 事件用 **Bind Event to <事件名>** 綁定，接 Custom Event。**事件要在呼叫 `StartSystem` / `StartConnectWebSocket` 之前綁定**，而且每次 BeginPlay 都要重新綁定（換關卡後舊的綁定會失效）。
- 標成「自動，不要呼叫」的節點由插件內部處理，手動呼叫會造成重複連線或重複初始化。
- 定位只在 Android 頭盔上運作。在編輯器（PIE）或 Win64 執行時不會開相機，不會觸發 `OnSystemReady`；不要為了在編輯器收到它而修改流程。
- 改動藍圖前先讀現有的 BeginPlay 邏輯，在原本的流程上加，不要整段重寫開發者的藍圖。

## 標準串接

### A. 頭盔端（Content）：玩家 Pawn

1. Pawn 加入 **MultiVR Component**，屬性不用設定。
2. **Event BeginPlay**：
   1. `Get MultiVRGIS` → 綁定事件（至少 `OnSystemReady`、`WSMessage_CloseGame`，其他依需求見[事件](#事件)）。
   2. 讀取命令列參數：`Get Command Line` → `Parse Command Line` → 從輸出的 `Params`（Map）用 `Find` 取值。Key **不含減號**：`serverip`、`wsserverip`、`wsport`、`roomId`、`mapName`。找不到時用預設值（方便單機測試）。
   3. 分支：
      - `serverip` 有值 **且** `Is Standalone` = true → `Execute Console Command`：`open <serverip>`。到此結束；連進伺服器後關卡重新載入，BeginPlay 會再跑一次並走下一個分支。
      - 否則，`Is Connected` = false → 呼叫 **Start System**：

        | 參數 | 填入 |
        |------|------|
        | IP | `wsserverip` |
        | Port | `wsport` |
        | Client Id | 空字串（插件自動使用裝置 IP，必須留空） |
        | Map Name | `mapName` |
        | Room ID | `roomId` |
        | Is HTCLBS | false（Quest 一律 false） |
        | Slam Type | `ARUCO` |
        | HMD Type | `"quest3s"` |

      - `Is Connected` = true → 不要再呼叫 Start System。
3. **OnSystemReady**（首次定位完成）→ 開始遊戲邏輯。
4. **WSMessage_CloseGame** → `Quit Game`。

Lobby 啟動遊戲時帶入的命令列範例：
`-wsserverip=192.168.9.102 -wsport=5000 -mapName=tt -roomId=room1 -serverip=192.168.9.102:7777`

### B. 遊戲伺服器端（Content Server）：GameMode

1. **Event BeginPlay** → `Is Dedicated Server`，false 就結束。
2. 綁定 `OnWebAction_StartGame`、`OnWebAction_PauseGame`。
3. 讀命令列 `wsserverip`、`wsport`、`roomId`、`headsetIds`（逗號分隔，用 `Parse Into Array` 切成陣列）。
4. 呼叫 **Start Connect Web Socket**（IP、Port、ClientID 留空、RoomID、HeadsetIds）。
5. 載入期間用 **WSSend Progress**（0～100）回報進度；狀態改變時用 **WSSend Game Status** 回報。

伺服器啟動參數範例：`<專案>Server.exe /Game/<地圖> -port=7777 -ip=<本機區網 IP> -wsserverip=<後台 IP> -wsport=5000 -roomId=room1 -headsetIds=HS01,HS02`

### C. 顯示其他玩家

綁定 **OnDetectNearbyUsers**（持續觸發）→ 對陣列中每個 `FUser`：以 `Clientid` 為 key 找或生成角色 Actor，設定 `Position` / `Rotation`。座標已與本機場景一致，可直接使用。長時間沒出現在陣列中的玩家可移除其角色。

### D. 緊急警報

- **OnEmergencyAlert** → 依 `Level` 顯示 UI：`CRITICAL` 全螢幕強制、`WARNING` 覆蓋並暫停、`NOTICE` 角落通知。文字使用 `Instruction`（已含多語系），`Cause` 只用來選圖示或音效。插件已自動回覆 ack。
- **OnEmergencyClear** → 清除**所有**警報 UI，不用比對 `AlertId`（可能是空字串）。

## Multi VRGIS 節點

### 常用

| 節點 | 參數 → 回傳 | 說明 |
|------|-------------|------|
| `StartSystem` | IP, Port, ClientId, MapName, RoomID: String；IsHTCLBS: bool；SlamType: `ESlamType`；HMDType: String | 頭盔端一鍵啟動：連後台、下載標定與地圖、開相機定位，完成後觸發 `OnSystemReady`。每個遊戲只呼叫一次 |
| `StartConnectWebSocket` | IP, Port, ClientID, RoomID: String；HeadsetIds: String 陣列 | 伺服器端連後台。ClientID 留空 |
| `IsConnected` | → bool | 是否已連上後台 |
| `CloseWebSocket` | — | 關閉連線 |
| `GetRoomID` / `GetClientID` | → String | 目前房間代號 / 頭盔 ID |
| `GetIsHTCLBS` | → bool | 是否為 HTC LBS 模式 |
| `WSSend_Progress` | percent: int32 | 伺服器端回報載入進度（0～100） |
| `WSSend_GameStatus` | GameStatus: `EGameStatus` | 伺服器端回報遊戲狀態 |
| `GetZoneState` | pos: Vector → `EMultiVRZoneState` | 該位置相對牆、柱危險區的狀態 |
| `GetHeadsetIDBySN` | SN: String → String | 以頭盔序號查頭盔 ID，查不到回傳空字串 |

### 相機畫面（除錯用）

| 節點 | 說明 |
|------|------|
| `GetCameraTexture` → Texture2D | 建立 640×480 的相機畫面 Texture。**只呼叫一次**並存成變數（每次呼叫都會建新的 Texture） |
| `UpdateCameraTexture` → bool | 把最新相機影像寫入該 Texture，在 Tick 中呼叫。true = 本次有更新 |
| `GetCameraData` | 輸出 width、height |

### 進階

| 節點 | 說明 |
|------|------|
| `WebSocketSend(text)` | 送出自訂字串給後台（需與系統方約定格式） |
| `SetOutlierFilterParam(RejectDistCm, ConfirmCount, HistoryLen)` | 定位離群過濾參數，預設 100 cm / 3 次。一般不需調整 |
| `SetOutlierFilterParamZ(RejectDistZCm)` | 高度離群門檻，預設 30 cm。一般不需調整 |
| `ConnectWebRTC` / `CloseWebRTC` / `EndWebRTC` / `CallOffer` / `WebRTC_SendOffer` / `WebRTC_SendAnswer` / `WebRTC_SendIceCandidate` | 頭盔畫面串流信令，供營運端使用。開發者一般不需呼叫 |
| `GetStringValue` / `GetNumberValue` / `GetBoolValue` / `GetJsonStringValue` / `GetJsonStringArrayValue` / `GetStringArrayValue` / `GetNumberArrayValue` / `GetFloatArrayValue` | (JsonString, Key) → 值。解析 `WSOnMessage` 收到的 JSON 字串 |

### 自動，不要呼叫

| 節點 | 原因 |
|------|------|
| `ActiveCamera` | `StartSystem` 會在需要時開相機 |
| `InitSlam_Aruco` | 插件收到地圖後自動初始化，marker 尺寸以地圖為準 |
| `WSSend_HeadSetData` | MultiVR Component 每 0.05 秒自動上傳 |
| `SendEmergencyAlertAck` | 收到警報時已自動回覆 |
| `SetBaseOffsetInMeters` / `SetBaseRotationInMeters` | 會改變頭盔追蹤基準，干擾定位 |
| `GetBattery` | 未實作 |

### 測試用

| 節點 | 說明 |
|------|------|
| `StartConnectMultiWebSocket` / `WSSend_HeadSetDataToIndex` / `CloseAllWebSockets` | 在一台電腦上模擬多台頭盔連線，正式遊戲不要使用 |

## 事件

| 事件 | 參數 | 端 | 觸發時機 |
|------|------|----|----------|
| `OnSystemReady` | — | 頭盔 | 首次定位完成，可開始遊戲 |
| `OnDetectNearbyUsers` | Users: `FUser` 陣列 | 頭盔 | 收到其他玩家位置（持續觸發） |
| `OnCameraBlock` | — | 頭盔 | 頭盔相機被遮住，可提示玩家 |
| `OnHMDLanguageSet` | Language: String | 頭盔 | 後台設定語系 |
| `OnTemperatureGet` | Temperature: int32 | 頭盔 | 收到場館氣溫 |
| `OnEmergencyAlert` | AlertData: `FEmergencyAlertData` | 頭盔 | 緊急警報 |
| `OnEmergencyClear` | ClearData: `FEmergencyClearData` | 頭盔 | 解除警報 |
| `OnUpdateEyeTracking` | GazeData, StereoGazeData, IsSuccess | 頭盔 | 每幀眼動資料（需啟用 Meta XR 且裝置支援） |
| `OnUpdateFaceTracking` | FaceState, IsSuccess | 頭盔 | 每幀表情資料（70 組 blendshape 權重） |
| `WSMessage_CloseGame` | — | 頭盔 | 工作人員結束遊戲，請 `Quit Game` |
| `OnWebAction_StartGame` | — | 伺服器 | 工作人員按「開始遊戲」 |
| `OnWebAction_PauseGame` | — | 伺服器 | 工作人員按「暫停遊戲」 |
| `WSOnConnected` | — | 共用 | 連上後台 |
| `WSOnReConnected` | — | 共用 | 斷線後重連成功（斷線會自動重試） |
| `WSOnConnectClose` | — | 共用 | 連線關閉 |
| `WSOnConnectError` | Message: String | 共用 | 連線錯誤 |
| `WSOnMessage` | Message: String | 共用 | 收到任何原始訊息（除錯或自訂協定） |
| `WSMessage_StartGame` | roomid, execPath, ip, port | — | 舊流程使用，目前不需綁定 |

## MultiVR Component 節點

| 節點 | 說明 |
|------|------|
| `SetAutoZonePassthrough(bEnable)` | 靠近牆、柱時自動開透視（預設開）。關閉後透明度回到 `SetMetaPassthroughOpacity` 設定的值 |
| `SetMetaPassthroughOpacity(Opacity)` → bool | 透視基礎透明度，0 = 關閉、1 = 全透視 |
| `SetDetectInfo(DetectCD, InterpSpeed)` | 定位冷卻秒數（預設 0.5）與位置平滑速度。一般不需調整 |
| `SetPillarFlashParam(MinDistCm, CooldownSec)` | 觸發 `OnRelocalizeFlash` 的條件：校正距離門檻（預設 100 cm）與冷卻（預設 3 秒） |
| `OnRelocalizeFlash`（可覆寫事件） | 位置大幅校正、場景直接跳過去時觸發。在 Pawn 藍圖中選中元件後實作此事件，接閃爍或淡入淡出過場 |

## 資料型別

| 型別 | 內容 |
|------|------|
| `FUser` | `Clientid`: String、`Position`: Vector、`Rotation`: Rotator、`IsSameRoom`: bool |
| `FEmergencyAlertData` | `AlertId`: String、`Level`: `EEmergencyLevel`、`Cause`: `EEmergencyCause`、`Instruction`: String、`Timestamp`: int64 |
| `FEmergencyClearData` | `AlertId`: String、`ResumedRooms`: String 陣列、`Timestamp`: int64 |
| `ESlamType` | `ARUCO`（marker 定位，一般使用）、`MARKLESS`、`MIX` |
| `EGameStatus` | `GAME_IDLE`、`GAME_PLAYING`、`GAME_END`、`GAME_PAUSE` |
| `EMultiVRZoneState` | `Safe`、`Warning`、`Danger` |
| `EEmergencyLevel` | `NOTICE`、`WARNING`、`CRITICAL` |
| `EEmergencyCause` | `CUSTOM`、`FIRE`、`EARTHQUAKE`、`EVACUATION` |

## 完成後請開發者驗證

1. Compile、Save 修改過的藍圖。
2. 打包 APK 裝到頭盔，用 adb 模擬 Lobby 啟動：
   `adb shell "am start -S -n <Package Name>/com.epicgames.unreal.GameActivity --es cmdline '-wsserverip=<後台IP> -wsport=5000 -mapName=<地圖> -roomId=<房間> -serverip=<伺服器IP>:7777'"`
3. 玩家正對牆上的 marker 站穩，應在數秒內觸發 `OnSystemReady`。
