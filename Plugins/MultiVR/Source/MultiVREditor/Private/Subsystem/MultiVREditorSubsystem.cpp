// Fill out your copyright notice in the Description page of Project Settings.


#include "Subsystem/MultiVREditorSubsystem.h"

#include "Modules/ModuleManager.h"
#include "AssetToolsModule.h"
#include "IAssetTools.h"

#include "Object/HttpObject.h"

#include "Widgets/Notifications/SNotificationList.h"
#include "Framework//Notifications//NotificationManager.h"
#include "Misc/AsyncTaskNotification.h"
#include "AssetRegistry/AssetRegistryModule.h"


void UMultiVREditorSubsystem::ImportFBXFile(const TArray<FString>& FilePath)
{
    if (FilePath.Num() == 0) return;

    IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

    //只用第一個檔案（FBX）的名稱當匯入資料夾
    FString ImportBaseName = FPaths::GetBaseFilename(FilePath[0]);

    TArray<FString> TempFilesToImport;
    for (const FString& File : FilePath)
    {
        FString FolderPath = FPaths::GetPath(File);
        IFileManager::Get().MakeDirectory(*FolderPath, true);
        TempFilesToImport.Add(File);
    }

    AssetTools.ImportAssets(
        TempFilesToImport,
        FString::Printf(TEXT("/Game/GalaxyImport/%s"), *ImportBaseName),
        nullptr, false, nullptr, true, false
    );
}

void UMultiVREditorSubsystem::DeleteFBXFile(const FString& AssetName)
{
    FString TargetFile = FPaths::Combine(FPaths::ProjectSavedDir(), "Galaxy", FPaths::GetBaseFilename(AssetName), AssetName);
    FString DeleteDirectoryPath = FPaths::GetPath(TargetFile);
        if (FPaths::DirectoryExists(DeleteDirectoryPath))
        {
            IFileManager::Get().DeleteDirectory(*DeleteDirectoryPath, false, true);
        }

}

void UMultiVREditorSubsystem::HandleLoginResponse(const FString &ResponseJson)
{


    //single用 JsonObject , array 用JsonArray
    TSharedPtr<FJsonObject> JsonObject;

    //創建JsonReader
    TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(ResponseJson);

    //解構
    // single用
    if (FJsonSerializer::Deserialize(JsonReader, JsonObject))
    {
        Token = JsonObject->GetStringField(TEXT("token"));
        UE_LOG(LogTemp, Log, TEXT("Handle Login Success => Token : %s"), *Token);
        return;
    }


    UE_LOG(LogTemp, Log, TEXT("Handle Login Failed"));



}

void UMultiVREditorSubsystem::HandleMenuTreeResponse(const FString &ResponseJson , TArray<FMenuTreeData>& Datas)
{


    TArray<FMenuTreeData> MenuTreeDatas;

    //你的Json String


    TArray<TSharedPtr<FJsonValue>> JsonArray;

    //創建JsonReader
    TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(ResponseJson);

    //解構

    //array 用
    if (FJsonSerializer::Deserialize(JsonReader, JsonArray))
    {
        for (const TSharedPtr<FJsonValue>& Value : JsonArray)
        {
            TSharedPtr<FJsonObject> JsonObject = Value->AsObject();
            if (JsonObject.IsValid())
            {

                FString CategoryName = JsonObject->GetStringField(TEXT("name"));

                MenuTreeDatas.Add(FMenuTreeData(true, CategoryName));


                const TArray<TSharedPtr<FJsonValue>>* ChildrenArray;
                if (JsonObject->TryGetArrayField(TEXT("children"), ChildrenArray))
                {
                    for (const TSharedPtr<FJsonValue>& ChildValue : *ChildrenArray)
                    {
                        TSharedPtr<FJsonObject> ChildObj = ChildValue->AsObject();
                        if (!ChildObj.IsValid()) continue;

                        FString ChildName = ChildObj->GetStringField(TEXT("name"));
                        FString ChildType = ChildObj->GetStringField(TEXT("type"));
                        FString ChildID = ChildObj->GetStringField(TEXT("id"));
                        MenuTreeDatas.Add(FMenuTreeData(false, ChildName, ChildID));
                        UE_LOG(LogTemp, Log, TEXT("Child Name: %s, Type: %s , ID : %s"), *ChildName, *ChildType, *ChildID);
                    }
                }


            }
        }
      
        Datas = MenuTreeDatas;
        UE_LOG(LogTemp, Log, TEXT("Handle MenuTree Success"));
        return;
    }

    UE_LOG(LogTemp, Log, TEXT("Handle MenuTree Failed"));

}

void UMultiVREditorSubsystem::HandleCategoryAssetsResponse(const FString &ResponseJson, TArray<FCategoryAssetsData>& Datas)
{

    TArray< FCategoryAssetsData> CategoryAssetsData;


    TArray<TSharedPtr<FJsonValue>> JsonArray;

    //創建JsonReader
    TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(ResponseJson);

    //解構

    //array 用
    if (FJsonSerializer::Deserialize(JsonReader, JsonArray))
    {
        for (const TSharedPtr<FJsonValue>& Value : JsonArray)
        {
            TSharedPtr<FJsonObject> JsonObject = Value->AsObject();
            if (JsonObject.IsValid())
            {

                FString AssetID = JsonObject->GetStringField(TEXT("id"));
                FString AssetName = JsonObject->GetStringField(TEXT("name"));
                FString Assetthumbnail = JsonObject->GetStringField(TEXT("thumbnail"));
                UE_LOG(LogTemp, Log, TEXT("Asset Name: %s,  ID : %s , thumbnail : %s"), *AssetName, *AssetID, *Assetthumbnail);

                CategoryAssetsData.Add(FCategoryAssetsData(AssetName, AssetID, Assetthumbnail));

            }
        }


        Datas = CategoryAssetsData;
        UE_LOG(LogTemp, Log, TEXT("Handle CategoryAssets Success"));
        return;

        
    }

    UE_LOG(LogTemp, Log, TEXT("Handle CategoryAssets Failed"));

}

void UMultiVREditorSubsystem::HandleAssetData(const FString& ResponseJson, TArray<FGalaxyAssetData>& Datas)
{
    TArray<FGalaxyAssetData> AssetData;

    // ✅ Root 是單一 Object，用 FJsonObject
    TSharedPtr<FJsonObject> JsonObject;
    TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(ResponseJson);
    FString CompFileName;
    double CompContentLength = 0;

    if (FJsonSerializer::Deserialize(JsonReader, JsonObject) && JsonObject.IsValid())
    {
        // ✅ 先取 representations array
        const TArray<TSharedPtr<FJsonValue>>* representations;
        if (JsonObject->TryGetArrayField(TEXT("representations"), representations))
        {
            for (const TSharedPtr<FJsonValue>& representation : *representations)
            {
                TSharedPtr<FJsonObject> ChildObj = representation->AsObject();
                if (!ChildObj.IsValid()) continue;

                const TArray<TSharedPtr<FJsonValue>>* ComponentsArray;
                if (ChildObj->TryGetArrayField(TEXT("components"), ComponentsArray))
                {
                    for (const TSharedPtr<FJsonValue>& CompValue : *ComponentsArray)
                    {
                        TSharedPtr<FJsonObject> CompObj = CompValue->AsObject();
                        if (!CompObj.IsValid()) continue;


                        // ✅ 拿取所需的 components 欄位
                        CompObj->TryGetStringField(TEXT("filename"), CompFileName);
                        CompObj->TryGetNumberField(TEXT("contentLength"), CompContentLength);

                        UE_LOG(LogTemp, Log, TEXT("Component Found => Name: %s, Size: %.0f"), *CompFileName, CompContentLength);


                    }
                }
                // ✅ 再取每個 representation 裡的 models
                const TArray<TSharedPtr<FJsonValue>>* models;
                if (ChildObj->TryGetArrayField(TEXT("models"), models))
                {
                    for (const TSharedPtr<FJsonValue>& modelValue : *models)
                    {
                        TSharedPtr<FJsonObject> modelObj = modelValue->AsObject();
                        if (!modelObj.IsValid()) continue;

                        FString ModelID, Modelname, Modelformat;
                        double ModelContentLength = 0;

                        JsonObject->TryGetStringField(TEXT("id"), ModelID);
                        modelObj->TryGetStringField(TEXT("filename"), Modelname);
                        modelObj->TryGetStringField(TEXT("format"), Modelformat);
                        modelObj->TryGetNumberField(TEXT("contentLength"), ModelContentLength);

                        EDownloadModelFormat format = EDownloadModelFormat::FBX;
                        if (Modelformat == "MAX") format = EDownloadModelFormat::MAX;

                        AssetData.Add(FGalaxyAssetData(Modelname, ModelID, format, (int64)ModelContentLength, CompFileName,(int64)CompContentLength));

                        UE_LOG(LogTemp, Log, TEXT("model => Name: %s, ID: %s, format: %s"), *Modelname, *ModelID, *Modelformat);
                    }
                }
            }
        }

        if (AssetData.Num() > 0)
        {
            Datas = AssetData;
            UE_LOG(LogTemp, Log, TEXT("Handle AssetData Success, Count: %d"), Datas.Num());
            return;
        }
    }

    UE_LOG(LogTemp, Log, TEXT("Handle AssetData Failed"));
}


void UMultiVREditorSubsystem::HandleAssetDownloadData(const FString& ResponseJson, FString& ModelDownloadURL, FString& TextureDownloadURL, FString& ModelFileName, FString& TextureFileName)
{
    // 外層是陣列，用 TArray 解
    TArray<TSharedPtr<FJsonValue>> JsonArray;
    TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(ResponseJson);

    if (!FJsonSerializer::Deserialize(JsonReader, JsonArray) || JsonArray.Num() == 0)
    {
        return;
    }

    // 取第一個物件
    TSharedPtr<FJsonObject> RepObject = JsonArray[0]->AsObject();
    TArray<TSharedPtr<FJsonValue>> components = RepObject->GetArrayField(TEXT("components"));
    for (auto& ModelValue : components)
    {
        TSharedPtr<FJsonObject> Model = ModelValue->AsObject();
        if (Model->GetIntegerField(TEXT("level")) == 0)
        {
            TextureDownloadURL = Model->GetStringField(TEXT("path"));
            TextureFileName = Model->GetStringField(TEXT("filename"));
            break;
        }
    }

    // 取 models 陣列，找 level 0
    TArray<TSharedPtr<FJsonValue>> Models = RepObject->GetArrayField(TEXT("models"));
    for (auto& ModelValue : Models)
    {
        TSharedPtr<FJsonObject> Model = ModelValue->AsObject();
        if (Model->GetIntegerField(TEXT("level")) == 0)
        {
            ModelDownloadURL = Model->GetStringField(TEXT("path"));
            ModelFileName = Model->GetStringField(TEXT("filename"));
            break;
        }
    }

    UE_LOG(LogTemp, Log, TEXT("Handle AssetDownloadData : No model found"));
}

UHttpObject* UMultiVREditorSubsystem::CreateHttpRequest()
{
	return NewObject<UHttpObject>(this);
}

void UMultiVREditorSubsystem::ShowNotification(const FString& Message, float Duration)
{
    FNotificationInfo NotifyInfo(FText::FromString(Message));

    NotifyInfo.bUseLargeFont = true;
    NotifyInfo.ExpireDuration = Duration;


    FSlateNotificationManager::Get().AddNotification(NotifyInfo);


}

void UMultiVREditorSubsystem::ShowNotificationWithIcon(const FString& Message, float Duration, bool IsSuccess)
{

    FAsyncTaskNotificationConfig NotificationConfig;

    NotificationConfig.TitleText = FText::FromString("Processing");
    NotificationConfig.ExpireDuration = Duration;

    FAsyncTaskNotification Notification(NotificationConfig);

    Notification.SetComplete(FText::FromString(Message), FText::FromString(""), IsSuccess);


    //FNotificationInfo NotifyInfo(FText::FromString(Message));

    //NotifyInfo.bUseLargeFont = true;
    //NotifyInfo.ExpireDuration = Duration;
    //NotifyInfo.bUseSuccessFailIcons = true;
    //
    //if (IsSuccess)
    //{
    //    NotifyInfo.Image = FAppStyle::Get().GetBrush("NotificationList.SuccessImage");
    //}
    //else
    //{
    //    NotifyInfo.Image = FAppStyle::Get().GetBrush("NotificationList.FailImage");
    //}

    //FSlateNotificationManager::Get().AddNotification(NotifyInfo);
}

void UMultiVREditorSubsystem::GetStringValue(const FString &JsonString , const FString &Key, FString& Value)
{



    //single用 JsonObject , array 用JsonArray
    TSharedPtr<FJsonObject> JsonObject;

    //創建JsonReader
    TSharedRef<TJsonReader<>> JsonReader = TJsonReaderFactory<>::Create(JsonString);

    //解構
    // single用
    if (FJsonSerializer::Deserialize(JsonReader, JsonObject))
    {
        Value = JsonObject->GetStringField(Key);

    }

}
