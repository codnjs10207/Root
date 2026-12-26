#include "Weather/RootAuroraEffect.h"

#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherParticleComponent.h"

#define LOCTEXT_NAMESPACE "RootAuroraEffect"

namespace
{
	// 장막이 좌우로 천천히 흔들리는 각도
	constexpr double RootAuroraSwayAngle = 5.0;
	constexpr double RootAuroraSwaySpeed = 0.07;

	struct FRootAuroraCurtain
	{
		const TCHAR* Name;
		double Yaw;
		double Scale;
	};

	// 메시는 원점에서 +X 쪽 하늘에 걸려 있으므로 돌려서 하늘을 채움
	constexpr FRootAuroraCurtain RootAuroraCurtains[] =
	{
		{ TEXT("CurtainA"), 10.0, 1.0 },
		{ TEXT("CurtainB"), 130.0, 1.2 },
		{ TEXT("CurtainC"), 245.0, 0.9 }
	};
}

ARootAuroraEffect::ARootAuroraEffect()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> DustMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CurtainMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Aurora.SM_Weather_Aurora"));

	// 빛이 부서져 내리는 듯한 가루
	Particles->SetStaticMesh(DustMesh.Object);
	FRootWeatherParticleSettings& Dust = Particles->Settings;
	Dust.Count = 70;
	Dust.Velocity = FVector(8.0f, 5.0f, -14.0f);
	Dust.Scale = FVector(0.014f);
	Dust.ScaleVariation = 0.6f;
	Dust.SwayDistance = 35.0f;
	Dust.Color = FLinearColor(0.35f, 1.0f, 0.72f);
	Dust.Glow = 2.5f;

	for (const FRootAuroraCurtain& Settings : RootAuroraCurtains)
	{
		UStaticMeshComponent* Curtain = CreateDefaultSubobject<UStaticMeshComponent>(Settings.Name);
		Curtain->SetupAttachment(SceneRoot);
		Curtain->SetStaticMesh(CurtainMesh.Object);
		Curtain->SetRelativeRotation(FRotator(0.0, Settings.Yaw, 0.0));
		Curtain->SetRelativeScale3D(FVector(Settings.Scale));
		Curtain->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Curtain->SetCastShadow(false);
		Curtain->SetVisibility(false);
		Curtains.Add(Curtain);
	}
}

void ARootAuroraEffect::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bShown = RootGameState && RootGameState->IsNight() && !IsUnderRoof();
	const double Time = GetWorld()->GetTimeSeconds() * RootAuroraSwaySpeed * UE_TWO_PI;
	for (int32 Index = 0; Index < Curtains.Num(); ++Index)
	{
		Curtains[Index]->SetVisibility(bShown);
		Curtains[Index]->SetRelativeRotation(
			FRotator(0.0, RootAuroraCurtains[Index].Yaw + RootAuroraSwayAngle * FMath::Sin(Time + Index * 2.0), 0.0));
	}

	if (bShown && URootQuestComponent::FindSecret(this, RootSecret::Aurora))
	{
		const APlayerController* Player = GetWorld()->GetFirstPlayerController();
		ARootPlayerController::ShowMessageTo(Player ? Player->GetPawn() : nullptr,
			LOCTEXT("Found", "하늘에 오로라가 떴습니다. 밭의 작물들이 고개를 듭니다"));
	}
}

#undef LOCTEXT_NAMESPACE
