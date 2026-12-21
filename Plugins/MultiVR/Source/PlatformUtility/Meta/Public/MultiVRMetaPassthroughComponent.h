


#pragma once

#include "CoreMinimal.h"
#include "Components/SceneComponent.h"


#include "OculusXRPassthroughLayerComponent.h"

#include "MultiVRMetaPassthroughComponent.generated.h"






class UCameraComponent;

UCLASS(Blueprintable, meta = (DisplayName = "Custom Passthrough Layer Base", BlueprintSpawnableComponent), ClassGroup = OculusXRHMD)
class MULTIVRMETAMODULE_API UMultiVRMetaPassthroughComponent : public UOculusXRPassthroughLayerComponent
{
	GENERATED_BODY()

public:

	void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	void SetupComponent();

	void SetTextureOpacity(float value);


};



