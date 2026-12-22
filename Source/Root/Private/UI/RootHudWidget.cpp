#include "UI/RootHudWidget.h"

#include "Building/RootBuildComponent.h"
#include "Combat/RootHealthComponent.h"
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
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootHudWidget"

namespace
{
	// 알림이 사라지기 전 서서히 투명해지는 시간(초)
	constexpr float RootMessageFadeTime = 0.5f;
}

void URootHudWidget::NativeConstruct()
{
	Super::NativeConstruct();

	PromptText->SetVisibility(ESlateVisibility::Collapsed);
	MessageText->SetVisibility(ESlateVisibility::Collapsed);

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
	MessageText->SetRenderOpacity(1.0f);
	MessageText->SetVisibility(ESlateVisibility::HitTestInvisible);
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
	if (BuildText.IsEmpty() && ActionText.IsEmpty())
	{
		PromptText->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	// 건축 중에는 상호작용보다 건축 조작을 먼저 안내
	PromptText->SetText(BuildText.IsEmpty() ? FText::Format(LOCTEXT("Prompt", "[E] {0}"), ActionText) : BuildText);
	PromptText->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootHudWidget::UpdateMessage(float DeltaTime)
{
	if (MessageTimeLeft <= 0.0f)
	{
		return;
	}

	MessageTimeLeft -= DeltaTime;
	if (MessageTimeLeft <= 0.0f)
	{
		MessageText->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	MessageText->SetRenderOpacity(FMath::Min(MessageTimeLeft / RootMessageFadeTime, 1.0f));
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
	QuestText->SetVisibility(TrackerText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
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
	if (!Seed)
	{
		SeedText->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	SeedText->SetText(FText::Format(LOCTEXT("Seed", "[R] {0} x{1}"),
		Seed->DisplayName, FText::AsNumber(Inventory->GetItemCount(Seed))));
	SeedText->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootHudWidget::HandleCoinsChanged(int32 NewCoins)
{
	CoinText->SetText(FText::Format(LOCTEXT("Coins", "{0} 코인"), FText::AsNumber(NewCoins)));
}

#undef LOCTEXT_NAMESPACE
