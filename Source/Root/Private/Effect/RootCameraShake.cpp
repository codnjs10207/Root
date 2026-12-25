#include "Effect/RootCameraShake.h"

#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/RootUserSettings.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

namespace
{
	// 1초에 가라앉는 세기
	constexpr float RootShakeDecay = 1.9f;
	constexpr float RootShakeFrequency = 17.0f;

	// 가장 세게 흔들릴 때의 각도와 거리(cm)
	constexpr float RootShakeAngle = 2.4f;
	constexpr float RootShakeDistance = 9.0f;
}

void URootCameraShake::Shake(const UObject* Source, float AddedStrength)
{
	const UWorld* World = Source ? Source->GetWorld() : nullptr;
	const APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
	if (!PlayerController || !PlayerController->PlayerCameraManager || !URootUserSettings::Get().bCameraShake)
	{
		return;
	}

	APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager;
	UCameraModifier* Modifier = CameraManager->FindCameraModifierByClass(StaticClass());
	if (!Modifier)
	{
		Modifier = CameraManager->AddNewCameraModifier(StaticClass());
	}
	if (URootCameraShake* CameraShake = Cast<URootCameraShake>(Modifier))
	{
		CameraShake->Strength = FMath::Min(CameraShake->Strength + AddedStrength, 1.0f);
	}
}

bool URootCameraShake::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	if (Strength <= 0.0f)
	{
		return false;
	}

	ElapsedTime += DeltaTime;
	const float Time = ElapsedTime * RootShakeFrequency;
	const float Amount = FMath::Square(Strength);
	const auto Noise = [Time](float Offset) { return FMath::PerlinNoise1D(Time + Offset); };

	InOutPOV.Rotation += FRotator(Noise(0.0f), Noise(37.3f), Noise(71.9f) * 0.6f) * (RootShakeAngle * Amount);
	InOutPOV.Location += FRotationMatrix(InOutPOV.Rotation).TransformVector(FVector(0.0, Noise(113.1f), Noise(151.7f)))
		* (RootShakeDistance * Amount);

	Strength = FMath::Max(Strength - RootShakeDecay * DeltaTime, 0.0f);
	return false;
}
