#include "Dungeon/RootMineral.h"

#include "Combat/RootCombatComponent.h"
#include "Combat/RootHealthComponent.h"
#include "Combat/RootLaserDamageType.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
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

ARootMineral::ARootMineral()
{
	PrimaryActorTick.bCanEverTick = false;

	// 공격 판정에 잡히도록 WorldDynamic 사용
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CrystalMesh(TEXT("/Game/Root/Art/Props/SM_Mineral_Quartz.SM_Mineral_Quartz"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(CrystalMesh.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Health = CreateDefaultSubobject<URootHealthComponent>(TEXT("Health"));
	Health->SetMaxHealth(60.0f);
}

void ARootMineral::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);

	// 떨어뜨리는 첫 번째 아이템에 맞는 모습으로 표시
	const URootItemData* MainDrop = Drops.IsEmpty() ? nullptr : Drops[0].Item.Get();
	if (MainDrop && MainDrop->MineralMesh)
	{
		Mesh->SetStaticMesh(MainDrop->MineralMesh);
	}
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

	return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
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
		Stack.Count += MiningBonus + ExtraOre;
		ARootItemPickup::SpawnDrop(this, Stack);
		URootQuestComponent::Report(this, ERootQuestGoal::Mine, Stack.Item, Stack.Count);
	}

	if (const ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->DropRelic(*this);
	}
	SetMined(true);
}

void ARootMineral::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	Health->RestoreFull();
	SetMined(RequiredWeather && RequiredWeather != NewWeather);
}

void ARootMineral::SetMined(bool bNewMined)
{
	bMined = bNewMined;
	SetActorHiddenInGame(IsMined());
	SetActorEnableCollision(!IsMined());
}

void ARootMineral::SetPresent(bool bNewPresent)
{
	bPresent = bNewPresent;
	SetMined(bMined);
}

#undef LOCTEXT_NAMESPACE
