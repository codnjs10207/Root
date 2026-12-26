#include "Leisure/RootSeat.h"

#include "Audio/RootAudioSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Leisure/RootActivitySpot.h"
#include "Leisure/RootSitComponent.h"
#include "Player/RootCharacter.h"

#define LOCTEXT_NAMESPACE "RootSeat"

ARootSeat::ARootSeat()
{
	PrimaryActorTick.bCanEverTick = false;
	PromptText = LOCTEXT("Sit", "의자에 앉기");

	// 상호작용 검사에만 잡히고 아무것도 막지 않음
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetBoxExtent(FVector(28.0, 28.0, 45.0));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);
}

bool ARootSeat::CanDoActivity(const APawn& Sitter) const
{
	return Activity && Activity->IsAvailable(Sitter);
}

bool ARootSeat::CanInteract(const APawn* Interactor) const
{
	// 앉아 있는 동안에는 앉은 자리만 고를 수 있음
	const URootSitComponent* Sitting = URootSitComponent::Find(Interactor);
	return Sitting && (!Sitting->IsSitting() || Sitting->IsSittingOn(*this));
}

FText ARootSeat::GetInteractionText(const APawn* Interactor) const
{
	const URootSitComponent* Sitting = URootSitComponent::Find(Interactor);
	if (!Sitting || !Sitting->IsSittingOn(*this))
	{
		return PromptText;
	}
	if (Sitting->HasTreat())
	{
		const FRootTreat& Treat = Sitting->GetTreat();
		return FText::Format(Treat.bDrink ? LOCTEXT("Drink", "{0} 마시기") : LOCTEXT("Eat", "{0} 먹기"), Treat.Name);
	}
	return CanDoActivity(*Interactor) ? Activity->GetInteractionText(Interactor) : LOCTEXT("StandUp", "일어나기");
}

void ARootSeat::Interact(APawn* Interactor)
{
	URootSitComponent* Sitting = URootSitComponent::Find(Interactor);
	if (!Sitting)
	{
		return;
	}

	if (!Sitting->IsSitting())
	{
		Sitting->Sit(*this);
		URootAudioSubsystem* Audio = GetWorld()->GetSubsystem<URootAudioSubsystem>();
		if (Music && Audio && Sitting->IsSittingOn(*this))
		{
			Audio->PlayPerformance(Music, GetActorLocation());
		}
	}
	else if (Sitting->HasTreat())
	{
		Sitting->Consume();
	}
	else if (CanDoActivity(*Interactor))
	{
		Activity->Interact(Interactor);
	}
	else
	{
		Sitting->StandUp();
	}
}

#undef LOCTEXT_NAMESPACE
