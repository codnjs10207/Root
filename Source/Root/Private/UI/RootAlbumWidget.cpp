#include "UI/RootAlbumWidget.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/ButtonSlot.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/Spacer.h"
#include "Components/TextBlock.h"
#include "Components/UniformGridPanel.h"
#include "Components/UniformGridSlot.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootKeys.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Photo/RootPhotoLibrary.h"
#include "Player/RootPlayerController.h"
#include "Styling/SlateTypes.h"
#include "UI/RootButton.h"
#include "UI/RootPhotoViewWidget.h"
#include "UI/RootUIMotion.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootAlbumWidget"

namespace
{
	// 통신기에서는 고른 사진을 크게 보여 주고 작은 사진을 왼쪽에 두 줄로, 고르는 창에서는 작은 사진만 늘어놓음
	constexpr int32 RootAlbumColumns = 2;
	constexpr int32 RootAlbumRows = 5;
	constexpr int32 RootPickerColumns = 3;
	constexpr int32 RootPickerRows = 3;
	constexpr float RootAlbumTileGap = 10.0f;
	constexpr float RootPickerTileGap = 12.0f;
	constexpr float RootAlbumTilePadding = 7.0f;
	const FVector2D RootAlbumTilePicture(142.0, 80.0);
	const FVector2D RootPickerTilePicture(232.0, 130.0);

	// 통신기 화면의 오른쪽을 꽉 채우는 크기
	const FVector2D RootAlbumDetailPicture(838.0, 471.0);
	constexpr float RootAlbumDetailWidth = 860.0f;
	constexpr float RootAlbumButtonPadding = 10.0f;
	constexpr float RootAlbumEmptyWidth = 560.0f;
	constexpr float RootPickerRight = 60.0f;

	// 통신기 창(20)보다 위
	constexpr int32 RootPhotoViewZOrder = 30;

}

void URootAlbumWidget::SetPicker(int32 HungPhotoId, TFunction<void(int32)> OnPicked)
{
	ChosenPhotoId = HungPhotoId;
	PickAction = MoveTemp(OnPicked);
}

URootAlbumWidget::FColors URootAlbumWidget::GetColors() const
{
	const auto Color = [](uint8 R, uint8 G, uint8 B) { return FLinearColor::FromSRGBColor(FColor(R, G, B)); };
	if (IsPicker())
	{
		return { Color(13, 19, 28), Color(109, 82, 49), Color(43, 95, 112), URootUIStyle::GetTitleColor(),
			URootUIStyle::GetTextColor(), Color(203, 189, 155) };
	}
	return { Color(11, 40, 27), Color(60, 150, 96), Color(24, 80, 50), Color(120, 255, 170), Color(120, 255, 170), Color(120, 200, 150) };
}

void URootAlbumWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);

	// 앨범으로 쓸지 고르는 창으로 쓸지는 화면에 오를 때 정해짐
	WidgetTree->RootWidget = WidgetTree->ConstructWidget<UOverlay>();
}

void URootAlbumWidget::NativeConstruct()
{
	Super::NativeConstruct();

	URootPhotoLibrary& Library = URootPhotoLibrary::Get(*this);
	if (!DeletedHandle.IsValid())
	{
		DeletedHandle = Library.OnDeleted.AddUObject(this, &URootAlbumWidget::HandleDeleted);
	}
	if (Grid)
	{
		return;
	}

	Library.RefreshPhotos();
	if (IsPicker())
	{
		CreatePicker();
		PageIndex = FindPage(ChosenPhotoId);
	}
	else
	{
		CreateAlbum(*CastChecked<UOverlay>(WidgetTree->RootWidget));
	}
	ShowPage();
}

void URootAlbumWidget::NativeDestruct()
{
	const UGameInstance* GameInstance = GetGameInstance();
	if (URootPhotoLibrary* Library = GameInstance ? GameInstance->GetSubsystem<URootPhotoLibrary>() : nullptr)
	{
		Library->OnDeleted.Remove(DeletedHandle);
		DeletedHandle.Reset();
	}
	if (View)
	{
		View->RemoveFromParent();
		View = nullptr;
	}

	Super::NativeDestruct();
}

UTextBlock* URootAlbumWidget::CreateColoredText(const FText& Text, int32 FontSize, bool bDim)
{
	UTextBlock* TextBlock = URootUIStyle::CreateText(*WidgetTree, Text, FontSize);
	const FColors Colors = GetColors();
	TextBlock->SetColorAndOpacity(FSlateColor(bDim ? Colors.DimText : Colors.Text));
	return TextBlock;
}

int32 URootAlbumWidget::GetPageSize() const
{
	return IsPicker() ? RootPickerColumns * RootPickerRows : RootAlbumColumns * RootAlbumRows;
}

int32 URootAlbumWidget::FindPage(int32 PhotoId) const
{
	return FMath::Max(URootPhotoLibrary::Get(*this).GetPhotos().IndexOfByKey(PhotoId), 0) / GetPageSize();
}

void URootAlbumWidget::CreateAlbum(UOverlay& Root)
{
	Grid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	Grid->SetSlotPadding(FMargin(0.0f, 0.0f, RootAlbumTileGap, RootAlbumTileGap));
	UVerticalBox* Left = WidgetTree->ConstructWidget<UVerticalBox>();
	Left->AddChildToVerticalBox(Grid)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	UVerticalBoxSlot* PageSlot = Left->AddChildToVerticalBox(CreatePageRow());
	PageSlot->SetHorizontalAlignment(HAlign_Center);
	PageSlot->SetPadding(FMargin(0.0f, 0.0f, RootAlbumTileGap, 0.0f));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	Row->AddChildToHorizontalBox(Left);
	Row->AddChildToHorizontalBox(CreateDetail())->SetPadding(FMargin(12.0f, 0.0f, 0.0f, 0.0f));
	UOverlaySlot* RowSlot = Root.AddChildToOverlay(Row);
	RowSlot->SetHorizontalAlignment(HAlign_Fill);
	RowSlot->SetVerticalAlignment(VAlign_Fill);

	EmptyText = CreateColoredText(FRootKeys::Describe(LOCTEXT("Empty",
		"아직 찍은 사진이 없습니다.\n{Photo} 키를 누르면 사진 모드가 열리고, {Shot} 키를 누르면 보이는 화면을 그대로 찍습니다.")), 18, true);
	EmptyText->SetWrapTextAt(RootAlbumEmptyWidth);
	Root.AddChild(EmptyText);
}

void URootAlbumWidget::CreatePicker()
{
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	UHorizontalBox* TitleRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	UTextBlock* Title = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("PickerTitle", "액자에 걸 사진"), 30);
	URootUIStyle::ApplyTitle(*Title);
	UHorizontalBoxSlot* TitleSlot = TitleRow->AddChildToHorizontalBox(Title);
	TitleSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	TitleSlot->SetVerticalAlignment(VAlign_Center);
	TitleRow->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Close", "닫기"), 18, [this]()
	{
		if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
		{
			PlayerController->CloseModal();
		}
	}));
	Column->AddChildToVerticalBox(TitleRow);
	Column->AddChildToVerticalBox(CreateColoredText(LOCTEXT("PickerHint", "사진을 누르면 바로 걸립니다"), 16, true))
		->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 14.0f));

	// 사진이 적어도 창의 크기가 그대로이도록 자리를 잡아 둠
	Grid = WidgetTree->ConstructWidget<UUniformGridPanel>();
	Grid->SetSlotPadding(FMargin(0.0f, 0.0f, RootPickerTileGap, RootPickerTileGap));
	EmptyText = CreateColoredText(FRootKeys::Describe(LOCTEXT("PickerEmpty",
		"아직 찍은 사진이 없습니다.\n{Photo} 키를 눌러 사진을 찍은 뒤에 다시 와 주세요.")), 18, true);
	EmptyText->SetWrapTextAt(RootAlbumEmptyWidth);
	UOverlay* PhotoArea = WidgetTree->ConstructWidget<UOverlay>();
	PhotoArea->AddChildToOverlay(Grid);
	PhotoArea->AddChildToOverlay(EmptyText);
	USizeBox* PhotoBox = WidgetTree->ConstructWidget<USizeBox>();
	PhotoBox->SetMinDesiredWidth(RootPickerColumns * (RootPickerTilePicture.X + RootAlbumTilePadding * 2.0f + RootPickerTileGap));
	PhotoBox->SetMinDesiredHeight(RootPickerRows * (RootPickerTilePicture.Y + RootAlbumTilePadding * 2.0f + RootPickerTileGap));
	PhotoBox->SetContent(PhotoArea);
	Column->AddChildToVerticalBox(PhotoBox);

	UHorizontalBox* BottomRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	BottomRow->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("TakeDown", "사진 빼기"), 18, [this]() { Choose(INDEX_NONE); }));
	BottomRow->AddChildToHorizontalBox(WidgetTree->ConstructWidget<USpacer>())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	BottomRow->AddChildToHorizontalBox(CreatePageRow())->SetPadding(FMargin(0.0f, 0.0f, RootPickerTileGap, 0.0f));
	Column->AddChildToVerticalBox(BottomRow)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));

	// 바라보던 액자가 가려지지 않게 오른쪽에 붙임
	UOverlaySlot* WindowSlot = CastChecked<UOverlay>(WidgetTree->RootWidget)
		->AddChildToOverlay(URootUIStyle::CreateWindow(*WidgetTree, *Column));
	WindowSlot->SetHorizontalAlignment(HAlign_Right);
	WindowSlot->SetVerticalAlignment(VAlign_Center);
	WindowSlot->SetPadding(FMargin(0.0f, 0.0f, RootPickerRight, 0.0f));
}

UWidget* URootAlbumWidget::CreateDetail()
{
	const FColors Colors = GetColors();
	Detail = WidgetTree->ConstructWidget<UVerticalBox>();
	DetailImage = WidgetTree->ConstructWidget<UImage>();
	Detail->AddChildToVerticalBox(URootUIStyle::CreatePanel(*WidgetTree, *DetailImage, Colors.Fill, Colors.Line, 8.0f, FMargin(9.0f)));
	DetailDate = CreateColoredText(FText::GetEmpty(), 22);
	UHorizontalBox* InfoRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* DateSlot = InfoRow->AddChildToHorizontalBox(DetailDate);
	DateSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	DateSlot->SetVerticalAlignment(VAlign_Center);
	InfoRow->AddChildToHorizontalBox(CreateColoredText(LOCTEXT("FileHint", "그림 파일로도 저장되어 있습니다"), 16, true))
		->SetVerticalAlignment(VAlign_Center);
	UVerticalBoxSlot* InfoSlot = Detail->AddChildToVerticalBox(InfoRow);
	InfoSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	InfoSlot->SetPadding(FMargin(6.0f, 0.0f));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	DeleteButton = URootButton::Create(*WidgetTree, LOCTEXT("Delete", "지우기"), 17, [this]() { AskDelete(); });
	URootButton* Buttons[] =
	{
		URootButton::Create(*WidgetTree, LOCTEXT("Enlarge", "크게 보기"), 17, [this]() { OpenView(); }),
		URootButton::Create(*WidgetTree, LOCTEXT("OpenFolder", "폴더 열기"), 17, [this]() { URootPhotoLibrary::Get(*this).OpenFolder(); }),
		DeleteButton
	};
	for (URootButton* Button : Buttons)
	{
		if (UButtonSlot* LabelSlot = Cast<UButtonSlot>(Button->GetChildAt(0)->Slot))
		{
			LabelSlot->SetPadding(FMargin(16.0f, 8.0f + RootAlbumButtonPadding));
		}
		UHorizontalBoxSlot* ButtonSlot = Row->AddChildToHorizontalBox(Button);
		ButtonSlot->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
		ButtonSlot->SetPadding(FMargin(Button == Buttons[0] ? 0.0f : 12.0f, 0.0f, 0.0f, 0.0f));
	}
	Detail->AddChildToVerticalBox(Row);

	USizeBox* DetailBox = WidgetTree->ConstructWidget<USizeBox>();
	DetailBox->SetWidthOverride(RootAlbumDetailWidth);
	DetailBox->SetContent(Detail);
	return DetailBox;
}

UWidget* URootAlbumWidget::CreatePageRow()
{
	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	PreviousButton = URootButton::Create(*WidgetTree, LOCTEXT("PreviousPage", "이전"), 17, [this]() { TurnPage(-1); });
	NextButton = URootButton::Create(*WidgetTree, LOCTEXT("NextPage", "다음"), 17, [this]() { TurnPage(1); });
	PageText = CreateColoredText(FText::GetEmpty(), 18);
	Row->AddChildToHorizontalBox(PreviousButton);
	UHorizontalBoxSlot* TextSlot = Row->AddChildToHorizontalBox(PageText);
	TextSlot->SetPadding(FMargin(18.0f, 0.0f));
	TextSlot->SetVerticalAlignment(VAlign_Center);
	Row->AddChildToHorizontalBox(NextButton);
	return Row;
}

UWidget* URootAlbumWidget::CreateTile(int32 PhotoId)
{
	UImage* Picture = WidgetTree->ConstructWidget<UImage>();
	FillImage(*Picture, PhotoId, ERootPhotoSize::Thumbnail, IsPicker() ? RootPickerTilePicture : RootAlbumTilePicture);
	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(Picture);
	const bool bChosen = PhotoId == ChosenPhotoId;
	Column->AddChildToVerticalBox(CreateColoredText(URootPhotoLibrary::DescribeDate(PhotoId), IsPicker() ? 14 : 12, !bChosen))
		->SetPadding(FMargin(3.0f, 3.0f, 0.0f, 0.0f));

	URootButton* Tile = URootButton::CreateWithContent(*WidgetTree, *Column, FMargin(RootAlbumTilePadding), [this, PhotoId]() { Choose(PhotoId); });

	// 사진이 돋보이도록 금테 단추 대신 가는 테두리만 두름
	const FColors Colors = GetColors();
	const FSlateRoundedBoxBrush ChosenBrush(Colors.ChosenFill, 8.0f, Colors.ChosenLine, 2.0f);
	FButtonStyle Style = Tile->GetStyle();
	Style.SetNormal(bChosen ? ChosenBrush : FSlateRoundedBoxBrush(Colors.Fill, 8.0f, Colors.Line, 2.0f));
	Style.SetHovered(FSlateRoundedBoxBrush(bChosen ? Colors.ChosenFill : Colors.Fill, 8.0f, Colors.ChosenLine, 2.0f));
	Style.SetPressed(ChosenBrush);
	Tile->SetStyle(Style);
	return Tile;
}

void URootAlbumWidget::FillImage(UImage& Image, int32 PhotoId, ERootPhotoSize PhotoSize, const FVector2D& Size)
{
	URootUIStyle::SetImageRegion(Image, nullptr, FBox2f(FVector2f::ZeroVector, FVector2f::One()), Size);
	URootPhotoLibrary::Get(*this).Load(PhotoId, PhotoSize, [WeakImage = TWeakObjectPtr<UImage>(&Image), Size](UTexture2D* Texture)
	{
		if (WeakImage.IsValid() && Texture)
		{
			URootUIStyle::SetImageRegion(*WeakImage, Texture, URootPhotoLibrary::GetCrop(*Texture, Size.X / Size.Y), Size);
		}
	});
}

void URootAlbumWidget::ShowPage()
{
	const TArray<int32>& Photos = URootPhotoLibrary::Get(*this).GetPhotos();
	const int32 PageSize = GetPageSize();
	const int32 Columns = IsPicker() ? RootPickerColumns : RootAlbumColumns;
	const int32 PageCount = FMath::Max(1, FMath::DivideAndRoundUp(Photos.Num(), PageSize));
	PageIndex = FMath::Clamp(PageIndex, 0, PageCount - 1);

	Grid->ClearChildren();
	const int32 First = PageIndex * PageSize;
	for (int32 Index = First; Index < FMath::Min(First + PageSize, Photos.Num()); ++Index)
	{
		const int32 Cell = Index - First;
		Grid->AddChildToUniformGrid(CreateTile(Photos[Index]), Cell / Columns, Cell % Columns);
	}

	PageText->SetText(FText::Format(LOCTEXT("Page", "{0} / {1}"), PageIndex + 1, PageCount));
	PreviousButton->SetIsEnabled(PageIndex > 0);
	NextButton->SetIsEnabled(PageIndex < PageCount - 1);
	EmptyText->SetVisibility(Photos.IsEmpty() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (!Detail)
	{
		return;
	}

	// 앨범은 늘 한 장을 크게 보여 줌
	const bool bHasPhoto = !Photos.IsEmpty();
	PageText->SetVisibility(bHasPhoto ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	PreviousButton->SetVisibility(bHasPhoto ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	NextButton->SetVisibility(bHasPhoto ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	Detail->SetVisibility(bHasPhoto ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	if (bHasPhoto && !Photos.Contains(ChosenPhotoId))
	{
		Choose(Photos[First]);
	}
}

void URootAlbumWidget::TurnPage(int32 Step)
{
	PageIndex += Step;
	ShowPage();
	URootUIMotion::Play(*Grid, ERootMotion::Fade);
}

void URootAlbumWidget::Choose(int32 PhotoId)
{
	ChosenPhotoId = PhotoId;
	if (IsPicker())
	{
		URootAudioSubsystem::Play(this, ERootSound::Paper, 0.7f);
		PickAction(PhotoId);
	}
	else
	{
		bAskingDelete = false;
		DeleteButton->SetText(LOCTEXT("Delete", "지우기"));
		DetailDate->SetText(URootPhotoLibrary::DescribeDate(PhotoId));
		FillImage(*DetailImage, PhotoId, ERootPhotoSize::Full, RootAlbumDetailPicture);
	}
	ShowPage();
}

void URootAlbumWidget::AskDelete()
{
	if (!bAskingDelete)
	{
		bAskingDelete = true;
		DeleteButton->SetText(LOCTEXT("ConfirmDelete", "정말 지울까요?"));
		return;
	}

	// 지운 자리에 온 사진을 이어서 보여 줌
	URootPhotoLibrary& Library = URootPhotoLibrary::Get(*this);
	const int32 DeletedPhotoId = ChosenPhotoId;
	const int32 Index = Library.GetPhotos().IndexOfByKey(DeletedPhotoId);
	Library.Delete(DeletedPhotoId);
	const TArray<int32>& Photos = Library.GetPhotos();
	if (!Photos.IsEmpty())
	{
		Choose(Photos[FMath::Clamp(Index, 0, Photos.Num() - 1)]);
	}
}

void URootAlbumWidget::OpenView()
{
	if (View || ChosenPhotoId == INDEX_NONE)
	{
		return;
	}

	View = CreateWidget<URootPhotoViewWidget>(GetOwningPlayer(), URootPhotoViewWidget::StaticClass());
	View->OnClosed = [this](int32 LastPhotoId) { CloseView(LastPhotoId); };
	View->ShowPhoto(ChosenPhotoId);
	View->AddToViewport(RootPhotoViewZOrder);
	URootUIMotion::Play(*View, ERootMotion::Fade);
}

void URootAlbumWidget::CloseView(int32 LastPhotoId)
{
	if (!View)
	{
		return;
	}

	URootPhotoViewWidget* ClosedView = View;
	View = nullptr;
	URootUIMotion::CloseWidget(*ClosedView, RootPhotoViewZOrder);
	SetKeyboardFocus();

	// 크게 보며 넘긴 사진을 앨범에서도 고른 것으로 함
	PageIndex = FindPage(LastPhotoId);
	Choose(LastPhotoId);
}

void URootAlbumWidget::HandleDeleted(int32 PhotoId)
{
	ShowPage();
}

#undef LOCTEXT_NAMESPACE
