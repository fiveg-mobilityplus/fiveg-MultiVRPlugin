// Fill out your copyright notice in the Description page of Project Settings.
#pragma once
#include "Http.h" 
#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "HttpObject.generated.h"

UENUM(BlueprintType)
enum class EHttpMethod : uint8
{
    GET,
    POST,
    PUT,
};

UENUM(BlueprintType)
enum class EContentType : uint8
{
    None,
    application_json,
};

DECLARE_DYNAMIC_DELEGATE_TwoParams(FHttpCallbackDelegate, FString, ResponseString, bool, IsSuccess);
DECLARE_DYNAMIC_DELEGATE_ThreeParams(FHttpThumbnailCallbackDelegate, FString, ResponseString, bool, IsSuccess, const UTexture2D*, Thumbnail);
DECLARE_DYNAMIC_DELEGATE_ThreeParams(FHttpAssetCallbackDelegate, FString, ResponseString, bool, IsSuccess, const TArray<FString>&, AssetPaths);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDownloadProgress, int64, BytesReceived);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDownloadComplete);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnDownloadFailed, FString, ErrorMessage);


UCLASS()
class MULTIVREDITOR_API UHttpObject : public UObject
{
    GENERATED_BODY()

public:
    UHttpObject();

private:
    int64 AccumulatedBytes = 0;
    TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> HttpRequest;
    TSharedPtr<IHttpRequest, ESPMode::ThreadSafe> HttpRequest2; // 新增：Texture 用
    TSharedPtr<FJsonObject> JsonObject;

    FString DownloadAssetName = "";
    FString DownloadTextureURL = "";   // 新增：暫存 TextureURL
    TArray<FString> DownloadedFiles;   // 新增：收集下載結果
    int64 TotalExpectedSize = 0;
    int64 ModelActualSize = 0;

    FHttpCallbackDelegate HttpCallbackDelegate;
    FHttpThumbnailCallbackDelegate HttpThumbnailCallbackDelegate;
    FHttpAssetCallbackDelegate HttpAssetCallbackDelegate;

public:
    UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
    void SendHttpRequest(FHttpCallbackDelegate Callback, FString URL, EContentType ContentType, EHttpMethod Method);

    UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
    void SetHeader(TArray<FString> Keys, TArray<FString> Values);

    UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
    void SetStringField(TArray<FString> Keys, TArray<FString> Values);

    UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
    void SetNumberField(TArray<FString> Keys, TArray<int32> Values);

    UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
    void DownloadThumbnail(FHttpThumbnailCallbackDelegate Callback, FString URL);

    UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
    void DownloadAsset(FHttpAssetCallbackDelegate Callback, FString ModelURL, FString TextureURL, FString AssetName);

    UFUNCTION(BlueprintCallable, Category = "MultiVREditor")
    bool CheckDownloadAssetFileExists(FString AssetName);

    UPROPERTY(BlueprintAssignable, Category = "MultiVREditor")
    FOnDownloadProgress OnDownloadProgress;


    UPROPERTY(BlueprintAssignable, Category = "MultiVREditor")
    FOnDownloadComplete OnDownloadComplete;

    UPROPERTY(BlueprintAssignable, Category = "MultiVREditor")
    FOnDownloadFailed OnDownloadFailed;

private:
    bool ExtractZipToDirectory(const FString& ZipFilePath, const FString& OutputDir, TArray<FString>& OutExtractedFiles);
};