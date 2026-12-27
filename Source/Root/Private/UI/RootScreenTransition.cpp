#include "UI/RootScreenTransition.h"

#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "Framework/Application/IInputProcessor.h"
#include "Framework/Application/SlateApplication.h"
#include "Styling/CoreStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Images/SImage.h"

namespace
{
	// 수면 화면(100)보다 위
	constexpr int32 RootCurtainZOrder = 1000;

	constexpr float RootDarkenTime = 0.3f;

	// 바뀐 장면의 카메라와 하늘이 자리를 잡는 동안 어둡게 두는 시간과 프레임 수
	constexpr float RootDarkHoldTime = 0.1f;
	constexpr int32 RootDarkHoldFrames = 3;

	// 새로 연 맵은 텍스처와 그림자가 뒤늦게 나타나므로 더 기다림
	constexpr float RootLevelSettleTime = 0.5f;

	// 맵을 여는 데 실패해도 화면이 어두운 채로 남지 않게 하는 한도
	constexpr float RootLevelWaitLimit = 10.0f;

	// 맵을 여느라 멈춘 시간만큼 건너뛰지 않게 하는 한도
	constexpr float RootTransitionMaxStep = 0.05f;

	// 화면이 바뀌는 동안 누른 것이 다음 화면의 버튼이나 캐릭터로 넘어가지 않게 버림
	// 떼는 입력은 그대로 두어 누르고 있던 키가 남지 않음
	class FRootInputBlocker : public IInputProcessor
	{
	public:
		virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}
		virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override { return true; }
		virtual bool HandleMouseButtonDownEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return true; }
		virtual bool HandleMouseButtonDoubleClickEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent) override { return true; }
	};
}

URootScreenTransition* URootScreenTransition::Find(const UObject& WorldContext)
{
	const UWorld* World = GEngine ? GEngine->GetWorldFromContextObject(&WorldContext, EGetWorldErrorMode::ReturnNull) : nullptr;
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	URootScreenTransition* Transition = GameInstance ? GameInstance->GetSubsystem<URootScreenTransition>() : nullptr;

	// 화면이 없는 서버에서는 가리지 않고 바로 바꿈
	return Transition && GameInstance->GetGameViewportClient() ? Transition : nullptr;
}

void URootScreenTransition::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	LevelOpenedHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &URootScreenTransition::HandleLevelOpened);
}

void URootScreenTransition::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(LevelOpenedHandle);
	FTSTicker::RemoveTicker(TickerHandle);
	TickerHandle.Reset();
	Changes.Reset();
	SetPhase(EPhase::Clear);
	Super::Deinitialize();
}

void URootScreenTransition::Play(const UObject& WorldContext, TFunction<void()> Change, float BrightenTime)
{
	URootScreenTransition* Transition = Find(WorldContext);
	if (!Transition)
	{
		Change();
		return;
	}

	// 여러 개가 겹치면 가장 천천히 밝아지는 것에 맞춤
	const bool bAlreadyBusy = Transition->Phase == EPhase::Darkening || Transition->Phase == EPhase::Dark;
	Transition->BrightenDuration = bAlreadyBusy ? FMath::Max(Transition->BrightenDuration, BrightenTime) : BrightenTime;
	if (Transition->Phase == EPhase::Dark && Transition->Changes.IsEmpty())
	{
		Transition->DarkTime = FMath::Min(Transition->DarkTime, 0.0f);
		Transition->DarkFrames = 0;
		Change();
		return;
	}

	Transition->Changes.Add(MoveTemp(Change));
	if (!bAlreadyBusy)
	{
		Transition->SetPhase(EPhase::Darkening);
	}
}

void URootScreenTransition::StartDark(const UObject& WorldContext, float BrightenTime)
{
	if (URootScreenTransition* Transition = Find(WorldContext))
	{
		Transition->BrightenDuration = BrightenTime;
		Transition->Darkness = 1.0f;
		Transition->SetPhase(EPhase::Dark);
	}
}

void URootScreenTransition::WaitForLevel(const UObject& WorldContext)
{
	if (URootScreenTransition* Transition = Find(WorldContext))
	{
		Transition->bWaitingForLevel = true;
	}
}

bool URootScreenTransition::IsBusy(const UObject& WorldContext)
{
	const URootScreenTransition* Transition = Find(WorldContext);
	return Transition && (Transition->Phase == EPhase::Darkening || Transition->Phase == EPhase::Dark);
}

void URootScreenTransition::SetPhase(EPhase NewPhase)
{
	Phase = NewPhase;
	DarkTime = 0.0f;
	DarkFrames = 0;

	if (Phase == EPhase::Clear)
	{
		Darkness = 0.0f;
		bWaitingForLevel = false;
		HideCurtain();
	}
	else
	{
		ShowCurtain();
		if (!TickerHandle.IsValid())
		{
			TickerHandle = FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateUObject(this, &URootScreenTransition::Advance));
		}
	}

	const bool bBlocksInput = Phase == EPhase::Darkening || Phase == EPhase::Dark;
	if (bBlocksInput != InputBlocker.IsValid() && FSlateApplication::IsInitialized())
	{
		if (bBlocksInput)
		{
			InputBlocker = MakeShared<FRootInputBlocker>();
			FSlateApplication::Get().RegisterInputPreProcessor(InputBlocker);
		}
		else
		{
			FSlateApplication::Get().UnregisterInputPreProcessor(InputBlocker);
			InputBlocker.Reset();
		}
	}
}

bool URootScreenTransition::Advance(float DeltaTime)
{
	const float Step = FMath::Min(DeltaTime, RootTransitionMaxStep);
	switch (Phase)
	{
	case EPhase::Darkening:
		Darkness = FMath::Min(Darkness + Step / RootDarkenTime, 1.0f);
		if (Darkness >= 1.0f)
		{
			SetPhase(EPhase::Dark);
		}
		break;

	case EPhase::Dark:
		++DarkFrames;
		if (!Changes.IsEmpty())
		{
			// 완전히 어두운 화면이 한 번 나온 뒤에 바꿔야 맵을 여느라 멈춰도 덜 어두운 채로 굳지 않음
			if (DarkFrames > 1)
			{
				RunChanges();
			}
			break;
		}

		DarkTime += Step;
		if (bWaitingForLevel)
		{
			bWaitingForLevel = DarkTime < RootLevelWaitLimit;
		}
		else if (DarkTime >= RootDarkHoldTime && DarkFrames >= RootDarkHoldFrames)
		{
			SetPhase(EPhase::Brightening);
		}
		break;

	case EPhase::Brightening:
		Darkness = FMath::Max(Darkness - Step / FMath::Max(BrightenDuration, UE_KINDA_SMALL_NUMBER), 0.0f);
		if (Darkness <= 0.0f)
		{
			SetPhase(EPhase::Clear);
		}
		break;

	default:
		break;
	}

	ApplyDarkness();
	if (Phase == EPhase::Clear)
	{
		TickerHandle.Reset();
		return false;
	}
	return true;
}

void URootScreenTransition::RunChanges()
{
	// 바꾸는 도중에 부탁한 것은 이미 어두우므로 그 자리에서 불림
	const TArray<TFunction<void()>> Ready = MoveTemp(Changes);
	Changes.Reset();
	DarkTime = 0.0f;
	DarkFrames = 0;
	for (const TFunction<void()>& Change : Ready)
	{
		Change();
	}
}

void URootScreenTransition::HandleLevelOpened(UWorld* World)
{
	if (Phase == EPhase::Clear || !World || World->GetGameInstance() != GetGameInstance())
	{
		return;
	}

	bWaitingForLevel = false;
	DarkTime = -RootLevelSettleTime;
	DarkFrames = 0;
	ShowCurtain();
}

void URootScreenTransition::ApplyDarkness()
{
	if (Curtain)
	{
		Curtain->SetColorAndOpacity(FLinearColor(0.0f, 0.0f, 0.0f, FMath::SmoothStep(0.0f, 1.0f, Darkness)));
	}
}

void URootScreenTransition::ShowCurtain()
{
	UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient();
	if (!Viewport)
	{
		return;
	}

	if (Curtain)
	{
		// 맵이 바뀌며 화면에서 빠졌더라도 다시 덮음
		Viewport->RemoveViewportWidgetContent(Curtain.ToSharedRef());
	}
	else
	{
		SAssignNew(Curtain, SImage)
			.Image(FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")))
			.Visibility(EVisibility::HitTestInvisible);
	}
	ApplyDarkness();
	Viewport->AddViewportWidgetContent(Curtain.ToSharedRef(), RootCurtainZOrder);
}

void URootScreenTransition::HideCurtain()
{
	UGameViewportClient* Viewport = GetGameInstance()->GetGameViewportClient();
	if (Curtain && Viewport)
	{
		Viewport->RemoveViewportWidgetContent(Curtain.ToSharedRef());
	}
	Curtain.Reset();
}
