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

	// 때린 쪽(월드 방향)으로 화면이 짧게 밀렸다 돌아옴. Power는 1이 보통 타격
	static void Kick(const UObject* Source, const FVector& Direction, float Power);

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

private:
	// 흔들림을 껐거나 화면이 없으면 nullptr
	static URootCameraShake* Find(const UObject* Source);
	void ApplyShake(float DeltaTime, FMinimalViewInfo& InOutPOV);
	void ApplyKick(FMinimalViewInfo& InOutPOV);

	float Strength = 0.0f;
	float ElapsedTime = 0.0f;

	FVector KickDirection = FVector::ForwardVector;
	float KickPower = 0.0f;
	float KickTime = 0.0f;
};
