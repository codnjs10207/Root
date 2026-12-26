#include "Leisure/RootActivitySpot.h"

#include "Audio/RootAudioSubsystem.h"
#include "Combat/RootHealthComponent.h"
#include "Components/BoxComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/RootItemPickup.h"
#include "Leisure/RootLeisureComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Resident/RootAffinityComponent.h"

#define LOCTEXT_NAMESPACE "RootActivitySpot"

ARootActivitySpot::ARootActivitySpot()
{
	PrimaryActorTick.bCanEverTick = false;

	// 상호작용 검사에만 잡히고 아무것도 막지 않음
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetBoxExtent(FVector(45.0, 45.0, 60.0));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);
}

void ARootActivitySpot::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		// 광장 맵에 돌아오면 BeginPlay를 다시 부르므로 두 번 등록하지 않음
		RootGameState->OnDayChanged.AddUniqueDynamic(this, &ARootActivitySpot::HandleDayChanged);
	}
	UpdateShown();
}

URootLeisureComponent* ARootActivitySpot::GetLeisure(const APawn& Visitor)
{
	const ARootPlayerState* RootPlayerState = Visitor.GetPlayerState<ARootPlayerState>();
	return RootPlayerState ? RootPlayerState->GetLeisure() : nullptr;
}

bool ARootActivitySpot::IsDoneToday(const APawn& Visitor) const
{
	const URootLeisureComponent* Leisure = GetLeisure(Visitor);
	return Leisure && Leisure->IsDoneToday(ActivityId);
}

bool ARootActivitySpot::IsAvailable(const APawn& Visitor) const
{
	return GetLeisure(Visitor) && (bRepeatable || !IsDoneToday(Visitor));
}

bool ARootActivitySpot::IsReady(const APawn& Visitor) const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (bNightOnly && RootGameState && !RootGameState->IsNight())
	{
		return false;
	}

	return !RequiredSpots.ContainsByPredicate(
		[&Visitor](const ARootActivitySpot* Spot) { return Spot && !Spot->IsDoneToday(Visitor); });
}

bool ARootActivitySpot::CanInteract(const APawn* Interactor) const
{
	return Interactor && !bSeatOnly && (IsAvailable(*Interactor) || !DoneText.IsEmpty());
}

FText ARootActivitySpot::GetInteractionText(const APawn* Interactor) const
{
	return Interactor && IsAvailable(*Interactor) ? PromptText : DoneText;
}

void ARootActivitySpot::Interact(APawn* Interactor)
{
	ARootCharacter* Visitor = Cast<ARootCharacter>(Interactor);
	if (!Visitor || !IsAvailable(*Visitor))
	{
		return;
	}

	if (IsReady(*Visitor))
	{
		Perform(*Visitor);
	}
	else
	{
		ARootPlayerController::ShowMessageTo(Visitor, NotReadyText);
	}
}

void ARootActivitySpot::Perform(ARootCharacter& Visitor)
{
	Finish(Visitor, ResultText);
}

void ARootActivitySpot::Finish(ARootCharacter& Visitor, const FText& Text, int32 ExtraCoins)
{
	if (URootAudioSubsystem* Audio = GetWorld()->GetSubsystem<URootAudioSubsystem>())
	{
		if (bPerformance)
		{
			Audio->PlayPerformance(Sound, GetActorLocation());
		}
		else
		{
			Audio->PlaySoundAt(Sound, GetActorLocation());
		}
	}

	if (!IsDoneToday(Visitor))
	{
		GetLeisure(Visitor)->MarkDone(ActivityId);
		GiveRewards(Visitor, ExtraCoins);
		UpdateShown();
	}

	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController());
	if (PlayerController && !ResultTitle.IsEmpty())
	{
		PlayerController->ShowNotice(ResultTitle, Text);
	}
	else
	{
		ARootPlayerController::ShowMessageTo(&Visitor, Text);
	}
}

void ARootActivitySpot::GiveRewards(ARootCharacter& Visitor, int32 ExtraCoins) const
{
	ARootPlayerState* RootPlayerState = Visitor.GetPlayerState<ARootPlayerState>();
	if (RewardCoins + ExtraCoins > 0)
	{
		RootPlayerState->AddCoins(RewardCoins + ExtraCoins);
	}
	for (const FRootItemStack& Reward : RewardItems)
	{
		if (Reward.IsEmpty())
		{
			continue;
		}

		// 가방에 다 들어가지 않으면 남은 것은 발밑에 내려놓음
		FRootItemStack Left = Reward;
		Left.Count -= RootPlayerState->GetInventory()->AddItem(Reward.Item, Reward.Count);
		if (!Left.IsEmpty())
		{
			ARootItemPickup::SpawnDropAt(GetWorld(), Left, Visitor.GetActorLocation());
		}
	}
	if (bRestoreBody)
	{
		Visitor.GetHealth()->RestoreFull();
		RootPlayerState->GetBattery()->Charge(1.0f);
	}

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (RootGameState && Host)
	{
		RootGameState->GetAffinity()->Befriend(*Host, HostPoints);
	}
}

void ARootActivitySpot::UpdateShown() const
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	const APawn* Visitor = PlayerController ? PlayerController->GetPawn() : nullptr;
	const bool bShown = Visitor && IsDoneToday(*Visitor);
	for (AActor* Actor : ShownWhenDone)
	{
		if (Actor)
		{
			Actor->SetActorHiddenInGame(!bShown);
		}
	}
}

void ARootActivitySpot::HandleDayChanged(int32 NewDay)
{
	UpdateShown();
}

#undef LOCTEXT_NAMESPACE
