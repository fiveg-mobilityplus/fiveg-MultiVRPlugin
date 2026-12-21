// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/NoExportTypes.h"
#include "MultiVRPluginSettings.generated.h"

/**
 * 
 */
UCLASS(config = MultiVRPlugin, defaultconfig)
class MULTIVR_API UMultiVRPluginSettings : public UObject
{
	GENERATED_BODY()

public:

	//UPROPERTY(config, EditAnywhere, Category = "MultiVR")
	//bool IsAutoConnected = true;

	//UPROPERTY(config, EditAnywhere, Category = "MultiVR" , meta = (ToolTip = "ex : ws://192.168.9.223:5000/ " , EditCondition = "IsAutoConnected" , EditConditionHides))
	//FString WebSocketURL = "";

	//UPROPERTY(config, EditAnywhere, Category = "MultiVR", meta = ( EditCondition = "IsAutoConnected", EditConditionHides))
	//FString ClientID = "";

};
