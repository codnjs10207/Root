#include "UI/RootCommunicatorWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Building/RootCabinInterior.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Dungeon/RootPowerLine.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Farming/RootCropData.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootCommissionComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Quest/RootQuestData.h"
#include "UI/RootAlbumWidget.h"
#include "UI/RootButton.h"
#include "UI/RootForecastMapWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"

#define LOCTEXT_NAMESPACE "RootCommunicatorWidget"

namespace
{
	const FVector2D RootCommunicatorSize(1500.0, 880.0);
	constexpr float RootTabIconSize = 48.0f;
	constexpr float RootTabLockSize = 24.0f;
	constexpr float RootTabWidth = 150.0f;
	constexpr float RootForecastMapHeight = 360.0f;
	constexpr int32 RootQuestColumns = 6;
	constexpr float RootQuestTileWidth = 176.0f;
	constexpr float RootQuestTileHeight = 126.0f;

	const FLinearColor RootScreenFill = FLinearColor::FromSRGBColor(FColor(8, 30, 20));
	const FLinearColor RootScreenPanel = FLinearColor::FromSRGBColor(FColor(11, 40, 27));
	const FLinearColor RootScreenBright = FLinearColor::FromSRGBColor(FColor(24, 80, 50));
	const FLinearColor RootScreenLine = FLinearColor::FromSRGBColor(FColor(60, 150, 96));
	const FLinearColor RootScreenText = FLinearColor::FromSRGBColor(FColor(120, 255, 170));
	const FLinearColor RootScreenDim = FLinearColor::FromSRGBColor(FColor(120, 200, 150));
	const FLinearColor RootScreenGold = FLinearColor::FromSRGBColor(FColor(255, 214, 110));

	UTextBlock* CreateScreenText(UWidgetTree& WidgetTree, const FText& Text, int32 FontSize, const FLinearColor& Color = RootScreenText)
	{
		UTextBlock* TextBlock = URootUIStyle::CreateText(WidgetTree, Text, FontSize);
		TextBlock->SetColorAndOpacity(FSlateColor(Color));
		return TextBlock;
	}

	UHorizontalBoxSlot* AddToRow(UHorizontalBox& Row, UWidget& Widget, bool bFill, float Gap = 0.0f)
	{
		UHorizontalBoxSlot* RowSlot = Row.AddChildToHorizontalBox(&Widget);
		RowSlot->SetVerticalAlignment(VAlign_Center);
		RowSlot->SetPadding(FMargin(0.0f, 0.0f, Gap, 0.0f));
		if (bFill)
		{
			RowSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		}
		return RowSlot;
	}

	FText GetRegionName(const URootWeatherData* Region)
	{
		return Region && !Region->RegionName.IsEmpty() ? Region->RegionName : LOCTEXT("ClearRegion", "맑은 고원");
	}

	FText GetSettlementLockText()
	{
		return LOCTEXT("SettlementLocked", "모든 동력을 해결하면 잠금이 해제됩니다");
	}

	FText DescribeHeading(float Heading)
	{
		const FText Names[] =
		{
			LOCTEXT("North", "북"), LOCTEXT("NorthEast", "북동"), LOCTEXT("East", "동"), LOCTEXT("SouthEast", "남동"),
			LOCTEXT("South", "남"), LOCTEXT("SouthWest", "남서"), LOCTEXT("West", "서"), LOCTEXT("NorthWest", "북서")
		};
		const int32 Index = FMath::RoundToInt32(Heading / 45.0f) % UE_ARRAY_COUNT(Names);
		return FText::Format(LOCTEXT("HeadingFormat", "{0} {1}도"), Names[Index], FText::AsNumber(FMath::RoundToInt32(Heading)));
	}

	FText DescribeTime(float MinuteOfDay)
	{
		const int32 Minute = FMath::RoundToInt32(MinuteOfDay);
		return FText::FromString(FString::Printf(TEXT("%02d:%02d"), Minute / 60, Minute % 60));
	}

	FText DescribeCropEffects(const URootWeatherData* Weather)
	{
		TArray<FText> Lines;
		if (Weather)
		{
			for (const FRootWeatherCropEffect& Effect : Weather->CropEffects)
			{
				if (!Effect.Crop)
				{
					continue;
				}
				if (Effect.bStopsGrowth)
				{
					Lines.Add(FText::Format(LOCTEXT("CropStops", "{0} 성장 멈춤"), Effect.Crop->DisplayName));
				}
				if (Effect.BonusHarvest > 0)
				{
					Lines.Add(FText::Format(LOCTEXT("CropBonus", "{0} 수확 +{1}"), Effect.Crop->DisplayName, FText::AsNumber(Effect.BonusHarvest)));
				}
				if (Effect.RustChance > 0.0f)
				{
					Lines.Add(FText::Format(LOCTEXT("CropRust", "{0} 녹슴 {1}"), Effect.Crop->DisplayName, FText::AsPercent(Effect.RustChance)));
				}
			}
		}
		return Lines.IsEmpty() ? LOCTEXT("CropNormal", "영향 없음") : FText::Join(INVTEXT(", "), Lines);
	}

	FText DescribeGround(const URootWeatherData* Weather)
	{
		if (Weather && !Weather->WindVelocity.IsNearlyZero())
		{
			return LOCTEXT("GroundWindy", "바람에 몸이 밀림");
		}

		const bool bSlippery = Weather && Weather->GroundFrictionScale < 1.0f;
		const bool bSlowsPets = Weather && Weather->PetSpeedScale < 1.0f;
		if (bSlippery && bSlowsPets)
		{
			return LOCTEXT("GroundBoth", "미끄러움, 펫이 느려짐");
		}
		if (bSlippery)
		{
			return LOCTEXT("GroundSlippery", "미끄러움");
		}
		return bSlowsPets ? LOCTEXT("GroundSlow", "펫이 느려짐") : LOCTEXT("GroundNormal", "보통");
	}

	FText DescribeDistance(const FRootForecast& Today, const FRootForecast& Tomorrow)
	{
		if (Tomorrow.Distance <= 0.0f)
		{
			return LOCTEXT("NoTravel", "정착 중, 이동하지 않음");
		}

		FNumberFormattingOptions Format;
		Format.SetMinimumFractionalDigits(1);
		Format.SetMaximumFractionalDigits(1);
		FNumberFormattingOptions SignedFormat = Format;
		SignedFormat.SetAlwaysSign(true);
		return FText::Format(LOCTEXT("DistanceFormat", "{0}km (오늘보다 {1}km)"),
			FText::AsNumber(Tomorrow.Distance, &Format), FText::AsNumber(Tomorrow.Distance - Today.Distance, &SignedFormat));
	}
}

URootCommunicatorWidget::URootCommunicatorWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> ForecastFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Forecast"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> CommissionFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Commission"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> QuestFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Quest"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> AlbumFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Album"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> CabinFinder(TEXT("/Game/Root/Art/Icons/T_Icon_CabinUpgrade"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> SettlementFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Settlement"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> LockFinder(TEXT("/Game/Root/Art/Icons/T_Icon_Lock"));
	TabTextures = { ForecastFinder.Object, CommissionFinder.Object, QuestFinder.Object, AlbumFinder.Object, CabinFinder.Object,
		SettlementFinder.Object };
	LockTexture = LockFinder.Object;
	SetIsFocusable(true);
}

ARootGameState* URootCommunicatorWidget::GetRootGameState() const
{
	return GetWorld()->GetGameState<ARootGameState>();
}

ARootPlayerState* URootCommunicatorWidget::GetUser() const
{
	const APlayerController* PlayerController = GetOwningPlayer();
	return PlayerController ? PlayerController->GetPlayerState<ARootPlayerState>() : nullptr;
}

UBorder* URootCommunicatorWidget::CreateScreenPanel(UWidget& Content, const FMargin& PanelPadding, bool bBright)
{
	return URootUIStyle::CreatePanel(*WidgetTree, Content, bBright ? RootScreenBright : RootScreenPanel,
		bBright ? RootScreenText : RootScreenLine, 8.0f, PanelPadding);
}

void URootCommunicatorWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	UCanvasPanel* Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UBorder* Screen = URootUIStyle::CreatePanel(*WidgetTree, *Column, RootScreenFill,
		FLinearColor::FromSRGBColor(FColor(150, 100, 50)), 26.0f, FMargin(36.0f, 24.0f));
	USizeBox* ScreenBox = WidgetTree->ConstructWidget<USizeBox>();
	ScreenBox->SetWidthOverride(RootCommunicatorSize.X);
	ScreenBox->SetHeightOverride(RootCommunicatorSize.Y);
	ScreenBox->SetContent(Screen);

	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(URootUIStyle::CreateWindow(*WidgetTree, *ScreenBox));
	WindowSlot->SetAnchors(FAnchors(0.5f, 0.5f));
	WindowSlot->SetAlignment(FVector2D(0.5, 0.5));
	WindowSlot->SetPosition(FVector2D::ZeroVector);
	WindowSlot->SetAutoSize(true);

	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(TitleRow)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
	AddToRow(*TitleRow, *CreateScreenText(*WidgetTree, LOCTEXT("Title", "통신기"), 30), false, 24.0f);
	AddToRow(*TitleRow, *CreateScreenText(*WidgetTree, LOCTEXT("Connected", "중앙 관제소 연결됨"), 15, RootScreenLine), true);
	AddToRow(*TitleRow, *URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
	}), false);

	UHorizontalBox* Body = WidgetTree->ConstructWidget<UHorizontalBox>();
	Column->AddChildToVerticalBox(Body)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	UVerticalBox* TabColumn = WidgetTree->ConstructWidget<UVerticalBox>();
	Body->AddChildToHorizontalBox(TabColumn)->SetPadding(FMargin(0.0f, 0.0f, 30.0f, 0.0f));
	const FText TabNames[] =
	{
		LOCTEXT("ForecastTab", "내일 날씨"), LOCTEXT("CommissionTab", "받은 의뢰"), LOCTEXT("QuestTab", "퀘스트"),
		LOCTEXT("AlbumTab", "사진 앨범"), LOCTEXT("CabinTab", "집 증축"), LOCTEXT("SettlementTab", "지역 정착")
	};
	static_assert(UE_ARRAY_COUNT(TabNames) == static_cast<int32>(ETab::Count));
	for (int32 Index = 0; Index < static_cast<int32>(ETab::Count); ++Index)
	{
		UVerticalBox* TabContent = WidgetTree->ConstructWidget<UVerticalBox>();
		TabContent->AddChildToVerticalBox(CreateTabIcon(static_cast<ETab>(Index)))
			->SetHorizontalAlignment(HAlign_Center);
		UVerticalBoxSlot* NameSlot = TabContent->AddChildToVerticalBox(URootUIStyle::CreateText(*WidgetTree, TabNames[Index], 17));
		NameSlot->SetHorizontalAlignment(HAlign_Center);
		NameSlot->SetPadding(FMargin(0.0f, 5.0f, 0.0f, 0.0f));

		URootButton* Button = URootButton::CreateWithContent(*WidgetTree, *TabContent, FMargin(3.0f, 10.0f), [this, Index]()
		{
			ShowTab(static_cast<ETab>(Index));
		});
		if (Index == static_cast<int32>(ETab::Settlement) && !ARootPowerLine::AreAllRestored(GetWorld()))
		{
			Button->SetToolTip(URootUIStyle::CreateToolTip(*WidgetTree, TabNames[Index], GetSettlementLockText()));
		}
		USizeBox* ButtonBox = WidgetTree->ConstructWidget<USizeBox>();
		ButtonBox->SetWidthOverride(RootTabWidth);
		ButtonBox->SetContent(Button);
		TabColumn->AddChildToVerticalBox(ButtonBox)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
		TabButtons.Add(Button);
	}

	Page = WidgetTree->ConstructWidget<UVerticalBox>();
	Body->AddChildToHorizontalBox(Page)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
}

void URootCommunicatorWidget::NativeConstruct()
{
	Super::NativeConstruct();

	ShowTab(ETab::Forecast);
}

void URootCommunicatorWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 빈 곳을 눌러 초점이 게임 화면으로 넘어간 동안에는 게임 쪽 입력으로 확인
	const APlayerController* PlayerController = GetOwningPlayer();
	if (PlayerController && PlayerController->WasInputKeyJustPressed(EKeys::Tab))
	{
		StepTab(1);
	}
}

FReply URootCommunicatorWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Tab)
	{
		StepTab(InKeyEvent.IsShiftDown() ? -1 : 1);
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

UWidget* URootCommunicatorWidget::CreateTabIcon(ETab Tab)
{
	UImage* Icon = URootUIStyle::CreateImage(*WidgetTree, TabTextures[static_cast<int32>(Tab)], RootTabIconSize);
	if (Tab != ETab::Settlement || ARootPowerLine::AreAllRestored(GetWorld()))
	{
		return Icon;
	}

	Icon->SetRenderOpacity(0.45f);
	UOverlay* Overlay = WidgetTree->ConstructWidget<UOverlay>();
	Overlay->AddChildToOverlay(Icon)->SetPadding(FMargin(RootTabLockSize * 0.5f, 0.0f));
	UOverlaySlot* LockSlot = Overlay->AddChildToOverlay(URootUIStyle::CreateImage(*WidgetTree, LockTexture, RootTabLockSize));
	LockSlot->SetHorizontalAlignment(HAlign_Left);
	LockSlot->SetVerticalAlignment(VAlign_Top);
	return Overlay;
}

void URootCommunicatorWidget::StepTab(int32 Step)
{
	constexpr int32 TabCount = static_cast<int32>(ETab::Count);
	ShowTab(static_cast<ETab>((static_cast<int32>(CurrentTab) + Step + TabCount) % TabCount));
}

void URootCommunicatorWidget::ShowTab(ETab NewTab)
{
	// 같은 탭의 내용만 새로 쓸 때는 깜빡이지 않게 함
	if (CurrentTab != NewTab)
	{
		URootUIMotion::Play(*Page, ERootMotion::Fade);
	}
	CurrentTab = NewTab;
	for (int32 Index = 0; Index < TabButtons.Num(); ++Index)
	{
		TabButtons[Index]->SetSelected(Index == static_cast<int32>(NewTab));
	}

	Page->ClearChildren();
	switch (NewTab)
	{
	case ETab::Forecast:
		ShowForecast();
		break;
	case ETab::Commission:
		ShowCommissions();
		break;
	case ETab::Quest:
		ShowQuests();
		break;
	case ETab::Album:
		ShowAlbum();
		break;
	case ETab::Cabin:
		ShowCabin();
		break;
	default:
		ShowSettlement();
		break;
	}

	// 누른 버튼이 사라져도 키 입력을 계속 받음
	SetKeyboardFocus();
}

void URootCommunicatorWidget::AddTitle(const FText& Text, const FText& Note)
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToRow(*Row, *CreateScreenText(*WidgetTree, Text, 24), true);
	AddToRow(*Row, *CreateScreenText(*WidgetTree, Note, 16, RootScreenDim), false);
	Page->AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
}

void URootCommunicatorWidget::AddNote(const FText& Text)
{
	UTextBlock* Note = CreateScreenText(*WidgetTree, Text, 17, RootScreenDim);
	Note->SetAutoWrapText(true);
	Page->AddChildToVerticalBox(Note)->SetPadding(FMargin(0.0f, 10.0f));
}

void URootCommunicatorWidget::ShowForecast()
{
	const ARootGameState* RootGameState = GetRootGameState();
	if (!RootGameState)
	{
		return;
	}

	URootForecastMapWidget* Map = CreateWidget<URootForecastMapWidget>(this, URootForecastMapWidget::StaticClass());
	Map->SetForecast(RootGameState->GetToday(), RootGameState->GetTomorrow(),
		HashCombine(RootGameState->GetWorldSeed(), RootGameState->GetCurrentDay()));
	Map->SetSettledRegion(RootGameState->GetSettledRegion());
	USizeBox* MapBox = WidgetTree->ConstructWidget<USizeBox>();
	MapBox->SetHeightOverride(RootForecastMapHeight);
	MapBox->SetContent(Map);
	Page->AddChildToVerticalBox(CreateScreenPanel(*MapBox, FMargin(3.0f)))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 16.0f));
	Page->AddChildToVerticalBox(CreateForecastTable(*RootGameState));
}

UWidget* URootCommunicatorWidget::CreateForecastTable(const ARootGameState& RootGameState)
{
	const FRootForecast& Tomorrow = RootGameState.GetTomorrow();
	const URootWeatherData* Weather = Tomorrow.Weather;
	const bool bHasAdvice = Weather && !Weather->Advice.IsEmpty();
	const TPair<FText, FText> Cells[] =
	{
		{ LOCTEXT("WeatherRow", "날씨"), Weather ? Weather->DisplayName : LOCTEXT("Clear", "맑음") },
		{ LOCTEXT("DistanceRow", "이동 거리"), DescribeDistance(RootGameState.GetToday(), Tomorrow) },
		{ LOCTEXT("HeadingRow", "방향"), DescribeHeading(Tomorrow.Heading) },
		{ LOCTEXT("RegionRow", "도착 지점"), GetRegionName(RootGameState.IsSettled() ? RootGameState.GetSettledRegion() : Weather) },
		{ LOCTEXT("RainRow", "비"), Weather && Weather->bWatersCrops
			? LOCTEXT("Rain", "하루 종일, 밭에 윤활유를 안 줘도 됨") : LOCTEXT("NoRain", "없음, 밭에 윤활유를 줘야 함") },
		{ LOCTEXT("CropRow", "작물"), DescribeCropEffects(Weather) },
		{ LOCTEXT("GroundRow", "바닥"), DescribeGround(Weather) },
		{ LOCTEXT("AdviceRow", "주의"), bHasAdvice ? Weather->Advice : LOCTEXT("NoAdvice", "따로 준비할 것 없음") },
		{ LOCTEXT("SunriseRow", "해 뜨는 시각"), DescribeTime(RootGameState.GetSunriseMinute()) },
		{ LOCTEXT("SunsetRow", "해 지는 시각"), DescribeTime(RootGameState.GetSunsetMinute()) }
	};

	// 왼쪽 열을 위에서 아래로 채운 뒤 오른쪽 열로 넘어감
	constexpr int32 RowsPerColumn = UE_ARRAY_COUNT(Cells) / 2;
	UHorizontalBox* Table = WidgetTree->ConstructWidget<UHorizontalBox>();
	for (int32 ColumnIndex = 0; ColumnIndex < 2; ++ColumnIndex)
	{
		UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
		for (int32 RowIndex = 0; RowIndex < RowsPerColumn; ++RowIndex)
		{
			const int32 CellIndex = ColumnIndex * RowsPerColumn + RowIndex;
			USizeBox* NameBox = WidgetTree->ConstructWidget<USizeBox>();
			NameBox->SetWidthOverride(140.0f);
			NameBox->SetContent(CreateScreenText(*WidgetTree, Cells[CellIndex].Key, 16, RootScreenDim));

			UTextBlock* ValueText = CreateScreenText(*WidgetTree, Cells[CellIndex].Value, 17, CellIndex < 2 ? RootScreenGold : RootScreenText);
			ValueText->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
			UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
			AddToRow(*Row, *NameBox, false, 10.0f);
			AddToRow(*Row, *ValueText, true);

			UBorder* RowPanel = URootUIStyle::CreatePanel(*WidgetTree, *Row, RowIndex % 2 == 0 ? RootScreenPanel : RootScreenFill,
				RootScreenBright, 0.0f, FMargin(18.0f, 9.0f));
			Column->AddChildToVerticalBox(RowPanel);
		}
		AddToRow(*Table, *Column, true, ColumnIndex == 0 ? 8.0f : 0.0f);
	}
	return Table;
}

void URootCommunicatorWidget::ShowCommissions()
{
	ARootGameState* RootGameState = GetRootGameState();
	ARootPlayerState* User = GetUser();
	if (!RootGameState || !User)
	{
		return;
	}

	const TArray<FRootCommission>& Commissions = RootGameState->GetCommissions()->GetCommissions();
	AddTitle(LOCTEXT("CommissionTitle", "받은 의뢰"), FText::Format(LOCTEXT("CommissionCount", "{0}건"), FText::AsNumber(Commissions.Num())));
	if (Commissions.IsEmpty())
	{
		AddNote(LOCTEXT("NoCommission", "지금은 받은 의뢰가 없습니다. 중앙 관제소가 이틀에 한 번쯤 새 의뢰를 보내옵니다."));
		return;
	}

	for (int32 Index = 0; Index < Commissions.Num(); ++Index)
	{
		const FRootCommission& Commission = Commissions[Index];
		const bool bReady = URootCommissionComponent::CanDeliver(*User, Commission);

		UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
		Texts->AddChildToVerticalBox(CreateScreenText(*WidgetTree, FText::Format(LOCTEXT("CommissionName", "{0} {1}개 보내기"),
			Commission.Item->DisplayName, FText::AsNumber(Commission.Count)), 20));
		Texts->AddChildToVerticalBox(CreateScreenText(*WidgetTree, FText::Format(LOCTEXT("CommissionDetail", "가진 것 {0}개, 보상 {1} 코인"),
			FText::AsNumber(User->GetInventory()->GetItemCount(Commission.Item)), FText::AsNumber(Commission.RewardCoins)), 16, RootScreenGold));

		URootButton* SendButton = URootButton::Create(*WidgetTree, LOCTEXT("Send", "보내기"), 18, [this, Index]()
		{
			ARootGameState* CurrentGameState = GetRootGameState();
			ARootPlayerState* Sender = GetUser();
			if (CurrentGameState && Sender)
			{
				CurrentGameState->GetCommissions()->Deliver(*Sender, Index);
			}
			ShowTab(ETab::Commission);
		});
		SendButton->SetIsEnabled(bReady);

		UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
		AddToRow(*Row, *URootUIStyle::CreateImage(*WidgetTree, Commission.Item->Icon, 72.0f), false, 20.0f);
		AddToRow(*Row, *Texts, true);
		AddToRow(*Row, *SendButton, false);
		Page->AddChildToVerticalBox(CreateScreenPanel(*Row, FMargin(20.0f, 14.0f), bReady))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 12.0f));
	}
}

void URootCommunicatorWidget::ShowQuests()
{
	const ARootGameState* RootGameState = GetRootGameState();
	if (!RootGameState)
	{
		return;
	}

	URootQuestComponent* Quests = RootGameState->GetQuests();
	Quests->MarkSeen();

	int32 CompletedCount = 0;
	UUniformGridPanel* Grid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	Grid->SetSlotPadding(FMargin(0.0f, 0.0f, 12.0f, 12.0f));
	for (int32 Index = 0; Index < Quests->GetQuests().Num(); ++Index)
	{
		CompletedCount += Quests->IsCompleted(Quests->GetQuests()[Index]) ? 1 : 0;
		Grid->AddChildToUniformGrid(CreateQuestTile(Index), Index / RootQuestColumns, Index % RootQuestColumns);
	}

	AddTitle(LOCTEXT("QuestTitle", "퀘스트"), FText::Format(LOCTEXT("QuestCount", "완료 {0} / 전체 {1}"),
		FText::AsNumber(CompletedCount), FText::AsNumber(Quests->GetQuests().Num())));

	if (const URootQuestData* Current = Quests->GetCurrentQuest())
	{
		UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
		Texts->AddChildToVerticalBox(CreateScreenText(*WidgetTree,
			FText::Format(LOCTEXT("CurrentQuest", "진행 중: {0}"), Current->Title), 20, RootScreenGold));
		UTextBlock* Description = CreateScreenText(*WidgetTree, FRootKeys::Describe(Current->Description), 16);
		Description->SetAutoWrapText(true);
		Texts->AddChildToVerticalBox(Description)->SetPadding(FMargin(0.0f, 6.0f));
		Texts->AddChildToVerticalBox(CreateScreenText(*WidgetTree, Quests->DescribeObjectives(*Current), 16, RootScreenDim));
		Page->AddChildToVerticalBox(CreateScreenPanel(*Texts, FMargin(20.0f, 14.0f)))->SetPadding(FMargin(0.0f, 0.0f, 0.0f, 14.0f));
	}

	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	Scroll->AddChild(Grid);
	Page->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
}

UWidget* URootCommunicatorWidget::CreateQuestTile(int32 QuestIndex)
{
	const URootQuestComponent* Quests = GetRootGameState()->GetQuests();
	const URootQuestData* Quest = Quests->GetQuests()[QuestIndex];
	const bool bCurrent = Quest == Quests->GetCurrentQuest();
	const bool bLocked = !bCurrent && !Quests->IsCompleted(Quest);

	// 잠긴 퀘스트는 자물쇠만 보이고, 커서를 대면 제목만 뜸
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UTexture2D* Texture = bLocked ? LockTexture : TabTextures[static_cast<int32>(ETab::Quest)];
	Column->AddChildToVerticalBox(URootUIStyle::CreateImage(*WidgetTree, Texture, 52.0f))->SetHorizontalAlignment(HAlign_Center);
	if (!bLocked)
	{
		UTextBlock* Title = CreateScreenText(*WidgetTree, Quest->Title, 14);
		Title->SetTextOverflowPolicy(ETextOverflowPolicy::Ellipsis);
		Column->AddChildToVerticalBox(Title)->SetHorizontalAlignment(HAlign_Center);
		Column->AddChildToVerticalBox(CreateScreenText(*WidgetTree,
			bCurrent ? LOCTEXT("InProgress", "진행 중") : LOCTEXT("Completed", "완료"), 12, bCurrent ? RootScreenGold : RootScreenLine))
			->SetHorizontalAlignment(HAlign_Center);
	}

	UBorder* Tile = CreateScreenPanel(*Column, FMargin(10.0f), bCurrent);
	Tile->SetVerticalAlignment(VAlign_Center);
	if (Quest)
	{
		Tile->SetToolTip(URootUIStyle::CreateToolTip(*WidgetTree, Quest->Title, FText::GetEmpty()));
	}

	USizeBox* TileBox = WidgetTree->ConstructWidget<USizeBox>();
	TileBox->SetWidthOverride(RootQuestTileWidth);
	TileBox->SetHeightOverride(RootQuestTileHeight);
	TileBox->SetContent(Tile);
	return TileBox;
}

void URootCommunicatorWidget::ShowAlbum()
{
	AddTitle(LOCTEXT("AlbumTitle", "사진 앨범"),
		FRootKeys::Describe(LOCTEXT("AlbumNote", "{Photo} 키로 사진 모드, {Shot} 키로 화면 그대로 찍기")));
	Page->AddChildToVerticalBox(CreateWidget<URootAlbumWidget>(this, URootAlbumWidget::StaticClass()))
		->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
}

void URootCommunicatorWidget::ShowCabin()
{
	const ARootCabinInterior* Interior = ARootCabinInterior::Find(GetWorld());
	const ARootPlayerState* User = GetUser();
	if (!Interior || !User)
	{
		return;
	}

	const auto DescribeSize = [](const FRootCabinStage& StageData)
	{
		return FText::Format(LOCTEXT("CabinSize", "{0}m x {1}m"), FText::AsNumber(StageData.Tiles.X * 2), FText::AsNumber(StageData.Tiles.Y * 2));
	};

	AddTitle(LOCTEXT("CabinTitle", "집 증축"),
		FText::Format(LOCTEXT("CabinStage", "지금 {0}단계"), FText::AsNumber(Interior->GetStage() + 1)));
	AddNote(FText::Format(LOCTEXT("CurrentSize", "지금 집의 크기: {0}"), DescribeSize(Interior->GetStageData(Interior->GetStage()))));

	const FRootCabinStage* NextStage = Interior->GetNextStage();
	if (!NextStage)
	{
		AddNote(LOCTEXT("CabinMax", "더 넓힐 수 없습니다. 이미 가장 넓은 집입니다."));
		return;
	}

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	Texts->AddChildToVerticalBox(CreateScreenText(*WidgetTree,
		FText::Format(LOCTEXT("NextSize", "다음 크기: {0}"), DescribeSize(*NextStage)), 22));
	const FText Items = URootInventoryComponent::DescribeItems(NextStage->Cost);
	Texts->AddChildToVerticalBox(CreateScreenText(*WidgetTree,
		FText::Format(LOCTEXT("CabinCost", "{0} 코인, {1}"), FText::AsNumber(NextStage->Coins), Items), 17, RootScreenGold))
		->SetPadding(FMargin(0.0f, 8.0f));
	Texts->AddChildToVerticalBox(CreateScreenText(*WidgetTree,
		LOCTEXT("CabinKeep", "놓아 둔 가구는 그대로 남고, 통신기는 새 구석으로 옮겨집니다"), 15, RootScreenDim));

	const bool bCanUpgrade = Interior->CanUpgrade(*User);
	URootButton* UpgradeButton = URootButton::Create(*WidgetTree, LOCTEXT("Upgrade", "넓히기"), 20, [this]()
	{
		ARootCabinInterior* CurrentInterior = ARootCabinInterior::Find(GetWorld());
		ARootPlayerState* Buyer = GetUser();
		if (CurrentInterior && Buyer && CurrentInterior->Upgrade(*Buyer))
		{
			ARootPlayerController::ShowMessageTo(GetOwningPlayerPawn(), LOCTEXT("Upgraded", "집이 넓어졌습니다"));
		}
		ShowTab(ETab::Cabin);
	});
	UpgradeButton->SetIsEnabled(bCanUpgrade);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToRow(*Row, *Texts, true);
	AddToRow(*Row, *UpgradeButton, false);
	Page->AddChildToVerticalBox(CreateScreenPanel(*Row, FMargin(24.0f, 20.0f), bCanUpgrade));
}

void URootCommunicatorWidget::ShowSettlement()
{
	const ARootGameState* RootGameState = GetRootGameState();
	const ARootGameMode* GameMode = GetWorld()->GetAuthGameMode<ARootGameMode>();
	if (!RootGameState || !GameMode)
	{
		return;
	}

	if (!ARootPowerLine::AreAllRestored(GetWorld()))
	{
		AddTitle(LOCTEXT("SettlementTitle", "지역 정착"), LOCTEXT("Locked", "잠김"));
		AddNote(GetSettlementLockText());
		AddNote(LOCTEXT("SettlementHint", "거신이 눈을 뜨면 원하는 지역에 머물게 할 수 있습니다."));
		return;
	}

	const bool bSettled = RootGameState->IsSettled();
	AddTitle(LOCTEXT("SettlementTitle", "지역 정착"), bSettled
		? FText::Format(LOCTEXT("SettledIn", "{0}에 정착"), GetRegionName(RootGameState->GetSettledRegion()))
		: LOCTEXT("Walking", "거신이 걷는 중"));
	AddNote(LOCTEXT("SettlementHelp", "지역을 고르면 거신이 내일 도착해 머무르고, 주로 그 지역의 날씨가 나타납니다. 언제든 다시 걷게 할 수 있습니다."));

	UVerticalBox* Regions = WidgetTree->ConstructWidget<UVerticalBox>();
	const FMargin RowPadding(0.0f, 0.0f, 12.0f, 12.0f);
	Regions->AddChildToVerticalBox(CreateRegionRow(nullptr))->SetPadding(RowPadding);
	for (URootWeatherData* Region : GameMode->GetWeatherPool())
	{
		if (Region)
		{
			Regions->AddChildToVerticalBox(CreateRegionRow(Region))->SetPadding(RowPadding);
		}
	}
	UScrollBox* Scroll = WidgetTree->ConstructWidget<UScrollBox>();
	URootUIStyle::ApplyScrollBar(*Scroll, 0.0f);
	Scroll->AddChild(Regions);
	Page->AddChildToVerticalBox(Scroll)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));

	if (bSettled)
	{
		UVerticalBoxSlot* DepartSlot = Page->AddChildToVerticalBox(URootButton::Create(*WidgetTree, LOCTEXT("Depart", "다시 걷기"), 20, [this]()
		{
			if (ARootGameMode* CurrentGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
			{
				CurrentGameMode->Depart();
			}
			ShowTab(ETab::Settlement);
		}));
		DepartSlot->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));
		DepartSlot->SetHorizontalAlignment(HAlign_Right);
	}
}

UWidget* URootCommunicatorWidget::CreateRegionRow(URootWeatherData* Region)
{
	const ARootGameState* RootGameState = GetRootGameState();
	const bool bChosen = RootGameState->IsSettled() && RootGameState->GetSettledRegion() == Region;

	UVerticalBox* Texts = WidgetTree->ConstructWidget<UVerticalBox>();
	Texts->AddChildToVerticalBox(CreateScreenText(*WidgetTree, FText::Format(LOCTEXT("RegionTitle", "{0}, {1}"),
		GetRegionName(Region), Region ? Region->DisplayName : LOCTEXT("Clear", "맑음")), 21, bChosen ? RootScreenGold : RootScreenText));
	Texts->AddChildToVerticalBox(CreateScreenText(*WidgetTree, FText::Format(LOCTEXT("RegionDetail", "작물: {0}   바닥: {1}   비: {2}"),
		DescribeCropEffects(Region), DescribeGround(Region),
		Region && Region->bWatersCrops ? LOCTEXT("RegionRain", "날마다") : LOCTEXT("RegionNoRain", "없음")), 16, RootScreenDim))
		->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));

	URootButton* SettleButton = URootButton::Create(*WidgetTree,
		bChosen ? LOCTEXT("Chosen", "정착함") : LOCTEXT("Settle", "정착하기"), 18, [this, WeakRegion = TWeakObjectPtr<URootWeatherData>(Region)]()
	{
		if (ARootGameMode* GameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
		{
			GameMode->SettleIn(WeakRegion.Get());
		}
		ShowTab(ETab::Settlement);
	});
	SettleButton->SetIsEnabled(!bChosen);

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	AddToRow(*Row, *Texts, true);
	AddToRow(*Row, *SettleButton, false);
	return CreateScreenPanel(*Row, FMargin(24.0f, 16.0f), bChosen);
}

#undef LOCTEXT_NAMESPACE
