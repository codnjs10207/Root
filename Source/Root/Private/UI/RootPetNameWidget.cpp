#include "UI/RootPetNameWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/BorderSlot.h"
#include "Components/EditableText.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/Image.h"
#include "Components/Overlay.h"
#include "Components/OverlaySlot.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/LocalPlayer.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Pet/RootPet.h"
#include "Player/RootPlayerController.h"
#include "TimerManager.h"
#include "UI/RootButton.h"
#include "UI/RootUIStyle.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPetNameWidget"

namespace
{
	constexpr float RootPetNameWindowWidth = 620.0f;
	constexpr float RootPetNamePortraitSize = 128.0f;
	constexpr float RootPetNameIconSize = 100.0f;
	constexpr float RootPetNameFieldHeight = 56.0f;
	constexpr float RootDiceSize = 44.0f;
	constexpr float RootDiceRollTime = 0.45f;
	const FLinearColor RootPetNameShadeColor(0.0f, 0.0f, 0.0f, 0.4f);
	const FLinearColor RootPetNameNoteColor = FLinearColor::FromSRGBColor(FColor(190, 172, 140));
	const FLinearColor RootPetNameWarningColor = FLinearColor::FromSRGBColor(FColor(240, 128, 96));
}

URootPetNameWidget::URootPetNameWidget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UTexture2D> PortraitFinder(TEXT("/Game/Root/Art/UI/T_UI_Portrait"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> DiceFinder(TEXT("/Game/Root/Art/UI/T_UI_Dice"));
	PortraitTexture = PortraitFinder.Object;
	DiceTexture = DiceFinder.Object;
}

void URootPetNameWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	SetIsFocusable(true);
	UBorder* Shade = WidgetTree->ConstructWidget<UBorder>();
	Shade->SetBrushColor(RootPetNameShadeColor);
	Shade->SetHorizontalAlignment(HAlign_Center);
	Shade->SetVerticalAlignment(VAlign_Center);
	WidgetTree->RootWidget = Shade;

	PetIcon = URootUIStyle::CreateImage(*WidgetTree, nullptr, RootPetNameIconSize);
	UOverlay* Portrait = WidgetTree->ConstructWidget<UOverlay>();
	Portrait->AddChildToOverlay(URootUIStyle::CreateImage(*WidgetTree, PortraitTexture, RootPetNamePortraitSize));
	UOverlaySlot* IconSlot = Portrait->AddChildToOverlay(PetIcon);
	IconSlot->SetHorizontalAlignment(HAlign_Center);
	IconSlot->SetVerticalAlignment(VAlign_Center);

	UTextBlock* TitleText = URootUIStyle::CreateText(*WidgetTree, LOCTEXT("Title", "이름 짓기"), 28);
	URootUIStyle::ApplyTitle(*TitleText);
	LengthNote = URootUIStyle::CreateText(*WidgetTree,
		FText::Format(LOCTEXT("Length", "{0}자까지 쓸 수 있어요"), FText::AsNumber(MaxNameLength)), 15);
	LengthNote->SetColorAndOpacity(FSlateColor(RootPetNameNoteColor));

	UHorizontalBox* Buttons = WidgetTree->ConstructWidget<UHorizontalBox>();
	Buttons->AddChildToHorizontalBox(URootButton::Create(*WidgetTree, LOCTEXT("Back", "돌아가기"), 18, [this]() { Close(); }));
	ConfirmButton = URootButton::Create(*WidgetTree, LOCTEXT("Confirm", "이렇게 부르기"), 18, [this]() { Confirm(); });
	Buttons->AddChildToHorizontalBox(ConfirmButton)->SetPadding(FMargin(14.0f, 0.0f, 0.0f, 0.0f));

	UHorizontalBox* NameRow = WidgetTree->ConstructWidget<UHorizontalBox>();
	NameRow->AddChildToHorizontalBox(&CreateNameField())->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	NameRow->AddChildToHorizontalBox(&CreateDice())->SetPadding(FMargin(10.0f, 0.0f, 0.0f, 0.0f));

	UVerticalBox* Column = WidgetTree->ConstructWidget<UVerticalBox>();
	Column->AddChildToVerticalBox(TitleText);
	Column->AddChildToVerticalBox(NameRow)->SetPadding(FMargin(0.0f, 14.0f, 0.0f, 0.0f));
	Column->AddChildToVerticalBox(LengthNote)->SetPadding(FMargin(2.0f, 8.0f, 0.0f, 0.0f));
	UVerticalBoxSlot* ButtonSlot = Column->AddChildToVerticalBox(Buttons);
	ButtonSlot->SetHorizontalAlignment(HAlign_Right);
	ButtonSlot->SetPadding(FMargin(0.0f, 20.0f, 0.0f, 0.0f));

	UHorizontalBox* Row = WidgetTree->ConstructWidget<UHorizontalBox>();
	UHorizontalBoxSlot* PortraitSlot = Row->AddChildToHorizontalBox(Portrait);
	PortraitSlot->SetVerticalAlignment(VAlign_Center);
	PortraitSlot->SetPadding(FMargin(0.0f, 0.0f, 26.0f, 0.0f));
	Row->AddChildToHorizontalBox(Column)->SetSize(FSlateChildSize(ESlateSizeRule::Fill));
	USizeBox* WindowBox = WidgetTree->ConstructWidget<USizeBox>();
	WindowBox->SetWidthOverride(RootPetNameWindowWidth);
	WindowBox->SetContent(Row);
	Shade->SetContent(URootUIStyle::CreateWindow(*WidgetTree, *WindowBox));
}

void URootPetNameWidget::NativeConstruct()
{
	Super::NativeConstruct();

	// 화면에 놓인 뒤에야 키보드를 받을 수 있음. 앞의 창을 닫으며 게임 화면으로 돌려놓는 일보다 뒤가 되도록 같은 줄에 세움
	GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		GetOwningLocalPlayer()->GetSlateOperations().SetUserFocus(NameField->TakeWidget(), EFocusCause::SetDirectly);
	}));
}

void URootPetNameWidget::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	// 빠르게 한 바퀴 돌고 천천히 멈춤
	if (DiceTimeLeft > 0.0f)
	{
		DiceTimeLeft = FMath::Max(DiceTimeLeft - InDeltaTime, 0.0f);
		Dice->SetRenderTransformAngle(-360.0f * FMath::Cube(DiceTimeLeft / RootDiceRollTime));
	}
}

void URootPetNameWidget::SetPet(ARootPet& NewPet)
{
	Pet = &NewPet;
	NameField->SetText(NewPet.GetPetName());
	if (UTexture2D* Icon = NewPet.GetIcon())
	{
		PetIcon->SetBrushFromTexture(Icon);
		URootUIStyle::SetImageSize(*PetIcon, FVector2D(RootPetNameIconSize));
		PetIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

FReply URootPetNameWidget::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (InKeyEvent.GetKey() == EKeys::Escape)
	{
		Close();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply URootPetNameWidget::NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	// 이름에 쓰는 글자가 창을 닫는 키나 미니맵 같은 게임의 키로 넘어가지 않게 함
	Super::NativeOnKeyDown(InGeometry, InKeyEvent);
	return FReply::Handled();
}

FReply URootPetNameWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	// 빈 곳을 눌러도 키보드가 게임 화면으로 넘어가지 않게 함
	Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
	return FReply::Handled();
}

UWidget& URootPetNameWidget::CreateNameField()
{
	NameField = WidgetTree->ConstructWidget<UEditableText>();
	FEditableTextStyle NameStyle = NameField->WidgetStyle;
	NameStyle.SetColorAndOpacity(FSlateColor(URootUIStyle::GetTextColor()));
	NameField->SetWidgetStyle(NameStyle);
	NameField->SetFont(URootUIStyle::GetFont(22));
	NameField->SetClearKeyboardFocusOnCommit(false);
	NameField->SetSelectAllTextWhenFocused(true);
	NameField->OnTextChanged.AddDynamic(this, &URootPetNameWidget::HandleNameChanged);
	NameField->OnTextCommitted.AddDynamic(this, &URootPetNameWidget::HandleNameCommitted);

	UBorder* FieldBorder = URootUIStyle::CreateSlot(*WidgetTree, *NameField);
	UBorderSlot* FieldSlot = CastChecked<UBorderSlot>(NameField->Slot);
	FieldSlot->SetPadding(FMargin(18.0f, 0.0f));
	FieldSlot->SetVerticalAlignment(VAlign_Center);
	USizeBox* FieldBox = WidgetTree->ConstructWidget<USizeBox>();
	FieldBox->SetHeightOverride(RootPetNameFieldHeight);
	FieldBox->SetContent(FieldBorder);
	return *FieldBox;
}

UWidget& URootPetNameWidget::CreateDice()
{
	Dice = URootUIStyle::CreateImage(*WidgetTree, DiceTexture, RootDiceSize);
	URootButton* DiceButton = URootButton::CreateWithContent(*WidgetTree, *Dice,
		FMargin((RootPetNameFieldHeight - RootDiceSize) * 0.5f), [this]() { RollName(); });
	URootUIStyle::ClearButtonPadding(*DiceButton);
	DiceButton->SetToolTip(URootUIStyle::CreateToolTip(*WidgetTree, LOCTEXT("RandomName", "아무 이름이나 짓기"), FText::GetEmpty()));

	USizeBox* DiceBox = WidgetTree->ConstructWidget<USizeBox>();
	DiceBox->SetWidthOverride(RootPetNameFieldHeight);
	DiceBox->SetHeightOverride(RootPetNameFieldHeight);
	DiceBox->SetContent(DiceButton);
	return *DiceBox;
}

void URootPetNameWidget::RollName()
{
	// 번역할 때 언어마다 어울리는 이름으로 통째로 바꿀 수 있도록 한 문장에 모아 둠
	const FText NameList = LOCTEXT("RandomNames",
		"나사,볼트,너트,톱니,태엽이,삐걱이,덜컹이,딸깍이,찌릿이,반짝이,깡통이,고철이,구리,주석이,은납이,놋쇠,몽이,두부,콩이,보리,감자,호두,만두,찹쌀이,누룽지,단추,꼬마,솜이,뭉치,구름이,별이,달이,기름이,연기,굴뚝이,부릉이,뚜뚜,삐삐,또각이,방울이,초롱이,토리,밤톨이,까치,모카,쿠키,젤리");
	TArray<FString> Names;
	NameList.ToString().ParseIntoArray(Names, TEXT(","));

	// 다른 펫이 쓰는 이름과 지금 칸에 적힌 이름은 뺌
	Names.Remove(NameField->GetText().ToString());
	for (const ARootPet* OtherPet : TActorRange<ARootPet>(GetWorld()))
	{
		Names.Remove(OtherPet->GetPetName().ToString());
	}
	if (!Names.IsEmpty())
	{
		NameField->SetText(FText::FromString(Names[FMath::RandHelper(Names.Num())]));
	}
	DiceTimeLeft = RootDiceRollTime;

	// 바로 Enter로 정하거나 이어서 고칠 수 있게 함
	NameField->SetKeyboardFocus();
}

void URootPetNameWidget::HandleNameChanged(const FText& Text)
{
	// 한글을 조합하는 중에 글을 자르면 글자가 깨지므로 고치지 않고 알리기만 함
	const bool bTooLong = IsNameTooLong();
	LengthNote->SetColorAndOpacity(FSlateColor(bTooLong ? RootPetNameWarningColor : RootPetNameNoteColor));
	ConfirmButton->SetIsEnabled(!bTooLong);
}

void URootPetNameWidget::HandleNameCommitted(const FText& Text, ETextCommit::Type CommitMethod)
{
	if (CommitMethod == ETextCommit::OnEnter)
	{
		Confirm();
	}
}

void URootPetNameWidget::Confirm()
{
	if (IsNameTooLong())
	{
		return;
	}
	if (Pet.IsValid())
	{
		Pet->GiveName(NameField->GetText().ToString().TrimStartAndEnd());
	}
	Close();
}

void URootPetNameWidget::Close()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetOwningPlayer()))
	{
		PlayerController->CloseModal();
	}
}

bool URootPetNameWidget::IsNameTooLong() const
{
	return NameField->GetText().ToString().TrimStartAndEnd().Len() > MaxNameLength;
}

#undef LOCTEXT_NAMESPACE
