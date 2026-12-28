#include "Dungeon/RootDeviceGlow.h"

#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

namespace RootDeviceGlow
{
	// FBX에 저장된 불빛 칸의 이름
	const FName GlowSlotName(TEXT("M_DeviceGlow"));

	void ApplyGlow(UStaticMeshComponent* Mesh, UMaterialInterface* GlowMaterial)
	{
		const int32 GlowSlot = Mesh->GetMaterialIndex(GlowSlotName);
		if (GlowSlot != INDEX_NONE)
		{
			Mesh->SetMaterial(GlowSlot, GlowMaterial);
		}
	}

	void SetColor(UStaticMeshComponent* Mesh, const FLinearColor& Color)
	{
		const int32 GlowSlot = Mesh->GetMaterialIndex(GlowSlotName);
		if (GlowSlot == INDEX_NONE)
		{
			return;
		}

		if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(GlowSlot))
		{
			Material->SetVectorParameterValue(TEXT("Color"), Color);
		}
	}
}
