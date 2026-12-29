#include "Combat/RootRepairPart.h"

#include "Combat/RootHealthComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEffect.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Player/RootCharacter.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RootPartHeal = 20.0f;

	// 떨어진 뒤 사라질 때까지의 시간과, 사라지기 전에 깜빡이는 시간(초)
	constexpr float RootPartLifeTime = 15.0f;
	constexpr float RootPartBlinkTime = 3.0f;
	constexpr float RootPartBlinkPeriod = 0.3f;

	// 플레이어의 중심에서 이 안에 있으면 닿은 것으로 봄
	constexpr double RootPartTouchDistance = 85.0;
	constexpr double RootPartTouchHeight = 160.0;

	// 메시의 크기와 상관없이 이 지름으로 보임
	constexpr float RootPartDiameter = 48.0f;
	constexpr float RootPartFloatHeight = 45.0f;
	constexpr float RootPartFloatSwing = 6.0f;
	constexpr float RootPartSpinSpeed = 90.0f;
}

ARootRepairPart::ARootRepairPart()
{
	PrimaryActorTick.bCanEverTick = true;
	InitialLifeSpan = RootPartLifeTime;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> GearMesh(TEXT("/Game/Root/Art/Props/SM_ClockPart_Gear.SM_ClockPart_Gear"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	Mesh->SetupAttachment(RootComponent);
	Mesh->SetStaticMesh(GearMesh.Object);
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, RootPartFloatHeight));
	Mesh->SetCollisionProfileName(TEXT("NoCollision"));
	Mesh->SetCanEverAffectNavigation(false);
	Mesh->SetReceivesDecals(false);

	Light = CreateDefaultSubobject<UPointLightComponent>(TEXT("Light"));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(FVector(0.0f, 0.0f, RootPartFloatHeight + 25.0f));
	Light->SetIntensityUnits(ELightUnits::Candelas);
	Light->SetIntensity(14.0f);
	Light->SetLightColor(FLinearColor(0.12f, 1.0f, 0.25f));
	Light->SetAttenuationRadius(260.0f);
	Light->SetCastShadows(false);
}

void ARootRepairPart::BeginPlay()
{
	Super::BeginPlay();

	if (const UStaticMesh* PartMesh = Mesh->GetStaticMesh())
	{
		const double Diameter = PartMesh->GetBounds().BoxExtent.GetMax() * 2.0;
		Mesh->SetRelativeScale3D(FVector(RootPartDiameter / FMath::Max(Diameter, 1.0)));
	}
	ARootEffect::Spawn(this, ERootEffect::Harvest, GetActorLocation());
}

void ARootRepairPart::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float Swing = FMath::Sin(GetGameTimeSinceCreation() * 2.6f) * RootPartFloatSwing;
	Mesh->SetRelativeLocation(FVector(0.0f, 0.0f, RootPartFloatHeight + Swing));
	Mesh->AddRelativeRotation(FRotator(0.0f, RootPartSpinSpeed * DeltaSeconds, 0.0f));

	const float TimeLeft = GetLifeSpan();
	const bool bShown = TimeLeft > RootPartBlinkTime || FMath::Fmod(TimeLeft, RootPartBlinkPeriod) > RootPartBlinkPeriod * 0.4f;
	Mesh->SetVisibility(bShown);
	Light->SetVisibility(bShown);

	// 겹침 알림 대신 매번 살펴서, 다치지 않은 채 밟고 있다가 맞아도 바로 주워짐
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const ARootCharacter* Character = It->IsValid() ? It->Get()->GetPawn<ARootCharacter>() : nullptr;
		if (!Character || Character->GetHealth()->IsDepleted() || Character->GetHealth()->GetHealthRatio() >= 1.0f)
		{
			continue;
		}

		const FVector Offset = Character->GetActorLocation() - GetActorLocation();
		if (Offset.Size2D() <= RootPartTouchDistance && FMath::Abs(Offset.Z) <= RootPartTouchHeight)
		{
			Character->GetHealth()->Heal(RootPartHeal);
			ARootEffect::Spawn(this, ERootEffect::Harvest, GetActorLocation() + FVector(0.0, 0.0, RootPartFloatHeight));
			Destroy();
			return;
		}
	}
}
