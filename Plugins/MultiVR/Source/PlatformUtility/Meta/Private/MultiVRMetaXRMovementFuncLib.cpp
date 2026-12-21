// Fill out your copyright notice in the Description page of Project Settings.


#include "MultiVRMetaXRMovementFuncLib.h"

bool UMultiVRMetaXRMovementFuncLib::IsSupportEyeTracking()
{
	return IsEyeTrackingSupported();
}

bool UMultiVRMetaXRMovementFuncLib::IsSupportFaceTracking()
{
	return IsFaceTrackingSupported();
}
