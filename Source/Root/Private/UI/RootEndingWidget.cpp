#include "UI/RootEndingWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "Player/RootPlayerController.h"
#include "UI/RootUIStyle.h"

void URootEndingWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	ContinueButton->OnClicked.AddDynamic(this, &URootEndingWidget::HandleContinueClicked);

	URootUIStyle::ApplyFonts(*WidgetTree);

	// 위젯 블루프린트에서 이름을 따로 짓지 않은 제목
	if (UTextBlock* Title = WidgetTree->FindWidget<UTextBlock>(TEXT("TextBlock_104")))
	{
		URootUIStyle::ApplyTitle(*Title);
	}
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
