#include "Leisure/RootTreatCounter.h"

#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Leisure/RootSitComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootTreatCounter"

void ARootTreatCounter::Perform(ARootCharacter& Visitor)
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController()))
	{
		PlayerController->OpenMenu(ResultTitle, [WeakThis = TWeakObjectPtr<ARootTreatCounter>(this),
			WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor)](URootMenuWidget& Menu)
			{
				if (WeakThis.IsValid() && WeakVisitor.IsValid())
				{
					WeakThis->BuildMenu(Menu, *WeakVisitor);
				}
			});
	}
}

void ARootTreatCounter::BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor)
{
	const ARootPlayerState* RootPlayerState = Visitor.GetPlayerState<ARootPlayerState>();
	const bool bHolding = Visitor.GetSitting()->HasTreat();
	const bool bDrunkToday = RootPlayerState->GetLeisure()->HasDrunkToday();

	Menu.AddText(ResultText);
	if (bHolding)
	{
		Menu.AddText(FRootKeys::Describe(LOCTEXT("Holding", "손에 든 것을 먼저 드세요. 의자에 앉아 {Interact} 키를 누르면 됩니다.")));
	}
	else if (bDrunkToday && Treats.ContainsByPredicate([](const FRootTreat& Treat) { return Treat.Tea != ERootTea::None; }))
	{
		Menu.AddText(FText::Format(LOCTEXT("DrunkToday", "차는 하루에 한 잔만 마실 수 있습니다. ({0})"),
			RootPlayerState->GetLeisure()->DescribeTea()));
	}

	for (int32 Index = 0; Index < Treats.Num(); ++Index)
	{
		const FRootTreat& Treat = Treats[Index];
		const bool bAvailable = !bHolding && RootPlayerState->GetCoins() >= Treat.Price
			&& (Treat.Tea == ERootTea::None || !bDrunkToday);
		Menu.AddEntry(Treat.Name, FText::Format(LOCTEXT("Price", "{0} 코인"), FText::AsNumber(Treat.Price)), bAvailable,
			[WeakThis = TWeakObjectPtr<ARootTreatCounter>(this), WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor), Index]()
			{
				if (WeakThis.IsValid() && WeakVisitor.IsValid())
				{
					WeakThis->Buy(*WeakVisitor, WeakThis->Treats[Index]);
				}
			}, Treat.Description);
	}
}

void ARootTreatCounter::Buy(ARootCharacter& Visitor, const FRootTreat& Treat)
{
	if (!Visitor.GetPlayerState<ARootPlayerState>()->SpendCoins(Treat.Price))
	{
		return;
	}

	Visitor.GetSitting()->HoldTreat(Treat);
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController()))
	{
		PlayerController->CloseModal();
	}
	ARootPlayerController::ShowMessageTo(&Visitor, LOCTEXT("TakeSeat", "빈자리에 앉아서 드세요"));
}

#undef LOCTEXT_NAMESPACE
