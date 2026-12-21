#pragma once

#include "CoreMinimal.h"
#include "MultiVRDatas.generated.h"

USTRUCT(BlueprintType)
struct FUser
{
	GENERATED_BODY()

public:

	FUser() :
		Clientid(TEXT("")),
		Position(FVector::ZeroVector),
		Rotation(FRotator::ZeroRotator),
		IsSameRoom(false)
	{}

	FUser(FString _Clientid, FVector _Position, FRotator _Rotation , bool _IsSameRoom) :
		Clientid(_Clientid),
		Position(_Position),
		Rotation(_Rotation),
		IsSameRoom(_IsSameRoom)
	{}

	UPROPERTY(Editanywhere, BlueprintReadOnly , Category = "MultiVR")
	FString Clientid;

	UPROPERTY(Editanywhere, BlueprintReadOnly , Category = "MultiVR")
	FVector Position;

	UPROPERTY(Editanywhere, BlueprintReadOnly , Category = "MultiVR")
	FRotator Rotation;

	UPROPERTY(Editanywhere, BlueprintReadOnly, Category = "MultiVR")
	bool IsSameRoom;
};


enum class EHMDDeviceType : uint8
{
	QUEST3,
	QUEST3S,
	QUESTPRO,
	HTC,
};

UENUM(BlueprintType)
enum class EGameStatus : uint8
{
	GAME_IDLE,
	GAME_PLAYING,
	GAME_END,
	GAME_PAUSE,
};

UENUM(BlueprintType)
enum class ESlamType : uint8
{
	ARUCO,
	MARKLESS,
	MIX,
};

// 危險區狀態:給藍圖判斷玩家目前位置(牆/柱危險區)的危險程度
UENUM(BlueprintType)
enum class EMultiVRZoneState : uint8
{
	Safe       UMETA(DisplayName = "Safe"),
	Warning    UMETA(DisplayName = "Warning"),
	Danger     UMETA(DisplayName = "Danger"),
};


enum class ESlamState : uint8
{
	Init       UMETA(DisplayName = "Init"),
	Lerping    UMETA(DisplayName = "Lerping"),
	Recenter   UMETA(DisplayName = "Recenter"),
	Waiting    UMETA(DisplayName = "Wating"),

};

UENUM(BlueprintType)
enum class EEmergencyLevel : uint8
{
	NOTICE     UMETA(DisplayName = "NOTICE"),
	WARNING    UMETA(DisplayName = "WARNING"),
	CRITICAL   UMETA(DisplayName = "CRITICAL"),
};

UENUM(BlueprintType)
enum class EEmergencyCause : uint8
{
	CUSTOM        UMETA(DisplayName = "CUSTOM"),
	FIRE          UMETA(DisplayName = "FIRE"),
	EARTHQUAKE    UMETA(DisplayName = "EARTHQUAKE"),
	EVACUATION    UMETA(DisplayName = "EVACUATION"),
};

USTRUCT(BlueprintType)
struct FEmergencyAlertData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	FString AlertId;

	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	EEmergencyLevel Level = EEmergencyLevel::NOTICE;

	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	EEmergencyCause Cause = EEmergencyCause::CUSTOM;

	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	FString Instruction;

	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	int64 Timestamp = 0;
};

USTRUCT(BlueprintType)
struct FEmergencyClearData
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	FString AlertId;

	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	TArray<FString> ResumedRooms;

	UPROPERTY(BlueprintReadOnly, Category = "MultiVR")
	int64 Timestamp = 0;
};


USTRUCT(BlueprintType)
struct MULTIVR_API FMultiVIOculusXRFaceState
{
	GENERATED_BODY()
public:
	FMultiVIOculusXRFaceState() : 
		bIsValid(false),
		bIsEyeFollowingBlendshapesValid(false),
		Time(0.f)
		{
			ExpressionWeights.SetNum(static_cast<int32>(70));
			ExpressionWeightConfidences.SetNum(static_cast<int32>(70));
		};

	UPROPERTY(BlueprintReadOnly, Category = "OculusXR|Movement")
	TArray<float> ExpressionWeights;

	UPROPERTY(BlueprintReadOnly, Category = "OculusXR|Movement")
	TArray<float> ExpressionWeightConfidences;

	UPROPERTY(BlueprintReadOnly, Category = "OculusXR|Movement")
	bool bIsValid;

	UPROPERTY(BlueprintReadOnly, Category = "OculusXR|Movement")
	bool bIsEyeFollowingBlendshapesValid;

	UPROPERTY(BlueprintReadOnly, Category = "OculusXR|Movement")
	float Time;

};


