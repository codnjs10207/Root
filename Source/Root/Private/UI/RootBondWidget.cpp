#include "UI/RootBondWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/ScrollBoxSlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameState.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Inventory/RootItemData.h"
#include "Player/RootPlayerController.h"
#include "Resident/RootAffinityComponent.h"
#include "Resident/RootResidentData.h"
#include "TimerManager.h"
#include "UI/RootButton.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootBondWidget"

namespace
{
	const FVector2D RootBondSize(1240.0, 780.0);
	const FVector2D RootBondListFace(72.0, 81.0);
	const FVector2D RootBondPageFace(200.0, 225.0);
	constexpr float RootBondListWidth = 420.0f;
	constexpr float RootBondGiftSize = 56.0f;
	const FLinearColor RootBondRowColor = FLinearColor::FromSRGBColor(FColor(30, 22, 14, 190));
	const FLinearColor RootBondRowLine = FLinearColor::FromSRGBColor(FColor(120, 86, 44));
	const FLinearColor RootBondOpenLine = FLinearColor::FromSRGBColor(FColor(255, 206, 96));
	const FLinearColor RootBondFaintColor = FLinearColor::FromSRGBColor(FColor(170, 150, 120));
	const FLinearColor RootBondBarColor = FLinearColor::FromSRGBColor(FColor(232, 74, 96));

	UHorizontalBoxSlot* AddToBondRow(UHorizontalBox& Row, UWidget& Widget, float Gap)
	{
		UHorizontalBoxSlot* RowSlot = Row.AddChildToHorizontalBox(&Widget);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, Gap, 0.0f));
		RowSlot->SetVerticalAlignment(VAlign_Center);
		return RowSlot;
	}

	UImage* CreateFace(UWidgetTree& WidgetTree, const URootResidentData& Resident, const FVector2D& Size, bool bMet)
	{
		UImage* Face = WidgetTree.ConstructWidget<UImage>();
		URootUIStyle::SetImageRegion(*Face, Resident.FaceSheet, URootResidentData::GetFaceUV(ERootFace::Normal), Size);
		Face->SetColorAndOpacity(bMet ? FLinearColor::White : FLinearColor(0.0f, 0.0f, 0.0f, 0.7f));
		return Face;
	}
}

URootBondWidget::URootBondWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> HeartFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Heart"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> EmptyHeartFinder(TEXT("/Game/Root/Art/Icons/T_Icon_HeartEmpty"));
	HeartTexture = HeartFinder.Object;
	EmptyHeartTexture = EmptyHeartFinder.Object;
}

const URootAffinityComponent* URootBondWidget::GetAffinity() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState ? RootGameState->GetAffinity() : nullptr;
}

void URootBondWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(CreateTitleRow())->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	ResidentList = WidgetTree->ConstructWidget<UScrollBox>();
	USizeBox* ListBox = WidgetTree->ConstructWidget<USizeBox>();
	ListBox->SetWidthOverride(RootBondListWidth);
	ListBox->AddChild(ResidentList);
	Body->AddChildToHorizontalBox(ListBox)->SetPadding(FMargin(0.0f, 0.0f, 24.0f, 0.0f));
	Page = WidgetTree->ConstructWidget<UScrollBox>();
	Body->AddChildToHorizontalBox(Page)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *Column));
	WindowSlot->SetAnchors(FAnchors(0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetSize(RootBondSize);
}

void URootBondWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 처음에는 가장 먼저 만난 주민을 보여 줌
	const URootAffinityComponent* Affinity = GetAffinity();
	if (Affinity && !Selected && !Affinity->GetState().Bonds.IsEmpty())
	{
		Selected = Affinity->GetState().Bonds[0].Resident;
	}
	Refresh();
}

UWidget* URootBondWidget::CreateTitleRow()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "호감도"), 28);
	URootUIStyle::ApplyTitle(*Title);
	AddToBondRow(*Row, *Title, 0.0f)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	AddToBondRow(*Row, *URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
	}), 0.0f);
	return Row;
}

void URootBondWidget::Refresh()
{
	RefreshList();
	ShowResident();
}

void URootBondWidget::RefreshList()
{
	const float ScrollOffset = ResidentList->GetScrollOffset();
	ResidentList->ClearChildren();
	if (const URootAffinityComponent* Affinity = GetAffinity())
	{
		for (URootResidentData* Resident : Affinity->GetResidents())
		{
			CastChecked<UScrollBoxSlot>(ResidentList->AddChild(CreateResidentRow(*Resident)))->SetPadding(FMargin(0.0f, 0.0f, 8.0f, 8.0f));
		}
	}
	ResidentList->SetScrollOffset(ScrollOffset);
}

UWidget* URootBondWidget::CreateResidentRow(URootResidentData& Resident)
{
	const URootAffinityComponent* Affinity = GetAffinity();
	const bool bMet = Affinity->FindBond(&Resident) != nullptr;

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	const FText Name = !bMet ? INVTEXT("???") : Affinity->GetPartner() == &Resident
		? FText::Format(LOCTEXT("PartnerName", "{0} (연인)"), Resident.DisplayName) : Resident.DisplayName;
	Texts->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree, Name, 20));
	if (bMet)
	{
		Texts->AddChildToVerticalBox(CreateHearts(Resident, 24.0f))->SetPadding(FMargin(0.0f, 6.0f, 0.0f, 0.0f));
	}

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToBondRow(*Row, *CreateFace(*WidgetTree, Resident, RootBondListFace, bMet), 14.0f);
	AddToBondRow(*Row, *Texts, 0.0f)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UBorder* Panel = URootUIStyle::CreatePanel(*WidgetTree, *Row, RootBondRowColor,
		Selected == &Resident ? RootBondOpenLine : RootBondRowLine, 10.0f, FMargin(12.0f, 6.0f));
	URootButton* Button = URootButton::CreateWithContent(*WidgetTree, *Panel, FMargin(0.0f), [this, &Resident]()
	{
		Selected = &Resident;
		// 누른 버튼이 자기 처리 도중에 지워지지 않도록 다음 틱에 다시 만듦
		GetWorld()->GetTimerManager().SetTimerForNextTick(this, &URootBondWidget::Refresh);
	});
	Button->SetIsEnabled(bMet);
	return Button;
}

UWidget* URootBondWidget::CreateHearts(const URootResidentData& Resident, float Size)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	const int32 Hearts = GetAffinity()->GetHearts(&Resident);
	for (int32 Index = 0; Index < Resident.GetMaxHearts(); ++Index)
	{
		AddToBondRow(*Row, *URootUIStyle::CreateImage(*WidgetTree, Index < Hearts ? HeartTexture : EmptyHeartTexture, Size), 4.0f);
	}
	return Row;
}

void URootBondWidget::AddHeading(const FText& Text)
{
	UTextBlock* Heading = URootUIStyle::CreateText(*WidgetTree, Text, 20);
	URootUIStyle::ApplyTitle(*Heading);
	CastChecked<UScrollBoxSlot>(Page->AddChild(Heading))->SetPadding(FMargin(0.0f, 22.0f, 0.0f, 8.0f));
}

void URootBondWidget::AddLine(const FText& Text, bool bFaint)
{
	UTextBlock* Line = URootUIStyle::CreateText(*WidgetTree, Text, 17);
	Line->SetAutoWrapText(true);
	if (bFaint)
	{
		Line->SetColorAndOpacity(FSlateColor(RootBondFaintColor));
	}
	CastChecked<UScrollBoxSlot>(Page->AddChild(Line))->SetPadding(FMargin(0.0f, 2.0f, 12.0f, 4.0f));
}

void URootBondWidget::ShowResident()
{
	Page->ClearChildren();
	URootUIMotion::Play(*Page, ERootMotion::Fade);
	const URootAffinityComponent* Affinity = GetAffinity();
	const FRootBond* Bond = Affinity ? Affinity->FindBond(Selected) : nullptr;
	if (!Bond)
	{
		AddLine(LOCTEXT("Empty", "아직 만난 주민이 없습니다. 광장에서 주민에게 말을 걸어 보세요."), true);
		return;
	}

	const URootResidentData& Resident = *Selected;
	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	UTextBlock* Name = URootUIStyle::CreateText(*WidgetTree, Resident.DisplayName, 28);
	URootUIStyle::ApplyTitle(*Name);
	Texts->AddChildToVerticalBox(Name);
	Texts->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree, Resident.Role, 17));
	Texts->AddChildToVerticalBox(CreateHearts(Resident, 34.0f))->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 8.0f));

	if (Bond->Hearts < Resident.GetMaxHearts())
	{
		UProgressBar* Progress = WidgetTree->ConstructWidget<UProgressBar>();
		URootUIStyle::ApplyProgressBar(*Progress);
		Progress->SetFillColorAndOpacity(RootBondBarColor);
		Progress->SetPercent(Affinity->GetHeartProgress(Resident));
		USizeBox* ProgressBox = WidgetTree->ConstructWidget<USizeBox>();
		ProgressBox->SetWidthOverride(300.0f);
		ProgressBox->SetHeightOverride(20.0f);
		ProgressBox->AddChild(Progress);
		Texts->AddChildToVerticalBox(ProgressBox)->SetHorizontalAlignment(HAlign_Left);
	}

	UHorizontalBox* Header = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToBondRow(*Header, *CreateFace(*WidgetTree, Resident, RootBondPageFace, true), 20.0f);
	AddToBondRow(*Header, *Texts, 0.0f)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	Page->AddChild(Header);
	AddLine(Resident.Description, false);

	const FRootFavor* Favor = Affinity->GetPendingFavor(Resident);
	if (Favor && Bond->bFavorAsked)
	{
		AddHeading(LOCTEXT("Favor", "부탁"));
		AddLine(Affinity->DescribeFavor(Resident), false);
	}
	AddGifts(Resident, *Bond);
	AddStories(Resident, *Bond);
}

void URootBondWidget::AddGifts(const URootResidentData& Resident, const FRootBond& Bond)
{
	AddHeading(LOCTEXT("Gifts", "준 선물"));
	if (Bond.GivenItems.IsEmpty())
	{
		AddLine(LOCTEXT("NoGifts", "아직 선물한 적이 없습니다."), true);
		return;
	}

	const TPair<ERootGiftTaste, FText> Tastes[] =
	{
		{ ERootGiftTaste::Love, LOCTEXT("Love", "아주 좋아함") },
		{ ERootGiftTaste::Like, LOCTEXT("Like", "좋아함") },
		{ ERootGiftTaste::Normal, LOCTEXT("Normal", "보통") },
		{ ERootGiftTaste::Dislike, LOCTEXT("Dislike", "싫어함") }
	};
	for (const TPair<ERootGiftTaste, FText>& Taste : Tastes)
	{
		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		USizeBox* LabelBox = WidgetTree->ConstructWidget<USizeBox>();
		LabelBox->SetWidthOverride(130.0f);
		LabelBox->AddChild(URootUIStyle::CreateText(*WidgetTree, Taste.Value, 17));
		AddToBondRow(*Row, *LabelBox, 0.0f);

		bool bAny = false;
		for (const URootItemData* Item : Bond.GivenItems)
		{
			if (Resident.GetTaste(Item) == Taste.Key)
			{
				UImage* Icon = URootUIStyle::CreateImage(*WidgetTree, Item->Icon, RootBondGiftSize);
				Icon->SetToolTip(URootUIStyle::CreateToolTip(*WidgetTree, Item->DisplayName, FText::GetEmpty()));
				AddToBondRow(*Row, *Icon, 8.0f);
				bAny = true;
			}
		}
		if (bAny)
		{
			CastChecked<UScrollBoxSlot>(Page->AddChild(Row))->SetPadding(FMargin(0.0f, 2.0f));
		}
	}
}

void URootBondWidget::AddStories(const URootResidentData& Resident, const FRootBond& Bond)
{
	if (Resident.Stories.IsEmpty())
	{
		return;
	}

	AddHeading(LOCTEXT("Stories", "이야기"));
	for (int32 Index = 0; Index < Resident.Stories.Num(); ++Index)
	{
		const FRootStory& Story = Resident.Stories[Index];
		const bool bSeen = Index < Bond.SeenStories;
		AddLine(bSeen
			? FText::Format(LOCTEXT("Seen", "{0}. {1}"), FText::AsNumber(Index + 1), Story.Title)
			: FText::Format(LOCTEXT("Locked", "{0}. ??? (하트 {1}칸)"), FText::AsNumber(Index + 1), FText::AsNumber(Story.RequiredHearts)), !bSeen);
	}
}

#undef LOCTEXT_NAMESPACE
