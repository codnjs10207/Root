#include "Festival/RootHarvestContest.h"

#include "Achievement/RootAchievements.h"
#include "Building/RootBuildableData.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/World.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Player/RootCharacter.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootHarvestContest"

void ARootHarvestContest::Perform(ARootCharacter& Visitor)
{
	Entries.Reset();
	Super::Perform(Visitor);
}

int32 ARootHarvestContest::GetScore() const
{
	int32 Value = 0;
	for (const FRootItemStack& Entry : Entries)
	{
		Value += Entry.Item->SellPrice * Entry.Count;
	}
	return FMath::RoundToInt32(Value * (1.0f + VarietyBonus * FMath::Max(Entries.Num() - 1, 0)));
}

void ARootHarvestContest::BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor)
{
	TArray<URootItemData*> Crops;
	const URootInventoryComponent* Inventory = Visitor.GetPlayerState<ARootPlayerState>()->GetInventory();
	for (const FRootItemStack& Stack : Inventory->GetSlots())
	{
		if (!Stack.IsEmpty() && Stack.Item->ItemType == ERootItemType::Crop)
		{
			Crops.AddUnique(Stack.Item);
		}
	}
	if (Crops.IsEmpty())
	{
		Menu.AddText(LOCTEXT("NoCrops", "가방에 작물이 없습니다. 수확한 작물을 가져오세요."));
		return;
	}

	Menu.AddHeader(FText::Format(LOCTEXT("Chosen", "심사대에 올린 작물 {0} / {1}종류"), FText::AsNumber(Entries.Num()), FText::AsNumber(MaxKinds)));
	for (URootItemData* Crop : Crops)
	{
		const FRootItemStack* Entry = Entries.FindByPredicate([Crop](const FRootItemStack& Other) { return Other.Item == Crop; });
		const int32 Count = FMath::Min(Inventory->GetItemCount(Crop), MaxCount);
		AddChoice(Menu, Visitor, Crop->DisplayName,
			FText::Format(Entry ? LOCTEXT("TakeBack", "{0}개 올림  내리기") : LOCTEXT("Put", "{0}개 올리기"), FText::AsNumber(Count)),
			Entry || Entries.Num() < MaxKinds,
			[this, WeakCrop = TWeakObjectPtr<URootItemData>(Crop)](ARootCharacter& Chooser)
			{
				if (WeakCrop.IsValid())
				{
					Toggle(Chooser, *WeakCrop);
				}
			}, FText::GetEmpty(), Crop->Icon);
	}
	AddChoice(Menu, Visitor, LOCTEXT("Judge", "심사 받기"), FText::Format(LOCTEXT("Score", "예상 {0}점"), FText::AsNumber(GetScore())),
		!Entries.IsEmpty() && IsAvailable(Visitor), [this](ARootCharacter& Chooser) { Judge(Chooser); },
		LOCTEXT("JudgeHint", "낸 작물은 축제 수프가 되어 돌아오지 않습니다."));
}

void ARootHarvestContest::Toggle(ARootCharacter& Visitor, URootItemData& Crop)
{
	if (Entries.RemoveAll([&Crop](const FRootItemStack& Entry) { return Entry.Item == &Crop; }) > 0 || Entries.Num() >= MaxKinds)
	{
		return;
	}

	FRootItemStack& Entry = Entries.AddDefaulted_GetRef();
	Entry.Item = &Crop;
	Entry.Count = FMath::Min(Visitor.GetPlayerState<ARootPlayerState>()->GetInventory()->GetItemCount(&Crop), MaxCount);
}

void ARootHarvestContest::Judge(ARootCharacter& Visitor)
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState || Entries.IsEmpty() || !IsAvailable(Visitor))
	{
		return;
	}

	struct FResult
	{
		FText Name;
		int32 Score = 0;
		bool bOwn = false;
	};
	TArray<FResult> Results;
	Results.Add({LOCTEXT("OwnEntry", "내 농장의 작물"), GetScore(), true});

	// 저장을 다시 불러와도 주민의 점수가 바뀌지 않게 날짜로 정함
	const uint32 Seed = HashCombine(GetTypeHash(RootGameState->GetWorldSeed()), GetTypeHash(RootGameState->GetCurrentDay()));
	FRandomStream Random(static_cast<int32>(Seed));
	for (const FRootContestRival& Rival : Rivals)
	{
		Results.Add({Rival.Name, Random.RandRange(Rival.Score.X, FMath::Max(Rival.Score.X, Rival.Score.Y)), false});
	}
	// 점수가 같으면 플레이어를 앞에 둠
	Results.StableSort([](const FResult& A, const FResult& B) { return A.Score > B.Score; });

	ARootPlayerState* RootPlayerState = Visitor.GetPlayerState<ARootPlayerState>();
	for (const FRootItemStack& Entry : Entries)
	{
		RootPlayerState->GetInventory()->RemoveItem(Entry.Item, Entry.Count);
	}
	Entries.Reset();

	const int32 Place = Results.IndexOfByPredicate([](const FResult& Result) { return Result.bOwn; });
	const int32 Coins = RankCoins.IsValidIndex(Place) ? RankCoins[Place] : 0;
	if (Place == 0)
	{
		URootAchievements::Report(*this, RootDeed::ContestWin);
	}
	TArray<FText> Rows;
	for (int32 Index = 0; Index < Results.Num(); ++Index)
	{
		Rows.Add(FText::Format(LOCTEXT("Row", "{0}등  {1}  {2}점"), FText::AsNumber(Index + 1), Results[Index].Name,
			FText::AsNumber(Results[Index].Score)));
	}
	Rows.Add(FText::Format(LOCTEXT("Prize", "\n상금으로 {0} 코인을 받았습니다."), FText::AsNumber(Coins)));
	if (Place == 0 && Trophy)
	{
		RootPlayerState->AddFurniture(Trophy, 1);
		Rows.Add(FText::Format(LOCTEXT("Trophy", "1등 상품으로 {0}|hpp(을,를) 받았습니다. 건축 메뉴에서 놓을 수 있습니다."), Trophy->DisplayName));
	}
	Finish(Visitor, FText::Join(FText::FromString(TEXT("\n")), Rows), Coins);
}

#undef LOCTEXT_NAMESPACE
