
#include "MultiVRMetaEyeTrackingComponent.h"

#include "OculusXRMovementFunctionLibrary.h"



void UMultiVRMetaEyeTrackingComponent::BeginPlay()
{
   Super::BeginPlay();

   UOculusXRMovementFunctionLibrary::StartEyeTracking();
   
}