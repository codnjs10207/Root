#include "Building/RootLightningRod.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Inventory/RootItemPickup.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

namespace
{
	// SM_LightningRod의 꼭대기 높이
	constexpr float RootRodHeight = 300.0f;
	constexpr float RootBoltVisibleTime = 0.35f;
}

ARootLightningRod::ARootLightningRod()
{
	SetBuildingArt(TEXT("SM_LightningRod"), TEXT("M_Facility2"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoltMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Bolt.SM_Weather_Bolt"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	BoltMaterial = MaterialFinder.Object;

	// 번개 메시의 원점은 땅에 닿는 끝이므로 피뢰침 꼭대기에 둠
	Bolt = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bolt"));
	Bolt->SetupAttachment(SceneRoot);
	Bolt->SetRelativeLocation(FVector(0.0f, 0.0f, RootRodHeight));
	Bolt->SetStaticMesh(BoltMesh.Object);
	Bolt->SetCollisionProfileName(TEXT("NoCollision"));
	Bolt->SetCanEverAffectNavigation(false);
	Bolt->SetCastShadow(false);
	Bolt->SetVisibility(false);

	Flash = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flash"));
	Flash->SetupAttachment(SceneRoot);
	Flash->SetRelativeLocation(FVector(0.0f, 0.0f, RootRodHeight + 40.0f));
	Flash->SetLightColor(FLinearColor(0.6f, 0.78f, 1.0f));
	Flash->SetIntensity(40000.0f);
	Flash->SetAttenuationRadius(1500.0f);
	Flash->SetCastShadows(false);
	Flash->SetVisibility(false);
}

void ARootLightningRod::BeginPlay()
{
	Super::BeginPlay();

	if (UMaterialInstanceDynamic* Material = Bolt->CreateDynamicMaterialInstance(0, BoltMaterial))
	{
		Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(0.7f, 0.82f, 1.0f));
		Material->SetScalarParameterValue(TEXT("Glow"), 6.0f);
		Material->SetScalarParameterValue(TEXT("Opacity"), 1.0f);
	}

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootLightningRod::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());
	}
}

void ARootLightningRod::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	GetWorldTimerManager().ClearTimer(StrikeTimerHandle);

	if (StormWeather && StormWeather == NewWeather)
	{
		const float Delay = FMath::FRandRange(MinStrikeDelay, FMath::Max(MinStrikeDelay, MaxStrikeDelay));
		GetWorldTimerManager().SetTimer(StrikeTimerHandle, this, &ARootLightningRod::Strike, Delay, false);
	}
}

void ARootLightningRod::Strike()
{
	SetBoltVisible(true);
	GetWorldTimerManager().SetTimer(BoltTimerHandle, this, &ARootLightningRod::HideBolt, RootBoltVisibleTime, false);

	ARootItemPickup::SpawnDropAt(GetWorld(), Reward, GetActorLocation() + GetActorForwardVector() * GridSize);
}

void ARootLightningRod::SetBoltVisible(bool bVisible)
{
	Bolt->SetVisibility(bVisible);
	Flash->SetVisibility(bVisible);
}

void ARootLightningRod::HideBolt()
{
	SetBoltVisible(false);
}
