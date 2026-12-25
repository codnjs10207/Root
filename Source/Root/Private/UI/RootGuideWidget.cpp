#include "UI/RootGuideWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootGuideWidget"

namespace
{
	struct FRootGuideStep
	{
		FText Key;
		FText Text;

		// 이 행동을 한 번 하면 끝남. 첫 단계는 걸은 거리로 확인
		ERootQuestGoal Goal;
	};

	const TArray<FRootGuideStep>& GetSteps()
	{
		static const TArray<FRootGuideStep> Steps =
		{
			{ INVTEXT("WASD"), LOCTEXT("Move", "걸어서 농장 둘러보기"), ERootQuestGoal::OpenCrate },
			{ INVTEXT("E"), LOCTEXT("Crate", "보급 상자 열기"), ERootQuestGoal::OpenCrate },
			{ INVTEXT("E"), LOCTEXT("Plant", "빈 땅에 씨앗 심기"), ERootQuestGoal::Plant },
			{ INVTEXT("E"), LOCTEXT("Water", "심은 씨앗에 윤활유 주기"), ERootQuestGoal::Water },
			{ INVTEXT("E"), LOCTEXT("Sleep", "충전 침대에서 아침까지 자기"), ERootQuestGoal::Sleep }
		};
		return Steps;
	}

	constexpr double RootGuideWalkDistance = 400.0;

	// 키 이름을 버튼 모양의 작은 판에 담고, 그 옆에 설명을 놓음
	UTextBlock* AddKeyRow(UWidgetTree& WidgetTree, UVerticalBox& Column, const FText& Key, const FText& Text, int32 FontSize,
		UTextBlock** OutKeyText = nullptr)
	{
		UHorizontalBox* Row = WidgetTree.ConstructWidget<UHorizontalBox>();
		Column.AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 5.0f));

		UTextBlock* KeyText = URootUIStyle::CreateText(WidgetTree, Key, FontSize);
		UBorder* KeyPlate = WidgetTree.ConstructWidget<UBorder>();
		KeyPlate->SetContent(KeyText);
		URootUIStyle::ApplyKeyPlate(*KeyPlate);
		Row->AddChildToHorizontalBox(KeyPlate)->SetVerticalAlignment(VAlign_Center);

		UTextBlock* Label = URootUIStyle::CreateText(WidgetTree, Text, FontSize);
		UHorizontalBoxSlot* LabelSlot = Row->AddChildToHorizontalBox(Label);
		LabelSlot->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));
		LabelSlot->SetVerticalAlignment(VAlign_Center);

		if (OutKeyText)
		{
			*OutKeyText = KeyText;
		}
		return Label;
	}
}

UBorder* URootGuideWidget::AddPlate(const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position, UVerticalBox*& OutColumn)
{
	UBorder* Plate = WidgetTree->ConstructWidget<UBorder>();
	URootUIStyle::ApplyPlate(*Plate);
	OutColumn = WidgetTree->ConstructWidget<UVerticalBox>();
	Plate->SetContent(OutColumn);

	UCanvasPanelSlot* PlateSlot = CastChecked<UCanvasPanel>(WidgetTree->RootWidget)->AddChildToCanvas(Plate);
	PlateSlot->SetAnchors(Anchors);
	PlateSlot->SetAlignment(Alignment);
	PlateSlot->SetPosition(Position);
	PlateSlot->SetAutoSize(true);
	return Plate;
}

void URootGuideWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	WidgetTree->RootWidget = WidgetTree->ConstructWidget<UCanvasPanel>();

	UVerticalBox* StepColumn = nullptr;
	// 화면 위 알림 글자를 가리지 않도록 그 아래에 놓음
	StepPlate = AddPlate(FAnchors(0.5f, 0.0f), FVector2D(0.5, 0.0), FVector2D(0.0, 190.0), StepColumn);
	StepTitle = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 16);
	URootUIStyle::ApplyTitle(*StepTitle);
	StepColumn->AddChildToVerticalBox(StepTitle);
	UTextBlock* KeyText = nullptr;
	StepText = AddKeyRow(*WidgetTree, *StepColumn, FText::GetEmpty(), FText::GetEmpty(), 18, &KeyText);
	StepKey = KeyText;

	UVerticalBox* ControlColumn = nullptr;
	ControlPlate = AddPlate(FAnchors(1.0f, 0.5f), FVector2D(1.0, 0.5), FVector2D(-32.0, 60.0), ControlColumn);
	UTextBlock* ControlTitle = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Controls", "조작 (H 키로 켜고 끄기)"), 16);
	URootUIStyle::ApplyTitle(*ControlTitle);
	ControlColumn->AddChildToVerticalBox(ControlTitle);

	const TPair<FText, FText> Controls[] =
	{
		{ LOCTEXT("LeftClick", "좌클릭"), LOCTEXT("Attack", "공격") },
		{ LOCTEXT("RightClick", "우클릭"), LOCTEXT("Guard", "방패") },
		{ INVTEXT("Shift"), LOCTEXT("Dash", "대시") },
		{ INVTEXT("Space"), LOCTEXT("Jump", "점프") },
		{ INVTEXT("R"), LOCTEXT("Seed", "씨앗 바꾸기") },
		{ INVTEXT("Q"), LOCTEXT("Consumable", "소모품 쓰기") },
		{ INVTEXT("1 2 3 4"), LOCTEXT("QuickSlot", "무기 바꾸기") },
		{ INVTEXT("I"), LOCTEXT("Bag", "가방") },
		{ INVTEXT("B"), LOCTEXT("Build", "건축과 재배치") },
		{ INVTEXT("P"), LOCTEXT("Pet", "펫 부르기") },
		{ INVTEXT("K J M"), LOCTEXT("Windows", "스킬, 일지, 지도") },
		{ INVTEXT("L"), LOCTEXT("Bonds", "호감도") },
		{ INVTEXT("N"), LOCTEXT("Minimap", "미니맵 켜고 끄기") },
		{ INVTEXT("ESC"), LOCTEXT("Menu", "메뉴와 설정") }
	};
	for (const TPair<FText, FText>& Control : Controls)
	{
		AddKeyRow(*WidgetTree, *ControlColumn, Control.Key, Control.Value, 15);
	}
}

void URootGuideWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 이미 첫날을 보낸 저장이면 아무것도 보여 주지 않음
	const bool bFinished = IsStepDone(GetSteps().Num() - 1);
	ControlPlate->SetVisibility(bFinished ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	ShowStep(bFinished ? INDEX_NONE : 0);
}

void URootGuideWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (CurrentStep == INDEX_NONE)
	{
		return;
	}

	const APawn* Pawn = GetOwningPlayerPawn();
	if (Pawn && !bHasStartLocation)
	{
		bHasStartLocation = true;
		StartLocation = Pawn->GetActorLocation();
	}

	if (!IsStepDone(CurrentStep))
	{
		return;
	}

	if (CurrentStep + 1 < GetSteps().Num())
	{
		ShowStep(CurrentStep + 1);
	}
	else
	{
		ShowStep(INDEX_NONE);
		ControlPlate->SetVisibility(ESlateVisibility::Collapsed);
	}
}

bool URootGuideWidget::IsStepDone(int32 Step) const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return false;
	}

	if (Step == 0)
	{
		const APawn* Pawn = GetOwningPlayerPawn();
		if (Pawn && bHasStartLocation && FVector::Dist2D(Pawn->GetActorLocation(), StartLocation) > RootGuideWalkDistance)
		{
			return true;
		}
	}
	return RootGameState->GetQuests()->HasRecord(GetSteps()[Step].Goal);
}

void URootGuideWidget::ShowStep(int32 NewStep)
{
	CurrentStep = NewStep;
	if (CurrentStep == INDEX_NONE)
	{
		StepPlate->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FRootGuideStep& Step = GetSteps()[CurrentStep];
	StepTitle->SetText(FText::Format(LOCTEXT("StepTitle", "첫걸음 {0}/{1}"),
		FText::AsNumber(CurrentStep + 1), FText::AsNumber(GetSteps().Num())));
	StepKey->SetText(Step.Key);
	StepText->SetText(Step.Text);
	StepPlate->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootGuideWidget::ToggleControls()
{
	const bool bVisible = ControlPlate->GetVisibility() != ESlateVisibility::Collapsed;
	ControlPlate->SetVisibility(bVisible ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

#undef LOCTEXT_NAMESPACE
