// Fill out your copyright notice in the Description page of Project Settings.


#include "Object/HttpObject.h"

// ENGINE_MAJOR_VERSION / ENGINE_MINOR_VERSION:下方 HTTP 進度 API 要依引擎版本分支
#include "Runtime/Launch/Resources/Version.h"



#include "Dom/JsonObject.h"
#include "Serialization/JsonWriter.h"
#include "Serialization/JsonSerializer.h"

#include "Misc/FileHelper.h"
#include "HAL/PlatformFilemanager.h"
#include "Misc/Paths.h"

#include "Modules/ModuleManager.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"

#include "ImageUtils.h"

#include "MinizWrapper.h"



UHttpObject::UHttpObject()
{

	HttpRequest = FHttpModule::Get().CreateRequest();
	JsonObject = MakeShareable(new FJsonObject);
}

void UHttpObject::SendHttpRequest(FHttpCallbackDelegate Callback, FString URL, EContentType ContentType ,EHttpMethod Method)
{

	HttpCallbackDelegate = Callback;


	//設定URL
    HttpRequest->SetURL(URL);

	//設定ContentType
	switch (ContentType)
	{
	case EContentType::None:
		break;
	case EContentType::application_json:
		HttpRequest->SetHeader("Content-Type", "application/json");
		break;
	default:
		break;
	}

	//設定方法
	switch (Method)
	{
	case EHttpMethod::GET:
		HttpRequest->SetVerb(TEXT("GET"));
		break;
	case EHttpMethod::POST:
		HttpRequest->SetVerb(TEXT("POST"));
		break;
	case EHttpMethod::PUT:
		HttpRequest->SetVerb(TEXT("PUT"));
		break;
	default:
		HttpRequest->SetVerb(TEXT("GET"));
		break;
	}
    


	// 準備 JSON 資料
	if (Method != EHttpMethod::GET)
	{
		FString RequestBody;
		TSharedRef<TJsonWriter<>> Writer = TJsonWriterFactory<>::Create(&RequestBody);
		FJsonSerializer::Serialize(JsonObject.ToSharedRef(), Writer);
		HttpRequest->SetContentAsString(RequestBody);
	}



    // 綁定回傳
    HttpRequest->OnProcessRequestComplete().BindLambda(
        [&](FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
        {
            if (bWasSuccessful && Response.IsValid())
            {
                UE_LOG(LogTemp, Log, TEXT("Request Success => %d (%d bytes)"), Response->GetResponseCode(), Response->GetContent().Num());   // 內容可能含登入 Token,不印


                if (Response->GetResponseCode() == 200)
                {

                    //你的Json String
                    FString JsonString = Response->GetContentAsString();

					HttpCallbackDelegate.ExecuteIfBound(JsonString, true);

                }
                else
                {

					HttpCallbackDelegate.ExecuteIfBound("" , false);

                }



            }
            else
            {
				if (Response.IsValid())
				{
					UE_LOG(LogTemp, Log, TEXT("Request Failed => %d (%d bytes)"), Response->GetResponseCode(), Response->GetContent().Num());
				}
				else
				{
					UE_LOG(LogTemp, Log, TEXT("Request Failed , Response is null"));
				}
					
				

				HttpCallbackDelegate.ExecuteIfBound("", false);
            }

			ConditionalBeginDestroy();
			
        }
    );

    HttpRequest->ProcessRequest();
    



}

void UHttpObject::SetHeader(TArray<FString> Keys, TArray<FString> Values)
{
	int32 num = Keys.Num();

	if (num != Values.Num())
		return;
	

	for (int i = 0; i < num; i++)
	{
		HttpRequest->SetHeader(Keys[i], Values[i]);
	}

	
}

void UHttpObject::SetStringField(TArray<FString> Keys, TArray<FString> Values)
{
	int32 num = Keys.Num();

	if (num != Values.Num())
		return;


	for (int i = 0; i < num; i++)
	{
		JsonObject->SetStringField(Keys[i], Values[i]);
	}

}

void UHttpObject::SetNumberField(TArray<FString> Keys, TArray<int32> Values)
{
	int32 num = Keys.Num();

	if (num != Values.Num())
		return;


	for (int i = 0; i < num; i++)
	{
		JsonObject->SetNumberField(Keys[i], Values[i]);
	}

}

void UHttpObject::DownloadThumbnail(FHttpThumbnailCallbackDelegate Callback, FString URL)
{

	HttpThumbnailCallbackDelegate = Callback;


	//設定URL
	HttpRequest->SetURL(URL);

	//設定ContentType
	HttpRequest->SetHeader("Content-Type", "application/json");

	//設定方法
	HttpRequest->SetVerb(TEXT("GET"));


	HttpRequest->OnProcessRequestComplete().BindLambda(
		[&](FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful)
		{
			if (bWasSuccessful && Response.IsValid())
			{

				UE_LOG(LogTemp, Log, TEXT("Thumbnail Request Success => %d (%d bytes)"), Response->GetResponseCode(), Response->GetContent().Num());


				if (Response->GetResponseCode() == 200)
				{
					const TArray<uint8>& ImageData = Response->GetContent();

					UTexture2D* Texture = FImageUtils::ImportBufferAsTexture2D(ImageData);

					if (Texture)
					{
						HttpThumbnailCallbackDelegate.ExecuteIfBound("", true , Texture);

						ConditionalBeginDestroy();

						return;
					}
				}

			}

			UE_LOG(LogTemp, Error, TEXT("Thumbnail Request Failed."));

			HttpThumbnailCallbackDelegate.ExecuteIfBound("", false, nullptr);

			ConditionalBeginDestroy();


		});


	HttpRequest->ProcessRequest();


}

void UHttpObject::DownloadAsset(FHttpAssetCallbackDelegate Callback, FString ModelURL, FString TextureURL, FString AssetName)
{
    HttpAssetCallbackDelegate = Callback;
    DownloadAssetName = AssetName;
    DownloadTextureURL = TextureURL;
    DownloadedFiles.Empty();
    AccumulatedBytes = 0;  // ★ 重置偏移

    bool bHasTexture = !TextureURL.IsEmpty();

    FString ModelFile = FPaths::Combine(FPaths::ProjectSavedDir(), "Galaxy", FPaths::GetBaseFilename(DownloadAssetName), DownloadAssetName);

    FString TextureAssetName = TEXT("");
    if (bHasTexture)
    {
        FString PureURL, QueryParams;
        if (TextureURL.Split(TEXT("?"), &PureURL, &QueryParams))
            TextureAssetName = FPaths::GetCleanFilename(PureURL);
        else
            TextureAssetName = FPaths::GetCleanFilename(TextureURL);
    }
    FString TextureFile = bHasTexture
        ? FPaths::Combine(FPaths::ProjectSavedDir(), "Galaxy", FPaths::GetBaseFilename(DownloadAssetName), TextureAssetName)
        : TEXT("");

    // === 快取檢查 ===
    bool bModelCached = IFileManager::Get().FileExists(*ModelFile);
    bool bTextureCached = bHasTexture ? IFileManager::Get().FileExists(*TextureFile) : true;

    if (bModelCached && bTextureCached)
    {
        UE_LOG(LogTemp, Log, TEXT("Assets already cached."));
        TArray<FString> CachedFiles = { ModelFile };
        if (bHasTexture) CachedFiles.Add(TextureFile);
        HttpAssetCallbackDelegate.ExecuteIfBound("", true, CachedFiles);
        OnDownloadComplete.Broadcast();  // ★ 快取也要通知完成
        ConditionalBeginDestroy();
        return;
    }

    // === 第一步：下載 Model ===
    HttpRequest->SetURL(ModelURL);
    HttpRequest->SetHeader("Content-Type", "application/json");
    HttpRequest->SetVerb(TEXT("GET"));

    // ★ 改用 [this] 而非 [&]，避免懸空參考
    // UE 5.4 起 IHttpRequest::OnRequestProgress()(int32 位元組數)被移除,
    // 改為 OnRequestProgress64()(uint64),以支援超過 2 GB 的下載。
#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 4)
    HttpRequest->OnRequestProgress64().BindLambda(
        [this](FHttpRequestPtr, uint64, uint64 BytesReceived)
#else
    HttpRequest->OnRequestProgress().BindLambda(
        [this](FHttpRequestPtr, int32, int32 BytesReceived)
#endif
        {
            OnDownloadProgress.Broadcast(AccumulatedBytes + static_cast<int64>(BytesReceived));
        });

    HttpRequest->OnProcessRequestComplete().BindLambda(
        [this, ModelFile, TextureFile, bHasTexture](FHttpRequestPtr, FHttpResponsePtr Response, bool bWasSuccessful)
        {
            if (bWasSuccessful && Response.IsValid() && Response->GetResponseCode() == 200)
            {
                const TArray<uint8>& FileData = Response->GetContent();
                if (FFileHelper::SaveArrayToFile(FileData, *ModelFile))
                {
                    UE_LOG(LogTemp, Log, TEXT("Download Model Success: %s"), *ModelFile);
                    DownloadedFiles.Add(ModelFile);

                    // ★ 記錄 Model 大小，作為 Texture 進度的偏移基準
                    AccumulatedBytes = FileData.Num();

                    if (!bHasTexture)
                    {
                        // ★ 用專屬 delegate 通知完成，不依賴 Progress 判斷
                        HttpAssetCallbackDelegate.ExecuteIfBound("", true, DownloadedFiles);
                        OnDownloadComplete.Broadcast();
                        ConditionalBeginDestroy();
                        return;
                    }

                    // === 第二步：下載 Texture ===
                    HttpRequest2 = FHttpModule::Get().CreateRequest();
                    HttpRequest2->SetURL(DownloadTextureURL);
                    HttpRequest2->SetVerb(TEXT("GET"));

#if ENGINE_MAJOR_VERSION > 5 || (ENGINE_MAJOR_VERSION == 5 && ENGINE_MINOR_VERSION >= 4)
                    HttpRequest2->OnRequestProgress64().BindLambda(
                        [this](FHttpRequestPtr, uint64, uint64 BytesReceived)
#else
                    HttpRequest2->OnRequestProgress().BindLambda(
                        [this](FHttpRequestPtr, int32, int32 BytesReceived)
#endif
                        {
                            // ★ Texture 進度疊加在 Model 完成大小之後，進度條不會歸零
                            OnDownloadProgress.Broadcast(AccumulatedBytes + static_cast<int64>(BytesReceived));
                        });

                    HttpRequest2->OnProcessRequestComplete().BindLambda(
                        [this, TextureFile](FHttpRequestPtr, FHttpResponsePtr Response2, bool bWasSuccessful2)
                        {
                            int32 RespCode = Response2.IsValid() ? Response2->GetResponseCode() : 0;
                            if (bWasSuccessful2 && Response2.IsValid() && RespCode == 200)
                            {
                                const TArray<uint8>& FileData2 = Response2->GetContent();
                                if (FFileHelper::SaveArrayToFile(FileData2, *TextureFile))
                                {
                                    UE_LOG(LogTemp, Log, TEXT("Download Texture Success: %s"), *TextureFile);

                                    // ★ 若為 ZIP 檔，解壓後用解壓結果取代原始路徑
                                    if (TextureFile.EndsWith(TEXT(".zip"), ESearchCase::IgnoreCase))
                                    {
                                        FString ExtractDir = FPaths::GetPath(TextureFile);
                                        TArray<FString> ExtractedFiles;
                                        if (ExtractZipToDirectory(TextureFile, ExtractDir, ExtractedFiles))
                                        {
                                            // 刪除原始 zip 檔
                                            IFileManager::Get().Delete(*TextureFile);
                                            DownloadedFiles.Append(ExtractedFiles);
                                            UE_LOG(LogTemp, Log, TEXT("Texture ZIP extracted, %d files"), ExtractedFiles.Num());
                                        }
                                        else
                                        {
                                            UE_LOG(LogTemp, Warning, TEXT("Texture ZIP extraction failed, using raw zip"));
                                            DownloadedFiles.Add(TextureFile);
                                        }
                                    }
                                    else
                                    {
                                        DownloadedFiles.Add(TextureFile);
                                    }

                                    HttpAssetCallbackDelegate.ExecuteIfBound("", true, DownloadedFiles);
                                    OnDownloadComplete.Broadcast();
                                    ConditionalBeginDestroy();
                                    return;
                                }
                            }
                            UE_LOG(LogTemp, Warning, TEXT("Texture Download Failed (Code: %d)"), RespCode);
                            HttpAssetCallbackDelegate.ExecuteIfBound("", false, {});
                            OnDownloadFailed.Broadcast(TEXT("Texture download failed"));  // ★
                            ConditionalBeginDestroy();
                        });

                    HttpRequest2->ProcessRequest();
                    return;
                }
            }
            UE_LOG(LogTemp, Error, TEXT("Download Model Failed."));
            HttpAssetCallbackDelegate.ExecuteIfBound("", false, {});
            OnDownloadFailed.Broadcast(TEXT("Model download failed"));  // ★
            ConditionalBeginDestroy();
        });

    HttpRequest->ProcessRequest();
}

bool UHttpObject::CheckDownloadAssetFileExists(FString AssetName)
{

	DownloadAssetName = AssetName;

	FString TargetFile = FPaths::Combine(FPaths::ProjectSavedDir(), "Galaxy", FPaths::GetBaseFilename(DownloadAssetName), DownloadAssetName);

	if (IFileManager::Get().FileExists(*TargetFile))
	{

		return true;

	}
	else
	{
		return false;
	}

}

bool UHttpObject::ExtractZipToDirectory(const FString& ZipFilePath, const FString& OutputDir, TArray<FString>& OutExtractedFiles)
{
    OutExtractedFiles.Empty();
    IFileManager::Get().MakeDirectory(*OutputDir, true);

    // 先將 ZIP 讀入記憶體（避免 fopen 對中文/空格路徑的問題）
    TArray<uint8> ZipData;
    if (!FFileHelper::LoadFileToArray(ZipData, *ZipFilePath))
    {
        UE_LOG(LogTemp, Error, TEXT("ExtractZip: Failed to load zip file: %s"), *ZipFilePath);
        return false;
    }

    mz_zip_archive Zip;
    FMemory::Memzero(&Zip, sizeof(Zip));

    if (!mz_zip_reader_init_mem(&Zip, ZipData.GetData(), ZipData.Num(), 0))
    {
        UE_LOG(LogTemp, Error, TEXT("ExtractZip: Failed to parse zip: %s"), *ZipFilePath);
        return false;
    }

    mz_uint NumFiles = mz_zip_reader_get_num_files(&Zip);

    for (mz_uint i = 0; i < NumFiles; i++)
    {
        mz_zip_archive_file_stat FileStat;
        if (!mz_zip_reader_file_stat(&Zip, i, &FileStat))
        {
            continue;
        }

        // 跳過目錄
        if (mz_zip_reader_is_file_a_directory(&Zip, i))
        {
            continue;
        }

        FString RelativePath = UTF8_TO_TCHAR(FileStat.m_filename);
        FString FullOutputPath = FPaths::Combine(OutputDir, RelativePath);
        FPaths::NormalizeFilename(FullOutputPath);

        // Zip-slip 安全檢查
        FString CanonicalOutput = FPaths::ConvertRelativePathToFull(FullOutputPath);
        FString CanonicalDir = FPaths::ConvertRelativePathToFull(OutputDir);
        if (!CanonicalOutput.StartsWith(CanonicalDir))
        {
            UE_LOG(LogTemp, Warning, TEXT("ExtractZip: Skipping path outside output dir: %s"), *RelativePath);
            continue;
        }

        // 確保父目錄存在
        IFileManager::Get().MakeDirectory(*FPaths::GetPath(FullOutputPath), true);

        // 解壓到記憶體，再用 UE API 寫檔（支援 Unicode 路徑）
        size_t UncompSize = 0;
        void* pData = mz_zip_reader_extract_to_heap(&Zip, i, &UncompSize, 0);
        if (pData)
        {
            TArrayView<const uint8> DataView(static_cast<const uint8*>(pData), static_cast<int32>(UncompSize));
            if (FFileHelper::SaveArrayToFile(DataView, *FullOutputPath))
            {
                OutExtractedFiles.Add(FullOutputPath);
                UE_LOG(LogTemp, Log, TEXT("ExtractZip: Extracted => %s"), *FullOutputPath);
            }
            mz_free(pData);
        }
        else
        {
            UE_LOG(LogTemp, Warning, TEXT("ExtractZip: Failed to extract: %s"), *RelativePath);
        }
    }

    mz_zip_reader_end(&Zip);

    UE_LOG(LogTemp, Log, TEXT("ExtractZip: %d files extracted to %s"), OutExtractedFiles.Num(), *OutputDir);
    return OutExtractedFiles.Num() > 0;
}
