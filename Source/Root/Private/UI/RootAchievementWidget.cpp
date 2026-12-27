#include "UI/RootAchievementWidget.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Engine/Texture2D.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootAchievementWidget"

namespace
{
	constexpr float RootAchievementNoticeWidth = 376.0f;
	constexpr float RootAchievementNoticeIconSize = 78.0f;

	constexpr float RootAchievementNoticeTime = 4.0f;
	constexpr float RootAchievementArriveTime = 0.4f;
	constexpr float RootAchievementLeaveTime = 0.4f;
	constexpr double RootAchievementSlideDistance = 60.0;

	// 순간이동 직후처럼 화면이 잠깐 멈춰도 나타나는 과정이 건너뛰어지지 않게 하는 한도
	constexpr float RootAchievementMaxStep = 0.05f;

	// 도전과제가 생기기 전의 세이브를 이어 할 때처럼 한꺼번에 이보다 많이 이루면 한 번만 알림
	constexpr int32 RootAchievementMaxNotices = 3;
}

void URootAchievementWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Icon = URootUIStyle::CreateImage(*WidgetTree, nullptr, RootAchievementNoticeIconSize);
	DetailText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
	TitleText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 27);
	URootUIStyle::ApplyTitle(*TitleText);

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	Texts->AddChildToVerticalBox(DetailText);
	Texts->AddChildToVerticalBox(TitleText);

	UHorizontalBox* Content = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* IconSlot = Content->AddChildToHorizontalBox(Icon);
	IconSlot->SetPadding(FMargin(0.0f, 0.0f, 18.0f, 0.0f));
	IconSlot->SetVerticalAlignment(VAlign_Center);
	Content->AddChildToHorizontalBox(Texts)->SetVerticalAlignment(VAlign_Center);

	UBorder* Plate = WidgetTree->ConstructWidget<UBorder>();
	Plate->SetContent(Content);
	URootUIStyle::ApplyPlate(*Plate);
	Plate->SetPadding(FMargin(18.0f, 10.0f, 24.0f, 10.0f));

	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetMinDesiredWidth(RootAchievementNoticeWidth);
	Box->SetContent(Plate);
	WidgetTree->RootWidget = Box;

	SetVisibility(ESlateVisibility::Collapsed);
}

void URootAchievementWidget::Enqueue(const TArray<const FRootAchievement*>& Achievements)
{
	const URootAchievements& Subsystem = URootAchievements::Get(*this);
	if (Achievements.Num() > RootAchievementMaxNotices)
	{
		Queue.Add({ FText::Format(LOCTEXT("Many", "도전과제 {0}개 달성"), FText::AsNumber(Achievements.Num())),
			LOCTEXT("ManyDetail", "일지에서 볼 수 있습니다"), Subsystem.GetIcon(*Achievements.Last()) });
		return;
	}

	for (const FRootAchievement* Achievement : Achievements)
	{
		Queue.Add({ Achievement->Title, LOCTEXT("Unlocked", "도전과제 달성"), Subsystem.GetIcon(*Achievement) });
	}
}

bool URootAchievementWidget::IsWaiting() const
{
	return !Queue.IsEmpty() && GetVisibility() == ESlateVisibility::Collapsed;
}

void URootAchievementWidget::ShowNext()
{
	if (!IsWaiting())
	{
		return;
	}

	const FNotice Notice = Queue[0];
	Queue.RemoveAt(0);
	TitleText->SetText(Notice.Title);
	DetailText->SetText(Notice.Detail);
	UTexture2D* Texture = Notice.Icon.Get();
	URootUIStyle::SetImageRegion(*Icon, Texture, FBox2f(FVector2f::ZeroVector, FVector2f::One()), FVector2D(RootAchievementNoticeIconSize));

	ShownTime = 0.0f;
	ApplyTime();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	URootAudioSubsystem::Play(this, ERootSound::MemoryChime, 0.7f);
}

void URootAchievementWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ShownTime += FMath::Min(InDeltaTime, RootAchievementMaxStep);
	if (ShownTime >= RootAchievementNoticeTime)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	ApplyTime();
}

void URootAchievementWidget::ApplyTime()
{
	// 왼쪽에서 미끄러져 들어왔다가 같은 쪽으로 나감
	const float Arrival = 1.0f - FMath::Cube(1.0f - FMath::Clamp(ShownTime / RootAchievementArriveTime, 0.0f, 1.0f));
	const float Leaving = FMath::SmoothStep(RootAchievementNoticeTime - RootAchievementLeaveTime, RootAchievementNoticeTime, ShownTime);
	SetRenderOpacity(Arrival * (1.0f - Leaving));
	SetRenderTranslation(FVector2D(-RootAchievementSlideDistance * (1.0 - Arrival + Leaving), 0.0));
}

#undef LOCTEXT_NAMESPACE
