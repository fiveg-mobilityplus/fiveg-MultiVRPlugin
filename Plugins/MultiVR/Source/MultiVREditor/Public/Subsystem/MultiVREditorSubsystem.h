// Fill out your copyright notice in the Description page of Project Settings.

#pragma once





#include "CoreMinimal.h"
#include "EditorSubsystem.h"
#include "MultiVREditorSubsystem.generated.h"

/**
 * 
 */


class UHttpObject;


UENUM(BlueprintType)
enum class EDownloadModelFormat : uint8
{
	FBX,
	MAX,

};

USTRUCT(BlueprintType)
struct FMenuTreeData
{
	GENERATED_BODY()

public:

	FMenuTreeData()
		: IsMainCategory(false)
		, Name(TEXT(""))
		, CategoryID(TEXT(""))
	{
	}


	FMenuTreeData(bool _IsMainCategory, const FString& _Name)
		: IsMainCategory(_IsMainCategory), Name(_Name), CategoryID(TEXT(""))
	{
	}

	FMenuTreeData(bool _IsMainCategory, const FString& _Name, const FString& _CategoryID)
		: IsMainCategory(_IsMainCategory), Name(_Name), CategoryID(_CategoryID)
	{
	}


	UPROPERTY(Editanywhere, BlueprintReadOnly , Category = "MultiVREditor")
	bool IsMainCategory;

	UPROPERTY(Editanywhere, BlueprintReadOnly , Category = "MultiVREditor")
	FString Name;

	UPROPERTY(Editanywhere, BlueprintReadOnly , Category = "MultiVREditor")
	FString CategoryID;

};

USTRUCT(BlueprintType)
struct FCategoryAssetsData
{
	GENERATED_BODY()

public:

	FCategoryAssetsData()
		: Name(TEXT(""))
		, ID(TEXT(""))
		, thumbnail(TEXT(""))
	{
	}

	FCategoryAssetsData(FString _Name, FString _ID, FString _thumbnail)
		: Name(_Name)
		, ID(_ID)
		, thumbnail(_thumbnail)
	{
	}



	UPROPERTY(Editanywhere, BlueprintReadOnly, Category = "MultiVREditor")
	FString Name;

	UPROPERTY(Editanywhere, BlueprintReadOnly, Category = "MultiVREditor")
	FString ID;

	UPROPERTY(Editanywhere, BlueprintReadOnly, Category = "MultiVREditor")
	FString thumbnail;

};

USTRUCT(BlueprintType)
struct FGalaxyAssetData
{
	GENERATED_BODY()

public:

	FGalaxyAssetData()
		: Name(TEXT(""))
		, ID(TEXT(""))
		, Format(EDownloadModelFormat::FBX)
		, ContentLength()
		, TextureName(TEXT(""))
		, TextureContentLength()
	{
	}

	FGalaxyAssetData(FString _Name, FString _ID, EDownloadModelFormat _Format, int64 _ModelSize, FString _TexName, int64 _TexSize = 0)
		: Name(_Name)
		, ID(_ID)
		, Format(_Format)
		, ContentLength(_ModelSize) // Model 大小
		, TextureName(_TexName)
		, TextureContentLength(_TexSize)
	{
	}



	UPROPERTY(Editanywhere, BlueprintReadOnly, Category = "MultiVREditor")
	FString Name;

	UPROPERTY(Editanywhere, BlueprintReadOnly, Category = "MultiVREditor")
	FString ID;

	UPROPERTY(Editanywhere, BlueprintReadOnly, Category = "MultiVREditor")
	EDownloadModelFormat Format;

	UPROPERTY(BlueprintReadWrite, Category = "MultiVREditor")
	int64 ContentLength;

	UPROPERTY(Editanywhere, BlueprintReadOnly, Category = "MultiVREditor")
	FString TextureName;

	UPROPERTY(BlueprintReadWrite, Category = "MultiVREditor")
	int64 TextureContentLength;

};


UCLASS()
class MULTIVREDITOR_API UMultiVREditorSubsystem : public UEditorSubsystem
{
	GENERATED_BODY()



//Data
private:

	//Token
	FString Token = "";



//Parser
public:
	
	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void HandleLoginResponse(const FString &ResponseJson);

	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void HandleMenuTreeResponse(const FString &ResponseJson , TArray<FMenuTreeData> &Datas);

	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void HandleCategoryAssetsResponse(const FString &ResponseJson, TArray<FCategoryAssetsData>& Datas);

	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void HandleAssetData(const FString &ResponseJson , TArray<FGalaxyAssetData>& Datas);

	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void HandleAssetDownloadData(const FString &ResponseJson , FString &ModelDownloadURL , FString& TextureDownloadURL,FString & ModelFileName, FString& TextureFileName);

public:
	

	//�]�wToken
	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void SetToken(const FString &_Token) { Token = _Token; }

	//���oToken
	UFUNCTION(BlueprintCallable , BlueprintPure, Category = "MultiVREditor")
	FString GetToken() { return Token; }

	//�ɤJAsset
	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void ImportFBXFile(const TArray<FString>& FilePath);
	
	//Delete TempModelFile
	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void DeleteFBXFile(const FString& AssetName);

	//�إ�Http����
	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	UHttpObject* CreateHttpRequest();
	



//Notification
public:

	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void ShowNotification(const FString& Message, float Duration);

	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void ShowNotificationWithIcon(const FString& Message, float Duration, bool IsSuccess);


	
//File Handle
public:

	UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
	void GetStringValue(const FString &JsonString, const FString &Key , FString &Value);
	
	FDelegateHandle Handle;


};
