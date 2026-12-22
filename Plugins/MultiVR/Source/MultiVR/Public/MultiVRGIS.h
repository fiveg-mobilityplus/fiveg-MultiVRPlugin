// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "Http.h" 

#include "IWebSocket.h"
#include "WebSocketsModule.h"
#include "IWebSocketsManager.h"

#include "MultiVRDatas.h"

#include "Engine/Texture2D.h"

#include "Sockets.h"
#include "SocketSubsystem.h"
#include "IPAddress.h"
#include "Common/UdpSocketReceiver.h"
#include "Common/UdpSocketBuilder.h"



#include "EyeTrackerTypes.h"

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Engine/EngineBaseTypes.h"   // ENetworkFailure / ETravelFailure
#include "MultiVRGIS.generated.h"

class UNetDriver;   // Server 不用 PCH 時不會順帶進來










//*** Common ***

//Websocket Connected deleage
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWSOnConnected);

//Websocket Close Connection
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWSOnConnectClose);

//Websocket Connect Error
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWSOnConnectError, FString, Message);

//Websocket Raw Message
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWSOnMessage, FString, Message);

//End event receive
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWSMessage_CloseGame);

//Websocket ReConnected deleage
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWSOnReConnected);

//********************



//*** Lobby - Client HMD Use Only ***


//Start Game event receive
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FWSMessage_StartGame, FString, roomid, FString, execPath, FString, ip, int32, port);

//********************



//*** Content - Client HMD Use Only ***

//Nearby person detect message
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDetectNearbyUsers, const TArray<FUser>&, Users);

//SystemReady (First detect aruco)
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSystemReady);

//Camera view block event
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCameraBlock);

//HMD language Setting
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnHMDLanguageSet, FString, Language);

//Get Temperature
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnTemperatureGet, int32, Temperature);

//Emergency alert from server (fire / earthquake / evacuation / custom)
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEmergencyAlert, const FEmergencyAlertData&, AlertData);

//Emergency clear from server - headset should clear all alert UI
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnEmergencyClear, const FEmergencyClearData&, ClearData);


//********************




//*** GameServer Use Only ***

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWebAction_StartGame);

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWebAction_PauseGame);



//********************






//Use for c++ only

//Slam Aruco
// 第三個參數 bPillar:此次定位是否由「柱子 marker」驅動(→ 場景直接拉過去+閃爍過場)
DECLARE_MULTICAST_DELEGATE_ThreeParams(FOnDetectAruco, FVector , FRotator , bool);

//For Only Fiveg system
DECLARE_MULTICAST_DELEGATE(FOnNoSlamReady);

// websocket 要求重新同步位姿(重做第一次定位以校正 yaw)→ 通知 Component 把 SlamState 退回 Init
DECLARE_MULTICAST_DELEGATE(FOnRequestResyncPose);



//********************


//Use for META PLATFORM


//Eye Tracking
DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnUpdateEyeTracking , FEyeTrackerGazeData , GazeData , FEyeTrackerStereoGazeData , StereoGazeData , bool , IsSuccess);

//Face Tracking
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnUpdateFaceTracking, FMultiVIOculusXRFaceState, FaceState , bool, IsSuccess);




//********************


/**
 * 
 */
UCLASS()
class MULTIVR_API UMultiVRGIS : public UGameInstanceSubsystem 
{
	GENERATED_BODY()





//override 
public:


	virtual void Initialize(FSubsystemCollectionBase& Collection) override;

	virtual void Deinitialize() override;

	void CrashHandleFunc();

	





//Parameter
public:

	//Websocket Ref
	TSharedPtr<IWebSocket> WebSocket;

	//Websocket OnMessage delegate
	UPROPERTY(BlueprintAssignable , Category = "MultiVR")
	FWSOnMessage WSOnMessage;

	//Websocket OnConnected delegate
	UPROPERTY(BlueprintAssignable, Category = "MultiVR")
	FWSOnConnected WSOnConnected;

	//Websocket OnConnectClose delegate
	UPROPERTY(BlueprintAssignable, Category = "MultiVR")
	FWSOnConnectClose WSOnConnectClose;

	//Websocket OnConnectError delegate
	UPROPERTY(BlueprintAssignable, Category = "MultiVR")
	FWSOnConnectError WSOnConnectError;

	//Websocket OnReConnected delegate
	UPROPERTY(BlueprintAssignable, Category = "MultiVR")
	FWSOnReConnected WSOnReConnected;


	//Detect close game event
	UPROPERTY(BlueprintAssignable, Category = "MultiVR")
	FWSMessage_CloseGame WSMessage_CloseGame;




	//StartGame Event
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Lobby")
	FWSMessage_StartGame WSMessage_StartGame;



	//Detect nearbyperson delegate
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Content")
	FOnDetectNearbyUsers OnDetectNearbyUsers;

	//Slam init doen delegate
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Content")
	FOnSystemReady OnSystemReady;

	//Camera view block
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Content")
	FOnCameraBlock OnCameraBlock;

	//HMD setting language
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Content")
	FOnHMDLanguageSet OnHMDLanguageSet;

	//Temperature get
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Content")
	FOnTemperatureGet OnTemperatureGet;

	//Emergency alert event - broadcast when server sends "emergency_alert" (auto-acked by C++)
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Content")
	FOnEmergencyAlert OnEmergencyAlert;

	//Emergency clear event - broadcast when server sends "emergency_clear"
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Content")
	FOnEmergencyClear OnEmergencyClear;


	//Operator Action - StartGame btn press
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|GameServer")
	FOnWebAction_StartGame OnWebAction_StartGame;

	//Operator Action - PauseGame btn press
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|GameServer")
	FOnWebAction_PauseGame OnWebAction_PauseGame;



	
	//Use for C++ Only
	FOnDetectAruco OnDetectAruco;

	FOnNoSlamReady OnNoSlamReady;

	FOnRequestResyncPose OnRequestResyncPose;

	// ---- 定位離群過濾參數(可在 Blueprint 調整)----
	// RejectDistCm:新定位離最近歷史中位數超過這麼多 cm → 視為離群
	// ConfirmCount :離群後,要連續幾次都指向同一新位置才承認是「真移動」(否則丟棄)
	// HistoryLen  :用來算中位數的歷史筆數
	float OutlierRejectDist = 100.f;
	int32 OutlierConfirmCount = 3;
	int32 SlamHistoryLen = 5;

	// 高度的門檻要跟水平分開:水平走動 1 公尺很正常,但頭在 1 公尺內上下 30cm 不是走路走得出來的。
	// 用同一個 100cm 門檻等於 Z 完全沒在過濾 —— 實測(2026-09-16, 11 分鐘)被丟棄的定位 Z 落在
	// 154~203cm,而它們是因為「XY 離群」被丟的、Z 沒被篩過,代表 SLAM 高度本身就在 ±25cm 晃
	// (nmk=1 佔 31%、zLow 佔 37.8%,單顆 marker 的深度/高度本來就最差)。
	// 真的蹲下/站起會連續好幾幀都指向新高度 → 走下面的 OutlierConfirmCount 確認路徑照樣放行。
	float OutlierRejectDistZ = 30.f;

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void SetOutlierFilterParam(float _RejectDistCm, int32 _ConfirmCount, int32 _HistoryLen)
	{ OutlierRejectDist = _RejectDistCm; OutlierConfirmCount = FMath::Max(1, _ConfirmCount); SlamHistoryLen = FMath::Max(1, _HistoryLen); }

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void SetOutlierFilterParamZ(float _RejectDistZCm) { OutlierRejectDistZ = _RejectDistZCm; }




	//Use for Meta Platform

	//Eye Tracking
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Content")
	FOnUpdateEyeTracking OnUpdateEyeTracking;

	//Face Tracking
	UPROPERTY(BlueprintAssignable, Category = "MultiVR|Content")
	FOnUpdateFaceTracking OnUpdateFaceTracking;



public:

	//Aruco Center Actor
	UPROPERTY()
	AActor* ArucoCenterActor;

	/** 伺服器 init_player_info 送來的玩家 ID。收到該訊息之前是空字串。 */
	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	FString MultiVRPlayerId;

	/** 伺服器 init_player_info 送來的玩家姓名。查無玩家或姓名不能用時是空字串。 */
	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	FString PlayerName;

private:






	//****** Websocket ****** 
	
	//Websocket ip
	FString WebsocketIP = "";

	//Websocket port
	FString WebsocketPort = "";

	//Websocket RoomID
	FString RoomID = "1234";

	//Websocket Clientid
	FString Clientid = "";

	//Websocket headsetids
	TArray<FString> WebsocketHeadsetIds;

	//WebSocket Try connect num
	int32 WebSocketRetryNum = 0;

	//Websocket is first connect server
	bool IsFirstConnectWebsocket = true;

	//是否手動關閉連線
	bool IsExpectedCloseWebSocket = false;

	//IsHTCLBS func
	bool IsHTCLBS = true;

	//Is Want to connect websocket
	bool IsWantToConnectWebsocket = false;

	//Is AndroidPermission pass
	bool IsHasPermission = false;

	//SlamType selection
	ESlamType SlamType = ESlamType::ARUCO;

	//Slam HMD Device  
	EHMDDeviceType HMDDeviceType = EHMDDeviceType::QUEST3S;


	//************




	//****** Aruco Optimization ******
	
	//Slam Detect Use
	int32 SampleNum = 0;

	//本批取樣內是否出現過「柱子驅動」的定位(→ broadcast 時通知 component 要閃爍過場)
	bool SampleAnyPillar = false;

	//本批取樣內是否出現過「高度不可信」的幀(單顆 marker,slam.cpp 帶 zLow)→ 校正端對 Z 收緊過濾
	bool SampleAnyZLow = false;
	//本批最後一幀採用的 marker 數(slam.cpp 帶 nmk)→ 供 VR 畫面顯示
	int32 SampleLastNmk = 0;

	// ---- 定位離群過濾(丟掉突然暴衝的單一離群值)----
	TArray<FVector> SlamPosHistory;                 // 最近幾次「已接受」的定位
	FVector PendingOutlierPos = FVector::ZeroVector; // 目前正在觀察的離群候選位置
	int32 OutlierStreak = 0;                         // 連續離群且互相一致的次數
	// true=接受(正常/已確認的真移動);false=單一離群,丟棄不廣播
	bool AcceptSlamPos(const FVector& NewPos);

	//Slam pos & rot sum
	FVector SamplePosSum;
	FRotator SampleRotSum;

	FVector PreSamplePos = FVector::ZeroVector;

	//Slam aruco map name
	FString MapName = "";



	//Aruco map data
	float x_start = 0;
	float x_end = 0;
	float y_start = 0;
	float y_end = 0;

	//危險區(牆/柱):載入時用 aruco offset/foward 轉成 UE 座標系的 AABB(cm)。框內=危險,框外 DangerMargin 內漸變通透。
	TArray<FBox2D> DangerZones;
	float DangerMargin = 40.f;                        // 距危險區邊界多少 cm 開始淡入通透(0.5m)
	float DangerFullMargin = 10.f;                    // 距邊界多少 cm 內完全通透(0.1m)
	FVector2D MapRawToUE(float p0, float p1) const;   // raw 地圖座標 → UE(cm),與 MultiVRGIS.cpp 玩家位置同一轉換

	//MultiVRComponent lerp position
	FVector MultiVRCompLerpPos = FVector::ZeroVector;


	//Limit First aruco slam yaw angle
	bool IsFirstArucoSlam = true;

	// 第一次定位「穩定閘門」:單顆 marker 時 yaw 會隨微幅移動平滑漂移(實測 1 秒漂 13.5°),
	// 場景 yaw 只在 first-init 鎖一次,鎖在漂移途中就整場歪。改成:站定、yaw 在視窗內收斂才鎖。
	TArray<TPair<double, float>> FirstInitYawHist;   // (時間, yaw) 追蹤所有牆面幀,判斷是否已收斂
	float FirstInitSettleWindow = 0.5f;              // 秒;往回看多長的視窗判定「站定」(調大更穩、鎖更慢)
	float FirstInitSettleTol    = 2.0f;              // 度;視窗內 yaw 擺動小於此才算收斂(實測:站定≤1.2、慢轉≥2.2,取2.0分隔)
	int32 FirstInitSettleMinN   = 5;                 // 視窗內至少要幾幀才有資格判定


	//NearbyUsers
	TArray<FUser> NearbyUserDatas;

	//************


	//****** UDP ******

	//UDP Listen & Send Socket
	FSocket* UDPSocket = nullptr;

	//UDP Listen Socket Receiver
	FUdpSocketReceiver* UDPReceiver = nullptr;

	//************





	//****** WebRTC ******

	FString WebRTC_operatorId = "";

	bool IsWebRTCConnect = false;


	//************

//Websocket 
public:

	//Websocket utility
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void StartConnectWebSocket(const FString& _IP  , const FString& _Port , const FString _ClientID , const FString& _RoomID ,  const TArray<FString>& HeadsetIds);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void WebSocketSend(FString text);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void CloseWebSocket();

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void CloseAllWebSockets();

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	bool IsConnected() { if(WebSocket && WebSocket->IsConnected()) { return true; } else return false; }

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void StartConnectMultiWebSocket(const FString& _IP, const FString& _ServerPort, const FString& _ClientID, const FString& _RoomID, bool _IsGameServer = false);


	void ProcessConnectWebSocket();
	

	//Data func utility
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	FString GetRoomID() { return RoomID; }

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	FString GetClientID() { return Clientid; }

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	bool GetIsHTCLBS() { return IsHTCLBS; }

	//UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void SetIsHTCLBS(bool _IsHTCLBS) { IsHTCLBS = _IsHTCLBS; }



	//Head Send pos & orient
	UFUNCTION(BlueprintCallable, Category = "MultiVR | Content")
	void WSSend_HeadSetData(FVector Position, FRotator Rotation);

	UFUNCTION(BlueprintCallable, Category = "MultiVR | Content")
	void WSSend_HeadSetDataToIndex(int32 SocketIndex, const FString& HeadsetID, FVector Position, FRotator Rotation);



	//Game Server Send Progress
	UFUNCTION(BlueprintCallable, Category = "MultiVR | GameServer")
	void WSSend_Progress(int32 percent);

	UFUNCTION(BlueprintCallable, Category = "MultiVR | GameServer")
	void WSSend_GameStatus(EGameStatus GameStatus);

	//ArUco 覆蓋密度,SLAM 運作時每秒自動送一次(headset_status 的 arucoVisible / arucoAvgVisible)
	void WSSend_ArucoCoverage(int32 Visible, float AvgVisible);

	//content server(播放遊戲的伺服器)連線狀況:狀態改變時送 headset_status.contentServer
	//connecting / connected / disconnected / failed;content server 本身(dedicated server)不送
	void SetContentServerState(const FString& State, const FString& Error = TEXT(""));
	void WSSend_ContentServerState();
	void HandleContentNetworkFailure(UWorld* World, UNetDriver* NetDriver, ENetworkFailure::Type FailureType, const FString& ErrorString);
	void HandleContentTravelFailure(UWorld* World, ETravelFailure::Type FailureType, const FString& ErrorString);
	void HandleContentPostLoadMap(UWorld* World);
	FString ContentServerState = TEXT("disconnected");
	FString ContentServerError;

	//Send emergency_alert_ack back to server. Called automatically when emergency_alert is received;
	//content can also call manually if needed.
	UFUNCTION(BlueprintCallable, Category = "MultiVR | Content")
	void SendEmergencyAlertAck(const FString& AlertId);



private:

	//*** WebSocket ReceiveMessage Handle ***//

	//WebsocketEvent : Connected
	void HandleOnConnected();

	//WebsocketEvent : OnMessage
	void HandleOnMessage(const FString& Message);

	//WebsocketEvent : OnConnectionError
	void HandleOnConnectionError(const FString& ErrorMessage);

	//WebsocketEvent : OnClosed
	void HandleOnClosed(int32 StatusCode, const FString& Reason, bool bWasClean);

	//Websocket try reconnect
	void RetryConnectWebsocket();


	//*** Aruco Map Data ***//

	//Setup ArucoMapData
	void SetupArucoMapData(FString MapYML);

	

//Json Get
public :

	UFUNCTION(BlueprintCallable , Category = "MultiVR")
	FString GetStringValue(const FString& JsonString, const FString& Key);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	int32 GetNumberValue(const FString& JsonString, const FString& Key);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	bool GetBoolValue(const FString& JsonString, const FString& Key);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	FString GetJsonStringValue(const FString& JsonString, const FString& Key);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	TArray<FString> GetJsonStringArrayValue(const FString& JsonString, const FString& Key);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	TArray<FString> GetStringArrayValue(const FString& JsonString, const FString& Key);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	TArray<int32> GetNumberArrayValue(const FString& JsonString, const FString& Key);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	TArray<float> GetFloatArrayValue(const FString& JsonString, const FString& Key);


//permission
private:

	void HandleAndroidPermission();

	void OnAndroidPermissionGrant(const TArray<FString> &permission , const TArray<bool> &isgrant);


//Slam 
public:

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void StartSystem(const FString& _IP, const FString& _Port , const FString& _ClientId, const FString& _MapName, const FString& _RoomID, bool _IsHTCLBS , ESlamType _SlamType, const FString& _HMDType);


	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void ActiveCamera();


	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void InitSlam_Aruco(float _arucosize, double _maxdetechlength);


	void InitSlam_Markless();


	void SetIsDetectCD(bool _IsDetectCD);

	// ===== 效能控制:藍圖只有一個 Set、一個 Get 節點。預設值 = 原本行為,隨時可呼叫 =====
	// 實測(Quest 3S):只有 SlamInterval 明顯影響 CPU(0 → 0.5 秒,約 89% → 62%);其餘影響很小。

	/** 一次設定全部效能參數(log 印一行 [PERFCTRL] 完整設定)。全部用預設值 = 原本行為。
	 *  bSlamPaused:暫停 SLAM,相機影像直接丟(只靠 Quest 自己追蹤,會漂移)。預設 false。
	 *  SlamInterval:兩次 SLAM 之間最少幾秒。0 = 不限(約每秒 10 次)。越大越省 CPU 但位置校正越慢,建議 0.3–0.5。
	 *  PluginLogLevel:0 = 全關、1 = 重要(建議正式上線)、2 = 全部含效能診斷(預設)。
	 *  UploadHz:頭盔位置每秒最多上傳幾次。0 = 不限(原本就是 20 次/秒,>= 20 沒有效果)。調低:別人看到你的動作較跳。
	 *  RemoteHz:其他玩家位置每秒最多處理幾次。0 = 全部處理(伺服器約 66 次/秒)。調低:其他玩家動作較不平滑。 */
	UFUNCTION(BlueprintCallable, Category = "MultiVR|Performance")
	void ApplyPerfSettings(bool bSlamPaused = false, float SlamInterval = 0.f,
		int32 PluginLogLevel = 2, float UploadHz = 0.f, float RemoteHz = 0.f);

	/** 讀目前全部效能參數(同 ApplyPerfSettings)與網路狀態:
	 *  Rtt/Server(ms,最近 10 秒):往返 = 送出位置 → 伺服器 → 收到回傳;伺服器停留 = 位置在伺服器裡等批次加處理。還沒有資料時為 0。
	 *  SentPerSec / ProcessedPerSec:最近 1 秒實際上傳與處理的位置筆數(驗證限速用)。 */
	UFUNCTION(BlueprintPure, Category = "MultiVR|Performance")
	void GetPerfSettings(bool& bSlamPaused, float& SlamInterval, int32& PluginLogLevel, float& UploadHz, float& RemoteHz,
		float& RttAvg, float& RttP95, float& ServerAvg, float& ServerP95, float& SentPerSec, float& ProcessedPerSec) const;


	void SetMultiVRCompLerpPos(FVector pos) { MultiVRCompLerpPos = pos; }

	// SLAM 延遲補償:最近一次提交定位的「拍照當下 wall-clock」(FPlatformTime::Seconds),供 MultiVRComponent 校正時查相機歷史
	double LastSlamFeedWall = 0;

	// 本次廣播定位的高度是否不可信(單顆 marker,slam.cpp zLow)→ MultiVRComponent 對 Z 收緊過濾
	bool LastSlamZLow = false;

	// 本次廣播定位採用的 marker 數(slam.cpp nmk)→ VR 畫面顯示「這次採用幾顆 marker」
	int32 LastSlamNmk = 0;


	void SetArucoCenterActor(AActor* actor) { ArucoCenterActor = actor; }

	
	void SetIsFirstArucoSlame(bool value) { IsFirstArucoSlam = value; }

	// resync 完成後回報後台 headset_tracking_update(Component 會呼叫,故放 public)
	void SendTrackingState(bool IsTracking);

	// websocket 觸發:重新同步位姿(重做第一次定位以校正 yaw,第一次定位 yaw 可能被釘歪)
	void RequestResyncPose();


	void OnSystemReadyFunc();

	
	void OnReadyInitSlam();

	//Setup Slam type to java
	void SetSlamSystemType(bool IsSingle);

//UDP


private:

	void SetupUDPSocket(float ListenPort);


	void SendUDPMessage(FString Msg);


	void UDPReceiverEvent(const FArrayReaderPtr& Data, const FIPv4Endpoint& Endpoint);





//HMD Camera



public:

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void SetBaseRotationInMeters(FRotator rotation = FRotator::ZeroRotator);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void SetBaseOffsetInMeters( FVector offset = FVector::ZeroVector);


	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void GetBattery();


private:




//WebRTC
	
public :


	//通知Local Server WebRTC連線
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void ConnectWebRTC();

	//通知Local Server WebRTC斷線
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void CloseWebRTC();


	//通知Local Server WebRTC斷線
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void EndWebRTC();

	//主動
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void CallOffer();


	//Send sdpOffer
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void WebRTC_SendOffer(FString sdp, FString TargetheadsetId = "");


	//Send sdpAnswer
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void WebRTC_SendAnswer(FString sdp, FString TargetheadsetId = "");


	//Send IceCandidate
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void WebRTC_SendIceCandidate(FString sdpMid, int32 sdpMLineIndex, FString candidate, FString TargetheadsetId = "");

	

	//被動

	//Remote send offer
	void WebRTC_OnRemoteOffer(FString msg);


	//Remote send answer
	void WebRTC_OnRemoteAnswer(FString msg);


	//Remote send icecandidate
	void WebRTC_OnRemoteIceCandidate(FString msg);


//Utility 

private:

	void HandleLanguageSetting(FString _language);


	
public:
//MetaPlatform


	float HandleMetaPassthroughOpacity(FVector pos);

	// 危險區狀態(給藍圖判斷目前位置危不危險)。用通透值分級:>=0.8 Danger、>=0.3 Warning、其餘 Safe。
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	EMultiVRZoneState GetZoneState(FVector pos);

	void UpdateEyeTracking();

	void UpdateFaceTracking(FMultiVIOculusXRFaceState FaceState, bool IsSuccess);


//For Develop

public:

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	FString GetHeadsetIDBySN(FString SN);

private:
	TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> HttpRequest;


private:

	void PrintLog(FString message);

	void HttpGetIPCallback(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful);








private:

	UTexture2D* androidCameraTexture;
	FUpdateTextureRegion2D* echoUpdateTextureRegion;
	TArray<TSharedPtr<IWebSocket>> WebSockets;

	TMap<FString, FString> SNMap = 
	{ 
		{"340YC20G7F0K0B" , "A01"},
		{"340YC20G7F09LS" , "A02"},
		{"340YC20G7F02SK" , "A03"},
		{"340YC20G8C0J1V" , "A04"},
		{"340YC20G7Q05LD" , "A05"},
		{"340YC20G7C0CPS" , "A06"},
		{"340YC20G8C0J4Y" , "A07"},
		{"340YC20G7J0BTQ" , "A08"},
		{"340YC20G7N03PZ" , "A09"},
		{"340YC20G8C07SJ" , "A10"},
		{"340YC20G7Q0C84" , "A11"},
		{"340YC20G6P00LQ" , "A12"},
		{"340YC20G7G006W" , "A13"},
		{"340YC20G7Q03ST" , "A14"},
		{"340YC20G7F09BL" , "A15"},
		{"340YC20G7P04GG" , "A16"},
		{"340YC20G8905DV" , "A17"},
		{"340YC20G6P00QS" , "A18"},
		{"340YC20G8C06JR" , "A19"},
		{"340YC20G7N0KQ6" , "A20"},
		{"340YC20G7J0DSW" , "A21"},
		{"340YC20G7F0L99" , "A22"},
		{"340YC20G8C08CX" , "A23"},
		{"340YC20G8C0HJD" , "A24"},
		{"340YC20G8C08CS" , "A25"},
		{"340YC20G7J0FTD" , "A26"},
		{"340YC20G8C0HSK" , "A27"},
		{"340YC20G7N01X9" , "A28"},
		{"340YC20G7N09ZZ" , "A29"},
		{"340YC20G7J0FQJ" , "A30"},
		{"340YC20G7F0CC0" , "A31"},
		{"340YC20G7Q05XJ" , "A32"},
		{"340YC20G890TVS" , "A33"},
		{"340YC10GBX09SJ" , "A34"},
		{"340YC10GC808YD" , "A35"},
		{"340YC10GBX118N" , "A36"},
		{"340YC10GBV07PK" , "A37"},
		{"340YC10GBW0W4Y" , "A38"},
		{"340YC10GBX15LH" , "A39"},
		{"340YC10GC8006V" , "A40"},
		{"340YC10GC20FJT" , "A41"},
		{"340YC10GBK18NV" , "A42"},
		{"340YC10GBX0PG3" , "A43"},
		{"340YC10GC60PKB" , "A44"},
		{"340YC10GC40HWG" , "A45"},
		{"340YC10GC309RQ" , "A46"},
		{"340YC10GC608LT" , "A47"},
		{"340YC10GC8086C" , "A48"},
		{"340YC20G7F0M5M" , "A49"},
		{"340YC20G8C0LCW" , "A50"},
		{"2G0YC5ZF9C0CMY" , "B01"}
	
	};

	struct FUpdateTextureRegionsData
	{
		FTexture2DResource* Texture2DResource;
		int32 MipIndex;
		uint32 NumRegions;
		FUpdateTextureRegion2D* Regions;
		uint32 SrcPitch;
		uint32 SrcBpp;
		uint8* SrcData;
	};
	//OpenAI Show Cam Texture
public :

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	UTexture2D* GetCameraTexture();
		
	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void GetCameraData(int32 &width , int32 &height);

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	bool UpdateCameraTexture();
	

	void HandleTexture(void* data);

	int YUVtoRGB(int y, int u, int v);






};
