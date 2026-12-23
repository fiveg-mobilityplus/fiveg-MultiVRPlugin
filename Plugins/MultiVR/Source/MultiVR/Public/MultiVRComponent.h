// Fill out your copyright notice in the Description page of Project Settings.

#pragma once


#include "MultiVRDatas.h"

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"

#if WITH_META_XR
#include "MultiVRMetaPassthroughComponent.h"
#include "MultiVRMetaEyeTrackingComponent.h"
#include "MultiVRMetaFaceTrackingComponent.h"
#endif

#include "GameFramework/Pawn.h"


#include "MultiVRComponent.generated.h"



class UMultiVRGIS;
class UCameraComponent;















UCLASS( ClassGroup=(Custom), meta=(BlueprintSpawnableComponent) )
class MULTIVR_API UMultiVRComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	// Sets default values for this component's properties
	UMultiVRComponent();


	

protected:
	// Called when the game starts
	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:	
	// Called every frame
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;






private:

	
	//Plugin GameInstance subsystem
	UPROPERTY()
	UMultiVRGIS* MultiVRGIS;

	//VRPawn Camera
	UPROPERTY()
	UCameraComponent* VRPawnCameraComponent = nullptr;


	//SlamState
	ESlamState SlamState = ESlamState::Init;

	//一次性系統就緒設定(SetupMetaComponent + OnSystemReadyFunc)是否已做過。
	//resync 會把 SlamState 退回 Init 重設 yaw,但這段設定不可重跑(會重綁 UDP、重觸發系統就緒)。
	bool bSystemReadySetupDone = false;

	//本次 Init 是否由 resync 觸發(是→定位完成後送 headset_tracking_update(true) 回報後台;第一次定位由 OnSystemReadyFunc 報)。
	bool bResyncPending = false;

	//偵測到 recenter,待下一幀 HandleTickCameraEvent 補償回 recenter 前位置 + 觸發 resync。
	bool bRecenterPending = false;





	

private:

	//Handle proximity_update TYPE message(bPillar:此次定位由柱子驅動 → 場景直接拉過去+閃爍過場)
	void HandleSlamMessage(FVector pos , FRotator orient , bool bPillar);

	//websocket 要求重新同步位姿:把 SlamState 退回 Init,下一個牆面 marker 重新校正 yaw
	void HandleResyncPoseRequest();

	//偵測到 recenter(MetaXR recenter 計數器變動,如長按 home)→ 補償回 recenter 前位置 + 觸發 resync
	void HandleControllerRecentered();

	//Transfer angle ex : 200 -> -160 , -200 -> 160;
	void TransferRotation(FRotator &Rotator);

	//Handle Only Fiveg Ready
	void HandleNoSlamReady();

	//Update Targetoffsetpos Func
	void UpdateHMDOffsetParam();



// ***************  MetaPassthrough ***************
#if WITH_META_XR


private:


	UMultiVRMetaPassthroughComponent* MultiVRMetaPassthroughComponent;

	UMultiVRMetaEyeTrackingComponent* MultiVRMetaEyeTrackingComponent;
	
	UMultiVRMetaFaceTrackingComponent* MultiVRMetaFaceTrackingComponent;

private:


	//Meta passthrough setup
	void SetupMetaComponent();

	void HandleGetPTOpacity();

	void HandleGetFaceTrackingData();

	void HandleTickCameraEvent();

#endif




//Debug
public:

	float InterpSpeed = 0.5;
	float DetectTimeSum = 0;
	float SurveyLogTimeSum = 0;   // [SURVEY-POS] 每秒一筆的計時
	float DetectCD = 0.5;

	FVector SlamPos = FVector::ZeroVector;
	FRotator SlamOrient = FRotator::ZeroRotator;

	//本次定位是否由柱子驅動(HandleSlamMessage 存入,供 GameThread 的 AsyncTask 使用)
	bool SlamIsPillar = false;

	//For slam calculation
	FVector TargetPos = FVector::ZeroVector;

	//SLAM 延遲補償:相機位置歷史(pawn 局部座標,key = FPlatformTime::Seconds() wall-clock);
	//校正時用「該幀拍照當下」的相機位置比對——時間由 MultiVRGIS::LastSlamFeedWall 帶過來(跟這裡同一個 wall clock,免時鐘轉換)。
	//位置跟旋轉都要記:SLAM 朝向是「拍照當下」的,若拿「現在」的頭盔 yaw 去減,
	//那 0.3~0.5 秒的轉頭就直接變成角度誤差(實測 r(轉頭速率,|角度誤差|)=+0.64,
	//頭不動時誤差中位 0.15 度,快速轉頭時 p90 達 53 度)。
	struct FCamPoseSample { double Time = 0; FVector Pos = FVector::ZeroVector; float Yaw = 0.f; };
	TArray<FCamPoseSample> CamPoseHistory;
	double SlamFeedWall = 0;          // 本次定位對應的「拍照當下」時間(HandleSlamMessage 於相機線程存入,GameThread 校正用)
	float CaptureFeedOffset = 0.03f;  // 秒;feedWall 略晚於真正拍照的小殘差(拍照→餵進UE),可微調更精準
	FVector GetCamPoseAtTime(double TargetTime) const;   // 拍照當下的相機位置
	float   GetCamYawAtTime(double TargetTime) const;    // 拍照當下的相機 yaw(pawn 局部)

	//移動場景元件,並同步把相機歷史平移到新座標系。
	//必須用這個而不是直接 SetRelativeLocation —— 移動本元件會連帶移動相機,不同步平移歷史的話,
	//下次校正會拿「移動前」的歷史比對「移動後」的位置,把自己剛做的位移再當成誤差又算一次,
	//修正量無法收斂;一次套用比例越高放大越快(順移時會指數發散)。
	void MoveSceneKeepingCamHistory(const FVector& NewRelLoc);

	//原地舒適度:人「站著不動」時完全不 lerp,避免周圍物件微飄頭暈。
	//判定依據是「頭部實際速度」而不是「修正量大小」—— 用修正量當代理會兩頭錯:
	//走動中但修正量剛好小 → 被誤凍;站著不動但誤差大 → 反而會動(最該凍的時候在動)。
	//人在移動時 vection 會蓋掉修正的視覺效果,那時才是修正的好時機。
	float StationaryHeadSpeed = 5.0f;      // cm/s;頭部水平速度低於此視為靜止
	float StationarySpeedWindow = 0.2f;    // 秒;用多長的歷史區間算速度(太短會被雜訊影響)
	float StationaryOverrideDist = 30.0f;  // cm;水平誤差大到這個程度,即使靜止也要修(不然會一直錯下去)
	//高度的例外門檻要比水平緊很多。水平飄移在走動時被 vection 蓋掉、站著時人也不太察覺;
	//但高度飄了 10cm 站著就看得出來(地板/桌面高度不對),而且死區原本用 Dist2D,
	//「XY 準、只有高度錯」時永遠不解除 → 站著不動就一直錯著,一走動才用 InterpSpeed 慢慢垂直滑。
	float StationaryOverrideDistZ = 10.0f; // cm;高度誤差超過此,即使靜止也要修

	//回傳頭部水平速度(cm/s),取自 CamPoseHistory;歷史不足時回傳 0(視為靜止)
	float GetHeadSpeed2D() const;

	//first-init 的頭部姿態閘門(度):歪頭或仰頭低頭超過此值就不鎖,等下一次定位。
	//⚠ 2026-09-17 從 3/3 放寬到 30/15。原本的依據「yaw 取法會被 pitch/roll 污染」已不存在 ——
	//  SLAM 側改用 atan2(fwd.x, fwd.z)、UE 側 FQuat::Rotator() 的 Yaw 本來就是前方向量方位角,
	//  兩者對 roll 完全免疫,只有 pitch 接近 ±90 度(抬頭看天花板)才退化 → 危險區在 75 度以上。
	//  3 度在實務上也卡死:場地牆面 marker 可能離地不到 1m,要看它就必須低頭。
	//  閘門本身保留:first-init 鎖歪要等柱子/recenter/resync 才救得回來,擋掉明顯歪的姿態仍划算。
	//  調大=比較好觸發但品質差、調小=更嚴格;pitch 給得比 roll 鬆,因為看低處 marker 一定要低頭。
	float FirstInitMaxHeadRoll  = 15.0f;
	float FirstInitMaxHeadPitch = 30.0f;

	//高度離群過濾(用 inside-out 驗證,分辨真蹲下 vs SLAM 離群)
	bool  SlamZLow = false;          // 本次定位高度是否不可信(單顆 marker,由 MultiVRGIS 帶入)
	int32 SlamNmk = 0;               // 本次定位採用的 marker 數(由 MultiVRGIS 帶入,VR 畫面顯示用)
	float ZStable = 0.f;             // 目前穩定的 Z 偏移基準(TargetPos.Z 的平滑值)
	bool  bZStableInit = false;      // ZStable 是否已初始化(Init 時設)
	float ZMaxDev = 8.0f;            // cm;TargetPos.Z 偏離 ZStable 超過此→判離群擋掉(zLow 時再收一半)

	//For Recenter
	bool IsDetectRecenter = false;
	float LastPosDelta = 0;
	float LastRotDelta = 0;
	FVector LastHMDPos = FVector::ZeroVector;
	FQuat LastHMDRot = FQuat::Identity;
	FVector LastCamLocation = FVector::ZeroVector;
	FRotator LastCamRotation = FRotator::ZeroRotator;


	FVector TargetBasePosOffset = FVector::ZeroVector;

	bool IsCanSlam = true;

	bool IsSetupDone = false;

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void SetDetectInfo(float _DetectCD, float _InterpSpeed) { DetectCD = _DetectCD; InterpSpeed = _InterpSpeed; }

	// 場景重定位「跳動」時觸發:把你現有的閃爍 Blueprint 綁到這個事件,跳動瞬間就會閃爍過場。
	UFUNCTION(BlueprintImplementableEvent, Category = "MultiVR")
	void OnRelocalizeFlash();

	// 柱子閃爍條件(避免一直閃):
	//  - 修正距離 < PillarFlashMinDist(cm) → 視為微修正,不閃、走平滑 Lerp
	//  - 兩次閃爍間隔 < PillarFlashCooldown(秒) → 冷卻中,不閃
	float PillarFlashMinDist = 100.f;   // cm,預設要「拉超過 1m」才算需要重定位
	float PillarFlashCooldown = 3.0f;   // 秒,兩次閃爍最短間隔
	float LastPillarFlashTime = -1000.f;

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void SetPillarFlashParam(float _MinDistCm, float _CooldownSec) { PillarFlashMinDist = _MinDistCm; PillarFlashCooldown = _CooldownSec; }

	// 靠近邊界/危險區自動通透的開關。true = 平常維持 SetMetaPassthroughOpacity 設的基礎通透,
	// 靠近邊界時從基礎值漸變到全通透;false = 只用基礎通透。GetZoneState 照常可用。
	bool bAutoZonePassthrough = true;
	float BasePassthroughOpacity = 0.f;   // SetMetaPassthroughOpacity 設的值

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	void SetAutoZonePassthrough(bool bEnable) { bAutoZonePassthrough = bEnable; if (!bEnable) SetMetaPassthroughOpacity(BasePassthroughOpacity); }

	UFUNCTION(BlueprintCallable, Category = "MultiVR")
	bool SetMetaPassthroughOpacity(float Opacity);




		


	float th_roll = 1.5;


	float th_pitch = 1.5;


	float th_yaw = 1.5;



	float HMDoffset = 10;

	bool IsWaitingThread = false;
};


