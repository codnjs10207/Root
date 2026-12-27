#include "Dungeon/RootLaserTrap.h"

#include "Achievement/RootAchievements.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Dungeon/RootDeviceGlow.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

ARootLaserTrap::ARootLaserTrap()
{
	PrimaryActorTick.bCanEverTick = false;

	SceneRoot = CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot"));
	SetRootComponent(SceneRoot);

	DamageArea = CreateDefaultSubobject<UBoxComponent>(TEXT("DamageArea"));
	DamageArea->SetupAttachment(SceneRoot);
	DamageArea->SetCollisionProfileName(TEXT("OverlapAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BeamMesh(TEXT("/Game/Root/Art/Dungeon/SM_Device_Beam.SM_Device_Beam"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> PostMesh(TEXT("/Game/Root/Art/Dungeon/SM_Device_LaserPost.SM_Device_LaserPost"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BodyMaterial(TEXT("/Game/Root/Art/Dungeon/M_Device.M_Device"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlowMaterial(TEXT("/Game/Root/Art/Dungeon/M_DeviceGlow.M_DeviceGlow"));

	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	Beam->SetupAttachment(SceneRoot);
	Beam->SetStaticMesh(BeamMesh.Object);
	Beam->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Beam->SetCastShadow(false);

	StartPost = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("StartPost"));
	EndPost = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EndPost"));
	for (UStaticMeshComponent* Post : { StartPost.Get(), EndPost.Get() })
	{
		Post->SetupAttachment(SceneRoot);
		Post->SetStaticMesh(PostMesh.Object);
		Post->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	}

	for (UStaticMeshComponent* Part : { Beam.Get(), StartPost.Get(), EndPost.Get() })
	{
		RootDeviceGlow::ApplyMaterials(Part, BodyMaterial.Object, GlowMaterial.Object);
	}

	BeamLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("BeamLight"));
	BeamLight->SetupAttachment(SceneRoot);
	BeamLight->SetIntensityUnits(ELightUnits::Candelas);
	BeamLight->SetIntensity(10.0f);
	BeamLight->SetCastShadows(false);
}

void ARootLaserTrap::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	const FVector Center(Length * 0.5f, 0.0f, 0.0f);
	DamageArea->SetRelativeLocation(Center);
	DamageArea->SetBoxExtent(FVector(Length * 0.5f, 8.0f, 8.0f));
	Beam->SetRelativeLocation(Center);
	Beam->SetRelativeScale3D(FVector(Length / 100.0f, 1.0f, 1.0f));

	// 두 발사 장치가 서로 마주 보도록 놓음
	EndPost->SetRelativeLocationAndRotation(FVector(Length, 0.0f, 0.0f), FRotator(0.0f, 180.0f, 0.0f));

	// 빛이 레이저를 따라 길게 퍼지도록 광원을 같은 길이로 늘림. 광원은 Z축으로 늘어나므로 눕혀서 X축에 맞춤
	BeamLight->SetRelativeLocationAndRotation(Center, FRotator(90.0f, 0.0f, 0.0f));
	BeamLight->SetSourceLength(Length);
	BeamLight->SetAttenuationRadius(Length * 0.5f + 250.0f);
	BeamLight->SetLightColor(ActiveColor);
	ShowBeam(true);
}

void ARootLaserTrap::BeginPlay()
{
	Super::BeginPlay();

	SetBeamActive(true);
}

void ARootLaserTrap::ShowBeam(bool bVisible)
{
	Beam->SetVisibility(bVisible);
	BeamLight->SetVisibility(bVisible);
	RootDeviceGlow::SetColor(Beam, ActiveColor);

	const FLinearColor& PostColor = bVisible ? ActiveColor : InactiveColor;
	RootDeviceGlow::SetColor(StartPost, PostColor);
	RootDeviceGlow::SetColor(EndPost, PostColor);
}

void ARootLaserTrap::SetBeamActive(bool bNewActive)
{
	ShowBeam(bNewActive);

	FTimerManager& TimerManager = GetWorldTimerManager();
	if (bNewActive)
	{
		TimerManager.SetTimer(DamageTimerHandle, this, &ARootLaserTrap::DamagePlayers, DamageInterval, true, 0.0f);
	}
	else
	{
		TimerManager.ClearTimer(DamageTimerHandle);
	}

	if (OffDuration > 0.0f)
	{
		const FTimerDelegate Toggle =
			FTimerDelegate::CreateUObject(this, &ARootLaserTrap::SetBeamActive, !bNewActive);
		TimerManager.SetTimer(ToggleTimerHandle, Toggle, bNewActive ? OnDuration : OffDuration, false);
	}
}

void ARootLaserTrap::DamagePlayers()
{
	TArray<AActor*> OverlappingPawns;
	DamageArea->GetOverlappingActors(OverlappingPawns, APawn::StaticClass());

	for (AActor* Actor : OverlappingPawns)
	{
		if (CastChecked<APawn>(Actor)->IsPlayerControlled())
		{
			UGameplayStatics::ApplyDamage(Actor, Damage, nullptr, this, nullptr);
			URootAchievements::Report(*this, RootDeed::LaserHit);
		}
	}
}
