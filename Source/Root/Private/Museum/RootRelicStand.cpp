#include "Museum/RootRelicStand.h"

#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Inventory/RootItemPickup.h"
#include "Museum/RootMuseumReward.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootRelicStand"

namespace
{
	// 전시대의 윗면
	constexpr float RootStandTop = 89.0f;

	// 유물을 모두 전시했을 때 더 받는 코인
	constexpr int32 RootMuseumCompleteReward = 5000;
}

ARootRelicStand::ARootRelicStand()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> StandMesh(TEXT("/Game/Root/Art/Props/SM_RelicPedestal.SM_RelicPedestal"));
	Stand = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Stand"));
	SetRootComponent(Stand);
	Stand->SetStaticMesh(StandMesh.Object);
	Stand->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> GlassMesh(TEXT("/Game/Root/Art/Props/SM_RelicPedestalGlass.SM_RelicPedestalGlass"));
	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	Glass->SetupAttachment(Stand);
	Glass->SetStaticMesh(GlassMesh.Object);
	Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Glass->SetCastShadow(false);

	Exhibit = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Exhibit"));
	Exhibit->SetupAttachment(Stand);
	Exhibit->SetRelativeLocation(FVector(0.0f, 0.0f, RootStandTop));
	Exhibit->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Lamp = CreateDefaultSubobject<UPointLightComponent>(TEXT("Lamp"));
	Lamp->SetupAttachment(Stand);
	Lamp->SetRelativeLocation(FVector(30.0f, 0.0f, 165.0f));
	Lamp->SetLightColor(FLinearColor(1.0f, 0.84f, 0.62f));
	Lamp->SetIntensity(700.0f);
	Lamp->SetAttenuationRadius(220.0f);
	Lamp->SetCastShadows(false);
	Lamp->SetVisibility(false);
}

void ARootRelicStand::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnExhibitsChanged.AddUObject(this, &ARootRelicStand::UpdateExhibit);
	}
	UpdateExhibit();
}

void ARootRelicStand::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 광장 맵이 내려간 뒤 지워지기 전까지 신호를 받지 않게 함
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnExhibitsChanged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

URootItemData* ARootRelicStand::GetRelic() const
{
	const ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>();
	return RootGameMode && RootGameMode->GetRelics().IsValidIndex(RelicIndex) ? RootGameMode->GetRelics()[RelicIndex].Get() : nullptr;
}

bool ARootRelicStand::IsExhibited() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootItemData* Relic = GetRelic();
	return RootGameState && Relic && RootGameState->IsExhibited(Relic);
}

void ARootRelicStand::UpdateExhibit()
{
	const bool bExhibited = IsExhibited();
	Exhibit->SetStaticMesh(bExhibited ? GetRelic()->WorldMesh : nullptr);
	Lamp->SetVisibility(bExhibited);
}

FText ARootRelicStand::GetInteractionText(const APawn* Interactor) const
{
	const URootItemData* Relic = GetRelic();
	if (!Relic)
	{
		return FText::GetEmpty();
	}
	if (IsExhibited())
	{
		return FText::Format(LOCTEXT("Read", "{0} 살펴보기"), Relic->DisplayName);
	}

	const ARootPlayerState* RootPlayerState = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	return RootPlayerState && RootPlayerState->GetInventory()->GetItemCount(Relic) > 0
		? FText::Format(LOCTEXT("Exhibit", "{0} 전시하기"), Relic->DisplayName)
		: LOCTEXT("Empty", "빈 전시대 살펴보기");
}

void ARootRelicStand::Interact(APawn* Interactor)
{
	ARootPlayerController* Visitor = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	URootItemData* Relic = GetRelic();
	const ARootPlayerState* RootPlayerState = Visitor ? Visitor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!Relic || !RootPlayerState)
	{
		return;
	}

	if (IsExhibited())
	{
		Visitor->ShowNotice(Relic->DisplayName, Relic->Description);
	}
	else if (RootPlayerState->GetInventory()->GetItemCount(Relic) > 0)
	{
		AddExhibit(*Visitor, *Relic);
	}
	else
	{
		ARootPlayerController::ShowMessageTo(Interactor,
			LOCTEXT("NotFound", "아직 찾지 못한 유물의 자리입니다. 유물은 광석을 캘 때 가끔 나옵니다"));
	}
}

void ARootRelicStand::AddExhibit(ARootPlayerController& Visitor, URootItemData& Relic)
{
	ARootPlayerState* RootPlayerState = Visitor.GetPlayerState<ARootPlayerState>();
	ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootPlayerState->GetInventory()->RemoveItem(&Relic, 1) || !RootGameState->Exhibit(&Relic))
	{
		return;
	}

	URootQuestComponent::Report(this, ERootQuestGoal::ExhibitRelic, &Relic);
	RootPlayerState->AddCoins(Relic.ExhibitReward);
	FText Reward = FText::Format(LOCTEXT("Reward", "전시 보상으로 {0} 코인을 받았습니다."), FText::AsNumber(Relic.ExhibitReward));
	if (Relic.ExhibitReplica)
	{
		RootPlayerState->AddFurniture(Relic.ExhibitReplica, 1);
		Reward = FText::Format(LOCTEXT("Replica", "{0}\n집에 놓을 수 있는 모형도 받았습니다. 건축 메뉴의 내 가구에 있습니다."), Reward);
	}

	const FText Milestone = GrantMilestone(Visitor, RootGameState->GetExhibits().Num());
	if (!Milestone.IsEmpty())
	{
		Reward = FText::Format(LOCTEXT("WithMilestone", "{0}\n\n{1}"), Reward, Milestone);
	}
	Visitor.ShowNotice(Relic.DisplayName, FText::Format(LOCTEXT("Story", "{0}\n\n{1}"), Relic.Description, Reward));
}

FText ARootRelicStand::GrantMilestone(ARootPlayerController& Visitor, int32 ExhibitCount)
{
	const ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>();
	if (ExhibitCount == RootGameMode->GetRelics().Num())
	{
		ARootPlayerState* RootPlayerState = Visitor.GetPlayerState<ARootPlayerState>();
		RootPlayerState->AddCoins(RootMuseumCompleteReward);

		FRootItemStack Egg;
		Egg.Item = RootGameMode->GetMuseumEgg();
		Egg.Count = 1;
		if (Egg.Item && RootPlayerState->GetInventory()->HasSpaceFor(Egg.Item, Egg.Count))
		{
			RootPlayerState->GetInventory()->AddItem(Egg.Item, Egg.Count);
		}
		else if (Visitor.GetPawn())
		{
			ARootItemPickup::SpawnDrop(Visitor.GetPawn(), Egg);
		}
		return FText::Format(LOCTEXT("Complete",
			"모든 유물을 모았습니다! 관장이 {0} 코인과 황금 알을 선물했습니다. 광장에는 관리자님의 동상이 세워졌습니다."),
			FText::AsNumber(RootMuseumCompleteReward));
	}
	if (ExhibitCount == RootMuseumReward::CuratorOutfitCount)
	{
		return LOCTEXT("Outfit", "여섯 번째 전시! 집의 거울에서 박물관장 모자와 금빛 몸 색을 고를 수 있습니다.");
	}
	if (ExhibitCount == RootMuseumReward::GoldenSkyshipCount)
	{
		return LOCTEXT("GoldenShip", "아홉 번째 전시! 농장 선착장의 작업장에서 하늘선을 황금색으로 칠할 수 있습니다.");
	}
	return FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
