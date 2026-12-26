#include "UI/RootHudWidget.h"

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
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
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
#include "Quest/RootGuideComponent.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootPlaceWidget.h"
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
}

void URootHudWidget::ShowMessage(const FText& Message)
{
	MessageText->SetText(Message);

	UWidget& MessagePlate = URootUIStyle::GetPlate(*MessageText);
	MessagePlate.SetRenderOpacity(1.0f);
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

	const auto AddKey = [this, Column](const FText& Key)
	{
		UTextBlock* KeyText = URootUIStyle::CreateText(*WidgetTree, Key, 16);
		KeyText->SetShadowOffset(FVector2D(1.0, 1.0));
		KeyText->SetShadowColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, 0.8f));
		Column->AddChildToVerticalBox(KeyText)->SetHorizontalAlignment(HAlign_Center);
	};
	AddKey(INVTEXT("J"));

	UVerticalBoxSlot* BondSlot = Column->AddChildToVerticalBox(URootUIStyle::CreateImage(*WidgetTree, BondTexture, RootBondMarkSize));
	BondSlot->SetHorizontalAlignment(HAlign_Center);
	BondSlot->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
	AddKey(INVTEXT("L"));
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
	PromptText->SetText(BuildText.IsEmpty() ? FText::Format(LOCTEXT("Prompt", "[E] {0}"), ActionText) : BuildText);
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

	MessagePlate.SetRenderOpacity(FMath::Min(MessageTimeLeft / RootMessageFadeTime, 1.0f));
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

	SeedText->SetText(FText::Format(LOCTEXT("Seed", "[R] {0} x{1}"),
		Seed->DisplayName, FText::AsNumber(Inventory->GetItemCount(Seed))));
	SeedPlate.SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootHudWidget::HandleCoinsChanged(int32 NewCoins)
{
	CoinText->SetText(FText::Format(LOCTEXT("Coins", "{0} 코인"), FText::AsNumber(NewCoins)));
}

#undef LOCTEXT_NAMESPACE
