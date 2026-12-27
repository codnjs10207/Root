#include "Resident/RootAffinityComponent.h"

#include "Achievement/RootAchievements.h"
#include "Building/RootBuildableData.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootPowerLine.h"
#include "EngineUtils.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Quest/RootErrandComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootAffinity"

namespace
{
	constexpr int32 RootTalkPoints = 10;

	// 같은 주민의 일상 대화를 다시 꺼내기 전에 쉬는 수. 고를 말이 이보다 적으면 절반만 쉼
	constexpr int32 RootRecentTalkCount = 30;

	int32 GetGiftPoints(ERootGiftTaste Taste)
	{
		switch (Taste)
		{
		case ERootGiftTaste::Love:
			return 45;
		case ERootGiftTaste::Like:
			return 25;
		case ERootGiftTaste::Dislike:
			return -15;
		default:
			return 8;
		}
	}

	bool IsTalkTime(ERootTalkTime Time, float Minute)
	{
		const float Hour = Minute / 60.0f;
		switch (Time)
		{
		case ERootTalkTime::Morning:
			return Hour >= 5.0f && Hour < 11.0f;
		case ERootTalkTime::Afternoon:
			return Hour >= 11.0f && Hour < 17.0f;
		case ERootTalkTime::Evening:
			return Hour >= 17.0f && Hour < 21.0f;
		case ERootTalkTime::Night:
			return Hour >= 21.0f || Hour < 5.0f;
		default:
			return true;
		}
	}

	FRootTalkLine MakeNarration(const FText& Text)
	{
		FRootTalkLine Line;
		Line.Text = Text;
		Line.bNarration = true;
		return Line;
	}
}

URootAffinityComponent::URootAffinityComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootAffinityComponent::Setup(const TArray<TObjectPtr<URootResidentData>>& NewResidents, URootItemData* NewRing)
{
	Residents = NewResidents;
	Residents.Remove(nullptr);
	Ring = NewRing;
}

int32 URootAffinityComponent::GetToday() const
{
	return GetOwner<ARootGameState>()->GetCurrentDay();
}

const FRootBond* URootAffinityComponent::FindBond(const URootResidentData* Resident) const
{
	return State.Bonds.FindByPredicate([Resident](const FRootBond& Bond) { return Bond.Resident == Resident; });
}

FRootBond& URootAffinityComponent::FindOrAddBond(URootResidentData& Resident)
{
	if (const FRootBond* Bond = FindBond(&Resident))
	{
		return const_cast<FRootBond&>(*Bond);
	}
	FRootBond& NewBond = State.Bonds.AddDefaulted_GetRef();
	NewBond.Resident = &Resident;
	return NewBond;
}

int32 URootAffinityComponent::GetHearts(const URootResidentData* Resident) const
{
	const FRootBond* Bond = FindBond(Resident);
	return Bond ? Bond->Hearts : 0;
}

bool URootAffinityComponent::IsKeeperStoryReady() const
{
	bool bFound = false;
	for (const URootResidentData* Resident : Residents)
	{
		if (!Resident->bKnowsKeeper)
		{
			continue;
		}
		bFound = true;
		const FRootBond* Bond = FindBond(Resident);
		if (!Bond || Bond->SeenStories < Resident->Stories.Num())
		{
			return false;
		}
	}
	return bFound;
}

int32 URootAffinityComponent::CountFriends(int32 MinHearts) const
{
	int32 Count = 0;
	for (const URootResidentData* Resident : Residents)
	{
		Count += GetHearts(Resident) >= MinHearts ? 1 : 0;
	}
	return Count;
}

int32 URootAffinityComponent::GetPointsPerHeart(const URootResidentData& Resident)
{
	return Resident.bRomance ? 100 : 60;
}

float URootAffinityComponent::GetHeartProgress(const URootResidentData& Resident) const
{
	const FRootBond* Bond = FindBond(&Resident);
	return Bond ? static_cast<float>(Bond->Points) / GetPointsPerHeart(Resident) : 0.0f;
}

const FRootFavor* URootAffinityComponent::GetPendingFavor(const URootResidentData& Resident) const
{
	const FRootBond* Bond = FindBond(&Resident);
	if (!Bond || !Resident.Favors.IsValidIndex(Bond->FinishedFavors))
	{
		return nullptr;
	}
	const FRootFavor& Favor = Resident.Favors[Bond->FinishedFavors];
	return Bond->Hearts >= Favor.AtHearts ? &Favor : nullptr;
}

const URootQuestComponent& URootAffinityComponent::GetQuests() const
{
	return *GetOwner<ARootGameState>()->GetQuests();
}

FText URootAffinityComponent::DescribeFavor(const URootResidentData& Resident) const
{
	const FRootFavor* Favor = GetPendingFavor(Resident);
	if (!Favor)
	{
		return FText::GetEmpty();
	}
	if (Favor->GoalCount <= 0)
	{
		return FText::Format(LOCTEXT("BringItems", "가져다주기: {0}"), URootInventoryComponent::DescribeItems(Favor->Items));
	}
	const FRootBond* Bond = FindBond(&Resident);
	const int32 Done = Bond->bFavorAsked
		? FMath::Clamp(GetQuests().GetCount(Favor->Goal) - Bond->FavorStartCount, 0, Favor->GoalCount) : 0;
	return FText::Format(LOCTEXT("DoGoal", "{0} {1}/{2}"), Favor->GoalText, FText::AsNumber(Done), FText::AsNumber(Favor->GoalCount));
}

bool URootAffinityComponent::FinishFavor(const FRootFavor& Favor, const FRootBond& Bond, ARootPlayerState& Player) const
{
	return Favor.GoalCount > 0
		? GetQuests().GetCount(Favor.Goal) - Bond.FavorStartCount >= Favor.GoalCount
		: Player.GetInventory()->RemoveItems(Favor.Items);
}

const FRootStory* URootAffinityComponent::GetNewStory(const FRootBond& Bond) const
{
	const TArray<FRootStory>& Stories = Bond.Resident->Stories;
	if (!Stories.IsValidIndex(Bond.SeenStories))
	{
		return nullptr;
	}

	// 부탁이 있는 하트의 이야기는 부탁을 들어준 뒤에 이어짐
	const FRootStory& Story = Stories[Bond.SeenStories];
	const FRootFavor* Favor = GetPendingFavor(*Bond.Resident);
	if (Bond.Hearts < Story.RequiredHearts || (Favor && Story.RequiredHearts >= Favor->AtHearts))
	{
		return nullptr;
	}

	// 엔딩과 같은 기준. 회로 퍼즐로 되살린 동력은 세지 않음
	TSet<FName> RestoredLines;
	for (const ARootPowerLine* PowerLine : TActorRange<ARootPowerLine>(GetWorld()))
	{
		if (GetOwner<ARootGameState>()->IsPowerRestored(PowerLine->GetPowerId()))
		{
			RestoredLines.Add(PowerLine->GetPowerId());
		}
	}
	return RestoredLines.Num() >= Story.RequiredPower ? &Story : nullptr;
}

int32 URootAffinityComponent::AddChoice(URootResidentData& Resident, int32 Choice, int32 Points)
{
	FRootBond& Bond = FindOrAddBond(Resident);
	const auto GetTotal = [&Bond, &Resident]() { return Bond.Hearts * GetPointsPerHeart(Resident) + Bond.Points; };
	const int32 Before = GetTotal();
	Bond.Choices.Add(Choice);
	AddPoints(Bond, Points);
	OnAffinityChanged.Broadcast();
	return GetTotal() - Before;
}

void URootAffinityComponent::Befriend(const URootResidentData& Resident, int32 Points)
{
	FRootBond* Bond = State.Bonds.FindByPredicate([&Resident](const FRootBond& Other) { return Other.Resident == &Resident; });
	if (Bond)
	{
		AddPoints(*Bond, Points);
		OnAffinityChanged.Broadcast();
	}
}

void URootAffinityComponent::AddPoints(FRootBond& Bond, int32 Points)
{
	const URootResidentData& Resident = *Bond.Resident;
	const int32 PointsPerHeart = GetPointsPerHeart(Resident);
	Bond.Points = FMath::Max(Bond.Points + Points, 0);
	while (Bond.Points >= PointsPerHeart && Bond.Hearts < Resident.GetMaxHearts() && !GetPendingFavor(Resident))
	{
		Bond.Points -= PointsPerHeart;
		++Bond.Hearts;
	}

	// 다 찼거나 부탁을 기다리는 동안에는 한 칸보다 더 쌓이지 않음
	const bool bFull = Bond.Hearts >= Resident.GetMaxHearts();
	Bond.Points = bFull ? 0 : FMath::Min(Bond.Points, PointsPerHeart);
}

FRootTalkLine URootAffinityComponent::MakeFavorOffer(const URootResidentData& Resident) const
{
	FRootTalkLine Line = MakeNarration(FText::Format(LOCTEXT("FavorOffer", "{0}의 부탁\n{1}"),
		Resident.DisplayName, DescribeFavor(Resident)));
	Line.Choices.AddDefaulted_GetRef().Text = LOCTEXT("Accept", "수락하기");
	Line.Choices.AddDefaulted_GetRef().Text = LOCTEXT("Decline", "거절하기");
	Line.bFavorOffer = true;
	return Line;
}

FRootTalkLine URootAffinityComponent::MakeFavorTask(const URootResidentData& Resident) const
{
	return MakeNarration(FText::Format(LOCTEXT("FavorTask", "{0}의 부탁\n{1}\n마친 뒤에 다시 말을 걸면 됩니다."),
		Resident.DisplayName, DescribeFavor(Resident)));
}

TArray<FRootTalkLine> URootAffinityComponent::AnswerFavor(URootResidentData& Resident, bool bAccepted)
{
	const FRootFavor* Favor = GetPendingFavor(Resident);
	FRootBond& Bond = FindOrAddBond(Resident);
	if (!Favor || Bond.bFavorAsked)
	{
		return {};
	}

	TArray<FRootTalkLine> Lines;
	const FRootTalkLine& Answer = bAccepted ? Favor->AcceptLine : Favor->DeclineLine;
	if (!Answer.Text.IsEmpty())
	{
		Lines.Add(Answer);
	}
	if (bAccepted)
	{
		Bond.bFavorAsked = true;
		Bond.FavorStartCount = Favor->GoalCount > 0 ? GetQuests().GetCount(Favor->Goal) : 0;
		Lines.Add(MakeFavorTask(Resident));
	}
	else
	{
		Bond.FavorDeclinedDay = GetToday();
	}
	OnAffinityChanged.Broadcast();
	return Lines;
}

TArray<FRootTalkLine> URootAffinityComponent::Talk(URootResidentData& Resident, ARootPlayerState& Player)
{
	const bool bFirstMeeting = !FindBond(&Resident);
	FRootBond& Bond = FindOrAddBond(Resident);
	if (Bond.LastTalkDay != GetToday())
	{
		Bond.LastTalkDay = GetToday();
		AddPoints(Bond, RootTalkPoints);
	}

	TArray<FRootTalkLine> Lines;
	const FRootFavor* Favor = GetPendingFavor(Resident);
	if (bFirstMeeting && !Resident.FirstMeeting.IsEmpty())
	{
		Lines = Resident.FirstMeeting;
	}
	else if (const FRootStory* Story = GetNewStory(Bond))
	{
		Lines = Story->Lines;
		++Bond.SeenStories;
	}
	else if (Favor && Bond.bFavorAsked && FinishFavor(*Favor, Bond, Player))
	{
		Lines = Favor->ThanksLines;
		++Bond.FinishedFavors;
		Bond.bFavorAsked = false;
		AddPoints(Bond, 0);
	}
	else if (Favor && !Bond.bFavorAsked && Bond.FavorDeclinedDay != GetToday())
	{
		Lines = Favor->AskLines;
		Lines.Add(MakeFavorOffer(Resident));
	}
	else if (TArray<FRootTalkLine> ErrandLines = GetOwner<ARootGameState>()->GetErrands()->Talk(Resident); !ErrandLines.IsEmpty())
	{
		Lines = MoveTemp(ErrandLines);
	}
	else
	{
		Lines = PickSmallTalk(Bond);
		if (Favor && Bond.bFavorAsked)
		{
			Lines.Add(MakeFavorTask(Resident));
		}
	}

	// 부탁을 수락할지 묻는 말은 맨 끝에 있어야 하므로 그때는 다음으로 미룸
	const bool bAsking = !Lines.IsEmpty() && Lines.Last().bFavorOffer;
	if (Resident.GiftFurniture && !Bond.bFurnitureGiven && Bond.Hearts >= Resident.GiftFurnitureHearts && !bAsking)
	{
		Bond.bFurnitureGiven = true;
		Player.AddFurniture(Resident.GiftFurniture, 1);
		Lines.Append(Resident.GiftFurnitureLines);
		Lines.Add(MakeNarration(FText::Format(LOCTEXT("GotFurniture", "{0}|hpp(을,를) 받았습니다.\nB 메뉴의 내 가구에 넣어 두었습니다."),
			Resident.GiftFurniture->DisplayName)));
	}

	if (Lines.IsEmpty())
	{
		Lines.Add(MakeNarration(LOCTEXT("Silent", "지금은 할 말이 없는 듯합니다.")));
	}

	URootQuestComponent::Report(this, ERootQuestGoal::Talk, &Resident);
	OnAffinityChanged.Broadcast();
	return Lines;
}

TArray<FRootTalkLine> URootAffinityComponent::PickSmallTalk(FRootBond& Bond) const
{
	const ARootGameState* RootGameState = GetOwner<ARootGameState>();
	const TArray<FRootSmallTalk>& Talks = Bond.Resident->SmallTalks;

	const int32 Today = RootGameState->GetCurrentDay();
	const ERootFestival Festival = RootFestival::GetUpcoming(Today);
	const bool bFestivalDay = RootFestival::GetOn(Today) != ERootFestival::None;

	TArray<int32> Candidates;
	for (int32 Index = 0; Index < Talks.Num(); ++Index)
	{
		const FRootSmallTalk& SmallTalk = Talks[Index];
		if (!SmallTalk.Lines.IsEmpty() && Bond.Hearts >= SmallTalk.MinHearts
			&& (!SmallTalk.bPartnerOnly || State.Partner == Bond.Resident)
			&& (SmallTalk.RequiredSecret.IsNone() || GetQuests().HasRecord(ERootQuestGoal::SeeSecret, SmallTalk.RequiredSecret))
			&& (!SmallTalk.Weather || SmallTalk.Weather == RootGameState->GetCurrentWeather())
			&& (SmallTalk.Festival == ERootFestival::None
				|| (SmallTalk.Festival == Festival && SmallTalk.bBeforeFestival != bFestivalDay))
			&& IsTalkTime(SmallTalk.Time, RootGameState->GetMinuteOfDay()))
		{
			Candidates.Add(Index);
		}
	}
	if (Candidates.IsEmpty())
	{
		return {};
	}

	// 축제 날에는 축제 이야기만 함
	const auto IsAboutToday = [&Talks](int32 Index) { return Talks[Index].Festival != ERootFestival::None; };
	if (bFestivalDay && Candidates.ContainsByPredicate(IsAboutToday))
	{
		Candidates = Candidates.FilterByPredicate(IsAboutToday);
	}

	// 최근에 한 말을 뺌. 고를 것이 남도록 기억하는 수를 후보의 절반까지로 줄임
	const int32 RestCount = FMath::Min(RootRecentTalkCount, Candidates.Num() / 2);
	const int32 FirstRecent = FMath::Max(Bond.RecentTalks.Num() - RestCount, 0);
	Candidates.RemoveAll([&Bond, FirstRecent](int32 Index) { return Bond.RecentTalks.FindLast(Index) >= FirstRecent; });
	if (Candidates.IsEmpty())
	{
		return {};
	}

	// 지금의 날씨, 시간, 축제, 숨은 이야기에만 하는 말이 있으면 절반은 그중에서 고름
	const TArray<int32> Special = Candidates.FilterByPredicate([&Talks](int32 Index)
	{
		return Talks[Index].Weather || Talks[Index].Time != ERootTalkTime::Any || Talks[Index].Festival != ERootFestival::None
			|| !Talks[Index].RequiredSecret.IsNone();
	});
	const TArray<int32>& Pool = !Special.IsEmpty() && FMath::RandBool() ? Special : Candidates;
	const int32 Picked = Pool[FMath::RandHelper(Pool.Num())];
	Bond.RecentTalks.Add(Picked);
	if (Bond.RecentTalks.Num() > RootRecentTalkCount)
	{
		Bond.RecentTalks.RemoveAt(0);
	}
	return Talks[Picked].Lines;
}

bool URootAffinityComponent::HasGiftedToday(const URootResidentData& Resident) const
{
	const FRootBond* Bond = FindBond(&Resident);
	return Bond && Bond->LastGiftDay == GetToday();
}

bool URootAffinityComponent::CanProposeTo(const URootResidentData& Resident) const
{
	return Resident.bRomance && !State.Partner && GetHearts(&Resident) >= Resident.GetMaxHearts();
}

bool URootAffinityComponent::CanGive(const URootResidentData& Resident) const
{
	return !HasGiftedToday(Resident) || CanProposeTo(Resident);
}

TArray<FRootTalkLine> URootAffinityComponent::Give(URootResidentData& Resident, URootItemData& Item, ARootPlayerState& Player,
	ERootGiftTaste& OutTaste)
{
	OutTaste = Resident.GetTaste(&Item);
	URootInventoryComponent* Inventory = Player.GetInventory();
	const FRootTalkLine Missing = MakeNarration(LOCTEXT("Missing", "가방에 그 물건이 없습니다."));
	if (&Item == Ring)
	{
		if (!CanProposeTo(Resident))
		{
			return { MakeNarration(State.Partner
				? LOCTEXT("HasPartner", "태엽 반지는 한 사람과만 나눠 낄 수 있습니다.")
				: LOCTEXT("TooEarly", "아직 태엽 반지를 건넬 만큼 가까운 사이가 아닙니다.")) };
		}
		if (!Inventory->RemoveItem(&Item, 1))
		{
			return { Missing };
		}
		State.Partner = &Resident;
		OutTaste = ERootGiftTaste::Love;
		OnAffinityChanged.Broadcast();
		return Resident.ProposalLines;
	}

	if (HasGiftedToday(Resident))
	{
		return { MakeNarration(LOCTEXT("GiftedToday", "선물은 하루에 한 번만 줄 수 있습니다.")) };
	}
	if (!Inventory->RemoveItem(&Item, 1))
	{
		return { Missing };
	}

	FRootBond& Bond = FindOrAddBond(Resident);
	Bond.LastGiftDay = GetToday();
	Bond.GivenItems.AddUnique(&Item);
	AddPoints(Bond, GetGiftPoints(OutTaste));
	URootQuestComponent::Report(this, ERootQuestGoal::GiveGift, &Resident);
	if (OutTaste == ERootGiftTaste::Love)
	{
		URootQuestComponent::Report(this, ERootQuestGoal::GiveLovedGift, &Resident);
	}
	else if (OutTaste == ERootGiftTaste::Dislike)
	{
		URootAchievements::Report(*this, RootDeed::BadGift);
	}
	OnAffinityChanged.Broadcast();

	const FRootTalkLine* Line = Resident.GiftLines.Find(OutTaste);
	return { Line ? *Line : MakeNarration(LOCTEXT("Given", "선물을 받아 주었습니다.")) };
}

void URootAffinityComponent::RestoreState(const FRootAffinityState& SavedState)
{
	State = SavedState;
	State.Bonds.RemoveAll([](const FRootBond& Bond) { return !Bond.Resident; });
	for (FRootBond& Bond : State.Bonds)
	{
		Bond.GivenItems.Remove(nullptr);
	}
	OnAffinityChanged.Broadcast();
}

#undef LOCTEXT_NAMESPACE
