#include "Quest/RootErrandComponent.h"

#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"

#define LOCTEXT_NAMESPACE "RootErrand"

URootErrandComponent::URootErrandComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

const ARootGameState& URootErrandComponent::GetGameState() const
{
	return *CastChecked<ARootGameState>(GetOwner());
}

void URootErrandComponent::SetErrands(const TArray<TObjectPtr<URootErrandData>>& NewErrands)
{
	Errands = NewErrands;
	Errands.Remove(nullptr);
}

void URootErrandComponent::Start()
{
	GetGameState().GetQuests()->OnQuestChanged.AddUObject(this, &URootErrandComponent::Update);
	Update();
}

void URootErrandComponent::RestoreState(const FRootErrandState& SavedState)
{
	State = SavedState;
	State.Errands.RemoveAll([](const FRootErrandProgress& Progress) { return !Progress.Errand; });
}

const FRootErrandProgress* URootErrandComponent::FindProgress(const URootErrandData* Errand) const
{
	return State.Errands.FindByPredicate([Errand](const FRootErrandProgress& Progress) { return Progress.Errand == Errand; });
}

FRootErrandProgress& URootErrandComponent::FindOrAddProgress(URootErrandData& Errand)
{
	FRootErrandProgress* Progress = State.Errands.FindByPredicate(
		[&Errand](const FRootErrandProgress& Candidate) { return Candidate.Errand == &Errand; });
	if (!Progress)
	{
		Progress = &State.Errands.AddDefaulted_GetRef();
		Progress->Errand = &Errand;
	}
	return *Progress;
}

bool URootErrandComponent::IsActive(const URootErrandData* Errand) const
{
	const FRootErrandProgress* Progress = FindProgress(Errand);
	return Progress && Progress->bAccepted && !Progress->bCompleted;
}

bool URootErrandComponent::IsCompleted(const URootErrandData* Errand) const
{
	const FRootErrandProgress* Progress = FindProgress(Errand);
	return Progress && Progress->bCompleted;
}

bool URootErrandComponent::IsReady(const URootErrandData& Errand) const
{
	return GetGameState().GetQuests()->IsComplete(Errand);
}

TArray<const URootErrandData*> URootErrandComponent::GetActiveErrands() const
{
	TArray<const URootErrandData*> Result;
	for (const FRootErrandProgress& Progress : State.Errands)
	{
		if (Progress.bAccepted && !Progress.bCompleted)
		{
			Result.Add(Progress.Errand);
		}
	}
	return Result;
}

TArray<const URootErrandData*> URootErrandComponent::GetCompletedErrands() const
{
	TArray<const URootErrandData*> Result;
	for (const FRootErrandProgress& Progress : State.Errands)
	{
		if (Progress.bCompleted)
		{
			Result.Add(Progress.Errand);
		}
	}
	return Result;
}

bool URootErrandComponent::CanOffer(const URootErrandData& Errand) const
{
	const FRootErrandProgress* Progress = FindProgress(&Errand);
	return !(Progress && (Progress->bAccepted || Progress->DeclinedDay == GetGameState().GetCurrentDay()))
		&& (!Errand.RequiredErrand || IsCompleted(Errand.RequiredErrand))
		&& GetGameState().GetQuests()->HasRecord(ERootQuestGoal::Sail);
}

URootErrandData* URootErrandComponent::FindOffer(const URootResidentData& Resident) const
{
	const TObjectPtr<URootErrandData>* Errand = Errands.FindByPredicate([this, &Resident](const URootErrandData* Candidate)
	{
		return Candidate->Giver == &Resident && CanOffer(*Candidate);
	});
	return Errand ? Errand->Get() : nullptr;
}

TArray<const URootResidentData*> URootErrandComponent::GetWaitingGivers() const
{
	TArray<const URootResidentData*> Givers;
	for (const URootErrandData* Errand : Errands)
	{
		if (Errand->Giver && CanOffer(*Errand))
		{
			Givers.AddUnique(Errand->Giver);
		}
	}
	return Givers;
}

FText URootErrandComponent::Describe(const URootErrandData& Errand) const
{
	const FText Objectives = GetGameState().GetQuests()->DescribeObjectives(Errand);
	return Errand.Giver && IsReady(Errand)
		? FText::Format(LOCTEXT("Return", "{0}\n모두 마쳤습니다. {1}에게 돌아가 말을 걸어 보세요."), Objectives, Errand.Giver->DisplayName)
		: Objectives;
}

TArray<FRootTalkLine> URootErrandComponent::Talk(const URootResidentData& Resident)
{
	// 완료하면 State가 바뀌므로 진행 중인 것을 따로 모아 놓고 확인
	for (const FRootErrandProgress& Progress : TArray<FRootErrandProgress>(State.Errands))
	{
		if (!Progress.bAccepted || Progress.bCompleted)
		{
			continue;
		}
		if (Progress.Errand->Giver == &Resident && IsReady(*Progress.Errand))
		{
			Complete(*Progress.Errand);
			return Progress.Errand->ThanksLines;
		}

		const FRootErrandVisit* Visit = Progress.Errand->Visits.FindByPredicate(
			[&Resident](const FRootErrandVisit& Candidate) { return Candidate.Resident == &Resident; });
		if (Visit && GetGameState().GetQuests()->GetCount(ERootQuestGoal::VisitResident, Visit->Resident) == 0)
		{
			URootQuestComponent::Report(this, ERootQuestGoal::VisitResident, Visit->Resident);
			return Visit->Lines;
		}
	}

	const URootErrandData* Offer = FindOffer(Resident);
	if (!Offer)
	{
		return {};
	}

	TArray<FRootTalkLine> Lines = Offer->AskLines;
	FRootTalkLine& Question = Lines.AddDefaulted_GetRef();
	Question.bNarration = true;
	Question.bErrandOffer = true;
	Question.Text = FText::Format(LOCTEXT("Offer", "광장 퀘스트: {0}\n{1}"), Offer->Title,
		GetGameState().GetQuests()->DescribeObjectives(*Offer));
	Question.Choices.AddDefaulted_GetRef().Text = LOCTEXT("Accept", "수락하기");
	Question.Choices.AddDefaulted_GetRef().Text = LOCTEXT("Decline", "거절하기");
	return Lines;
}

TArray<FRootTalkLine> URootErrandComponent::Answer(const URootResidentData& Resident, bool bAccepted)
{
	URootErrandData* Offer = FindOffer(Resident);
	if (!Offer)
	{
		return {};
	}

	FRootErrandProgress& Progress = FindOrAddProgress(*Offer);
	Progress.bAccepted = bAccepted;
	Progress.DeclinedDay = bAccepted ? 0 : GetGameState().GetCurrentDay();
	OnErrandsChanged.Broadcast();
	return { bAccepted ? Offer->AcceptLine : Offer->DeclineLine };
}

void URootErrandComponent::Complete(URootErrandData& Errand)
{
	FindOrAddProgress(Errand).bCompleted = true;
	for (const APlayerState* PlayerState : GetGameState().PlayerArray)
	{
		const APawn* PlayerPawn = PlayerState ? PlayerState->GetPawn() : nullptr;
		ARootPlayerState* RootPlayerState = PlayerPawn ? PlayerPawn->GetPlayerState<ARootPlayerState>() : nullptr;
		if (!RootPlayerState)
		{
			continue;
		}
		for (URootBuildableData* Furniture : Errand.RewardFurniture)
		{
			RootPlayerState->AddFurniture(Furniture, 1);
		}
	}
	GetGameState().GetQuests()->GiveReward(Errand);
	OnErrandsChanged.Broadcast();
}

void URootErrandComponent::Update()
{
	for (URootErrandData* Errand : Errands)
	{
		if (Errand->Giver)
		{
			continue;
		}
		if (CanOffer(*Errand))
		{
			FindOrAddProgress(*Errand).bAccepted = true;
			for (const APlayerState* PlayerState : GetGameState().PlayerArray)
			{
				if (const APawn* PlayerPawn = PlayerState ? PlayerState->GetPawn() : nullptr)
				{
					ARootPlayerController::ShowMessageTo(PlayerPawn, FText::Format(LOCTEXT("New", "새 광장 퀘스트: {0}"), Errand->Title));
				}
			}
		}
		if (IsActive(Errand) && IsReady(*Errand))
		{
			Complete(*Errand);
		}
	}
	OnErrandsChanged.Broadcast();
}

#undef LOCTEXT_NAMESPACE
