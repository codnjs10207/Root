#include "UI/RootHudWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Building/RootBuildComponent.h"
#include "Combat/RootHealthComponent.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interaction/RootInteractionComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Player/RootCharacter.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootUIStyle.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootHudWidget"

namespace
{
	// 알림이 사라지기 전 서서히 투명해지는 시간(초)
	constexpr float RootMessageFadeTime = 0.5f;
}

void URootHudWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	ApplyStyle();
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

	UpdateBars();
	UpdatePrompt();
	UpdateMessage(InDeltaTime);
}

void URootHudWidget::ShowMessage(const FText& Message)
{
	MessageText->SetText(Message);

	UWidget& MessagePlate = URootUIStyle::GetPlate(*MessageText);
	MessagePlate.SetRenderOpacity(1.0f);
	MessagePlate.SetVisibility(ESlateVisibility::HitTestInvisible);
	MessageTimeLeft = MessageDuration;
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
	if (!QuestText || !RootGameState)
	{
		return;
	}

	const FText TrackerText = RootGameState->GetQuests()->GetTrackerText();
	QuestText->SetText(TrackerText);
	URootUIStyle::GetPlate(*QuestText).SetVisibility(
		TrackerText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

void URootHudWidget::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	// 날씨는 매일 아침 갱신되므로 날짜도 여기서 함께 바꿈
	if (const ARootGameState* RootGameState = GetRootGameState())
	{
		DayText->SetText(FText::Format(LOCTEXT("Day", "Day {0}"), FText::AsNumber(RootGameState->GetCurrentDay())));
	}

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
