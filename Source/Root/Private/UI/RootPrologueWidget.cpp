#include "UI/RootPrologueWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "Player/RootPlayerController.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootPrologueWidget"

URootPrologueWidget::URootPrologueWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	Pages = {
		LOCTEXT("Page1", "세상을 정화하던 초거대 로봇, 거신들이 하나둘 멈춰 섰습니다.\n몸속에 둥지를 튼 기생충들이 동력선을 모두 끊어 버렸기 때문입니다."),
		LOCTEXT("Page2", "중앙 관제소는 거신을 고칠 기계 인형들을 보냈습니다.\n당신은 이 거신을 고칠 수 있는 마지막 관리자입니다."),
		LOCTEXT("Page3", "낡은 비행선이 구름 바다를 뚫고 거신의 머리 위에 도착했습니다.\n비행선은 보급 상자 하나만 남기고 떠났습니다."),
		LOCTEXT("Page4", "텅 빈 회로판 위에 첫 톱니바퀴 씨앗을 심으세요.\n힘을 모아 거신의 몸속으로 들어가 끊어진 동력선을 이어야 합니다.")
	};
}

void URootPrologueWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	NextButton->OnClicked.AddDynamic(this, &URootPrologueWidget::HandleNextClicked);

	URootUIStyle::ApplyFonts(*WidgetTree);
	URootUIStyle::ApplyButton(*NextButton);
	StoryText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));
	if (UCanvasPanel* Canvas = Cast<UCanvasPanel>(NextButton->GetParent()))
	{
		URootUIStyle::AddStoryWindow(*WidgetTree, *Canvas);
	}
	if (Pages.IsValidIndex(0))
	{
		StoryText->SetText(Pages[0]);
	}
}

void URootPrologueWidget::ShowPage(int32 NewPageIndex)
{
	PageIndex = NewPageIndex;
	if (Pages.IsValidIndex(PageIndex))
	{
		StoryText->SetText(Pages[PageIndex]);
	}
	else if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
	{
		PlayerController->PlayLanding();
	}
}

void URootPrologueWidget::HandleNextClicked()
{
	ShowPage(PageIndex + 1);
}

#undef LOCTEXT_NAMESPACE
