
#include "MultiVRMetaPassthroughComponent.h"



#include "Camera/CameraComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"

// *************** MultiVRMetaPassthroughComponent ***************


void UMultiVRMetaPassthroughComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{

   Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
}

void UMultiVRMetaPassthroughComponent::SetupComponent( )
{


   Shape = NewObject<UOculusXRStereoLayerShapeReconstructed>(this, NAME_None, RF_Public);

   // 必須明確指定 Overlay,不能吃 Meta 外掛的預設:
   //   5.3(v1.97)的 LayerOrder 沒給初值 → 歸零 = Overlay;5.8(v207)改成預設 Underlay。
   //   Underlay 時 opacity 只會「調暗 passthrough」,現實從哪透出來由遊戲畫面的 alpha 決定,
   //   5.8 開 MSAA 時 alpha 不穩 → 遊戲跟現實互搶、轉頭狂閃。
   //   Overlay 才是用 opacity 在遊戲和現實之間均勻混合(藍圖 SetMetaPassthroughOpacity 0.2 的本意)。
   Cast<UOculusXRStereoLayerShapeReconstructed>(Shape)->SetLayerPlacement(PassthroughLayerOrder_Overlay);
   Cast<UOculusXRStereoLayerShapeReconstructed>(Shape)->SetTextureOpacity(0);


}

void UMultiVRMetaPassthroughComponent::SetTextureOpacity(float value)
{
   Cast<UOculusXRStereoLayerShapeReconstructed>(Shape)->SetTextureOpacity(value);
}

