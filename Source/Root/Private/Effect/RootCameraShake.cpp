#include "Effect/RootCameraShake.h"

#include "Camera/CameraTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/RootUserSettings.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Misc/App.h"

namespace
{
	// 1초에 가라앉는 세기
	constexpr float RootShakeDecay = 1.9f;
	constexpr float RootShakeFrequency = 17.0f;

	// 가장 세게 흔들릴 때의 각도와 거리(cm)
	constexpr float RootShakeAngle = 2.4f;
	constexpr float RootShakeDistance = 9.0f;

	// 때리는 순간 화면이 밀리는 각도와 좁아지는 화각의 비율
	constexpr float RootKickYaw = 0.45f;
	constexpr float RootKickPitch = 0.30f;
	constexpr float RootKickRoll = 0.32f;
	constexpr float RootKickZoom = 0.013f;
	constexpr float RootKickTime = 0.35f;
	constexpr float RootKickRise = 0.018f;
}

URootCameraShake* URootCameraShake::Find(const UObject* Source)
{
	const UWorld* World = Source ? Source->GetWorld() : nullptr;
	const APlayerController* PlayerController = World ? World->GetFirstPlayerController() : nullptr;
	if (!PlayerController || !PlayerController->PlayerCameraManager || !URootUserSettings::Get().bCameraShake)
	{
		return nullptr;
	}

	APlayerCameraManager* CameraManager = PlayerController->PlayerCameraManager;
	UCameraModifier* Modifier = CameraManager->FindCameraModifierByClass(StaticClass());
	return Cast<URootCameraShake>(Modifier ? Modifier : CameraManager->AddNewCameraModifier(StaticClass()));
}

void URootCameraShake::Shake(const UObject* Source, float AddedStrength)
{
	if (URootCameraShake* CameraShake = Find(Source))
	{
		CameraShake->Strength = FMath::Min(CameraShake->Strength + AddedStrength, 1.0f);
	}
}

void URootCameraShake::Kick(const UObject* Source, const FVector& Direction, float Power)
{
	if (URootCameraShake* CameraShake = Find(Source))
	{
		CameraShake->KickDirection = Direction;
		CameraShake->KickPower = Power;
		CameraShake->KickTime = 0.0f;
	}
}

bool URootCameraShake::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	ApplyShake(DeltaTime, InOutPOV);
	ApplyKick(InOutPOV);
	return false;
}

void URootCameraShake::ApplyShake(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	if (Strength <= 0.0f)
	{
		return;
	}

	ElapsedTime += DeltaTime;
	const float Time = ElapsedTime * RootShakeFrequency;
	const float Amount = FMath::Square(Strength);
	const auto Noise = [Time](float Offset) { return FMath::PerlinNoise1D(Time + Offset); };

	InOutPOV.Rotation += FRotator(Noise(0.0f), Noise(37.3f), Noise(71.9f) * 0.6f) * (RootShakeAngle * Amount);
	InOutPOV.Location += FRotationMatrix(InOutPOV.Rotation).TransformVector(FVector(0.0, Noise(113.1f), Noise(151.7f)))
		* (RootShakeDistance * Amount);

	Strength = FMath::Max(Strength - RootShakeDecay * DeltaTime, 0.0f);
}

void URootCameraShake::ApplyKick(FMinimalViewInfo& InOutPOV)
{
	if (KickPower <= 0.0f)
	{
		return;
	}

	// 게임이 멈춘 동안에도 화면은 움직여야 하므로 실제 시간으로 잼
	KickTime += FMath::Min(static_cast<float>(FApp::GetDeltaTime()), 0.05f);
	if (KickTime >= RootKickTime)
	{
		KickPower = 0.0f;
		return;
	}

	const float Rise = FMath::Min(KickTime / RootKickRise, 1.0f);
	const float Amount = KickPower * Rise * FMath::Exp(-KickTime * 13.0f) * FMath::Cos(KickTime * 20.0f);

	// 화면에서 본 방향. X는 깊이, Y는 오른쪽
	const FVector Local = InOutPOV.Rotation.UnrotateVector(KickDirection);
	const float Side = FMath::Abs(Local.Y) > 0.1 ? static_cast<float>(FMath::Sign(Local.Y)) : 1.0f;
	InOutPOV.Rotation += FRotator(-RootKickPitch, RootKickYaw * Side, RootKickRoll * Side) * Amount;
	InOutPOV.FOV *= 1.0f - RootKickZoom * Amount;
}
