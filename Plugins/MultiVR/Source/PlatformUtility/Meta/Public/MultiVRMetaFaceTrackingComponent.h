


#pragma once

#include "CoreMinimal.h"

#include "OculusXRFaceTrackingComponent.h"

#include "MultiVRMetaFaceTrackingComponent.generated.h"




UCLASS(Blueprintable, meta = (DisplayName = "Custom OculusXR Face Tracking Component", BlueprintSpawnableComponent), ClassGroup = OculusXRHMD)
class MULTIVRMETAMODULE_API UMultiVRMetaFaceTrackingComponent : public UOculusXRFaceTrackingComponent
{
	GENERATED_BODY()

public:

	void BeginPlay() override;

	void GetFaceState(TArray<float> &_ExpressionWeights , TArray<float> & _ExpressionWeightConfidences , bool & _bIsValid , bool & _bIsEyeFollowingBlendshapesValid , float & _Time , bool & _IsSuccess);

};



