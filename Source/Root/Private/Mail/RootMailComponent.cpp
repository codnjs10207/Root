#include "Mail/RootMailComponent.h"

#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Mail/RootLetterData.h"
#include "Resident/RootAffinityComponent.h"

URootMailComponent::URootMailComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

int32 URootMailComponent::GetProgress(const URootLetterData& Letter, const ARootGameState& GameState)
{
	switch (Letter.Trigger)
	{
	case ERootLetterTrigger::RestoredPower:
		return GameState.GetRestoredPowerIds().Num();
	case ERootLetterTrigger::SkyshipStage:
		return GameState.GetSkyshipStage();
	case ERootLetterTrigger::Exhibits:
		return GameState.GetExhibits().Num();
	case ERootLetterTrigger::KeeperStory:
		return GameState.GetAffinity()->IsKeeperStoryReady() ? 1 : 0;
	case ERootLetterTrigger::Friends:
		return GameState.GetAffinity()->CountFriends(FriendHearts);
	case ERootLetterTrigger::Festival:
		// 하늘선이 없어 광장에 갈 수 없으면 초대하지 않음
		return GameState.GetSkyshipStage() > 0 && RootFestival::GetUpcoming(GameState.GetCurrentDay()) == Letter.Festival ? 1 : 0;
	default:
		return GameState.GetCurrentDay();
	}
}

void URootMailComponent::Deliver()
{
	const ARootGameState* RootGameState = GetOwner<ARootGameState>();
	const int32 Today = RootGameState->GetCurrentDay();

	// 다 읽은 지난 초대장은 치워서 같은 축제가 돌아오면 다시 받게 함
	State.Letters.RemoveAll([Today](const FRootLetter& Letter)
	{
		return Letter.Data && Letter.Data->Trigger == ERootLetterTrigger::Festival && Letter.bRead
			&& (Letter.bGiftTaken || !Letter.Data->HasGift()) && Today - Letter.ArrivedDay > RootFestival::NoticeDays;
	});

	int32 Delivered = 0;
	for (URootLetterData* Letter : AllLetters)
	{
		const bool bArrived = State.Letters.ContainsByPredicate([Letter](const FRootLetter& Other) { return Other.Data == Letter; });
		if (Letter && !bArrived && Delivered < MaxDailyLetters && GetProgress(*Letter, *RootGameState) >= Letter->RequiredValue)
		{
			FRootLetter& NewLetter = State.Letters.AddDefaulted_GetRef();
			NewLetter.Data = Letter;
			NewLetter.ArrivedDay = Today;
			++Delivered;
		}
	}

	if (Delivered > 0)
	{
		State.bBirdWaiting = true;
		OnMailChanged.Broadcast();
	}
}

bool URootMailComponent::HasUnread() const
{
	return State.Letters.ContainsByPredicate([](const FRootLetter& Letter) { return !Letter.bRead; });
}

void URootMailComponent::DismissBird()
{
	if (State.bBirdWaiting)
	{
		State.bBirdWaiting = false;
		OnMailChanged.Broadcast();
	}
}

void URootMailComponent::MarkRead(int32 Index)
{
	if (State.Letters.IsValidIndex(Index) && !State.Letters[Index].bRead)
	{
		State.Letters[Index].bRead = true;
		OnMailChanged.Broadcast();
	}
}

bool URootMailComponent::TakeGift(int32 Index, ARootPlayerState& Player)
{
	if (!State.Letters.IsValidIndex(Index) || State.Letters[Index].bGiftTaken || !State.Letters[Index].Data)
	{
		return false;
	}

	// 일부만 들어가면 넣은 것을 되돌려 선물이 사라지지 않게 함
	const URootLetterData& Letter = *State.Letters[Index].Data;
	URootInventoryComponent* Inventory = Player.GetInventory();
	TArray<FRootItemStack> Added;
	for (const FRootItemStack& Stack : Letter.GiftItems)
	{
		const int32 Count = Inventory->AddItem(Stack.Item, Stack.Count);
		FRootItemStack& AddedStack = Added.Add_GetRef(Stack);
		AddedStack.Count = Count;
		if (Count < Stack.Count)
		{
			for (const FRootItemStack& Undo : Added)
			{
				if (Undo.Count > 0)
				{
					Inventory->RemoveItem(Undo.Item, Undo.Count);
				}
			}
			return false;
		}
	}

	Player.AddCoins(Letter.GiftCoins);
	State.Letters[Index].bGiftTaken = true;
	OnMailChanged.Broadcast();
	return true;
}

void URootMailComponent::RestoreState(const FRootMailState& SavedState)
{
	State = SavedState;
	State.Letters.RemoveAll([](const FRootLetter& Letter) { return !Letter.Data; });
	OnMailChanged.Broadcast();
}
