#include "UI/RootBannerWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/TextBlock.h"
#include "Engine/Texture2D.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootBannerWidget"

namespace
{
	const FVector2D RootBannerSize(1080.0, 200.0);
	constexpr double RootBannerGearSize = 138.0;
	constexpr double RootBannerSparkSize = 40.0;
	constexpr int32 RootBannerSparkCount = 26;

	constexpr float RootBannerTime = 3.15f;
	constexpr float RootBannerLeaveTime = 0.4f;
	constexpr float RootBannerUnrollTime = 0.32f;

	// 톱니바퀴가 가운데에서 띠의 양 끝으로 굴러가는 거리
	constexpr double RootGearStart = 90.0;
	constexpr double RootGearTravel = 327.0;

	// 순간이동 직후처럼 화면이 잠깐 멈춰도 펼쳐지는 과정이 건너뛰어지지 않게 하는 한도
	constexpr float RootBannerMaxStep = 0.05f;

	float RootBannerEaseOut(float Progress)
	{
		return 1.0f - FMath::Cube(1.0f - FMath::Clamp(Progress, 0.0f, 1.0f));
	}
}

URootBannerWidget::URootBannerWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> BandFinder(TEXT("/Game/Root/Art/UI/T_UI_BannerBand"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> GearFinder(TEXT("/Game/Root/Art/UI/T_UI_BannerGear"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> SparkFinder(TEXT("/Game/Root/Art/UI/T_UI_Spark"));
	BandTexture = BandFinder.Object;
	GearTexture = GearFinder.Object;
	SparkTexture = SparkFinder.Object;
}

void URootBannerWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UOverlay* Layers = WidgetTree->ConstructWidget<UOverlay>();
	WidgetTree->RootWidget = Layers;
	Band = AddImage(*Layers, BandTexture, RootBannerSize);
	LeftGear = AddImage(*Layers, GearTexture, FVector2D(RootBannerGearSize));
	RightGear = AddImage(*Layers, GearTexture, FVector2D(RootBannerGearSize));
	for (int32 Index = 0; Index < RootBannerSparkCount; ++Index)
	{
		SparkImages.Add(AddImage(*Layers, SparkTexture, FVector2D(RootBannerSparkSize)));
	}

	KindText = AddText(*Layers, 19);
	URootUIStyle::ApplyTitle(*KindText);
	TitleText = AddText(*Layers, 37);
	URootUIStyle::ApplyTitle(*TitleText);
	TitleText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));
	DetailText = AddText(*Layers, 20);
	DetailText->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(FColor(255, 221, 140))));

	SetVisibility(ESlateVisibility::Collapsed);
}

UImage* URootBannerWidget::AddImage(UOverlay& Layers, UTexture2D* Texture, const FVector2D& Size) const
{
	UImage* Image = URootUIStyle::CreateImage(*WidgetTree, Texture, 1.0f);
	URootUIStyle::SetImageSize(*Image, Size);
	UOverlaySlot* ImageSlot = Layers.AddChildToOverlay(Image);
	ImageSlot->SetHorizontalAlignment(HAlign_Center);
	ImageSlot->SetVerticalAlignment(VAlign_Center);
	return Image;
}

UTextBlock* URootBannerWidget::AddText(UOverlay& Layers, int32 FontSize) const
{
	UTextBlock* Text = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), FontSize);
	Text->SetShadowOffset(FVector2D(2.0));
	Text->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
	UOverlaySlot* TextSlot = Layers.AddChildToOverlay(Text);
	TextSlot->SetHorizontalAlignment(HAlign_Center);
	TextSlot->SetVerticalAlignment(VAlign_Center);
	return Text;
}

void URootBannerWidget::Enqueue(ERootBanner Kind, const FText& Title, const FText& Detail)
{
	Queue.Add({ Kind, Title, Detail });
}

bool URootBannerWidget::IsWaiting() const
{
	return !Queue.IsEmpty() && GetVisibility() == ESlateVisibility::Collapsed;
}

void URootBannerWidget::ShowNext()
{
	if (!IsWaiting())
	{
		return;
	}

	const FBanner Banner = Queue[0];
	Queue.RemoveAt(0);
	const bool bLevelUp = Banner.Kind == ERootBanner::LevelUp;
	KindText->SetText(bLevelUp ? LOCTEXT("LevelUp", "레벨 업") : LOCTEXT("QuestDone", "퀘스트 완료"));
	TitleText->SetText(Banner.Title);
	DetailText->SetText(Banner.Detail);

	Sparks.Reset();
	for (int32 Index = 0; Index < RootBannerSparkCount; ++Index)
	{
		FSpark& Spark = Sparks.AddDefaulted_GetRef();
		Spark.Start = FVector2D(FMath::FRandRange(-450.0, 450.0), FMath::FRandRange(-69.0, 69.0));
		Spark.Delay = FMath::FRandRange(0.2f, 1.0f);
		Spark.Size = FMath::FRandRange(0.35f, 1.0f);
	}

	ShownTime = 0.0f;
	ApplyTime();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	URootAudioSubsystem::Play(this, bLevelUp ? ERootSound::LevelUp : ERootSound::QuestDone, 0.9f);
}

void URootBannerWidget::SetPaused(bool bPaused)
{
	// 감춘 위젯은 NativeTick이 불리지 않아 ShownTime도 멈춤
	if (GetVisibility() != ESlateVisibility::Collapsed)
	{
		SetVisibility(bPaused ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	}
}

void URootBannerWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	ShownTime += FMath::Min(InDeltaTime, RootBannerMaxStep);
	if (ShownTime >= RootBannerTime)
	{
		SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	ApplyTime();
}

void URootBannerWidget::ApplyTime()
{
	const float Leaving = FMath::SmoothStep(RootBannerTime - RootBannerLeaveTime, RootBannerTime, ShownTime);
	SetRenderOpacity(1.0f - Leaving);
	SetRenderTranslation(FVector2D(0.0, -15.0 * Leaving));

	const float Unrolled = RootBannerEaseOut(ShownTime / RootBannerUnrollTime);
	Band->SetRenderScale(FVector2D(FMath::Lerp(0.15f, 1.0f, Unrolled), 1.0f));
	Band->SetRenderOpacity(FMath::Min(ShownTime / 0.12f, 1.0f));

	// 빠르게 굴러 나온 뒤에는 천천히 돎. 양쪽이 서로 반대로 돌아감
	const float Spin = ShownTime * 70.0f + 260.0f * RootBannerEaseOut(ShownTime / 0.9f);
	const double GearDistance = RootGearStart + RootGearTravel * Unrolled;
	const FVector2D GearScale(FMath::Max(RootBannerEaseOut((ShownTime - 0.05f) / 0.35f), 0.01f));
	LeftGear->SetRenderTranslation(FVector2D(-GearDistance, 0.0));
	LeftGear->SetRenderTransformAngle(-Spin);
	LeftGear->SetRenderScale(GearScale);
	RightGear->SetRenderTranslation(FVector2D(GearDistance, 0.0));
	RightGear->SetRenderTransformAngle(Spin);
	RightGear->SetRenderScale(GearScale);

	for (int32 Index = 0; Index < SparkImages.Num(); ++Index)
	{
		const FSpark& Spark = Sparks[Index];
		const float Progress = FMath::Clamp((ShownTime - Spark.Delay) / 0.9f, 0.0f, 1.0f);
		const float Twinkle = FMath::Sin(Progress * UE_PI);
		SparkImages[Index]->SetRenderOpacity(Twinkle * 0.9f);
		SparkImages[Index]->SetRenderScale(FVector2D(FMath::Max(Spark.Size * Twinkle, 0.01f)));
		SparkImages[Index]->SetRenderTranslation(FVector2D(Spark.Start.X * (1.0 + 0.25 * Progress), Spark.Start.Y - 51.0 * Progress));
	}

	const float KindShown = RootBannerEaseOut((ShownTime - 0.18f) / 0.25f);
	KindText->SetRenderTranslation(FVector2D(0.0, -50.0));
	KindText->SetRenderOpacity(KindShown);
	TitleText->SetRenderTranslation(FVector2D(0.0, -2.0));
	TitleText->SetRenderScale(FVector2D(1.0f + 0.22f * (1.0f - KindShown)));
	TitleText->SetRenderOpacity(KindShown);
	const float DetailShown = RootBannerEaseOut((ShownTime - 0.45f) / 0.25f);
	DetailText->SetRenderTranslation(FVector2D(0.0, 51.0 + 12.0 * (1.0f - DetailShown)));
	DetailText->SetRenderOpacity(DetailShown);
}

#undef LOCTEXT_NAMESPACE
