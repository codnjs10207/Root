#include "UI/RootEndingWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Player/RootPlayerController.h"
#include "UI/RootUIStyle.h"

void URootEndingWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	ContinueButton->OnClicked.AddDynamic(this, &URootEndingWidget::HandleContinueClicked);

	URootUIStyle::ApplyFonts(*WidgetTree);
	URootUIStyle::ApplyButton(*ContinueButton);
	if (UCanvasPanel* Canvas = Cast<UCanvasPanel>(ContinueButton->GetParent()))
	{
		URootUIStyle::AddStoryWindow(*WidgetTree, *Canvas);
	}
}

void URootEndingWidget::HandleContinueClicked()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
	{
		PlayerController->CloseModal();
	}
}
