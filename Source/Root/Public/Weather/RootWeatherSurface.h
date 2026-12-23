#pragma once

#include "CoreMinimal.h"

class UMaterialInterface;
class UStaticMeshComponent;
class UTexture;

// 웅덩이, 얼음, 달궈진 바닥이 함께 쓰는 머티리얼 설정
struct FRootWeatherSurfaceSettings
{
	UTexture* BaseTexture = nullptr;
	float Roughness = 0.5f;

	// 무늬의 밝은 부분이 스스로 빛나는 세기
	float Glow = 0.0f;

	// 흐르는 물결의 세기. 0이면 잔잔함
	float Ripple = 0.0f;
};

namespace RootWeatherSurface
{
	void ApplyMaterial(UStaticMeshComponent* Mesh, UMaterialInterface* SourceMaterial, const FRootWeatherSurfaceSettings& Settings);
}
