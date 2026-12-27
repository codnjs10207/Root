#include "UI/RootUIMotion.h"

#include "Audio/RootAudioSubsystem.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/Border.h"
#include "Components/Button.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/NativeWidgetHost.h"
#include "Engine/World.h"
#include "UI/RootUIStyle.h"

namespace
{
	constexpr float RootOpenTime = 0.24f;
	constexpr float RootCloseTime = 0.14f;
	constexpr float RootRiseTime = 0.28f;
	constexpr float RootPopTime = 0.28f;
	constexpr float RootFadeTime = 0.2f;
	constexpr float RootFadeOutTime = 0.16f;

	constexpr float RootOpenScale = 0.90f;
	constexpr float RootCloseScale = 0.94f;
	constexpr float RootPopAmount = 0.13f;
	constexpr float RootRiseDistance = 64.0f;

	// 화면이 잠깐 멈춰도 움직임이 건너뛰어지지 않게 하는 한도
	constexpr float RootMotionMaxStep = 0.05f;

	// 버튼의 폭이 달라도 같은 만큼 커 보이도록 비율 대신 픽셀로 정함
	constexpr float RootHoverGrowth = 8.0f;
	constexpr float RootPressShrink = 14.0f;
	constexpr float RootMaxButtonScale = 0.05f;
	constexpr float RootHoverSpeed = 11.0f;
	constexpr float RootPressSpeed = 18.0f;

	// 목록이 새로 만들어지며 커서 밑에 놓인 버튼은 소리를 내지 않음
	constexpr float RootHoverSoundDelay = 0.25f;

	float RootMotionEaseOut(float Progress)
	{
		return 1.0f - FMath::Cube(1.0f - Progress);
	}

	// 1을 조금 넘었다가 돌아옴
	float RootMotionEaseOutBack(float Progress)
	{
		constexpr float Overshoot = 1.5f;
		const float Remaining = Progress - 1.0f;
		return 1.0f + (Overshoot + 1.0f) * FMath::Cube(Remaining) + Overshoot * FMath::Square(Remaining);
	}
}

void URootLeavingWindowWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Canvas = WidgetTree->ConstructWidget<UCanvasPanel>();
	WidgetTree->RootWidget = Canvas;
	SetVisibility(ESlateVisibility::HitTestInvisible);
}

void URootLeavingWindowWidget::Take(UBorder& Window)
{
	const FGeometry Geometry = Window.GetCachedGeometry();
	const FVector2D Size = Geometry.GetLocalSize();
	if (!Window.IsVisible() || Size.X < 1.0 || Size.Y < 1.0)
	{
		return;
	}

	FVector2D PixelPosition;
	FVector2D Position;
	USlateBlueprintLibrary::AbsoluteToViewport(this, Geometry.LocalToAbsolute(FVector2D::ZeroVector), PixelPosition, Position);

	Window.RemoveFromParent();
	UCanvasPanelSlot* WindowSlot = Canvas->AddChildToCanvas(&Window);
	WindowSlot->SetPosition(Position);
	WindowSlot->SetSize(Size);
}

void URootLeavingWindowWidget::TakeRest(UUserWidget& Owner, const TSharedRef<SWidget>& Look)
{
	LookOwner = &Owner;
	UNativeWidgetHost* Host = WidgetTree->ConstructWidget<UNativeWidgetHost>();
	Host->SetContent(Look);
	UCanvasPanelSlot* HostSlot = Canvas->AddChildToCanvas(Host);
	HostSlot->SetAnchors(FAnchors(0.0f, 0.0f, 1.0f, 1.0f));
	HostSlot->SetOffsets(FMargin(0.0f));
}

URootUIMotion* URootUIMotion::Find(const UWidget& Widget)
{
	const UWorld* World = Widget.GetWorld();
	return World ? World->GetSubsystem<URootUIMotion>() : nullptr;
}

bool URootUIMotion::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId URootUIMotion::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(URootUIMotion, STATGROUP_Tickables);
}

float URootUIMotion::GetDuration(const FMotion& Motion)
{
	switch (Motion.Type)
	{
	case ERootMotion::Open:
		return RootOpenTime;
	case ERootMotion::Close:
		return RootCloseTime;
	case ERootMotion::Rise:
		return RootRiseTime;
	case ERootMotion::Fade:
		return Motion.Amount > 0.0f ? Motion.Amount : RootFadeTime;
	case ERootMotion::FadeOut:
		return RootFadeOutTime;
	default:
		return RootPopTime;
	}
}

void URootUIMotion::Play(UWidget& Widget, ERootMotion Type, float Amount)
{
	if (URootUIMotion* Player = Find(Widget))
	{
		Player->Begin(Widget, Type, Amount, Type == ERootMotion::FadeOut ? 1.0f : 0.0f);
	}
}

void URootUIMotion::Begin(UWidget& Widget, ERootMotion Type, float Amount, float StartOpacity)
{
	// 나타나는 중에 톡 튀면 투명한 채로 남으므로 먼저 하던 움직임을 끝냄
	Motions.RemoveAll([&Widget](const FMotion& Playing) { return Playing.Widget == &Widget; });
	Widget.SetRenderTransform(FWidgetTransform());
	if (Type != ERootMotion::Pop)
	{
		Widget.SetRenderOpacity(1.0f);
	}

	FMotion& Motion = Motions.AddDefaulted_GetRef();
	Motion.Widget = &Widget;
	Motion.Type = Type;
	Motion.Amount = Amount;
	Motion.StartOpacity = StartOpacity;
	Apply(Widget, Motion);
}

bool URootUIMotion::Show(UWidget& Widget, bool bShown, ESlateVisibility ShownVisibility)
{
	URootUIMotion* Player = Find(Widget);
	const bool bHidden = Widget.GetVisibility() == ESlateVisibility::Collapsed;
	const bool bLeaving = !bHidden && Player && Player->Motions.ContainsByPredicate([&Widget](const FMotion& Motion)
	{
		return Motion.Widget == &Widget && Motion.Type == ERootMotion::FadeOut;
	});
	if (bShown != (bHidden || bLeaving))
	{
		return false;
	}

	if (!Player)
	{
		Widget.SetVisibility(bShown ? ShownVisibility : ESlateVisibility::Collapsed);
		return true;
	}

	// 사라지는 동안에는 누를 수 없고, 사라지다 다시 나타나면 그 진하기에서 이어짐
	const float StartOpacity = bHidden ? 0.0f : Widget.GetRenderOpacity();
	Widget.SetVisibility(bShown ? ShownVisibility : ESlateVisibility::HitTestInvisible);
	Player->Begin(Widget, bShown ? ERootMotion::Fade : ERootMotion::FadeOut, 0.0f, StartOpacity);
	return true;
}

void URootUIMotion::OpenWindows(const UUserWidget& Widget)
{
	for (UBorder* Window : URootUIStyle::FindWindows(Widget))
	{
		Play(*Window, ERootMotion::Open);
	}
}

void URootUIMotion::CloseWindows(const UUserWidget& Widget, int32 ZOrder)
{
	const TArray<UBorder*> Windows = URootUIStyle::FindWindows(Widget);
	APlayerController* Player = Widget.GetOwningPlayer();
	if (Windows.IsEmpty() || !Player || !Find(Widget))
	{
		return;
	}

	// 옮기는 동안 화면의 위젯이 지워지면 목록을 내린 자리가 처음으로 돌아감
	TArray<TSharedRef<SWidget>> KeptWidgets;
	URootLeavingWindowWidget* Leaving = CreateWidget<URootLeavingWindowWidget>(Player, URootLeavingWindowWidget::StaticClass());
	for (UBorder* Window : Windows)
	{
		KeptWidgets.Add(Window->TakeWidget());
		Leaving->Take(*Window);
	}
	Leaving->AddToViewport(ZOrder);
	Play(*Leaving, ERootMotion::Close);
}

void URootUIMotion::CloseWidget(UUserWidget& Widget, int32 ZOrder)
{
	CloseWindows(Widget, ZOrder);

	APlayerController* Player = Widget.GetOwningPlayer();
	UWidget* Root = Widget.WidgetTree ? Widget.WidgetTree->RootWidget.Get() : nullptr;
	if (!Root || !Player || !Find(Widget) || !Widget.IsInViewport())
	{
		Widget.RemoveFromParent();
		return;
	}

	// 어두운 배경이나 대화 창의 얼굴처럼 톱니 틀 밖에 있는 것
	const TSharedRef<SWidget> Look = Root->TakeWidget();
	Widget.RemoveFromParent();
	URootLeavingWindowWidget* Leaving = CreateWidget<URootLeavingWindowWidget>(Player, URootLeavingWindowWidget::StaticClass());
	Leaving->TakeRest(Widget, Look);
	Leaving->AddToViewport(ZOrder - 1);
	Play(*Leaving, ERootMotion::FadeOut);
}

void URootUIMotion::AddButton(UButton& Button)
{
	URootUIMotion* Player = Find(Button);
	if (Player && !Player->Buttons.ContainsByPredicate([&Button](const FButtonState& State) { return State.Button == &Button; }))
	{
		Player->Buttons.AddDefaulted_GetRef().Button = &Button;
	}
}

void URootUIMotion::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const float Step = FMath::Min(DeltaTime, RootMotionMaxStep);
	for (int32 Index = Motions.Num() - 1; Index >= 0; --Index)
	{
		FMotion& Motion = Motions[Index];
		UWidget* Widget = Motion.Widget.Get();
		Motion.Time += Step;
		if (Widget && Motion.Time < GetDuration(Motion))
		{
			Apply(*Widget, Motion);
			continue;
		}

		const bool bClosed = Motion.Type == ERootMotion::Close;
		const bool bHidden = Motion.Type == ERootMotion::FadeOut;
		const bool bPopped = Motion.Type == ERootMotion::Pop;
		Motions.RemoveAt(Index);
		if (!Widget)
		{
			continue;
		}
		if (bClosed || (bHidden && Widget->IsA<URootLeavingWindowWidget>()))
		{
			Widget->RemoveFromParent();
			continue;
		}
		if (bHidden)
		{
			Widget->SetVisibility(ESlateVisibility::Collapsed);
		}
		Widget->SetRenderTransform(FWidgetTransform());
		if (!bPopped)
		{
			Widget->SetRenderOpacity(1.0f);
		}
	}

	Buttons.RemoveAllSwap([](const FButtonState& State) { return !State.Button.IsValid(); });
	for (FButtonState& State : Buttons)
	{
		UpdateButton(State, Step);
	}
}

void URootUIMotion::Apply(UWidget& Widget, const FMotion& Motion)
{
	const float Progress = FMath::Clamp(Motion.Time / GetDuration(Motion), 0.0f, 1.0f);
	switch (Motion.Type)
	{
	case ERootMotion::Open:
		Widget.SetRenderScale(FVector2D(FMath::Lerp(RootOpenScale, 1.0f, RootMotionEaseOutBack(Progress))));
		Widget.SetRenderOpacity(FMath::Min(Progress * 2.2f, 1.0f));
		break;
	case ERootMotion::Close:
		Widget.SetRenderScale(FVector2D(FMath::Lerp(1.0f, RootCloseScale, FMath::Square(Progress))));
		Widget.SetRenderOpacity(1.0f - Progress);
		break;
	case ERootMotion::Rise:
	{
		const float Distance = Motion.Amount > 0.0f ? Motion.Amount : RootRiseDistance;
		Widget.SetRenderTranslation(FVector2D(0.0, Distance * (1.0f - RootMotionEaseOut(Progress))));
		Widget.SetRenderOpacity(FMath::Min(Progress * 1.6f, 1.0f));
		break;
	}
	case ERootMotion::Pop:
	{
		const float Growth = Motion.Amount > 0.0f ? Motion.Amount : RootPopAmount;
		Widget.SetRenderScale(FVector2D(1.0f + Growth * 1.7f * FMath::Sin(Progress * UE_PI) * (1.0f - Progress)));
		break;
	}
	case ERootMotion::Fade:
		Widget.SetRenderOpacity(FMath::Lerp(Motion.StartOpacity, 1.0f, RootMotionEaseOut(Progress)));
		break;
	case ERootMotion::FadeOut:
		Widget.SetRenderOpacity(Motion.StartOpacity * (1.0f - Progress));
		break;
	}
}

void URootUIMotion::UpdateButton(FButtonState& State, float DeltaTime) const
{
	UButton& Button = *State.Button;
	State.Age += DeltaTime;

	const bool bHovered = Button.GetIsEnabled() && Button.IsHovered();
	if (bHovered && !State.bHovered && State.Age > RootHoverSoundDelay)
	{
		URootAudioSubsystem::Play(&Button, ERootSound::Hover, 0.6f, 0.03f);
	}
	State.bHovered = bHovered;

	const float HoverTarget = bHovered ? 1.0f : 0.0f;
	const float PressTarget = bHovered && Button.IsPressed() ? 1.0f : 0.0f;
	if (State.Hover == HoverTarget && State.Press == PressTarget)
	{
		return;
	}
	State.Hover = FMath::FInterpConstantTo(State.Hover, HoverTarget, DeltaTime, RootHoverSpeed);
	State.Press = FMath::FInterpConstantTo(State.Press, PressTarget, DeltaTime, RootPressSpeed);

	const float Width = FMath::Max(static_cast<float>(Button.GetCachedGeometry().GetLocalSize().X), 1.0f);
	const float Growth = FMath::Min(RootHoverGrowth / Width, RootMaxButtonScale) * State.Hover;
	const float Shrink = FMath::Min(RootPressShrink / Width, RootMaxButtonScale * 1.5f) * State.Press;
	Button.SetRenderScale(FVector2D(1.0f + Growth - Shrink));
}
