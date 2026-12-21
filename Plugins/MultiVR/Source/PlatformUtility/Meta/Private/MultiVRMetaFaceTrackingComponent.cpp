
#include "MultiVRMetaFaceTrackingComponent.h"

#include "OculusXRMovementFunctionLibrary.h"
#include "OculusXRMovementTypes.h"

void UMultiVRMetaFaceTrackingComponent::BeginPlay()
{
   Super::BeginPlay();
   
   UOculusXRMovementFunctionLibrary::StartFaceTracking();

}

void UMultiVRMetaFaceTrackingComponent::GetFaceState(TArray<float>& _ExpressionWeights, TArray<float>& _ExpressionWeightConfidences, bool& _bIsValid, bool& _bIsEyeFollowingBlendshapesValid, float& _Time, bool& _IsSuccess)
{
	FOculusXRFaceState _FaceState;

	bool IsSuccess = UOculusXRMovementFunctionLibrary::TryGetFaceState(_FaceState);

	_ExpressionWeights = _FaceState.ExpressionWeights;
	_ExpressionWeightConfidences = _FaceState.ExpressionWeightConfidences;
	_bIsValid = _FaceState.bIsValid;
	_bIsEyeFollowingBlendshapesValid = _FaceState.bIsEyeFollowingBlendshapesValid;
	_Time = _FaceState.Time;
	_IsSuccess = IsSuccess;


}

