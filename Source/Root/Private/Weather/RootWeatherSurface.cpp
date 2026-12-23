#include "Weather/RootWeatherSurface.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"

void RootWeatherSurface::ApplyMaterial(
	UStaticMeshComponent* Mesh, UMaterialInterface* SourceMaterial, const FRootWeatherSurfaceSettings& Settings)
{
	UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0, SourceMaterial);
	if (!Material)
	{
		return;
	}

	Material->SetTextureParameterValue(TEXT("BaseTex"), Settings.BaseTexture);
	Material->SetScalarParameterValue(TEXT("Roughness"), Settings.Roughness);
	Material->SetScalarParameterValue(TEXT("Glow"), Settings.Glow);
	Material->SetScalarParameterValue(TEXT("Ripple"), Settings.Ripple);
}
