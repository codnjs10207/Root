#include "Player/RootPlayerController.h"

#include "Building/RootBuildComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Core/RootGameMode.h"
#include "DayCycle/RootSleepComponent.h"
#include "Dungeon/RootTitan.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Player/RootCharacter.h"
#include "Save/RootSaveSubsystem.h"
#include "TimerManager.h"
#include "UI/RootEndingWidget.h"
#include "UI/RootHudWidget.h"
#include "UI/RootInventoryWidget.h"
#include "UI/RootMapWidget.h"
#include "UI/RootMenuWidget.h"
#include "UI/RootPrologueWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPlayerController"

namespace
{
	// 모두 수면 화면(100)보다 아래
	constexpr int32 RootHudZOrder = 0;
	constexpr int32 RootInventoryZOrder = 10;
	constexpr int32 RootModalZOrder = 20;

	constexpr float RootViewFadeTime = 1.2f;

	bool IsRootWindowOpen(const UUserWidget* Window)
	{
		return Window && Window->GetVisibility() != ESlateVisibility::Collapsed;
	}
}

ARootPlayerController::ARootPlayerController()
{
	SleepComponent = CreateDefaultSubobject<URootSleepComponent>(TEXT("SleepComponent"));

	static ConstructorHelpers::FObjectFinder<UInputAction> JumpFinder(TEXT("/Game/Input/Actions/IA_Jump.IA_Jump"));
	JumpAction = JumpFinder.Object;
}

void ARootPlayerController::BeginPlay()
{
	Super::BeginPlay();

	// 로컬 플레이어가 없는 컨트롤러(서버의 원격 클라이언트)는 Subsystem이 nullptr
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (DefaultMappingContext)
		{
			Subsystem->AddMappingContext(DefaultMappingContext, 0);
		}

		if (MouseLookMappingContext)
		{
			Subsystem->AddMappingContext(MouseLookMappingContext, 0);
		}
	}

	if (IsLocalController())
	{
		CreateWidgets();
	}
}

void ARootPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	if (UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent))
	{
		const UInputAction* ToggleActions[] =
		{
			InteractAction, InventoryAction, BuildAction, SkillAction, JournalAction, MapAction
		};
		for (const UInputAction* ToggleAction : ToggleActions)
		{
			if (ToggleAction)
			{
				EnhancedInput->BindAction(ToggleAction, ETriggerEvent::Started, this, &ARootPlayerController::HandleToggleAction);
			}
		}
	}

	// ESC는 다른 키로 바꿀 일이 없으므로 Input Action 에셋 없이 바로 연결
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ARootPlayerController::HandleEscapeKey);
}

void ARootPlayerController::HandleToggleAction(const FInputActionInstance& Instance)
{
	// 창이 없을 때 여는 것은 캐릭터가 처리
	if (!IsModalOpen() || ModalOpenedFrame == GFrameCounter)
	{
		return;
	}

	const UInputAction* PressedAction = Instance.GetSourceAction();
	if (PressedAction == ModalToggleAction)
	{
		CloseModal();
	}
	else if (PressedAction == InventoryAction && IsRootWindowOpen(InventoryWidget))
	{
		ToggleInventory();
	}
	else if (PressedAction == MapAction && IsRootWindowOpen(MapWidget))
	{
		ToggleMap();
	}
}

void ARootPlayerController::HandleEscapeKey()
{
	// 한 번에 맨 위의 창 하나만 닫음
	if (IsModalOpen())
	{
		if (ModalToggleAction)
		{
			CloseModal();
		}
	}
	else if (IsRootWindowOpen(MapWidget))
	{
		ToggleMap();
	}
	else if (IsRootWindowOpen(InventoryWidget))
	{
		ToggleInventory();
	}
	else if (const ARootCharacter* RootCharacter = GetPawn<ARootCharacter>())
	{
		// 자는 동안이나 엔딩 장면처럼 조작이 막힌 때에는 열지 않음
		if (RootCharacter->GetBuild()->IsBuilding())
		{
			RootCharacter->GetBuild()->Cancel();
		}
		else if (RootCharacter->InputEnabled())
		{
			OpenSystemMenu();
		}
	}
}

void ARootPlayerController::CreateWidgets()
{
	if (HudWidgetClass)
	{
		HudWidget = CreateWidget<URootHudWidget>(this, HudWidgetClass);
		HudWidget->AddToViewport(RootHudZOrder);
	}

	if (InventoryWidgetClass)
	{
		InventoryWidget = CreateWidget<URootInventoryWidget>(this, InventoryWidgetClass);
		InventoryWidget->SetVisibility(ESlateVisibility::Collapsed);
		InventoryWidget->AddToViewport(RootInventoryZOrder);
	}

	if (MapWidgetClass)
	{
		MapWidget = CreateWidget<URootMapWidget>(this, MapWidgetClass);
		MapWidget->SetVisibility(ESlateVisibility::Collapsed);
		MapWidget->AddToViewport(RootInventoryZOrder);
	}
}

void ARootPlayerController::ToggleInventory()
{
	if (InventoryWidget)
	{
		const bool bOpen = InventoryWidget->GetVisibility() == ESlateVisibility::Collapsed;
		InventoryWidget->SetVisibility(bOpen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void ARootPlayerController::ToggleMap()
{
	if (!MapWidget)
	{
		return;
	}

	const bool bOpen = MapWidget->GetVisibility() == ESlateVisibility::Collapsed;
	MapWidget->SetVisibility(bOpen ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	if (bOpen)
	{
		MapWidget->Refresh();
	}
}

void ARootPlayerController::OpenMenu(const FText& Title, TFunction<void(URootMenuWidget&)> BuildContent,
	const UInputAction* ToggleAction)
{
	if (MenuWidgetClass && !IsModalOpen())
	{
		URootMenuWidget* MenuWidget = CreateWidget<URootMenuWidget>(this, MenuWidgetClass);
		MenuWidget->SetContent(Title, MoveTemp(BuildContent));
		OpenModal(MenuWidget, ToggleAction ? ToggleAction : InteractAction.Get());
	}
}

void ARootPlayerController::OpenSystemMenu()
{
	OpenMenu(LOCTEXT("SystemTitle", "시스템"),
		[WeakThis = TWeakObjectPtr<ARootPlayerController>(this)](URootMenuWidget& Menu)
		{
			Menu.AddHeader(LOCTEXT("ControlsHeader", "조작법"));
			Menu.AddText(LOCTEXT("Controls",
				"WASD 이동, 마우스 시점\n"
				"E 상호작용, R 씨앗 바꾸기\n"
				"왼쪽 클릭 공격, 오른쪽 클릭 방패, 왼쪽 Shift 대시, Q 소모품\n"
				"I 가방, K 스킬, B 건축, P 펫 부르기, J 일지, M 지도\n"
				"창은 ESC나 창을 연 키를 다시 누르면 닫힘\n"
				"열린 창이 없을 때 ESC를 누르면 이 메뉴가 열림"));

			Menu.AddHeader(LOCTEXT("GameHeader", "게임"));
			Menu.AddEntry(LOCTEXT("Quit", "게임 종료"), LOCTEXT("QuitDetail", "마지막으로 잔 뒤의 진행은 저장되지 않음"), true,
				[WeakThis]()
				{
					UKismetSystemLibrary::QuitGame(WeakThis.Get(), WeakThis.Get(), EQuitPreference::Quit, false);
				});
		});
}

void ARootPlayerController::ShowPrologue()
{
	if (PrologueWidgetClass && IsLocalController())
	{
		OpenModal(CreateWidget<URootPrologueWidget>(this, PrologueWidgetClass));
	}
}

void ARootPlayerController::ShowEnding()
{
	if (!EndingWidgetClass || !IsLocalController() || GetWorldTimerManager().IsTimerActive(EndingTimer))
	{
		return;
	}

	CloseModal();

	TActorIterator<ARootTitan> Titan(GetWorld());
	if (!Titan)
	{
		OpenEndingWidget();
		return;
	}

	// 거신이 눈을 뜨는 모습을 먼저 보여 준 뒤에 창을 엶
	for (UUserWidget* Window : { Cast<UUserWidget>(HudWidget), Cast<UUserWidget>(InventoryWidget), Cast<UUserWidget>(MapWidget) })
	{
		if (Window)
		{
			Window->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->DisableInput(this);
	}

	Titan->StartEndingShot();
	SetViewTarget(*Titan);
	PlayerCameraManager->StartCameraFade(1.0f, 0.0f, RootViewFadeTime, FLinearColor::Black);
	GetWorldTimerManager().SetTimer(EndingTimer, this, &ARootPlayerController::OpenEndingWidget, EndingViewTime);
}

void ARootPlayerController::OpenEndingWidget()
{
	OpenModal(CreateWidget<URootEndingWidget>(this, EndingWidgetClass));
}

void ARootPlayerController::ReturnViewToPawn()
{
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn || GetViewTarget() == ControlledPawn)
	{
		return;
	}

	SetViewTarget(ControlledPawn);
	PlayerCameraManager->StartCameraFade(1.0f, 0.0f, RootViewFadeTime, FLinearColor::Black);
	if (HudWidget)
	{
		HudWidget->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	}
}

void ARootPlayerController::OpenModal(UUserWidget* Widget, const UInputAction* ToggleAction)
{
	if (!Widget || IsModalOpen())
	{
		return;
	}

	ModalWidget = Widget;
	ModalToggleAction = ToggleAction;
	ModalOpenedFrame = GFrameCounter;
	ModalWidget->AddToViewport(RootModalZOrder);

	SetShowMouseCursor(true);
	SetInputMode(FInputModeGameAndUI());
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->DisableInput(this);
	}
}

void ARootPlayerController::CloseModal()
{
	if (!IsModalOpen())
	{
		return;
	}

	ModalWidget->RemoveFromParent();
	ModalWidget = nullptr;
	ModalToggleAction = nullptr;

	SetShowMouseCursor(false);
	SetInputMode(FInputModeGameOnly());
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->EnableInput(this);
	}
	ReturnViewToPawn();
}

void ARootPlayerController::ShowMessageTo(const APawn* TargetPawn, const FText& Message)
{
	const ARootPlayerController* PlayerController =
		TargetPawn ? Cast<ARootPlayerController>(TargetPawn->GetController()) : nullptr;
	if (PlayerController && PlayerController->HudWidget)
	{
		PlayerController->HudWidget->ShowMessage(Message);
	}
}

void ARootPlayerController::NextDay()
{
#if !UE_BUILD_SHIPPING
	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->AdvanceDay();
	}
#endif
}

void ARootPlayerController::NextWeather()
{
#if !UE_BUILD_SHIPPING
	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->CycleWeather();
	}
#endif
}

void ARootPlayerController::ResetSave()
{
#if !UE_BUILD_SHIPPING
	GetWorld()->GetSubsystem<URootSaveSubsystem>()->DeleteProgress();
	RestartLevel();
#endif
}

void ARootPlayerController::PlayEnding()
{
#if !UE_BUILD_SHIPPING
	ShowEnding();
#endif
}

#undef LOCTEXT_NAMESPACE
