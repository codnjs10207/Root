#include "Leisure/RootCardTable.h"

#include "Achievement/RootAchievements.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootCardTable"

void ARootCardTable::Perform(ARootCharacter& Visitor)
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController());
	if (!PlayerController)
	{
		return;
	}

	Shuffled = CardCoins;
	for (int32 Index = Shuffled.Num() - 1; Index > 0; --Index)
	{
		Shuffled.Swap(Index, FMath::RandRange(0, Index));
	}

	PlayerController->OpenMenu(ResultTitle, [WeakThis = TWeakObjectPtr<ARootCardTable>(this),
		WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor)](URootMenuWidget& Menu)
		{
			if (!WeakThis.IsValid() || !WeakVisitor.IsValid())
			{
				return;
			}

			Menu.AddText(WeakThis->ResultText);
			const FText Names[] = {LOCTEXT("Left", "왼쪽 카드"), LOCTEXT("Middle", "가운데 카드"), LOCTEXT("Right", "오른쪽 카드")};
			for (int32 Index = 0; Index < FMath::Min<int32>(UE_ARRAY_COUNT(Names), WeakThis->Shuffled.Num()); ++Index)
			{
				Menu.AddEntry(Names[Index], LOCTEXT("Pick", "뒤집기"), WeakThis->IsAvailable(*WeakVisitor), [WeakThis, WeakVisitor, Index]()
					{
						if (WeakThis.IsValid() && WeakVisitor.IsValid())
						{
							WeakThis->Draw(*WeakVisitor, Index);
						}
					});
			}
		});
}

void ARootCardTable::Draw(ARootCharacter& Visitor, int32 Index)
{
	const auto Describe = [](int32 Coins)
	{
		return Coins > 0 ? FText::Format(LOCTEXT("Coins", "{0} 코인"), FText::AsNumber(Coins)) : LOCTEXT("Joker", "꽝");
	};

	TArray<FText> Others;
	for (int32 Other = 0; Other < Shuffled.Num(); ++Other)
	{
		if (Other != Index)
		{
			Others.Add(Describe(Shuffled[Other]));
		}
	}
	const int32 Coins = Shuffled[Index];
	if (Coins == 0)
	{
		URootAchievements::Report(*this, RootDeed::DrawJoker);
	}
	Finish(Visitor, FText::Format(LOCTEXT("Result", "뽑은 카드는 {0}!\n나머지 카드는 {1}이었습니다.\n카드는 내일 다시 섞습니다."), Describe(Coins),
		FText::Join(LOCTEXT("And", ", "), Others)), Coins);
}

#undef LOCTEXT_NAMESPACE
