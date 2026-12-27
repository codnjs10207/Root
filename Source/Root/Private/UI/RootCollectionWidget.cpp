#include "UI/RootCollectionWidget.h"

#include "Algo/Count.h"
#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Building/RootBuildableData.h"
#include "Collection/RootCollectionComponent.h"
#include "Collection/RootCollectionData.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Components/WrapBox.h"
#include "Core/RootPlayerState.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Inventory/RootItemData.h"
#include "Pet/RootPetElementData.h"
#include "UI/RootButton.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootCollectionWidget"

namespace
{
	// 일지의 폭에 여섯 칸이 들어가는 크기
	const FVector2D RootCollectionCellSize(126.0, 124.0);

	// 칸의 테두리에 닿지 않을 만큼만 남긴 그림의 자리
	const FVector2D RootCollectionIconArea(114.0, 112.0);
	constexpr float RootCollectionGap = 10.0f;
	constexpr float RootCollectionRowGap = 14.0f;
	constexpr float RootCollectionBarHeight = 20.0f;

	// 검은 실루엣이 보이도록 못 모은 칸도 어둡지 않게 둠
	const FLinearColor RootHiddenCellColor = FLinearColor::FromSRGBColor(FColor(106, 85, 56));
	const FLinearColor RootHiddenCellLine = FLinearColor::FromSRGBColor(FColor(122, 92, 52));
	const FLinearColor RootFoundCellColor = FLinearColor::FromSRGBColor(FColor(160, 128, 80));
	const FLinearColor RootFoundCellLine = FLinearColor::FromSRGBColor(FColor(224, 176, 96));
	const FLinearColor RootRevealGlowColor = FLinearColor::FromSRGBColor(FColor(255, 214, 120));
	const FLinearColor RootCollectionBarColor = FLinearColor::FromSRGBColor(FColor(222, 168, 88));
	constexpr float RootCellCornerRadius = 4.0f;

	constexpr float RootNewMarkSize = 34.0f;

	const FLinearColor RootDropDownColor = FLinearColor::FromSRGBColor(FColor(30, 22, 14, 204));
	const FLinearColor RootDropDownLine = FLinearColor::FromSRGBColor(FColor(120, 86, 44));
	const FLinearColor RootDropDownOpenColor = FLinearColor::FromSRGBColor(FColor(58, 44, 22, 224));
	const FLinearColor RootDropDownOpenLine = FLinearColor::FromSRGBColor(FColor(200, 150, 74));
	const FLinearColor RootDropDownHoverColor = FLinearColor::FromSRGBColor(FColor(84, 64, 32, 230));
	constexpr float RootDropDownLineWidth = 2.0f;
	constexpr float RootDropDownRadius = 5.0f;
	constexpr float RootDropDownArrowSize = 24.0f;
	constexpr float RootDropDownGap = 12.0f;

	constexpr float RootRevealTime = 0.9f;

	// 여러 개를 한꺼번에 모았을 때 차례로 밝히는 간격(초)
	constexpr float RootRevealInterval = 0.09f;
	constexpr float RootRevealPopAmount = 0.08f;

	void ApplyDropDown(UButton& Button, bool bOpen)
	{
		const FLinearColor& FillColor = bOpen ? RootDropDownOpenColor : RootDropDownColor;
		const FSlateRoundedBoxBrush HoveredBrush(RootDropDownHoverColor, RootDropDownRadius, RootDropDownOpenLine, RootDropDownLineWidth);
		FButtonStyle Style = Button.GetStyle();
		Style.SetNormal(FSlateRoundedBoxBrush(FillColor, RootDropDownRadius, bOpen ? RootDropDownOpenLine : RootDropDownLine, RootDropDownLineWidth));
		Style.SetHovered(HoveredBrush);
		Style.SetPressed(HoveredBrush);
		Style.SetNormalPadding(FMargin(0.0f));
		Style.SetPressedPadding(FMargin(0.0f));
		Button.SetStyle(Style);
	}

	FText GetCollectionName(const UPrimaryDataAsset* Subject)
	{
		if (const URootItemData* Item = Cast<URootItemData>(Subject))
		{
			return Item->DisplayName;
		}
		if (const URootBuildableData* Buildable = Cast<URootBuildableData>(Subject))
		{
			return Buildable->DisplayName;
		}
		if (const URootPetElementData* Pet = Cast<URootPetElementData>(Subject))
		{
			return Pet->HatchedName.IsEmpty() ? FText::Format(LOCTEXT("PetName", "{0} 로봇"), Pet->DisplayName) : Pet->HatchedName;
		}
		return FText::GetEmpty();
	}

	// Light는 0이면 검은 실루엣, 1이면 원래 색. Glow는 칸이 금빛으로 물드는 정도
	// 여백을 뺀 그림이 잘리거나 찌그러지지 않고 칸을 채우는 크기
	FVector2D GetFittedSize(const FRootCollectionEntry& Entry)
	{
		const UTexture2D* Icon = Entry.Icon.Get();
		if (!Icon)
		{
			return RootCollectionIconArea;
		}
		const FVector2D Size = FVector2D(Entry.IconRegion.GetSize()) * FVector2D(Icon->GetSizeX(), Icon->GetSizeY());
		return Size * (RootCollectionIconArea / Size).GetMin();
	}

	void ApplyCollectionLight(UBorder& Panel, UImage& Icon, float Light, float Glow)
	{
		Icon.SetColorAndOpacity(FLinearColor(Light, Light, Light, 1.0f));
		const FLinearColor Fill = FMath::Lerp(RootHiddenCellColor, RootFoundCellColor, Light);
		const FLinearColor Line = FMath::Lerp(RootHiddenCellLine, RootFoundCellLine, Light);
		URootUIStyle::SetPanelColors(Panel, FMath::Lerp(Fill, RootRevealGlowColor, Glow), FMath::Lerp(Line, RootRevealGlowColor, Glow),
			RootCellCornerRadius);
	}
}

URootCollectionWidget::URootCollectionWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> ArrowFinder(TEXT("/Game/Root/Art/UI/T_UI_Arrow"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> NewMarkFinder(TEXT("/Game/Root/Art/UI/T_UI_NewMark"));
	ArrowTexture = ArrowFinder.Object;
	NewMarkTexture = NewMarkFinder.Object;
}

void URootCollectionWidget::SetViewport(const UScrollBox& NewViewport)
{
	Viewport = &NewViewport;
}

void URootCollectionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	WidgetTree->RootWidget = Column;

	UHorizontalBox* Summary = WidgetTree->ConstructWidget<UHorizontalBox>();
	SummaryText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 18);
	UHorizontalBoxSlot* TextSlot = Summary->AddChildToHorizontalBox(SummaryText);
	TextSlot->SetPadding(FMargin(0.0f, 0.0f, 18.0f, 0.0f));
	TextSlot->SetVerticalAlignment(VAlign_Center);
	SummaryBar = WidgetTree->ConstructWidget<UProgressBar>();
	URootUIStyle::ApplyProgressBar(*SummaryBar);
	SummaryBar->SetFillColorAndOpacity(RootCollectionBarColor);
	USizeBox* BarBox = WidgetTree->ConstructWidget<USizeBox>();
	BarBox->SetHeightOverride(RootCollectionBarHeight);
	BarBox->SetContent(SummaryBar);
	UHorizontalBoxSlot* BarSlot = Summary->AddChildToHorizontalBox(BarBox);
	BarSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	BarSlot->SetVerticalAlignment(VAlign_Center);
	Column->AddChildToVerticalBox(Summary)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, RootCollectionRowGap));

	PageRow = WidgetTree->ConstructWidget<UWrapBox>();
	PageRow->SetInnerSlotPadding(FVector2D(RootCollectionGap, RootCollectionGap));
	Column->AddChildToVerticalBox(PageRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, RootCollectionRowGap));

	CellList = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(CellList);
}

void URootCollectionWidget::NativeConstruct()
{
	Super::NativeConstruct();

	URootCollectionComponent* Collection = GetCollection();
	const URootCollectionData* Data = Collection ? Collection->GetData() : nullptr;
	if (!Data)
	{
		return;
	}

	Collection->AddEverythingOwned();
	const FRootCollectionProgress Total = Collection->Count();
	const float Ratio = Total.Total > 0 ? static_cast<float>(Total.Count) / Total.Total : 0.0f;
	SummaryText->SetText(FText::Format(LOCTEXT("Summary", "채운 도감 {0} / {1} ({2}%)"), FText::AsNumber(Total.Count),
		FText::AsNumber(Total.Total), FText::AsNumber(FMath::FloorToInt32(Ratio * 100.0f))));
	SummaryBar->SetPercent(Ratio);

	PageRow->ClearChildren();
	PageButtons.Reset();
	for (int32 Index = 0; Index < Data->Pages.Num(); ++Index)
	{
		const FRootCollectionPage& Page = Data->Pages[Index];
		const FRootCollectionProgress Progress = Collection->Count(Page);
		URootButton* Button = URootButton::Create(*WidgetTree, FText::Format(INVTEXT("{0} {1}/{2}"), Page.Title,
			FText::AsNumber(Progress.Count), FText::AsNumber(Progress.Total)), 15, [this, Index]() { ShowPage(Index); });
		URootUIStyle::ClearButtonPadding(*Button);
		PageRow->AddChildToWrapBox(Button);
		PageButtons.Add(Button);
	}
	ShowPage(PageIndex);
}

void URootCollectionWidget::NativeDestruct()
{
	if (LoadHandle)
	{
		LoadHandle->CancelHandle();
		LoadHandle.Reset();
	}
	Reveals.Reset();
	Sections.Reset();
	Super::NativeDestruct();
}

void URootCollectionWidget::ShowPage(int32 NewPageIndex)
{
	const URootCollectionComponent* Collection = GetCollection();
	if (!Collection || !Collection->GetData() || !Collection->GetData()->Pages.IsValidIndex(NewPageIndex))
	{
		return;
	}

	PageIndex = NewPageIndex;
	for (int32 Index = 0; Index < PageButtons.Num(); ++Index)
	{
		PageButtons[Index]->SetSelected(Index == PageIndex);
	}
	CellList->ClearChildren();
	Reveals.Reset();
	Sections.Reset();

	// 이름은 모은 것만 보이므로 나머지는 그림만 불러옴
	TArray<FSoftObjectPath> Paths;
	for (const FRootCollectionSection& Section : Collection->GetData()->Pages[PageIndex].Sections)
	{
		for (const FRootCollectionEntry& Entry : Section.Entries)
		{
			Paths.Add(Entry.Icon.ToSoftObjectPath());
			if (Collection->HasFound(Entry.GetId()))
			{
				Paths.Add(Entry.Subject.ToSoftObjectPath());
			}
		}
	}
	if (LoadHandle)
	{
		LoadHandle->CancelHandle();
	}
	LoadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(MoveTemp(Paths),
		FStreamableDelegate::CreateUObject(this, &URootCollectionWidget::FillPage));
}

void URootCollectionWidget::FillPage()
{
	if (!GetSections())
	{
		return;
	}

	CellList->ClearChildren();
	Reveals.Reset();
	Sections.Reset();
	const TArray<FRootCollectionSection>& SectionData = *GetSections();
	for (int32 Index = 0; Index < SectionData.Num(); ++Index)
	{
		Sections.AddDefaulted();
		if (!SectionData[Index].Title.IsEmpty())
		{
			CellList->AddChildToVerticalBox(&CreateHeader(SectionData[Index], Index))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, RootCollectionGap));
		}

		UWrapBox* Cells = WidgetTree->ConstructWidget<UWrapBox>();
		Cells->SetInnerSlotPadding(FVector2D(RootCollectionGap, RootCollectionGap));
		CellList->AddChildToVerticalBox(Cells)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, RootCollectionGap));
		Sections[Index].Cells = Cells;
		UpdateSection(Index);
	}
}

UWidget& URootCollectionWidget::CreateHeader(const FRootCollectionSection& Section, int32 SectionIndex)
{
	const URootCollectionComponent& Collection = *GetCollection();
	const int32 FoundCount = Algo::CountIf(Section.Entries,
		[&Collection](const FRootCollectionEntry& Entry) { return Collection.HasFound(Entry.GetId()); });

	UImage* Arrow = URootUIStyle::CreateImage(*WidgetTree, ArrowTexture, RootDropDownArrowSize);
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, Section.Title, 20);
	URootUIStyle::ApplyTitle(*Title);
	UTextBlock* NewText = URootUIStyle::CreateText(*WidgetTree, FText::GetEmpty(), 14);
	NewText->SetColorAndOpacity(FSlateColor(URootUIStyle::GetTitleColor()));
	UTextBlock* Count = URootUIStyle::CreateText(*WidgetTree, FText::Format(INVTEXT("{0}/{1}"), FText::AsNumber(FoundCount),
		FText::AsNumber(Section.Entries.Num())), 16);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (UWidget* Widget : TArray<UWidget*>{ Arrow, Title, NewText, Count })
	{
		UHorizontalBoxSlot* RowSlot = Row->AddChildToHorizontalBox(Widget);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, Widget == Count ? 0.0f : RootDropDownGap, 0.0f));
		RowSlot->SetVerticalAlignment(VAlign_Center);
		if (Widget == Title)
		{
			RowSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
	}

	URootButton* Button = URootButton::CreateWithContent(*WidgetTree, *Row, FMargin(16.0f, 8.0f), [this, SectionIndex]() { ToggleSection(SectionIndex); });

	FSection& View = Sections[SectionIndex];
	View.Header = Button;
	View.Arrow = Arrow;
	View.NewText = NewText;
	return *Button;
}

bool URootCollectionWidget::IsOpen(int32 SectionIndex) const
{
	// 처음에는 맨 위의 소제목만 펼쳐 둠
	const bool bOpenAtFirst = SectionIndex == 0;
	return ToggledSections.Contains(FIntPoint(PageIndex, SectionIndex)) != bOpenAtFirst;
}

void URootCollectionWidget::ToggleSection(int32 SectionIndex)
{
	const FIntPoint Key(PageIndex, SectionIndex);
	if (ToggledSections.Remove(Key) == 0)
	{
		ToggledSections.Add(Key);
	}
	UpdateSection(SectionIndex);
}

void URootCollectionWidget::UpdateSection(int32 SectionIndex)
{
	const TArray<FRootCollectionSection>* SectionData = GetSections();
	const FSection& View = Sections[SectionIndex];
	UWrapBox* Cells = View.Cells.Get();
	if (!SectionData || !Cells)
	{
		return;
	}

	const bool bOpen = IsOpen(SectionIndex);
	if (URootButton* Header = View.Header.Get())
	{
		ApplyDropDown(*Header, bOpen);
	}
	if (UImage* Arrow = View.Arrow.Get())
	{
		Arrow->SetRenderTransformAngle(bOpen ? 0.0f : -90.0f);
	}

	Cells->ClearChildren();
	Reveals.RemoveAll([SectionIndex](const FReveal& Reveal) { return Reveal.SectionIndex == SectionIndex; });
	Cells->SetVisibility(bOpen ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (bOpen)
	{
		for (const FRootCollectionEntry& Entry : (*SectionData)[SectionIndex].Entries)
		{
			Cells->AddChildToWrapBox(&CreateCell(Entry, SectionIndex));
		}
	}
	UpdateNewCount(SectionIndex);
}

void URootCollectionWidget::UpdateNewCount(int32 SectionIndex)
{
	const TArray<FRootCollectionSection>* SectionData = GetSections();
	UTextBlock* NewText = Sections[SectionIndex].NewText.Get();
	if (!SectionData || !NewText)
	{
		return;
	}

	const URootCollectionComponent& Collection = *GetCollection();
	const int32 NewCount = Algo::CountIf((*SectionData)[SectionIndex].Entries, [&Collection](const FRootCollectionEntry& Entry)
	{
		return Collection.HasFound(Entry.GetId()) && !Collection.IsRevealed(Entry.GetId());
	});
	NewText->SetText(NewCount > 0 ? FText::Format(LOCTEXT("NewCount", "새로 {0}"), FText::AsNumber(NewCount)) : FText::GetEmpty());
}

UWidget& URootCollectionWidget::CreateCell(const FRootCollectionEntry& Entry, int32 SectionIndex)
{
	const URootCollectionComponent& Collection = *GetCollection();
	const FName Id = Entry.GetId();
	const bool bFound = Collection.HasFound(Id);
	const bool bRevealed = bFound && Collection.IsRevealed(Id);

	UImage* Icon = WidgetTree->ConstructWidget<UImage>();
	URootUIStyle::SetImageRegion(*Icon, Entry.Icon.Get(), Entry.IconRegion, GetFittedSize(Entry));
	UBorder* Panel = URootUIStyle::CreatePanel(*WidgetTree, *Icon, RootHiddenCellColor, RootHiddenCellLine, RootCellCornerRadius, FMargin(0.0f));
	UBorderSlot* IconSlot = CastChecked<UBorderSlot>(Icon->Slot);
	IconSlot->SetHorizontalAlignment(HAlign_Center);
	IconSlot->SetVerticalAlignment(VAlign_Center);
	Panel->SetToolTip(URootUIStyle::CreateToolTip(*WidgetTree,
		bFound ? GetCollectionName(Entry.Subject.Get()) : INVTEXT("???"), FText::GetEmpty()));
	ApplyCollectionLight(*Panel, *Icon, bRevealed ? 1.0f : 0.0f, 0.0f);
	UOverlay* Cell = WidgetTree->ConstructWidget<UOverlay>();
	UOverlaySlot* PanelSlot = Cell->AddChildToOverlay(Panel);
	PanelSlot->SetHorizontalAlignment(HAlign_Fill);
	PanelSlot->SetVerticalAlignment(VAlign_Fill);
	if (bFound && !bRevealed)
	{
		Reveals.Add({ Panel, Icon, Id, SectionIndex });

		// 새것은 모서리를 접어 둠. 한 번 본 칸은 다음에 만들 때 붙지 않음
		UImage* Mark = URootUIStyle::CreateImage(*WidgetTree, NewMarkTexture, RootNewMarkSize);
		Mark->SetVisibility(ESlateVisibility::HitTestInvisible);
		UOverlaySlot* MarkSlot = Cell->AddChildToOverlay(Mark);
		MarkSlot->SetHorizontalAlignment(HAlign_Right);
		MarkSlot->SetVerticalAlignment(VAlign_Top);
	}

	USizeBox* Box = WidgetTree->ConstructWidget<USizeBox>();
	Box->SetWidthOverride(RootCollectionCellSize.X);
	Box->SetHeightOverride(RootCollectionCellSize.Y);
	Box->SetContent(Cell);
	return *Box;
}

void URootCollectionWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	URootCollectionComponent* Collection = GetCollection();
	if (!Collection || Reveals.IsEmpty())
	{
		return;
	}

	NextRevealDelay = FMath::Max(NextRevealDelay - InDeltaTime, 0.0f);
	const bool bAnyPlaying = Reveals.ContainsByPredicate([](const FReveal& Reveal) { return Reveal.bStarted; });
	for (FReveal& Reveal : Reveals)
	{
		UBorder* Panel = Reveal.Panel.Get();
		UImage* Icon = Reveal.Icon.Get();
		if (!Panel || !Icon)
		{
			continue;
		}

		if (!Reveal.bStarted)
		{
			if (NextRevealDelay > 0.0f || !IsInView(*Panel))
			{
				continue;
			}
			Reveal.bStarted = true;
			NextRevealDelay = RootRevealInterval;
			Collection->MarkRevealed(Reveal.Id);
			UpdateNewCount(Reveal.SectionIndex);
			URootUIMotion::Play(*Panel, ERootMotion::Pop, RootRevealPopAmount);

			// 여러 개가 잇따라 밝혀질 때는 처음에만 소리를 냄
			if (!bAnyPlaying)
			{
				URootAudioSubsystem::Play(this, ERootSound::Pickup);
			}
		}

		Reveal.Time += InDeltaTime;
		const float Progress = FMath::Clamp(Reveal.Time / RootRevealTime, 0.0f, 1.0f);
		ApplyCollectionLight(*Panel, *Icon, FMath::SmoothStep(0.0f, 1.0f, Progress), 0.38f * FMath::Sin(Progress * UE_PI));
	}
	Reveals.RemoveAll([](const FReveal& Reveal) { return !Reveal.Panel.IsValid() || Reveal.Time >= RootRevealTime; });
}

bool URootCollectionWidget::IsInView(const UBorder& Panel) const
{
	// 아직 한 번도 그리지 않은 칸은 크기가 0
	const FGeometry& PanelGeometry = Panel.GetCachedGeometry();
	if (!Viewport.IsValid() || PanelGeometry.GetLocalSize().IsNearlyZero())
	{
		return false;
	}
	const FSlateRect ViewRect = Viewport->GetCachedGeometry().GetLayoutBoundingRect();
	return ViewRect.ContainsPoint(PanelGeometry.GetLayoutBoundingRect().GetCenter());
}

URootCollectionComponent* URootCollectionWidget::GetCollection() const
{
	const ARootPlayerState* RootPlayerState = GetOwningPlayerState<ARootPlayerState>();
	return RootPlayerState ? RootPlayerState->GetCollection() : nullptr;
}

const TArray<FRootCollectionSection>* URootCollectionWidget::GetSections() const
{
	const URootCollectionComponent* Collection = GetCollection();
	const URootCollectionData* Data = Collection ? Collection->GetData() : nullptr;
	return Data && Data->Pages.IsValidIndex(PageIndex) ? &Data->Pages[PageIndex].Sections : nullptr;
}

#undef LOCTEXT_NAMESPACE
