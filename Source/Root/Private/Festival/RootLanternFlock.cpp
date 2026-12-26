#include "Festival/RootLanternFlock.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace
{
	constexpr float RootLanternFadeTime = 3.0f;
	constexpr float RootLanternSway = 60.0f;

	// 모두 같은 쪽으로 천천히 흘러감
	const FVector RootLanternWind(14.0, 9.0, 0.0);
}

ARootLanternFlock::ARootLanternFlock()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	OwnLantern = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OwnLantern"));
	OwnLantern->SetupAttachment(GetRootComponent());
	OwnLantern->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OwnLantern->SetCastShadow(false);
	OwnLantern->SetVisibility(false);
}

void ARootLanternFlock::BeginPlay()
{
	Super::BeginPlay();

	// 광장 맵은 떠났다가 돌아와도 같은 액터가 남아 BeginPlay를 다시 부름
	if (Groups.IsEmpty())
	{
		for (UStaticMesh* Mesh : Meshes)
		{
			UInstancedStaticMeshComponent* Group = NewObject<UInstancedStaticMeshComponent>(this);
			Group->SetStaticMesh(Mesh);
			Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Group->SetCastShadow(false);
			Group->SetupAttachment(GetRootComponent());
			Group->RegisterComponent();
			Groups.Add(Group);
		}
		if (Groups.IsEmpty())
		{
			return;
		}

		Lanterns.SetNum(Count);
		for (int32 Index = 0; Index < Lanterns.Num(); ++Index)
		{
			Groups[Index % Groups.Num()]->AddInstance(FTransform(FQuat::Identity, FVector::ZeroVector, FVector::ZeroVector));
		}
	}

	// 밤에 광장에 도착하면 이미 하늘이 등으로 차 있음
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	SetFlying(RootGameState && RootGameState->IsNight(), true);
}

void ARootLanternFlock::PickStart(FLantern& Lantern) const
{
	const double Distance = FMath::Sqrt(FMath::FRandRange(FMath::Square(Radius.X), FMath::Square(Radius.Y)));
	const double Angle = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI);
	Lantern.Start = FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Distance;
	Lantern.Phase = FMath::FRandRange(0.0f, UE_TWO_PI);
	Lantern.Scale = FMath::FRandRange(1.0f, 1.7f);
}

void ARootLanternFlock::SetFlying(bool bNewFlying, bool bAlreadyUp)
{
	bFlying = bNewFlying;
	for (UInstancedStaticMeshComponent* Group : Groups)
	{
		Group->SetVisibility(bFlying);
	}
	for (FLantern& Lantern : Lanterns)
	{
		PickStart(Lantern);
		Lantern.Age = FMath::FRandRange(0.0f, GetLifetime()) * (bAlreadyUp ? 1.0f : -1.0f);
	}
}

FVector ARootLanternFlock::GetDrift(float Age, float Phase) const
{
	const FVector Sway(FMath::Sin(Age * 0.35f + Phase), FMath::Cos(Age * 0.27f + Phase * 1.7f), 0.0);
	return RootLanternWind * Age + Sway * RootLanternSway + FVector(0.0, 0.0, RiseSpeed * Age);
}

float ARootLanternFlock::GetFade(float Age) const
{
	return FMath::Clamp(FMath::Min(Age, GetLifetime() - Age) / RootLanternFadeTime, 0.0f, 1.0f);
}

void ARootLanternFlock::Release(const FVector& Location, UStaticMesh* Mesh)
{
	OwnStart = Location;
	OwnAge = 0.0f;
	OwnLantern->SetStaticMesh(Mesh);
	OwnLantern->SetWorldLocation(Location);
	OwnLantern->SetVisibility(true);
}

void ARootLanternFlock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (OwnLantern->IsVisible())
	{
		// 손에서 막 떠난 등은 천천히 떠올라 오래 바라볼 수 있음
		OwnAge += DeltaSeconds * FMath::Clamp(OwnAge / 4.0f, 0.25f, 1.0f);
		OwnLantern->SetWorldLocation(OwnStart + GetDrift(OwnAge, 0.0f) - GetDrift(0.0f, 0.0f));
		OwnLantern->SetVisibility(OwnAge < GetLifetime());
	}

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bShouldFly = RootGameState && RootGameState->IsNight() && !IsHidden();
	if (bShouldFly != bFlying)
	{
		SetFlying(bShouldFly, false);
	}
	if (!bFlying || Groups.IsEmpty())
	{
		return;
	}

	TArray<TArray<FTransform>> Transforms;
	Transforms.SetNum(Groups.Num());
	for (int32 Index = 0; Index < Lanterns.Num(); ++Index)
	{
		FLantern& Lantern = Lanterns[Index];
		Lantern.Age += DeltaSeconds;
		if (Lantern.Age > GetLifetime())
		{
			PickStart(Lantern);
			Lantern.Age = 0.0f;
		}
		const float Scale = Lantern.Age > 0.0f ? GetFade(Lantern.Age) * Lantern.Scale : 0.0f;
		Transforms[Index % Groups.Num()].Emplace(FRotator(0.0, FMath::RadiansToDegrees(Lantern.Phase) + Lantern.Age * 4.0, 0.0),
			FVector(Lantern.Start, 0.0) + GetDrift(Lantern.Age, Lantern.Phase), FVector(Scale));
	}
	for (int32 Index = 0; Index < Groups.Num(); ++Index)
	{
		Groups[Index]->BatchUpdateInstancesTransforms(0, Transforms[Index], false, true, true);
	}
}
