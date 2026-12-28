#include "UI/RootHudWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Building/RootBuildComponent.h"
#include "Combat/RootBoilerBoss.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootSleepComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/RootInteractionComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Memory/RootMemoryComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootGuideComponent.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootAchievementWidget.h"
#include "UI/RootBannerWidget.h"
#include "UI/RootPlaceWidget.h"
#include "UI/RootQuestTrackerWidget.h"
#include "UI/RootStatusWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootHudWidget"

namespace
{
	// 알림이 사라지기 전 서서히 투명해지는 시간(초)
	constexpr float RootMessageFadeTime = 0.5f;

	// 1인칭에서 겨누는 점의 크기
	constexpr float RootAimDotSize = 8.0f;

	const FVector2D RootStatusPosition(18.0, 14.0);
	const FVector2D RootStatusSize(400.0, 270.0);

	// 장소 이름의 높이. 보스의 내구도와 알림보다 아래이고, 첫걸음 안내가 있으면 그 아래로 내림
	constexpr double RootPlaceTop = 196.0;
	constexpr double RootGuidePlaceTop = 352.0;

	// 배너의 높이. 장소 이름과 같은 까닭으로 첫걸음 안내가 있으면 내림
	constexpr double RootBannerTop = 248.0;
	constexpr double RootGuideBannerTop = 340.0;

	// 왼쪽 아래에 있는 미니맵의 위
	const FVector2D RootAchievementOffset(36.0, -424.0);

	constexpr float RootMessageSlideTime = 0.2f;
	constexpr double RootMessageSlideDistance = 24.0;
	constexpr float RootPromptRise = 12.0f;

	constexpr float RootCoinRollTime = 0.65f;
	constexpr float RootCoinDeltaTime = 1.5f;
	constexpr float RootCoinDeltaFadeTime = 0.4f;
	constexpr double RootCoinDeltaGap = 14.0;

	// 이보다 적게 벌면 짤랑이는 소리를 더하지 않음
	constexpr int32 RootCoinRollSoundAmount = 10;

	float RootHudEaseOut(float Progress)
	{
		return 1.0f - FMath::Cube(1.0f - FMath::Clamp(Progress, 0.0f, 1.0f));
	}
}

void URootHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	ApplyStyle();
	CreateStatusPanel();
	CreateCoinDelta();
	CreateQuestTracker();
	CreateBossPanel();
	CreatePlacePanel();
	CreateBannerPanel();
	CreateAchievementPanel();
	CreateAimDot();

	UpdateKeys();
	FRootKeys::OnChanged().AddUObject(this, &URootHudWidget::UpdateKeys);
}

void URootHudWidget::NativeConstruct()
{
	Super::NativeConstruct();

	URootUIStyle::GetPlate(*PromptText).SetVisibility(ESlateVisibility::Collapsed);
	URootUIStyle::GetPlate(*MessageText).SetVisibility(ESlateVisibility::Collapsed);

	if (ARootGameState* RootGameState = GetRootGameState())
	{
		RootGameState->OnWeatherChanged.AddUniqueDynamic(this, &URootHudWidget::HandleWeatherChanged);
		HandleWeatherChanged(RootGameState->GetCurrentWeather());

		RootGameState->GetQuests()->OnQuestChanged.RemoveAll(this);
		RootGameState->GetQuests()->OnQuestChanged.AddUObject(this, &URootHudWidget::UpdateQuest);
		RootGameState->GetGuide()->OnGuideChanged.RemoveAll(this);
		RootGameState->GetGuide()->OnGuideChanged.AddUObject(this, &URootHudWidget::UpdateQuest);
		RootGameState->GetMemories()->OnMemoriesChanged.RemoveAll(this);
		RootGameState->GetMemories()->OnMemoriesChanged.AddUObject(this, &URootHudWidget::UpdateQuest);
		UpdateQuest();
	}

	if (ARootPlayerState* RootPlayerState = GetRootPlayerState())
	{
		RootPlayerState->GetInventory()->OnInventoryChanged.AddUniqueDynamic(this, &URootHudWidget::HandleInventoryChanged);
		RootPlayerState->OnCoinsChanged.AddUniqueDynamic(this, &URootHudWidget::HandleCoinsChanged);
		RootPlayerState->OnCoinsMoved.RemoveAll(this);
		RootPlayerState->OnCoinsMoved.AddUObject(this, &URootHudWidget::HandleCoinsMoved);
		HandleCoinsChanged(RootPlayerState->GetCoins());
	}
	HandleInventoryChanged();
}

void URootHudWidget::NativeDestruct()
{
	if (ARootGameState* RootGameState = GetRootGameState())
	{
		RootGameState->OnWeatherChanged.RemoveDynamic(this, &URootHudWidget::HandleWeatherChanged);
		RootGameState->GetQuests()->OnQuestChanged.RemoveAll(this);
		RootGameState->GetGuide()->OnGuideChanged.RemoveAll(this);
		RootGameState->GetMemories()->OnMemoriesChanged.RemoveAll(this);
	}

	if (ARootPlayerState* RootPlayerState = GetRootPlayerState())
	{
		RootPlayerState->GetInventory()->OnInventoryChanged.RemoveDynamic(this, &URootHudWidget::HandleInventoryChanged);
		RootPlayerState->OnCoinsChanged.RemoveDynamic(this, &URootHudWidget::HandleCoinsChanged);
		RootPlayerState->OnCoinsMoved.RemoveAll(this);
	}

	Super::NativeDestruct();
}

void URootHudWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	UpdatePrompt();
	UpdateMessage(InDeltaTime);
	UpdateBoss();
	UpdateBanner();
	if (AchievementWidget && AchievementWidget->IsWaiting() && CanShowNotice())
	{
		AchievementWidget->ShowNext();
	}
	UpdateCoins(InDeltaTime);
	UpdateAimDot();
}

void URootHudWidget::CreateAimDot()
{
	UCanvasPanel* Canvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Canvas)
	{
		return;
	}

	AimDot = WidgetTree->ConstructWidget<UImage>();
	AimDot->SetBrush(FSlateRoundedBoxBrush(FLinearColor::White, RootAimDotSize * 0.5f, FLinearColor(0.0f, 0.0f, 0.0f, 0.6f), 1.0f));
	AimDot->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* DotSlot = Canvas->AddChildToCanvas(AimDot);
	DotSlot->SetAnchors(FAnchors(0.5f));
	DotSlot->SetAlignment(FVector2D(0.5));
	DotSlot->SetPosition(FVector2D::ZeroVector);
	DotSlot->SetSize(FVector2D(RootAimDotSize));
}

void URootHudWidget::UpdateAimDot()
{
	const ARootCharacter* RootCharacter = Cast<ARootCharacter>(GetOwningPlayerPawn());
	if (!AimDot || !RootCharacter)
	{
		return;
	}

	// 상호작용할 것을 보고 있으면 노랗게 바뀜
	const bool bShown = RootCharacter->IsFirstPerson() && RootCharacter->InputEnabled() && !RootCharacter->GetBuild()->IsBuilding();
	URootUIMotion::Show(*AimDot, bShown);
	AimDot->SetColorAndOpacity(RootCharacter->GetInteraction()->GetFocusedActor() ? URootUIStyle::GetTitleColor() : FLinearColor::White);
}

void URootHudWidget::ShowMessage(const FText& Message)
{
	// 떠 있는 알림이 바뀔 때는 제자리에서 글만 바꿈. 수확처럼 잇달아 뜨는 알림이 시끄럽지 않게 함
	if (MessageTimeLeft <= 0.0f)
	{
		MessageAge = 0.0f;
		URootAudioSubsystem::Play(this, ERootSound::Notice, 0.6f);
	}
	MessageText->SetText(Message);

	UWidget& MessagePlate = URootUIStyle::GetPlate(*MessageText);
	URootUIMotion::Play(MessagePlate, ERootMotion::Pop, MessageTimeLeft > 0.0f ? 0.04f : 0.08f);
	MessagePlate.SetVisibility(ESlateVisibility::HitTestInvisible);
	MessageTimeLeft = MessageDuration;
}

void URootHudWidget::ShowPlace(const FText& PlaceName)
{
	UCanvasPanelSlot* PlaceSlot = PlaceWidget ? Cast<UCanvasPanelSlot>(PlaceWidget->Slot) : nullptr;
	if (!PlaceSlot)
	{
		return;
	}

	const ARootGameState* RootGameState = GetRootGameState();
	const bool bGuiding = RootGameState && !RootGameState->GetGuide()->IsFinished();
	PlaceSlot->SetPosition(FVector2D(0.0, bGuiding ? RootGuidePlaceTop : RootPlaceTop));
	PlaceWidget->ShowPlace(PlaceName);
}

ARootGameState* URootHudWidget::GetRootGameState() const
{
	const UWorld* World = GetWorld();
	return World ? World->GetGameState<ARootGameState>() : nullptr;
}

ARootPlayerState* URootHudWidget::GetRootPlayerState() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	return PlayerController ? PlayerController->GetPlayerState<ARootPlayerState>() : nullptr;
}

void URootHudWidget::ApplyStyle()
{
	URootUIStyle::ApplyFonts(*WidgetTree);
	for (UTextBlock* Text : { SeedText.Get(), PromptText.Get(), MessageText.Get(), CoinText.Get() })
	{
		Text->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));
	}

	URootUIStyle::WrapInPlate(*WidgetTree, *CoinText);
	URootUIStyle::WrapInPlate(*WidgetTree, *SeedText);
	URootUIStyle::WrapInPlate(*WidgetTree, *PromptText);
	URootUIStyle::WrapInPlate(*WidgetTree, *MessageText);
}

void URootHudWidget::CreateStatusPanel()
{
	// 디자이너에 놓인 글과 막대 대신 상태 판을 씀
	for (UWidget* OldWidget : TArray<UWidget*>{ DayText, WeatherText, HealthBar, BatteryBar })
	{
		OldWidget->SetVisibility(ESlateVisibility::Collapsed);
	}

	UCanvasPanel* Canvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Canvas)
	{
		return;
	}

	StatusWidget = CreateWidget<URootStatusWidget>(this, URootStatusWidget::StaticClass());
	UCanvasPanelSlot* StatusSlot = Canvas->AddChildToCanvas(StatusWidget);
	StatusSlot->SetPosition(RootStatusPosition);
	StatusSlot->SetSize(RootStatusSize);
}

void URootHudWidget::CreateQuestTracker()
{
	const UCanvasPanelSlot* TextSlot = QuestText ? Cast<UCanvasPanelSlot>(QuestText->Slot) : nullptr;
	if (!TextSlot)
	{
		return;
	}

	// 디자이너에서 퀘스트 글을 둔 높이에, 코인 판과 오른쪽 끝을 맞춰 놓음
	QuestText->SetVisibility(ESlateVisibility::Collapsed);
	QuestTracker = CreateWidget<URootQuestTrackerWidget>(this, URootQuestTrackerWidget::StaticClass());
	UCanvasPanelSlot* TrackerSlot = CastChecked<UCanvasPanel>(QuestText->GetParent())->AddChildToCanvas(QuestTracker);
	TrackerSlot->SetLayout(TextSlot->GetLayout());
	TrackerSlot->SetAutoSize(true);
	if (const UCanvasPanelSlot* CoinSlot = CoinPlate ? Cast<UCanvasPanelSlot>(CoinPlate->Slot) : nullptr)
	{
		TrackerSlot->SetPosition(FVector2D(CoinSlot->GetPosition().X, TrackerSlot->GetPosition().Y));
	}
}

void URootHudWidget::UpdateKeys()
{
	if (QuestTracker)
	{
		QuestTracker->UpdateKeys();
	}
	HandleInventoryChanged();
}

void URootHudWidget::CreateBossPanel()
{
	UCanvasPanel* Canvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Canvas)
	{
		return;
	}

	BossPanel = WidgetTree->ConstructWidget<UVerticalBox>();
	UCanvasPanelSlot* PanelSlot = Canvas->AddChildToCanvas(BossPanel);
	PanelSlot->SetAnchors(FAnchors(0.5f, 0.0f));
	PanelSlot->SetAlignment(FVector2D(0.5, 0.0));
	PanelSlot->SetPosition(FVector2D(0.0, 36.0));
	PanelSlot->SetSize(FVector2D(620.0, 66.0));

	BossText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 22);
	BossText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTitleColor()));
	BossText->SetShadowOffset(FVector2D(1.5, 1.5));
	BossText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
	BossPanel->AddChildToVerticalBox(BossText)->SetHorizontalAlignment(HAlign_Center);

	BossBar = WidgetTree->ConstructWidget<UProgressBar>();
	URootUIStyle::ApplyProgressBar(*BossBar);
	BossBar->SetFillColorAndOpacity(FLinearColor(0.85f, 0.16f, 0.06f));
	UVerticalBoxSlot* BarSlot = BossPanel->AddChildToVerticalBox(BossBar);
	BarSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	BarSlot->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));

	BossPanel->SetVisibility(ESlateVisibility::Collapsed);
}

void URootHudWidget::CreatePlacePanel()
{
	UCanvasPanel* Canvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Canvas)
	{
		return;
	}

	PlaceWidget = CreateWidget<URootPlaceWidget>(this, URootPlaceWidget::StaticClass());
	UCanvasPanelSlot* PlaceSlot = Canvas->AddChildToCanvas(PlaceWidget);
	PlaceSlot->SetAnchors(FAnchors(0.5f, 0.0f));
	PlaceSlot->SetAlignment(FVector2D(0.5, 0.0));
	PlaceSlot->SetPosition(FVector2D(0.0, RootPlaceTop));
	PlaceSlot->SetAutoSize(true);
}

void URootHudWidget::UpdateBoss()
{
	if (!BossPanel)
	{
		return;
	}

	for (const ARootBoilerBoss* Boss : TActorRange<ARootBoilerBoss>(GetWorld()))
	{
		if (Boss->IsFighting())
		{
			BossText->SetText(Boss->GetBossName());
			BossBar->SetPercent(Boss->GetHealthRatio());
			URootUIMotion::Show(*BossPanel, true);
			return;
		}
	}
	URootUIMotion::Show(*BossPanel, false);
}

void URootHudWidget::UpdatePrompt()
{
	const ARootCharacter* RootCharacter = Cast<ARootCharacter>(GetOwningPlayerPawn());
	const FText BuildText = RootCharacter ? RootCharacter->GetBuild()->GetPromptText() : FText::GetEmpty();
	const FText ActionText = RootCharacter ? RootCharacter->GetInteraction()->GetPromptText() : FText::GetEmpty();
	UWidget& PromptPlate = URootUIStyle::GetPlate(*PromptText);
	if (BuildText.IsEmpty() && ActionText.IsEmpty())
	{
		URootUIMotion::Show(PromptPlate, false);
		return;
	}

	// 건축 중에는 상호작용보다 건축 조작을 먼저 안내
	PromptText->SetText(BuildText.IsEmpty() ? FText::Format(LOCTEXT("Prompt", "[{0}] {1}"), FRootKeys::GetKeyName(ERootKey::Interact), ActionText) : BuildText);
	const bool bWasHidden = PromptPlate.GetVisibility() == ESlateVisibility::Collapsed;
	if (URootUIMotion::Show(PromptPlate, true) && bWasHidden)
	{
		URootUIMotion::Play(PromptPlate, ERootMotion::Rise, RootPromptRise);
	}
}

void URootHudWidget::UpdateMessage(float DeltaTime)
{
	if (MessageTimeLeft <= 0.0f)
	{
		return;
	}

	UWidget& MessagePlate = URootUIStyle::GetPlate(*MessageText);
	MessageTimeLeft -= DeltaTime;
	if (MessageTimeLeft <= 0.0f)
	{
		MessagePlate.SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	MessageAge += DeltaTime;
	const float Arrival = RootHudEaseOut(MessageAge / RootMessageSlideTime);
	MessagePlate.SetRenderTranslation(FVector2D(0.0, (Arrival - 1.0f) * RootMessageSlideDistance));
	MessagePlate.SetRenderOpacity(FMath::Min(MessageTimeLeft / RootMessageFadeTime, Arrival));
}

void URootHudWidget::UpdateQuest()
{
	if (QuestTracker)
	{
		QuestTracker->Refresh();
	}
}

void URootHudWidget::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	if (StatusWidget)
	{
		StatusWidget->SetWeather(NewWeather);
	}
}

void URootHudWidget::HandleInventoryChanged()
{
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const URootInventoryComponent* Inventory = RootPlayerState ? RootPlayerState->GetInventory() : nullptr;
	const URootItemData* Seed = Inventory ? Inventory->GetSelectedSeed() : nullptr;
	UWidget& SeedPlate = URootUIStyle::GetPlate(*SeedText);
	if (!Seed)
	{
		URootUIMotion::Show(SeedPlate, false);
		return;
	}

	SeedText->SetText(FText::Format(LOCTEXT("Seed", "[{0}] {1} x{2}"),
		FRootKeys::GetKeyName(ERootKey::QuickSwitch), Seed->DisplayName, FText::AsNumber(Inventory->GetItemCount(Seed))));
	URootUIMotion::Show(SeedPlate, true);
}

void URootHudWidget::HandleCoinsChanged(int32 NewCoins)
{
	TargetCoins = NewCoins;
	if (CoinRollTimeLeft <= 0.0f)
	{
		SetShownCoins(NewCoins);
	}
}

void URootHudWidget::SetShownCoins(int32 NewShownCoins)
{
	ShownCoins = NewShownCoins;
	CoinText->SetText(FText::AsNumber(ShownCoins));
}

void URootHudWidget::HandleCoinsMoved(int32 Amount)
{
	// 잇달아 벌면 합쳐서 보여 줌. 벌다가 쓰면 새로 셈
	if (CoinDeltaTime < 0.0f || (CoinDelta > 0) != (Amount > 0))
	{
		CoinDelta = 0;
	}
	CoinDelta += Amount;
	CoinDeltaTime = 0.0f;
	CoinRollStart = ShownCoins;
	CoinRollTimeLeft = RootCoinRollTime;

	if (Amount >= RootCoinRollSoundAmount)
	{
		URootAudioSubsystem::Play(this, ERootSound::CoinRoll, 0.7f);
	}
	if (CoinPlate)
	{
		URootUIMotion::Play(*CoinPlate, ERootMotion::Pop, Amount > 0 ? 0.09f : 0.05f);
	}
	if (CoinDeltaText)
	{
		CoinDeltaText->SetText(FText::Format(Amount > 0 ? INVTEXT("+{0}") : INVTEXT("-{0}"), FText::AsNumber(FMath::Abs(CoinDelta))));
		CoinDeltaText->SetColorAndOpacity(FSlateColor(FLinearColor::FromSRGBColor(
			Amount > 0 ? FColor(255, 214, 110) : FColor(240, 140, 110))));
		CoinDeltaText->SetRenderOpacity(0.0f);
		CoinDeltaText->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

void URootHudWidget::UpdateCoins(float DeltaTime)
{
	if (CoinRollTimeLeft > 0.0f)
	{
		CoinRollTimeLeft = FMath::Max(CoinRollTimeLeft - DeltaTime, 0.0f);
		const float Progress = RootHudEaseOut(1.0f - CoinRollTimeLeft / RootCoinRollTime);
		SetShownCoins(CoinRollStart + FMath::RoundToInt32((TargetCoins - CoinRollStart) * Progress));
	}

	if (CoinDeltaTime < 0.0f || !CoinDeltaText)
	{
		return;
	}
	CoinDeltaTime += DeltaTime;
	if (CoinDeltaTime >= RootCoinDeltaTime)
	{
		CoinDeltaTime = -1.0f;
		CoinDeltaText->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// 숫자가 커지면 판이 넓어지므로 자리를 계속 맞춤
	const UCanvasPanelSlot* PlateSlot = CastChecked<UCanvasPanelSlot>(CoinPlate->Slot);
	const FVector2D PlateSize = CoinPlate->GetCachedGeometry().GetLocalSize();
	const FVector2D PlateCorner = PlateSlot->GetPosition() - PlateSlot->GetAlignment() * PlateSize;
	CastChecked<UCanvasPanelSlot>(CoinDeltaText->Slot)
		->SetPosition(PlateCorner + FVector2D(-RootCoinDeltaGap, PlateSize.Y * 0.5));

	const float Arrival = RootHudEaseOut(CoinDeltaTime / 0.25f);
	const float Leaving = FMath::Clamp((CoinDeltaTime - RootCoinDeltaTime + RootCoinDeltaFadeTime) / RootCoinDeltaFadeTime, 0.0f, 1.0f);
	CoinDeltaText->SetRenderOpacity(Arrival * (1.0f - Leaving));
	CoinDeltaText->SetRenderScale(FVector2D(0.6f + 0.4f * Arrival));
	CoinDeltaText->SetRenderTranslation(FVector2D(0.0, 15.0f * (1.0f - Arrival) - 12.0f * Leaving));
}

void URootHudWidget::CreateCoinDelta()
{
	CoinPlate = CoinText;
	while (CoinPlate && !Cast<UCanvasPanelSlot>(CoinPlate->Slot))
	{
		CoinPlate = CoinPlate->GetParent();
	}
	UCanvasPanel* Canvas = CoinPlate ? Cast<UCanvasPanel>(CoinPlate->GetParent()) : nullptr;
	if (!Canvas)
	{
		return;
	}

	CoinDeltaText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 26);
	CoinDeltaText->SetShadowOffset(FVector2D(2.0));
	CoinDeltaText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
	CoinDeltaText->SetVisibility(ESlateVisibility::Collapsed);
	UCanvasPanelSlot* DeltaSlot = Canvas->AddChildToCanvas(CoinDeltaText);
	DeltaSlot->SetAnchors(CastChecked<UCanvasPanelSlot>(CoinPlate->Slot)->GetAnchors());
	DeltaSlot->SetAlignment(FVector2D(1.0, 0.5));
	DeltaSlot->SetAutoSize(true);
}

void URootHudWidget::CreateBannerPanel()
{
	UCanvasPanel* Canvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Canvas)
	{
		return;
	}

	BannerWidget = CreateWidget<URootBannerWidget>(this, URootBannerWidget::StaticClass());
	UCanvasPanelSlot* BannerSlot = Canvas->AddChildToCanvas(BannerWidget);
	BannerSlot->SetAnchors(FAnchors(0.5f, 0.0f));
	BannerSlot->SetAlignment(FVector2D(0.5, 0.0));
	BannerSlot->SetPosition(FVector2D(0.0, RootBannerTop));
	BannerSlot->SetAutoSize(true);
}

void URootHudWidget::ShowBanner(ERootBanner Kind, const FText& Title, const FText& Detail)
{
	if (BannerWidget)
	{
		BannerWidget->Enqueue(Kind, Title, Detail);
	}
}

void URootHudWidget::CreateAchievementPanel()
{
	UCanvasPanel* Canvas = Cast<UCanvasPanel>(WidgetTree->RootWidget);
	if (!Canvas)
	{
		return;
	}

	AchievementWidget = CreateWidget<URootAchievementWidget>(this, URootAchievementWidget::StaticClass());
	UCanvasPanelSlot* AchievementSlot = Canvas->AddChildToCanvas(AchievementWidget);
	AchievementSlot->SetAnchors(FAnchors(0.0f, 1.0f));
	AchievementSlot->SetAlignment(FVector2D(0.0, 1.0));
	AchievementSlot->SetPosition(RootAchievementOffset);
	AchievementSlot->SetAutoSize(true);
}

void URootHudWidget::ShowAchievements(const TArray<const FRootAchievement*>& Achievements)
{
	if (AchievementWidget)
	{
		AchievementWidget->Enqueue(Achievements);
	}
}

bool URootHudWidget::CanShowNotice() const
{
	const ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer());
	return PlayerController && !PlayerController->IsModalOpen() && !PlayerController->IsWatchingScene()
		&& !PlayerController->GetSleepComponent()->IsSleeping();
}

void URootHudWidget::UpdateBanner()
{
	if (!BannerWidget)
	{
		return;
	}

	const bool bCanShow = CanShowNotice();
	BannerWidget->SetPaused(!bCanShow);
	if (!BannerWidget->IsWaiting() || !bCanShow
		|| (PlaceWidget && PlaceWidget->GetVisibility() != ESlateVisibility::Collapsed))
	{
		return;
	}

	const ARootGameState* RootGameState = GetRootGameState();
	const bool bGuiding = RootGameState && !RootGameState->GetGuide()->IsFinished();
	CastChecked<UCanvasPanelSlot>(BannerWidget->Slot)->SetPosition(FVector2D(0.0, bGuiding ? RootGuideBannerTop : RootBannerTop));
	BannerWidget->ShowNext();
}

#undef LOCTEXT_NAMESPACE
