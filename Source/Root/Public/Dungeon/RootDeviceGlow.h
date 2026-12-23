#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMeshComponent;

// 던전 장치 메시가 함께 쓰는 머티리얼 설정. 불빛 부분만 따로 색을 바꿀 수 있게 함
namespace RootDeviceGlow
{
	// 메시의 불빛 칸에는 GlowMaterial, 나머지 칸에는 BodyMaterial을 넣음
	void ApplyMaterials(UStaticMeshComponent* Mesh, UMaterialInterface* BodyMaterial, UMaterialInterface* GlowMaterial);

	// 불빛 칸의 색만 바꿈. 불빛 칸이 없는 메시는 그대로 둠
	void SetColor(UStaticMeshComponent* Mesh, const FLinearColor& Color);
}
