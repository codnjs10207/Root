#include "Festival/RootWishTable.h"

#include "Achievement/RootAchievements.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Festival/RootLanternFlock.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Resident/RootAffinityComponent.h"
#include "Resident/RootResidentData.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootWishTable"

namespace
{
	// 등이 떠나는 자리. 플레이어 앞의 가슴 높이
	constexpr double RootWishDistance = 70.0;
	constexpr double RootWishHeight = 20.0;
}

void ARootWishTable::BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor)
{
	for (int32 Index = 0; Index < Wishes.Num(); ++Index)
	{
		AddChoice(Menu, Visitor, Wishes[Index].Name, LOCTEXT("Release", "등에 적기"), IsAvailable(Visitor),
			[this, Index](ARootCharacter& Chooser)
			{
				CloseMenuThen(Chooser, [this, Index](ARootCharacter& Wisher) { MakeWish(Wisher, Index); });
			}, Wishes[Index].Description);
	}
}

void ARootWishTable::MakeWish(ARootCharacter& Visitor, int32 Index)
{
	if (!Wishes.IsValidIndex(Index) || !IsAvailable(Visitor))
	{
		return;
	}

	const FRootWish& Wish = Wishes[Index];
	if (TActorIterator<ARootLanternFlock> Flock(GetWorld()); Flock)
	{
		Flock->Release(Visitor.GetActorLocation() + Visitor.GetActorForwardVector() * RootWishDistance + FVector(0.0, 0.0, RootWishHeight),
			Wish.Lantern);
	}
	if (const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>(); RootGameState && Wish.BondPoints > 0)
	{
		for (const URootResidentData* Resident : RootGameState->GetAffinity()->GetResidents())
		{
			RootGameState->GetAffinity()->Befriend(*Resident, Wish.BondPoints);
		}
	}

	URootAchievements::Report(*this, RootDeed::Wish);
	RewardItems = Wish.Items;
	Finish(Visitor, Wish.Result);
}

#undef LOCTEXT_NAMESPACE
