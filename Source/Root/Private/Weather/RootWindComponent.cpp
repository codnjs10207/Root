#include "Weather/RootWindComponent.h"

#include "CollisionQueryParams.h"
#include "Core/RootGameState.h"
#include "DayCycle/RootSleepComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Leisure/RootSitComponent.h"
#include "Player/RootPlayerController.h"
#include "Weather/RootWeatherData.h"

namespace
{
	constexpr float RootWeakestGust = 0.3f;

	// 1초에 돌풍이 바뀌는 빠르기
	constexpr float RootGustFrequency = 0.45f;

	// 바닥을 찾을 때 몸 앞으로 내다보는 거리와 아래로 내려다보는 깊이(cm)
	constexpr float RootWindLookAhead = 70.0f;
	constexpr float RootWindFloorDepth = 180.0f;
}

URootWindComponent::URootWindComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

float URootWindComponent::GetGust(float Time)
{
	const float Noise = FMath::PerlinNoise1D(Time * RootGustFrequency) * 0.5f + 0.5f;
	return FMath::Lerp(RootWeakestGust, 1.0f, FMath::SmoothStep(0.25f, 0.75f, Noise));
}

void URootWindComponent::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &URootWindComponent::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());
	}
}

void URootWindComponent::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	WindVelocity = NewWeather ? NewWeather->WindVelocity : FVector::ZeroVector;
	SetComponentTickEnabled(!WindVelocity.IsNearlyZero());
}

void URootWindComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!CanBePushed() || IsSheltered())
	{
		return;
	}

	AActor* Owner = GetOwner();
	const FVector Step = WindVelocity * GetGust(GetWorld()->GetTimeSeconds()) * DeltaTime;
	if (HasFloorAt(Owner->GetActorLocation() + WindVelocity.GetSafeNormal2D() * RootWindLookAhead))
	{
		Owner->AddActorWorldOffset(Step, true);
	}
}

bool URootWindComponent::CanBePushed() const
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	const ARootPlayerController* PlayerController = Character ? Cast<ARootPlayerController>(Character->GetController()) : nullptr;
	if (!PlayerController || !Character->GetCharacterMovement()->IsMovingOnGround())
	{
		return false;
	}

	const URootSitComponent* Sitting = URootSitComponent::Find(Character);
	return !PlayerController->IsWatchingScene() && !PlayerController->IsModalOpen()
		&& !PlayerController->GetSleepComponent()->IsSleeping() && !(Sitting && Sitting->IsSitting());
}

bool URootWindComponent::IsSheltered() const
{
	const FVector Location = GetOwner()->GetActorLocation();
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootWindShelter), false, GetOwner());
	const FVector Upwind = Location - WindVelocity.GetSafeNormal2D() * ShelterDistance;
	const FVector Roof = Location + FVector(0.0f, 0.0f, RoofCheckHeight);
	return GetWorld()->LineTraceTestByChannel(Location, Upwind, ECC_Visibility, QueryParams)
		|| GetWorld()->LineTraceTestByChannel(Location, Roof, ECC_Visibility, QueryParams);
}

bool URootWindComponent::HasFloorAt(const FVector& Location) const
{
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootWindFloor), false, GetOwner());
	return GetWorld()->LineTraceTestByChannel(
		Location, Location - FVector(0.0f, 0.0f, RootWindFloorDepth), ECC_Pawn, QueryParams);
}
