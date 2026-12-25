#pragma once

#include "CoreMinimal.h"
#include "Camera/CameraModifier.h"
#include "RootCameraShake.generated.h"

// 충격이 쌓일수록 크게 흔들리고 빠르게 가라앉는 화면 흔들림. 설정 창에서 끌 수 있음
UCLASS()
class ROOT_API URootCameraShake : public UCameraModifier
{
	GENERATED_BODY()

public:
	// Strength는 0에서 1. 0.2면 가벼운 타격, 0.6이면 크게 맞은 정도
	static void Shake(const UObject* Source, float Strength);

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

private:
	float Strength = 0.0f;
	float ElapsedTime = 0.0f;
};
