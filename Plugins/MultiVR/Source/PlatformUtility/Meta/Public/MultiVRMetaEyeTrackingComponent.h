


#pragma once

#include "CoreMinimal.h"

#include "OculusXREyeTrackingComponent.h"

#include "MultiVRMetaEyeTrackingComponent.generated.h"




UCLASS(Blueprintable, meta = (DisplayName = "Custom OculusXR Eye Tracking Component", BlueprintSpawnableComponent), ClassGroup = OculusXRHMD)
class MULTIVRMETAMODULE_API UMultiVRMetaEyeTrackingComponent : public UOculusXREyeTrackingComponent
{
	GENERATED_BODY()

public:

	void BeginPlay() override;

};



