#include "Festival/RootFestivalStall.h"

#include "Audio/RootAudioSubsystem.h"
#include "Building/RootBuildableData.h"
#include "Combat/RootHealthComponent.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Player/RootCharacter.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootFestivalStall"

ARootFestivalStall::ARootFestivalStall()
{
	bRepeatable = true;
}

void ARootFestivalStall::BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor)
{
	// 산 뒤의 알림은 이 창에 가리므로 창 안에 보여 주고, 창을 새로 열면 지움
	if (NoticeMenu != &Menu)
	{
		NoticeMenu = &Menu;
		Notice = FText::GetEmpty();
	}
	if (!Notice.IsEmpty())
	{
		Menu.AddText(Notice);
	}

	const int32 Coins = Visitor.GetPlayerState<ARootPlayerState>()->GetCoins();
	const auto Describe = [](int32 Price) { return FText::Format(LOCTEXT("Price", "{0} 코인"), FText::AsNumber(Price)); };

	Menu.AddHeader(LOCTEXT("Treats", "먹거리"));
	for (int32 Index = 0; Index < Treats.Num(); ++Index)
	{
		AddChoice(Menu, Visitor, Treats[Index].Name, Describe(Treats[Index].Price), Coins >= Treats[Index].Price,
			[this, Index](ARootCharacter& Buyer) { Eat(Buyer, Treats[Index]); }, Treats[Index].Description);
	}
	if (Decorations.IsEmpty())
	{
		return;
	}

	Menu.AddHeader(LOCTEXT("Decorations", "축제 날에만 파는 장식"));
	for (URootBuildableData* Decoration : Decorations)
	{
		if (Decoration)
		{
			AddChoice(Menu, Visitor, Decoration->DisplayName, Describe(Decoration->BuyPrice), Coins >= Decoration->BuyPrice,
				[this, WeakDecoration = TWeakObjectPtr<URootBuildableData>(Decoration)](ARootCharacter& Buyer)
				{
					if (WeakDecoration.IsValid())
					{
						BuyDecoration(Buyer, *WeakDecoration);
					}
				}, Decoration->Description, Decoration->Icon);
		}
	}
}

void ARootFestivalStall::Eat(ARootCharacter& Visitor, const FRootTreat& Treat)
{
	ARootPlayerState* RootPlayerState = Visitor.GetPlayerState<ARootPlayerState>();
	if (!RootPlayerState->SpendCoins(Treat.Price))
	{
		return;
	}

	Visitor.GetHealth()->Heal(Treat.HealAmount);
	RootPlayerState->GetBattery()->Charge(Treat.BatteryCharge);
	URootAudioSubsystem::Play(this, Treat.bDrink ? ERootSound::Sip : ERootSound::Bite, 0.8f, 0.05f);
	Notice = FText::Format(LOCTEXT("Tasty", "{0}|hpp(을,를) 맛있게 먹고 기운이 났습니다"), Treat.Name);
}

void ARootFestivalStall::BuyDecoration(ARootCharacter& Visitor, URootBuildableData& Decoration)
{
	ARootPlayerState* RootPlayerState = Visitor.GetPlayerState<ARootPlayerState>();
	if (RootPlayerState->SpendCoins(Decoration.BuyPrice))
	{
		RootPlayerState->AddFurniture(&Decoration, 1);
		URootAudioSubsystem::Play(this, ERootSound::Coin, 0.7f);
		Notice = FText::Format(LOCTEXT("Bought", "{0}|hpp(을,를) 샀습니다. 건축 메뉴에서 놓을 수 있습니다"), Decoration.DisplayName);
	}
}

#undef LOCTEXT_NAMESPACE
