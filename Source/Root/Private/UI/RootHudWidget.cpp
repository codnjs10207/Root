#include "UI/RootHudWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Building/RootBuildComponent.h"
#include "Combat/RootBoilerBoss.h"
#include "Combat/RootHealthComponent.h"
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
#include "DayCycle/RootBatteryComponent.h"
#include "DayCycle/RootSleepComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/RootInteractionComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Memory/RootMemoryComponent.h"
#include "Pet/RootPet.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootGuideComponent.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootAchievementWidget.h"
#include "UI/RootBannerWidget.h"
#include "UI/RootGuideWidget.h"
#include "UI/RootPlaceWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootHudWidget"

namespace
{
	// 알림이 사라지기 전 서서히 투명해지는 시간(초)
	constexpr float RootMessageFadeTime = 0.5f;

	// 새 퀘스트의 느낌표는 평소 아이콘보다 아주 살짝 큼
	constexpr float RootQuestMarkSize = 52.0f;
	constexpr float RootNewQuestMarkSize = 58.0f;
	constexpr float RootBondMarkSize = 46.0f;
	constexpr double RootPetPlateGap = 10.0;

	// 장소 이름의 높이. 보스의 내구도와 알림보다 아래이고, 첫걸음 안내가 있으면 그 아래로 내림
	constexpr double RootPlaceTop = 196.0;
	constexpr double RootGuidePlaceTop = 352.0;

	// 배너의 높이. 장소 이름과 같은 까닭으로 첫걸음 안내가 있으면 내림
	constexpr double RootBannerTop = 248.0;
	constexpr double RootGuideBannerTop = 340.0;

	const FVector2D RootAchievementOffset(36.0, -44.0);

	// 첫날처럼 왼쪽 아래에 조작 목록이 켜져 있을 때는 그 오른쪽에 띄움
	const FVector2D RootAchievementBesideControlsOffset(262.0, -44.0);

	constexpr float RootMessageSlideTime = 0.2f;
	constexpr double RootMessageSlideDistance = 24.0;
	constexpr float RootPromptRise = 12.0f;

	constexpr float RootCoinRollTime = 0.65f;
	constexpr float RootCoinDeltaTime = 1.5f;
	constexpr float RootCoinDeltaFadeTime = 0.4f;
	constexpr double RootCoinDeltaGap = 14.0;

	// 이보다 적게 벌면 짤랑이는 소리를 더하지 않음
	constexpr int32 RootCoinRollSoundAmount = 10;

	// 느낌표가 두 번 뛰고 쉬는 주기
	constexpr float RootQuestHopInterval = 2.4f;
	constexpr float RootQuestHopTime = 0.32f;
	constexpr float RootQuestHopHeight = 13.0f;

	float RootHudEaseOut(float Progress)
	{
		return 1.0f - FMath::Cube(1.0f - FMath::Clamp(Progress, 0.0f, 1.0f));
	}
}

URootHudWidget::URootHudWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> QuestFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Quest"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> NewQuestFinder(TEXT("/Game/Root/Art/Icons/T_Icon_QuestNew"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> BondFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Heart"));
	BondTexture = BondFinder.Object;
	QuestTexture = QuestFinder.Object;
	NewQuestTexture = NewQuestFinder.Object;
}

void URootHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	ApplyStyle();
	CreateQuestMark();
	CreateBossPanel();
	CreatePlacePanel();
	CreateBannerPanel();
	CreateAchievementPanel();
	CreateCoinDelta();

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

	UpdateClock();
	UpdateBars();
	UpdatePrompt();
	UpdateMessage(InDeltaTime);
	UpdateBoss();
	UpdatePets();
	UpdateBanner();
	if (AchievementWidget && AchievementWidget->IsWaiting() && CanShowNotice())
	{
		const ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer());
		const URootGuideWidget* Guide = PlayerController ? PlayerController->GetGuideWidget() : nullptr;
		if (UCanvasPanelSlot* AchievementSlot = Cast<UCanvasPanelSlot>(AchievementWidget->Slot))
		{
			AchievementSlot->SetPosition(Guide && Guide->IsShowingControls() ? RootAchievementBesideControlsOffset : RootAchievementOffset);
		}
		AchievementWidget->ShowNext();
	}
	UpdateCoins(InDeltaTime);
	UpdateQuestMark(InDeltaTime);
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
	for (UTextBlock* Text : { DayText.Get(), WeatherText.Get(), SeedText.Get(), PromptText.Get(), MessageText.Get(), CoinText.Get(), QuestText.Get() })
	{
		if (Text)
		{
			Text->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));
		}
	}
	URootUIStyle::ApplyTitle(*DayText);
	URootUIStyle::ApplyProgressBar(*HealthBar);
	URootUIStyle::ApplyProgressBar(*BatteryBar);

	// 날짜부터 배터리 막대까지를 판 하나로 묶음
	UCanvasPanel* Canvas = Cast<UCanvasPanel>(DayText->GetParent());
	const UCanvasPanelSlot* DaySlot = Cast<UCanvasPanelSlot>(DayText->Slot);
	const UCanvasPanelSlot* BatterySlot = Cast<UCanvasPanelSlot>(BatteryBar->Slot);
	if (Canvas && DaySlot && BatterySlot)
	{
		const FVector2D Margin(22.0, 14.0);
		const FVector2D TopLeft = DaySlot->GetPosition() - Margin;
		const FVector2D BottomRight = BatterySlot->GetPosition() + BatterySlot->GetSize() + Margin;
		URootUIStyle::AddPlateBehind(*WidgetTree, *Canvas, TopLeft, BottomRight - TopLeft);

		PetText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
		UCanvasPanelSlot* PetSlot = Canvas->AddChildToCanvas(PetText);
		PetSlot->SetAutoSize(true);
		URootUIStyle::WrapInPlate(*WidgetTree, *PetText);

		// 감쌀 때 여백만큼 밀려나므로 판의 자리는 감싼 뒤에 정함
		CastChecked<UCanvasPanelSlot>(URootUIStyle::GetPlate(*PetText).Slot)
			->SetPosition(FVector2D(TopLeft.X, BottomRight.Y + RootPetPlateGap));
	}

	URootUIStyle::WrapInPlate(*WidgetTree, *CoinText);
	URootUIStyle::WrapInPlate(*WidgetTree, *SeedText);
	URootUIStyle::WrapInPlate(*WidgetTree, *PromptText);
	URootUIStyle::WrapInPlate(*WidgetTree, *MessageText);
	if (QuestText)
	{
		URootUIStyle::WrapInPlate(*WidgetTree, *QuestText);
	}
}

void URootHudWidget::UpdateClock()
{
	const ARootGameState* RootGameState = GetRootGameState();
	if (!RootGameState)
	{
		return;
	}

	const int32 Day = RootGameState->GetCurrentDay();
	const int32 Minute = FMath::FloorToInt32(RootGameState->GetMinuteOfDay());
	if (Day == ShownDay && Minute == ShownMinute)
	{
		return;
	}

	ShownDay = Day;
	ShownMinute = Minute;
	DayText->SetText(FText::Format(LOCTEXT("Day", "Day {0}  {1}"), FText::AsNumber(Day),
		FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minute / 60, Minute % 60))));
}

void URootHudWidget::UpdateBars()
{
	if (const ARootPlayerState* RootPlayerState = GetRootPlayerState())
	{
		BatteryBar->SetPercent(RootPlayerState->GetBattery()->GetChargeRatio());
	}

	if (const ARootCharacter* RootCharacter = Cast<ARootCharacter>(GetOwningPlayerPawn()))
	{
		HealthBar->SetPercent(RootCharacter->GetHealth()->GetHealthRatio());
	}
}

void URootHudWidget::CreateQuestMark()
{
	UWidget* Plate = QuestText ? &URootUIStyle::GetPlate(*QuestText) : nullptr;
	const UCanvasPanelSlot* PlateSlot = Plate ? Cast<UCanvasPanelSlot>(Plate->Slot) : nullptr;
	if (!PlateSlot)
	{
		return;
	}

	// 할 일이 몇 줄이든 글자를 가리지 않도록 퀘스트 판의 바로 아래에 쌓음
	UCanvasPanel* Canvas = CastChecked<UCanvasPanel>(Plate->GetParent());
	const FAnchorData Layout = PlateSlot->GetLayout();
	Plate->RemoveFromParent();
	UVerticalBox* Stack = WidgetTree->ConstructWidget<UVerticalBox>();
	Stack->AddChildToVerticalBox(Plate)->SetHorizontalAlignment(HAlign_Right);
	UCanvasPanelSlot* StackSlot = Canvas->AddChildToCanvas(Stack);
	StackSlot->SetLayout(Layout);
	StackSlot->SetAutoSize(true);

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->SetVisibility(ESlateVisibility::HitTestInvisible);
	UVerticalBoxSlot* ColumnSlot = Stack->AddChildToVerticalBox(Column);
	ColumnSlot->SetHorizontalAlignment(HAlign_Right);
	ColumnSlot->SetPadding(FMargin(0.0f, 8.0f, 6.0f, 0.0f));
	QuestMark = URootUIStyle::CreateImage(*WidgetTree, QuestTexture, RootQuestMarkSize);
	Column->AddChildToVerticalBox(QuestMark)->SetHorizontalAlignment(HAlign_Center);

	const auto AddKey = [this, Column]()
	{
		UTextBlock* KeyText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
		KeyText->SetShadowOffset(FVector2D(1.0, 1.0));
		KeyText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
		Column->AddChildToVerticalBox(KeyText)->SetHorizontalAlignment(HAlign_Center);
		return KeyText;
	};
	QuestKeyText = AddKey();

	UVerticalBoxSlot* BondSlot = Column->AddChildToVerticalBox(URootUIStyle::CreateImage(*WidgetTree, BondTexture, RootBondMarkSize));
	BondSlot->SetHorizontalAlignment(HAlign_Center);
	BondSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
	BondKeyText = AddKey();
}

void URootHudWidget::UpdateKeys()
{
	if (QuestKeyText && BondKeyText)
	{
		QuestKeyText->SetText(FRootKeys::GetKeyName(ERootKey::Journal));
		BondKeyText->SetText(FRootKeys::GetKeyName(ERootKey::Bonds));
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
			BossPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
			return;
		}
	}
	BossPanel->SetVisibility(ESlateVisibility::Collapsed);
}

void URootHudWidget::UpdatePrompt()
{
	const ARootCharacter* RootCharacter = Cast<ARootCharacter>(GetOwningPlayerPawn());
	const FText BuildText = RootCharacter ? RootCharacter->GetBuild()->GetPromptText() : FText::GetEmpty();
	const FText ActionText = RootCharacter ? RootCharacter->GetInteraction()->GetPromptText() : FText::GetEmpty();
	UWidget& PromptPlate = URootUIStyle::GetPlate(*PromptText);
	if (BuildText.IsEmpty() && ActionText.IsEmpty())
	{
		PromptPlate.SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// 건축 중에는 상호작용보다 건축 조작을 먼저 안내
	PromptText->SetText(BuildText.IsEmpty() ? FText::Format(LOCTEXT("Prompt", "[{0}] {1}"), FRootKeys::GetKeyName(ERootKey::Interact), ActionText) : BuildText);
	if (PromptPlate.GetVisibility() == ESlateVisibility::Collapsed)
	{
		URootUIMotion::Play(PromptPlate, ERootMotion::Rise, RootPromptRise);
	}
	PromptPlate.SetVisibility(ESlateVisibility::HitTestInvisible);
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
	const ARootGameState* RootGameState = GetRootGameState();
	if (!RootGameState)
	{
		return;
	}

	if (QuestMark)
	{
		const bool bNew = RootGameState->GetQuests()->HasNewQuest();
		UTexture2D* Texture = bNew ? NewQuestTexture : QuestTexture;
		if (Texture)
		{
			QuestMark->SetBrushFromTexture(Texture);
			URootUIStyle::SetImageSize(*QuestMark, FVector2D(bNew ? RootNewQuestMarkSize : RootQuestMarkSize));
		}
	}

	if (!QuestText)
	{
		return;
	}

	// 첫날의 퀘스트는 첫걸음 안내와 같은 일이라 한 곳에만 보여 줌
	FText TrackerText = RootGameState->GetGuide()->IsInChapter(ERootGuideChapter::Farm)
		? FText::GetEmpty() : RootGameState->GetQuests()->GetTrackerText();
	// 퀘스트를 모두 마친 뒤에는 거신의 기억을 되찾는 일을 보여 줌
	if (TrackerText.IsEmpty() && RootGameState->GetGuide()->IsFinished())
	{
		TrackerText = RootGameState->GetMemories()->GetTaskText();
	}
	QuestText->SetText(TrackerText);
	URootUIStyle::GetPlate(*QuestText).SetVisibility(
		TrackerText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void URootHudWidget::UpdatePets()
{
	if (!PetText)
	{
		return;
	}

	TArray<FText> Lines;
	for (const ARootPet* Pet : ARootPet::GetFollowing(GetWorld()))
	{
		Lines.Add(Pet->GetPetName());
	}

	UWidget& PetPlate = URootUIStyle::GetPlate(*PetText);
	if (Lines.IsEmpty())
	{
		PetPlate.SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	Lines.Insert(FText::Format(LOCTEXT("Pets", "함께 다니는 펫 {0}/{1}"),
		FText::AsNumber(Lines.Num()), FText::AsNumber(ARootPet::MaxFollowing)), 0);
	PetText->SetText(FText::Join(INVTEXT("\n"), Lines));
	PetPlate.SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootHudWidget::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	WeatherText->SetText(NewWeather ? NewWeather->DisplayName : LOCTEXT("Clear", "맑음"));
}

void URootHudWidget::HandleInventoryChanged()
{
	const ARootPlayerState* RootPlayerState = GetRootPlayerState();
	const URootInventoryComponent* Inventory = RootPlayerState ? RootPlayerState->GetInventory() : nullptr;
	const URootItemData* Seed = Inventory ? Inventory->GetSelectedSeed() : nullptr;
	UWidget& SeedPlate = URootUIStyle::GetPlate(*SeedText);
	if (!Seed)
	{
		SeedPlate.SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	SeedText->SetText(FText::Format(LOCTEXT("Seed", "[{0}] {1} x{2}"),
		FRootKeys::GetKeyName(ERootKey::QuickSwitch), Seed->DisplayName, FText::AsNumber(Inventory->GetItemCount(Seed))));
	SeedPlate.SetVisibility(ESlateVisibility::HitTestInvisible);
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
	CoinText->SetText(FText::Format(LOCTEXT("Coins", "{0} 코인"), FText::AsNumber(ShownCoins)));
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

void URootHudWidget::UpdateQuestMark(float DeltaTime)
{
	const ARootGameState* RootGameState = GetRootGameState();
	if (!QuestMark || !RootGameState)
	{
		return;
	}

	QuestHopTime = RootGameState->GetQuests()->HasNewQuest() ? FMath::Fmod(QuestHopTime + DeltaTime, RootQuestHopInterval) : 0.0f;
	const float Hops = QuestHopTime / RootQuestHopTime;
	const float Height = Hops < 2.0f ? FMath::Abs(FMath::Sin(Hops * UE_PI)) * (1.0f - Hops * 0.5f) : 0.0f;
	QuestMark->SetRenderTranslation(FVector2D(0.0, -RootQuestHopHeight * Height));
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
	if (!BannerWidget || !BannerWidget->IsWaiting() || !CanShowNotice()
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
