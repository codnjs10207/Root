#include "Dungeon/RootMineral.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Combat/RootCombatComponent.h"
#include "Combat/RootHealthComponent.h"
#include "Combat/RootLaserDamageType.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootMineralBreakData.h"
#include "Dungeon/RootMineralDebris.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Pet/RootPet.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "Skill/RootSkillComponent.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootMineral"

namespace
{
	// 광석 메시의 원점이 바닥에서 떨어진 높이
	constexpr float RootMineralHeight = 50.0f;

	// 맞았을 때 흔들리는 시간(초), 기우는 각도, 1초에 오가는 횟수
	constexpr float RootMineralShakeDuration = 0.3f;
	constexpr float RootMineralShakeAngle = 5.0f;
	constexpr float RootMineralShakeFrequency = 9.0f;
}

ARootMineral::ARootMineral()
{
	// 맞아서 흔들리는 동안에만 틱을 돌림
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;

	// 공격 판정에 잡히도록 WorldDynamic 사용
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrystalMesh(TEXT("/Game/Root/Art/Props/SM_Mineral_Quartz.SM_Mineral_Quartz"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(CrystalMesh.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Health = CreateDefaultSubobject<URootHealthComponent>(TEXT("Health"));
	Health->SetMaxHealth(60.0f);
}

ARootMineral* ARootMineral::SpawnAt(UWorld* World, const FRootItemStack& Stack, const FTransform& Transform)
{
	if (!World || Stack.IsEmpty())
	{
		return nullptr;
	}

	ARootMineral* Mineral = World->SpawnActorDeferred<ARootMineral>(StaticClass(), Transform, nullptr, nullptr,
		ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Mineral)
	{
		Mineral->Drops = { Stack };
		Mineral->FinishSpawning(Transform);
	}
	return Mineral;
}

void ARootMineral::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyMesh();
}

void ARootMineral::MakeRare(URootItemData& Item)
{
	FRootItemStack Stack;
	Stack.Item = &Item;
	Stack.Count = 1;
	Drops = { Stack };
	bRare = true;
	ApplyMesh();
}

void ARootMineral::ApplyMesh()
{
	const URootItemData* MainDrop = GetMainDrop();
	UStaticMesh* NewMesh = MainDrop ? MainDrop->MineralMesh.Get() : nullptr;
	if (const URootMineralBreakData* BreakData = GetBreakData())
	{
		if (bShowRubble)
		{
			NewMesh = BreakData->RubbleMesh;
		}
		else if (BreakData->CrackedMeshes.IsValidIndex(CrackStage))
		{
			NewMesh = BreakData->CrackedMeshes[CrackStage];
		}
	}
	if (NewMesh)
	{
		Mesh->SetStaticMesh(NewMesh);
	}
}

const URootMineralBreakData* ARootMineral::GetBreakData() const
{
	const URootItemData* MainDrop = GetMainDrop();
	return MainDrop ? MainDrop->MineralBreak.Get() : nullptr;
}

int32 ARootMineral::GetCrackStage() const
{
	const URootMineralBreakData* BreakData = GetBreakData();
	const float Lost = 1.0f - Health->GetHealthRatio();
	if (!BreakData || BreakData->CrackedMeshes.IsEmpty() || Lost <= 0.0f)
	{
		return INDEX_NONE;
	}
	const int32 StageCount = BreakData->CrackedMeshes.Num();
	return FMath::Min(FMath::FloorToInt32(Lost * StageCount), StageCount - 1);
}

void ARootMineral::BeginPlay()
{
	Super::BeginPlay();

	Health->OnDepleted.AddUObject(this, &ARootMineral::HandleDepleted);

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootMineral::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());
	}
}

float ARootMineral::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	AActor* DamageCauser)
{
	const bool bIsLaser =
		DamageEvent.DamageTypeClass && DamageEvent.DamageTypeClass->IsChildOf(URootLaserDamageType::StaticClass());
	if (bRequiresLaser && !bIsLaser)
	{
		ARootPlayerController::ShowMessageTo(EventInstigator ? EventInstigator->GetPawn() : nullptr,
			LOCTEXT("TooHard", "너무 단단합니다. 레이저 펫이 필요합니다"));
		return 0.0f;
	}

	const bool bWasMined = IsMined();
	const float Damage = Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
	if (Damage > 0.0f && !bWasMined)
	{
		ShowHit(DamageCauser);
	}
	return Damage;
}

void ARootMineral::ShowHit(const AActor* Causer)
{
	const URootMineralBreakData* BreakData = GetBreakData();
	if (!BreakData)
	{
		return;
	}

	// 다 캤으면 내구도 컴포넌트가 먼저 알려 이미 부스러기로 바뀐 뒤임
	const bool bShattered = IsMined();
	if (Causer)
	{
		HitDirection = (Causer->GetActorLocation() - GetActorLocation()).GetSafeNormal2D(UE_SMALL_NUMBER, HitDirection);
	}
	ARootMineralDebris::Spawn(*GetWorld(), *BreakData, GetActorLocation() - FVector(0.0f, 0.0f, RootMineralHeight),
		HitDirection, bShattered);

	USoundBase* Sound = bShattered ? BreakData->BreakSound.Get() : nullptr;
	if (!bShattered)
	{
		const int32 NewStage = GetCrackStage();
		if (NewStage != CrackStage)
		{
			CrackStage = NewStage;
			ApplyMesh();
			Sound = BreakData->CrackSound;
		}

		if (ShakeTime < 0.0f)
		{
			RestRotation = GetActorQuat();
		}
		ShakeTime = 0.0f;
		SetActorTickEnabled(true);
	}
	GetWorld()->GetSubsystem<URootAudioSubsystem>()->PlaySoundAt(Sound, GetActorLocation());
}

void ARootMineral::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ShakeTime += DeltaSeconds;
	if (ShakeTime >= RootMineralShakeDuration)
	{
		StopShake();
		return;
	}

	// 때린 사람의 반대쪽으로 먼저 기울고, 오갈수록 작아짐
	const float Strength = FMath::Square(1.0f - ShakeTime / RootMineralShakeDuration);
	const float Angle = -RootMineralShakeAngle * Strength * FMath::Cos(ShakeTime * RootMineralShakeFrequency * UE_TWO_PI);
	const FVector Axis = FVector::CrossProduct(FVector::UpVector, HitDirection);
	SetActorRotation(FQuat(Axis, FMath::DegreesToRadians(Angle)) * RestRotation, ETeleportType::TeleportPhysics);
}

void ARootMineral::StopShake()
{
	if (ShakeTime >= 0.0f)
	{
		SetActorRotation(RestRotation, ETeleportType::TeleportPhysics);
		ShakeTime = -1.0f;
	}
	SetActorTickEnabled(false);
}

void ARootMineral::HandleDepleted(AController* Miner)
{
	if (const ARootPlayerState* RootPlayerState = Miner ? Miner->GetPlayerState<ARootPlayerState>() : nullptr)
	{
		RootPlayerState->GetSkills()->AddExperience(Experience);
	}

	const ARootCharacter* MinerCharacter = Miner ? Cast<ARootCharacter>(Miner->GetPawn()) : nullptr;
	const int32 MiningBonus = MinerCharacter ? MinerCharacter->GetCombat()->GetMiningBonus() : 0;
	const int32 ExtraOre = ARootPet::RollExtraOre(GetWorld());
	for (FRootItemStack Stack : Drops)
	{
		if (Stack.IsEmpty())
		{
			continue;
		}
		if (!bRare)
		{
			Stack.Count += MiningBonus + ExtraOre;
		}
		ARootItemPickup::SpawnDrop(this, Stack);
		URootQuestComponent::Report(this, ERootQuestGoal::Mine, Stack.Item, Stack.Count);
		URootAchievements::Report(*this, RootDeed::Mine, Stack.Count);
	}

	if (const ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->DropRelic(*this);
	}
	const URootMineralBreakData* BreakData = GetBreakData();
	bShowRubble = BreakData && BreakData->RubbleMesh;
	SetMined(true);
	OnMined.Broadcast();
}

void ARootMineral::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	Health->RestoreFull();
	bShowRubble = false;
	SetMined(RequiredWeather && RequiredWeather != NewWeather);
}

void ARootMineral::SetMined(bool bNewMined)
{
	bMined = bNewMined;
	StopShake();
	CrackStage = GetCrackStage();
	ApplyMesh();
	SetActorHiddenInGame(IsMined() && !bShowRubble);
	SetActorEnableCollision(!IsMined());
}

void ARootMineral::SetPresent(bool bNewPresent)
{
	bPresent = bNewPresent;
	if (!bPresent)
	{
		bShowRubble = false;
	}
	SetMined(bMined);
}

#undef LOCTEXT_NAMESPACE
