#include "UI/RootGuideWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootGuideComponent.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootGuideWidget"

namespace
{
	constexpr float RootGuideArrowSize = 26.0f;

	// 조작 목록은 왼쪽 위의 펫 이름과 왼쪽 아래의 씨앗 사이에 들어가도록 줄 간격을 좁힘
	constexpr float RootStepRowGap = 5.0f;
	constexpr float RootControlRowGap = 3.0f;
	const FVector2D RootControlOffset(20.0, -92.0);

	// 이보다 먼 곳은 걸어서 갈 수 없는 다른 장소(집 안, 던전)이므로 화살표를 숨김
	constexpr double RootGuideMaxDistance = 30000.0;

	// 키 이름을 버튼 모양의 작은 판에 담고, 그 옆에 설명을 놓음
	UTextBlock* AddKeyRow(UWidgetTree& WidgetTree, UVerticalBox& Column, const FText& Key, const FText& Text, int32 FontSize,
		float RowGap, UTextBlock** OutKeyText = nullptr)
	{
		UHorizontalBox* Row = WidgetTree.ConstructWidget<UHorizontalBox>();
		Column.AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, RowGap));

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

URootGuideWidget::URootGuideWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> ArrowFinder(TEXT("/Game/Root/Art/UI/T_UI_MinimapArrow"));
	ArrowTexture = ArrowFinder.Object;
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
	StepText = AddKeyRow(*WidgetTree, *StepColumn, FText::GetEmpty(), FText::GetEmpty(), 18, RootStepRowGap, &KeyText);
	StepKey = KeyText;

	TargetRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	StepColumn->AddChildToVerticalBox(TargetRow)->SetHorizontalAlignment(HAlign_Center);
	TargetArrow = URootUIStyle::CreateImage(*WidgetTree, ArrowTexture, RootGuideArrowSize);
	TargetArrow->SetRenderTransformPivot(FVector2D(0.5, 0.5));
	TargetRow->AddChildToHorizontalBox(TargetArrow)->SetVerticalAlignment(VAlign_Center);
	TargetText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 15);
	UHorizontalBoxSlot* TargetSlot = TargetRow->AddChildToHorizontalBox(TargetText);
	TargetSlot->SetPadding(FMargin(8.0f, 0.0f, 0.0f, 0.0f));
	TargetSlot->SetVerticalAlignment(VAlign_Center);

	UVerticalBox* Column = nullptr;
	// 오른쪽에는 미니맵과 퀘스트가 있으므로 왼쪽 아래에 놓음
	ControlPlate = AddPlate(FAnchors(0.0f, 1.0f), FVector2D(0.0, 1.0), RootControlOffset, Column);
	ControlColumn = Column;
	FillControls();
	FRootKeys::OnChanged().AddUObject(this, &URootGuideWidget::HandleKeysChanged);
}

void URootGuideWidget::FillControls()
{
	ControlColumn->ClearChildren();
	UTextBlock* ControlTitle = URootUIStyle::CreateText(*WidgetTree,
		FRootKeys::Describe(LOCTEXT("Controls", "조작 ({Controls} 키로 켜고 끄기)")), 16);
	URootUIStyle::ApplyTitle(*ControlTitle);
	// 거친 붓의 H는 한글처럼 보임
	URootUIStyle::ApplyText(*ControlTitle);
	ControlColumn->AddChildToVerticalBox(ControlTitle);

	const TPair<FText, FText> Controls[] =
	{
		{ INVTEXT("{Attack}"), LOCTEXT("Attack", "공격") },
		{ INVTEXT("{Guard}"), LOCTEXT("Guard", "방패") },
		{ INVTEXT("{Dash}"), LOCTEXT("Dash", "대시") },
		{ INVTEXT("{Jump}"), LOCTEXT("Jump", "점프") },
		{ INVTEXT("{QuickSwitch}"), LOCTEXT("Seed", "씨앗 바꾸기") },
		{ INVTEXT("{UseItem}"), LOCTEXT("Consumable", "소모품 쓰기") },
		{ INVTEXT("{Slot1} {Slot2} {Slot3} {Slot4}"), LOCTEXT("QuickSlot", "무기 바꾸기") },
		{ INVTEXT("{Bag}"), LOCTEXT("Bag", "가방") },
		{ INVTEXT("{Build}"), LOCTEXT("Build", "건축과 재배치") },
		{ INVTEXT("{CallPet}"), LOCTEXT("Pet", "펫 부르기") },
		{ INVTEXT("{Skill} {Journal} {Map}"), LOCTEXT("Windows", "스킬, 일지, 지도") },
		{ INVTEXT("{Bonds}"), LOCTEXT("Bonds", "호감도") },
		{ INVTEXT("{Minimap}"), LOCTEXT("Minimap", "미니맵 켜고 끄기") },
		{ INVTEXT("ESC"), LOCTEXT("Menu", "메뉴와 설정") }
	};
	for (const TPair<FText, FText>& Control : Controls)
	{
		AddKeyRow(*WidgetTree, *ControlColumn, FRootKeys::Describe(Control.Key), Control.Value, 15, RootControlRowGap);
	}
}

void URootGuideWidget::HandleKeysChanged()
{
	FillControls();

	// 다음 틱에 할 일을 새로 써서 키 이름을 바꿈
	CurrentStep = nullptr;
}

void URootGuideWidget::NativeConstruct()
{
	Super::NativeConstruct();

	const URootGuideComponent* Guide = GetGuide();
	bFarmControls = Guide && Guide->IsInChapter(ERootGuideChapter::Farm);
	ControlPlate->SetVisibility(bFarmControls ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	StepPlate->SetVisibility(ESlateVisibility::Collapsed);
	CurrentStep = nullptr;
}

void URootGuideWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 왼쪽 아래는 대화 창의 자리이므로 창이 열린 동안은 목록을 비추지 않음
	const ARootPlayerController* PlayerController = GetOwningPlayer<ARootPlayerController>();
	ControlPlate->SetRenderOpacity(PlayerController && PlayerController->IsModalOpen() ? 0.0f : 1.0f);

	const URootGuideComponent* Guide = GetGuide();
	if (!Guide)
	{
		return;
	}

	const FRootGuideStep* Step = Guide->GetShownStep();
	if (Step != CurrentStep)
	{
		ShowStep(*Guide, Step);
	}
	if (CurrentStep)
	{
		UpdateTarget(*Guide);
	}
	if (bFarmControls && !Guide->IsInChapter(ERootGuideChapter::Farm))
	{
		bFarmControls = false;
		ControlPlate->SetVisibility(ESlateVisibility::Collapsed);
	}
}

const URootGuideComponent* URootGuideWidget::GetGuide() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? RootGameState->GetGuide() : nullptr;
}

void URootGuideWidget::ShowStep(const URootGuideComponent& Guide, const FRootGuideStep* NewStep)
{
	CurrentStep = NewStep;
	if (!CurrentStep)
	{
		StepPlate->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	int32 Number = 0;
	int32 Count = 0;
	Guide.GetStepNumber(*CurrentStep, Number, Count);
	StepTitle->SetText(FText::Format(LOCTEXT("StepTitle", "{0} {1}/{2}"),
		URootGuideComponent::GetChapterName(CurrentStep->Chapter), FText::AsNumber(Number), FText::AsNumber(Count)));
	StepKey->SetText(FRootKeys::Describe(CurrentStep->Key));
	StepText->SetText(CurrentStep->Text);
	StepPlate->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootGuideWidget::UpdateTarget(const URootGuideComponent& Guide)
{
	const AActor* Target = Guide.GetTarget();
	const APawn* Pawn = GetOwningPlayerPawn();
	const FVector ToTarget = Target && Pawn ? Target->GetActorLocation() - Pawn->GetActorLocation() : FVector::ZeroVector;
	const bool bVisible = Target && Pawn && ToTarget.Size() < RootGuideMaxDistance;
	TargetRow->SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!bVisible)
	{
		return;
	}

	// 화살표의 위쪽이 카메라가 보는 방향
	const double CameraYaw = GetOwningPlayer()->GetControlRotation().Yaw;
	TargetArrow->SetRenderTransformAngle(FRotator::NormalizeAxis(ToTarget.Rotation().Yaw - CameraYaw));
	TargetText->SetText(FText::Format(LOCTEXT("Target", "{0}  {1}m"),
		Guide.GetTargetName(), FText::AsNumber(FMath::RoundToInt(ToTarget.Size() / 100.0))));
}

void URootGuideWidget::ToggleControls()
{
	ControlPlate->SetVisibility(IsShowingControls() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
}

bool URootGuideWidget::IsShowingControls() const
{
	return ControlPlate->GetVisibility() != ESlateVisibility::Collapsed;
}

#undef LOCTEXT_NAMESPACE
