#include "Festival/RootFestivalSpot.h"

#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "TimerManager.h"
#include "UI/RootMenuWidget.h"

void ARootFestivalSpot::Perform(ARootCharacter& Visitor)
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController()))
	{
		PlayerController->OpenMenu(MenuTitle, [WeakThis = TWeakObjectPtr<ARootFestivalSpot>(this),
			WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor)](URootMenuWidget& Menu)
			{
				if (WeakThis.IsValid() && WeakVisitor.IsValid())
				{
					Menu.AddText(WeakThis->IntroText);
					WeakThis->BuildMenu(Menu, *WeakVisitor);
				}
			});
	}
}

void ARootFestivalSpot::AddChoice(URootMenuWidget& Menu, ARootCharacter& Visitor, const FText& Name, const FText& Detail, bool bAvailable,
	TFunction<void(ARootCharacter&)> OnChosen, const FText& Description, UTexture2D* Icon)
{
	Menu.AddEntry(Name, Detail, bAvailable, [WeakThis = TWeakObjectPtr<ARootFestivalSpot>(this),
		WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor), OnChosen = MoveTemp(OnChosen)]()
		{
			if (WeakThis.IsValid() && WeakVisitor.IsValid())
			{
				OnChosen(*WeakVisitor);
			}
		}, Description, Icon);
}

void ARootFestivalSpot::CloseMenuThen(ARootCharacter& Visitor, TFunction<void(ARootCharacter&)> Action)
{
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this,
		[WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor), Action = MoveTemp(Action)]()
		{
			ARootPlayerController* PlayerController =
				WeakVisitor.IsValid() ? Cast<ARootPlayerController>(WeakVisitor->GetController()) : nullptr;
			if (PlayerController)
			{
				PlayerController->CloseModal();
				Action(*WeakVisitor);
			}
		}));
}
