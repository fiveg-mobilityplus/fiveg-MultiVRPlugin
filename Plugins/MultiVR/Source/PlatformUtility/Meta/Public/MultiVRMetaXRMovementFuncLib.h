// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "OculusXRMovementFunctionLibrary.h"
#include "MultiVRMetaXRMovementFuncLib.generated.h"

/**
 * 
 */
UCLASS()
class MULTIVRMETAMODULE_API UMultiVRMetaXRMovementFuncLib : public UOculusXRMovementFunctionLibrary
{
	GENERATED_BODY()

public:

	static bool IsSupportEyeTracking();

	static bool IsSupportFaceTracking();
	
};
