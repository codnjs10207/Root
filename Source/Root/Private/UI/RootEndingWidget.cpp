#include "UI/RootEndingWidget.h"

#include "Components/Button.h"
#include "Player/RootPlayerController.h"

void URootEndingWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	ContinueButton->OnClicked.AddDynamic(this, &URootEndingWidget::HandleContinueClicked);
}

void URootEndingWidget::HandleContinueClicked()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
	{
		PlayerController->CloseModal();
	}
}
