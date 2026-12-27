#include "Player/RootPlayerController.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Building/RootBuildComponent.h"
#include "Building/RootCabinInterior.h"
#include "Camera/PlayerCameraManager.h"
#include "Combat/RootArmoryComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Core/RootUserSettings.h"
#include "DayCycle/RootSleepComponent.h"
#include "Dungeon/RootDungeonInterior.h"
#include "Dungeon/RootHeartRoom.h"
#include "Dungeon/RootPowerLine.h"
#include "Dungeon/RootTitan.h"
#include "Engine/LevelStreaming.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Festival/RootFestival.h"
#include "GameFramework/Character.h"
#include "GameFramework/Pawn.h"
#include "InputAction.h"
#include "InputCoreTypes.h"
#include "InputMappingContext.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Map/RootMapArea.h"
#include "Player/RootCharacter.h"
#include "Prologue/RootLandingScene.h"
#include "Quest/RootGuideComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Save/RootSaveSlots.h"
#include "Save/RootSaveSubsystem.h"
#include "TimerManager.h"
#include "Travel/RootSkyDock.h"
#include "UI/RootBagWidget.h"
#include "UI/RootBondWidget.h"
#include "UI/RootDialogueWidget.h"
#include "UI/RootEndingWidget.h"
#include "UI/RootGuideWidget.h"
#include "UI/RootHudWidget.h"
#include "UI/RootMapWidget.h"
#include "UI/RootMenuWidget.h"
#include "UI/RootMinimapWidget.h"
#include "UI/RootPrologueWidget.h"
#include "UI/RootPromptWidget.h"
#include "UI/RootQuickSlotWidget.h"
#include "UI/RootSettingsWidget.h"
#include "UI/RootTitleWidget.h"
#include "UI/RootTravelWidget.h"
#include "UI/RootUIMotion.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherData.h"
#include "Weather/RootWeatherSky.h"

#define LOCTEXT_NAMESPACE "RootPlayerController"

namespace
{
	// 모두 수면 화면(100)보다 아래
	constexpr int32 RootHudZOrder = 0;
	constexpr int32 RootLeavingZOrder = 19;
	constexpr int32 RootModalZOrder = 20;

	constexpr float RootQuickSlotBottom = 40.0f;
	const FVector2D RootMinimapWidgetSize(280.0, 316.0);
	const FVector2D RootMinimapOffset(-36.0, -36.0);
	constexpr float RootViewFadeTime = 1.2f;

	// 문이나 출입구를 지날 때 어두워지고, 어두운 채로 있고, 밝아지는 시간
	constexpr float RootPassageFadeOutTime = 0.22f;
	constexpr float RootPassageDarkTime = 0.08f;
	constexpr float RootPassageFadeInTime = 0.45f;
	const FName RootPlazaLevelName = TEXT("L_SkyPlaza");
	constexpr float RootSurroundingsInterval = 0.5f;
}

const FString ARootPlayerController::SkipTitleOption = TEXT("SkipTitle");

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
		if (MouseLookMappingContext)
		{
			Subsystem->AddMappingContext(MouseLookMappingContext, 0);
		}
	}

	if (IsLocalController())
	{
		ApplyKeys();
		FRootKeys::OnChanged().AddUObject(this, &ARootPlayerController::ApplyKeys);
		CreateWidgets();
		GetWorldTimerManager().SetTimer(SurroundingsTimer, this, &ARootPlayerController::UpdateSurroundings, RootSurroundingsInterval, true);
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

	BindDirectKeys();
}

void ARootPlayerController::ApplyKeys()
{
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer());
	if (Subsystem && DefaultMappingContext)
	{
		if (KeyContext)
		{
			Subsystem->RemoveMappingContext(KeyContext);
		}
		KeyContext = FRootKeys::CreateContext(*DefaultMappingContext, *this);
		Subsystem->AddMappingContext(KeyContext, 0);
	}
	BindDirectKeys();
}

void ARootPlayerController::BindDirectKeys()
{
	if (!InputComponent)
	{
		return;
	}

	// Input Action 에셋 없이 바로 연결한 키. 키를 바꾸면 모두 새로 연결
	InputComponent->KeyBindings.Reset();
	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &ARootPlayerController::HandleEscapeKey);
	InputComponent->BindKey(EKeys::Enter, IE_Pressed, this, &ARootPlayerController::HandleConfirmKey);
	InputComponent->BindKey(FRootKeys::Get(ERootKey::Controls), IE_Pressed, this, &ARootPlayerController::ToggleControls);
	InputComponent->BindKey(FRootKeys::Get(ERootKey::Minimap), IE_Pressed, this, &ARootPlayerController::ToggleMinimap);
	InputComponent->BindKey(FRootKeys::Get(ERootKey::Bonds), IE_Pressed, this, &ARootPlayerController::ToggleBonds);

	// 점프와 같은 키이므로 대화 창이 없을 때 점프를 막지 않게 함
	const FKey SkipKey = FRootKeys::Get(ERootKey::Jump);
	InputComponent->BindKey(SkipKey, IE_Pressed, this, &ARootPlayerController::HandleSkipKeyPressed).bConsumeInput = false;
	InputComponent->BindKey(SkipKey, IE_Repeat, this, &ARootPlayerController::HandleSkipKeyRepeated).bConsumeInput = false;

	const ERootKey QuickSlotKeys[] = { ERootKey::Slot1, ERootKey::Slot2, ERootKey::Slot3, ERootKey::Slot4 };
	static_assert(UE_ARRAY_COUNT(QuickSlotKeys) == URootArmoryComponent::QuickSlotCount);
	for (int32 Index = 0; Index < URootArmoryComponent::QuickSlotCount; ++Index)
	{
		FInputKeyBinding Binding(FInputChord(FRootKeys::Get(QuickSlotKeys[Index])), IE_Pressed);
		Binding.KeyDelegate.GetDelegateForManualSet().BindWeakLambda(this, [this, Index]() { SelectQuickSlot(Index); });
		InputComponent->KeyBindings.Add(MoveTemp(Binding));
	}
}

void ARootPlayerController::HandleToggleAction(const FInputActionInstance& Instance)
{
	// 창이 없을 때 여는 것은 캐릭터가 처리
	if (IsModalOpen() && ModalOpenedFrame != GFrameCounter && Instance.GetSourceAction() == ModalToggleAction)
	{
		// 대화 중에는 창을 닫는 대신 다음 말로 넘김
		URootDialogueWidget* Dialogue = Cast<URootDialogueWidget>(ModalWidget);
		if (Dialogue && Dialogue->HandleInteractKey())
		{
			return;
		}
		CloseModal();
	}
}

void ARootPlayerController::HandleConfirmKey()
{
	// 대화 창에 초점이 있으면 창이 먼저 받으므로 두 번 넘어가지 않음
	if (URootDialogueWidget* Dialogue = Cast<URootDialogueWidget>(ModalWidget))
	{
		Dialogue->HandleConfirmKey();
	}
}

void ARootPlayerController::HandleSkipKeyPressed()
{
	if (URootDialogueWidget* Dialogue = Cast<URootDialogueWidget>(ModalWidget))
	{
		Dialogue->HandleSkipKey(false);
	}
}

void ARootPlayerController::HandleSkipKeyRepeated()
{
	if (URootDialogueWidget* Dialogue = Cast<URootDialogueWidget>(ModalWidget))
	{
		Dialogue->HandleSkipKey(true);
	}
}

bool ARootPlayerController::InputKey(const FInputKeyEventArgs& Params)
{
	// 대화를 점프 키로 끝낸 뒤에도 누르고 있으면 반복 입력이 새로 누른 것으로 처리되어 점프하므로 버림
	if (Params.Event == IE_Repeat && Params.Key == FRootKeys::Get(ERootKey::Jump) && !IsModalOpen() && !IsInputKeyDown(Params.Key))
	{
		return true;
	}
	return Super::InputKey(Params);
}

void ARootPlayerController::ToggleBonds()
{
	const APawn* ControlledPawn = GetPawn();
	if (Cast<URootBondWidget>(ModalWidget))
	{
		CloseModal();
	}
	else if (!IsModalOpen() && !bWatchingScene && ControlledPawn && ControlledPawn->InputEnabled())
	{
		OpenModal(CreateWidget<URootBondWidget>(this, URootBondWidget::StaticClass()), InteractAction);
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

	QuickSlotWidget = CreateWidget<URootQuickSlotWidget>(this, URootQuickSlotWidget::StaticClass());
	// 위치와 크기를 정하는 함수가 앵커를 왼쪽 위로 되돌리므로 앵커는 맨 나중에 정함
	QuickSlotWidget->SetAlignmentInViewport(FVector2D(0.5, 1.0));
	QuickSlotWidget->SetPositionInViewport(FVector2D(0.0, -RootQuickSlotBottom), false);
	QuickSlotWidget->SetAnchorsInViewport(FAnchors(0.5f, 1.0f));
	QuickSlotWidget->AddToViewport(RootHudZOrder);

	MinimapWidget = CreateWidget<URootMinimapWidget>(this, URootMinimapWidget::StaticClass());
	MinimapWidget->SetAlignmentInViewport(FVector2D(1.0, 1.0));
	MinimapWidget->SetPositionInViewport(RootMinimapOffset, false);
	MinimapWidget->SetDesiredSizeInViewport(RootMinimapWidgetSize);
	MinimapWidget->SetAnchorsInViewport(FAnchors(1.0f, 1.0f));
	MinimapWidget->AddToViewport(RootHudZOrder);
}

void ARootPlayerController::OpenBag()
{
	OpenModal(CreateWidget<URootBagWidget>(this, URootBagWidget::StaticClass()), InventoryAction);
}

void ARootPlayerController::SelectQuickSlot(int32 SlotIndex)
{
	const APawn* ControlledPawn = GetPawn();
	ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>();
	if (RootPlayerState && ControlledPawn && ControlledPawn->InputEnabled())
	{
		URootArmoryComponent* Armory = RootPlayerState->GetArmory();
		if (Armory->GetActiveSlot() != SlotIndex)
		{
			URootAudioSubsystem::Play(this, ERootSound::SlotSelect, 0.8f, 0.04f);
		}
		Armory->SelectSlot(SlotIndex);
	}
}

void ARootPlayerController::OpenMap()
{
	if (IsModalOpen())
	{
		return;
	}

	URootMapWidget* MapWidget = CreateWidget<URootMapWidget>(this, URootMapWidget::StaticClass());
	MapWidget->SetOnClosed([WeakThis = TWeakObjectPtr<ARootPlayerController>(this)]()
	{
		WeakThis->CloseModal();
	});
	OpenModal(MapWidget, MapAction);
}

bool ARootPlayerController::PassThroughDark(APawn& Traveler, TFunction<void()> Move)
{
	ARootPlayerController* Player = Cast<ARootPlayerController>(Traveler.GetController());
	if (!Player || !Player->PlayerCameraManager)
	{
		Move();
		return true;
	}
	if (Player->PassageMove)
	{
		return false;
	}

	Player->PassageMove = MoveTemp(Move);
	Player->SetIgnoreMoveInput(true);
	Player->SetIgnoreLookInput(true);
	Player->PlayerCameraManager->StartCameraFade(0.0f, 1.0f, RootPassageFadeOutTime, FLinearColor::Black, false, true);
	Player->GetWorldTimerManager().SetTimer(Player->PassageTimer, Player, &ARootPlayerController::FinishPassage,
		RootPassageFadeOutTime + RootPassageDarkTime, false);
	return true;
}

void ARootPlayerController::FinishPassage()
{
	const TFunction<void()> Move = MoveTemp(PassageMove);
	PassageMove = nullptr;
	SetIgnoreMoveInput(false);
	SetIgnoreLookInput(false);
	Move();

	// 하늘과 안개가 밝아진 뒤에 바뀌지 않도록 어두울 때 맞춤
	UpdateSurroundings();

	// 카메라가 도착한 자리를 잡는 한 프레임 동안은 어둡게 둠
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		if (!PassageMove && PlayerCameraManager)
		{
			PlayerCameraManager->StartCameraFade(1.0f, 0.0f, RootPassageFadeInTime, FLinearColor::Black);
		}
	}));
}

void ARootPlayerController::StartVoyage(ERootSkyPlace Destination, const FText& ArrivalNotice)
{
	CloseModal();

	// 광장은 갈 때만 불러옴. 농장은 늘 불러와 있음
	ULevelStreaming* PlazaLevel = UGameplayStatics::GetStreamingLevel(this, RootPlazaLevelName);
	if (Destination == ERootSkyPlace::Plaza && PlazaLevel)
	{
		PlazaLevel->SetShouldBeLoaded(true);
		PlazaLevel->SetShouldBeVisible(true);
	}

	URootTravelWidget* Travel = CreateWidget<URootTravelWidget>(this, URootTravelWidget::StaticClass());
	Travel->Start(
		Destination == ERootSkyPlace::Plaza ? LOCTEXT("PlazaName", "중앙 관제소 광장") : LOCTEXT("FarmName", "거신의 머리 농장"),
		[WeakThis = TWeakObjectPtr<ARootPlayerController>(this), Destination]()
		{
			return ARootSkyDock::Find(WeakThis->GetWorld(), Destination) != nullptr;
		},
		[WeakThis = TWeakObjectPtr<ARootPlayerController>(this), Destination, ArrivalNotice]()
		{
			WeakThis->FinishVoyage(Destination, ArrivalNotice);
		});
	OpenModal(Travel);
}

void ARootPlayerController::FinishVoyage(ERootSkyPlace Destination, const FText& ArrivalNotice)
{
	CloseModal();
	PlayerCameraManager->StartCameraFade(1.0f, 0.0f, RootViewFadeTime, FLinearColor::Black);

	const ARootSkyDock* Dock = ARootSkyDock::Find(GetWorld(), Destination);
	APawn* ControlledPawn = GetPawn();
	if (!Dock || !ControlledPawn)
	{
		return;
	}

	Dock->Receive(*ControlledPawn);
	if (!ArrivalNotice.IsEmpty())
	{
		ShowNotice(LOCTEXT("PlazaClosed", "광장 문 닫음"), ArrivalNotice);
	}
	else if (ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>())
	{
		URootQuestComponent::Report(this, ERootQuestGoal::Sail);
		const FText CargoMessage = Dock->CollectCargo(*RootPlayerState);
		if (!CargoMessage.IsEmpty())
		{
			ShowMessageTo(ControlledPawn, CargoMessage);
		}
	}

	ULevelStreaming* PlazaLevel = UGameplayStatics::GetStreamingLevel(this, RootPlazaLevelName);
	if (Destination == ERootSkyPlace::Farm && PlazaLevel)
	{
		PlazaLevel->SetShouldBeVisible(false);
	}
}

bool ARootPlayerController::LeaveClosedPlaza()
{
	const ULevelStreaming* PlazaLevel = UGameplayStatics::GetStreamingLevel(this, RootPlazaLevelName);
	if (!PlazaLevel || !PlazaLevel->IsLevelVisible() || IsModalOpen() || bWatchingScene || SleepComponent->IsSleeping()
		|| !RootFestival::IsPreparing(GetWorld()))
	{
		return false;
	}

	// 돌아온 뒤의 안내 창이 오늘의 축제도 알려 줌
	CheckedFestivalDay = GetWorld()->GetGameState<ARootGameState>()->GetCurrentDay();
	StartVoyage(ERootSkyPlace::Farm, FText::Format(
		LOCTEXT("PlazaClosedText", "광장이 {0} 준비로 문을 닫아 농장으로 돌아왔습니다.\n아침 {1}시부터 다시 갈 수 있습니다."),
		RootFestival::GetName(RootFestival::GetCurrent(GetWorld())), FText::AsNumber(RootFestival::OpeningHour)));
	return true;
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
			Menu.AddText(FRootKeys::Describe(LOCTEXT("Controls",
				"{Forward} {Left} {Back} {Right} 이동, 마우스 시점\n"
				"{Interact} 상호작용, {QuickSwitch} 씨앗 바꾸기, {Slot1} {Slot2} {Slot3} {Slot4} 무기 고르기\n"
				"{Attack} 공격, {Guard} 방패, {Dash} 대시, {UseItem} 소모품\n"
				"{Bag} 가방, {Skill} 스킬, {Build} 건축, {CallPet} 펫 부르기, {Journal} 일지, {Map} 지도, {Minimap} 미니맵, {Controls} 조작 표시\n"
				"창은 ESC나 창을 연 키를 다시 누르면 닫힘\n"
				"열린 창이 없을 때 ESC를 누르면 이 메뉴가 열림")));

			Menu.AddHeader(LOCTEXT("GameHeader", "게임"));
			Menu.AddEntry(LOCTEXT("Settings", "설정"), LOCTEXT("SettingsDetail", "소리, 화면, 키 바꾸기"), true,
				[WeakThis]()
				{
					WeakThis->OpenSettings();
				});
			const ARootGameState* RootGameState = WeakThis->GetWorld()->GetGameState<ARootGameState>();
			if (RootGameState && !RootGameState->GetGuide()->IsFinished())
			{
				Menu.AddEntry(LOCTEXT("SkipGuide", "첫걸음 안내 끄기"), LOCTEXT("SkipGuideDetail", "다시 켤 수 없고, 광장에 데려다주는 마중선도 떠남"), true,
					[WeakThis]()
					{
						WeakThis->GetWorld()->GetGameState<ARootGameState>()->GetGuide()->Skip();
					});
			}
			Menu.AddEntry(LOCTEXT("ToTitle", "처음 화면으로"), LOCTEXT("ToTitleDetail", "마지막으로 저장된 때(잠이나 자정)로 돌아감"), true,
				[WeakThis]()
				{
					WeakThis->ReopenLevel();
				});
			Menu.AddEntry(LOCTEXT("Quit", "게임 종료"), LOCTEXT("QuitDetail", "마지막 저장(잠이나 자정) 뒤의 진행은 사라짐"), true,
				[WeakThis]()
				{
					UKismetSystemLibrary::QuitGame(WeakThis.Get(), WeakThis.Get(), EQuitPreference::Quit, false);
				});
		});
}

void ARootPlayerController::OpenSettings()
{
	CloseModal();

	URootSettingsWidget* Settings = CreateWidget<URootSettingsWidget>(this, URootSettingsWidget::StaticClass());
	Settings->SetOnClosed([WeakThis = TWeakObjectPtr<ARootPlayerController>(this)]()
	{
		WeakThis->CloseModal();
	});
	OpenModal(Settings, InteractAction);
}

void ARootPlayerController::ShowTitle()
{
	if (!IsLocalController())
	{
		return;
	}

	if (TActorIterator<ARootTitan> Titan(GetWorld()); Titan)
	{
		Titan->StartTitleShot();
		WatchScene(**Titan);
	}

	OpenModal(CreateWidget<URootTitleWidget>(this, URootTitleWidget::StaticClass()));
}

void ARootPlayerController::StartNewGame(const FString& FarmName)
{
	URootSaveSlots::Get(*this).BeginNew(FarmName);
	if (GetWorld()->GetSubsystem<URootSaveSubsystem>()->WasLoaded())
	{
		ReopenLevel(SkipTitleOption);
		return;
	}

	LeaveTitle();
	ShowPrologue();
}

void ARootPlayerController::ContinueGame(const FRootSaveSummary& Save)
{
	URootSaveSlots& SaveSlots = URootSaveSlots::Get(*this);
	const bool bAlreadyLoaded = GetWorld()->GetSubsystem<URootSaveSubsystem>()->WasLoaded()
		&& SaveSlots.GetNumber() == Save.Number;
	SaveSlots.Select(Save);
	if (!bAlreadyLoaded)
	{
		ReopenLevel(SkipTitleOption);
		return;
	}

	LeaveTitle();
	ShowGuide();
}

void ARootPlayerController::LeaveTitle()
{
	for (ARootTitan* Titan : TActorRange<ARootTitan>(GetWorld()))
	{
		Titan->StopTitleShot();
	}
	CloseModal();
}

void ARootPlayerController::ReopenLevel(const FString& Options)
{
	// RestartLevel은 처음에 연 옵션을 그대로 다시 쓰므로 맵 이름으로 새로 엶
	UGameplayStatics::OpenLevel(this, FName(UGameplayStatics::GetCurrentLevelName(this, true)), true, Options);
}

void ARootPlayerController::ShowGuide()
{
	if (!GuideWidget && IsLocalController())
	{
		GetWorld()->GetSubsystem<URootSaveSubsystem>()->StartPlayTime();
		GuideWidget = CreateWidget<URootGuideWidget>(this, URootGuideWidget::StaticClass());
		GuideWidget->AddToViewport(RootHudZOrder);
		if (const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
		{
			RootGameState->GetGuide()->Begin(*this);
		}
	}
}

void ARootPlayerController::ToggleControls()
{
	if (GuideWidget && !bWatchingScene)
	{
		GuideWidget->ToggleControls();
	}
}

void ARootPlayerController::ToggleMinimap()
{
	URootUserSettings& Settings = URootUserSettings::Get();
	Settings.bShowMinimap = !Settings.bShowMinimap;
	Settings.SaveSettings();
	UpdateSurroundings();
}

void ARootPlayerController::UpdateSurroundings()
{
	// 설정 창에서 끄고 켠 것도 여기서 반영
	if (MinimapWidget)
	{
		const bool bShowMinimap = URootUserSettings::Get().bShowMinimap && !bWatchingScene;
		MinimapWidget->SetVisibility(bShowMinimap ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	const APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn || LeaveClosedPlaza())
	{
		return;
	}

	const ARootCabinInterior* Cabin = ARootCabinInterior::Find(GetWorld());
	const ARootMapArea* MapArea = ARootMapArea::FindAt(GetWorld(), ControlledPawn->GetActorLocation());
	const bool bIndoors = (Cabin && Cabin->Contains(*ControlledPawn)) || (MapArea && MapArea->IsIndoors());
	if (bIndoors != bWasIndoors)
	{
		bWasIndoors = bIndoors;
		if (TActorIterator<ARootWeatherSky> Sky(GetWorld()); Sky)
		{
			Sky->SetIndoors(bIndoors);
		}
	}

	TActorIterator<ARootDungeonInterior> Dungeon(GetWorld());
	TActorIterator<ARootHeartRoom> HeartRoom(GetWorld());
	const bool bInHeartRoom = HeartRoom && HeartRoom->Contains(*ControlledPawn);
	if (bInHeartRoom != bWasInHeartRoom)
	{
		bWasInHeartRoom = bInHeartRoom;
		HeartRoom->SetOccupied(bInHeartRoom);
	}

	// 심장 엔진의 방은 던전과 바닥 높이가 같아서 안개와 먼지를 함께 씀
	const bool bInDungeon = Dungeon && (bInHeartRoom || Dungeon->Contains(*ControlledPawn));
	if (bInDungeon != bWasInDungeon)
	{
		bWasInDungeon = bInDungeon;
		Dungeon->SetOccupied(bInDungeon);
		if (TActorIterator<ARootWeatherSky> Sky(GetWorld()); Sky)
		{
			if (bInDungeon)
			{
				Sky->EnterDungeon(Dungeon->GetActorLocation().Z);
			}
			else
			{
				Sky->LeaveDungeon();
			}
		}
	}

	if (!bInDungeon)
	{
		ShownPlaceName = FText::GetEmpty();
	}
	else if (HudWidget && !bWatchingScene)
	{
		const FText PlaceName = bInHeartRoom ? HeartRoom->GetPlaceName() : Dungeon->GetPlaceName(*ControlledPawn);
		if (!PlaceName.IsEmpty() && !PlaceName.EqualTo(ShownPlaceName))
		{
			ShownPlaceName = PlaceName;
			HudWidget->ShowPlace(PlaceName);
		}
	}

	const ARootGameState* Calendar = GetWorld()->GetGameState<ARootGameState>();
	if (Calendar && Calendar->GetCurrentDay() != CheckedFestivalDay && HudWidget && !bWatchingScene && !SleepComponent->IsSleeping())
	{
		CheckedFestivalDay = Calendar->GetCurrentDay();
		if (const FText Notice = RootFestival::GetTodayNotice(*Calendar); !Notice.IsEmpty())
		{
			HudWidget->ShowMessage(Notice);
		}
	}

	// 자는 동안에는 거신의 발소리만 들리게 함
	// 광장 맵은 광장에 있는 동안에만 보임
	ERootMusic Music = bInDungeon ? ERootMusic::Dungeon : ERootMusic::Farm;
	const ULevelStreaming* PlazaLevel = UGameplayStatics::GetStreamingLevel(this, RootPlazaLevelName);
	if (!bInDungeon && PlazaLevel && PlazaLevel->IsLevelVisible())
	{
		const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
		Music = RootGameState && RootGameState->IsNight() ? ERootMusic::PlazaNight : ERootMusic::Plaza;
		switch (RootFestival::GetCurrent(GetWorld()))
		{
		case ERootFestival::Lantern:
			Music = ERootMusic::FestivalLantern;
			break;
		case ERootFestival::Race:
			Music = ERootMusic::FestivalRace;
			break;
		case ERootFestival::Harvest:
			Music = ERootMusic::FestivalHarvest;
			break;
		case ERootFestival::Ball:
			Music = ERootMusic::FestivalBall;
			break;
		default:
			break;
		}
	}
	if (SleepComponent->IsSleeping())
	{
		Music = ERootMusic::None;
	}
	else if (bWatchingScene)
	{
		Music = ERootMusic::Title;
	}
	if (URootAudioSubsystem* Audio = GetWorld()->GetSubsystem<URootAudioSubsystem>())
	{
		Audio->SetMusic(Music);
	}

	// 들어 본 곡은 주크박스에서 고를 수 있음
	const ARootGameState* MusicGameState = GetWorld()->GetGameState<ARootGameState>();
	const FName MusicName = URootAudioSubsystem::GetMusicName(Music);
	if (MusicGameState && !MusicName.IsNone() && !MusicGameState->GetQuests()->HasRecord(ERootQuestGoal::HearMusic, MusicName))
	{
		URootQuestComponent::Report(this, ERootQuestGoal::HearMusic, nullptr, 1, MusicName);
	}

	UpdateAchievements();
}

void ARootPlayerController::UpdateAchievements()
{
	// 타이틀 뒤에 불러와 둔 세이브는 아직 고른 것이 아니므로 게임을 시작한 뒤부터 확인
	if (!GuideWidget || !HudWidget || bWatchingScene)
	{
		return;
	}

	URootAchievements& Achievements = URootAchievements::Get(*this);
	const URootWeatherData* Weather = GetWorld()->GetGameState<ARootGameState>()->GetCurrentWeather();
	if (Weather && !Achievements.HasDeedKind(RootDeed::SeeWeather, Weather->GetFName()))
	{
		URootAchievements::Report(*this, RootDeed::SeeWeather, 1, Weather->GetFName());
	}

	const TArray<const FRootAchievement*> Unlocked = Achievements.Update(*this);
	if (!Unlocked.IsEmpty())
	{
		HudWidget->ShowAchievements(Unlocked);
	}
}

void ARootPlayerController::ShowPrologue()
{
	if (PrologueWidgetClass && IsLocalController())
	{
		OpenModal(CreateWidget<URootPrologueWidget>(this, PrologueWidgetClass));
	}
}

void ARootPlayerController::PlayLanding()
{
	CloseModal();
	if (!GetPawn<ACharacter>())
	{
		ShowGuide();
		return;
	}

	if (ARootLandingScene* Scene = GetWorld()->SpawnActor<ARootLandingScene>())
	{
		WatchScene(*Scene);
		Scene->Start(*this);
	}
}

void ARootPlayerController::FinishLanding()
{
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->EnableInput(this);
	}
	ReturnViewToPawn();
	ShowGuide();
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
	Titan->StartEndingShot();
	WatchScene(**Titan);
	GetWorldTimerManager().SetTimer(EndingTimer, this, &ARootPlayerController::OpenEndingWidget, EndingViewTime);
}

void ARootPlayerController::OpenEndingWidget()
{
	OpenModal(CreateWidget<URootEndingWidget>(this, EndingWidgetClass));
}

void ARootPlayerController::WatchScene(AActor& CameraActor)
{
	bWatchingScene = true;
	const TArray<UUserWidget*> Windows = { HudWidget, GuideWidget, QuickSlotWidget, MinimapWidget };
	for (UUserWidget* Window : Windows)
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

	SetViewTarget(&CameraActor);
	PlayerCameraManager->StartCameraFade(1.0f, 0.0f, RootViewFadeTime, FLinearColor::Black);
}

void ARootPlayerController::ReturnViewToPawn()
{
	APawn* ControlledPawn = GetPawn();
	if (!ControlledPawn || !bWatchingScene)
	{
		return;
	}

	bWatchingScene = false;
	SetViewTarget(ControlledPawn);
	PlayerCameraManager->StartCameraFade(1.0f, 0.0f, RootViewFadeTime, FLinearColor::Black);
	const TArray<UUserWidget*> Windows = { HudWidget, GuideWidget, QuickSlotWidget };
	for (UUserWidget* Window : Windows)
	{
		if (Window)
		{
			Window->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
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
	if (ModalWidget->IsA<URootDialogueWidget>())
	{
		// 얼굴과 창이 따로 움직이지 않도록 통째로 올라옴
		URootUIMotion::Play(*ModalWidget, ERootMotion::Rise);
	}
	else
	{
		URootUIMotion::OpenWindows(*ModalWidget);
	}
	URootAudioSubsystem::Play(this, ERootSound::Window, 0.7f);

	SetShowMouseCursor(true);
	SetInputMode(FInputModeGameAndUI());
	if (APawn* ControlledPawn = GetPawn())
	{
		ControlledPawn->DisableInput(this);
	}
}

void ARootPlayerController::OpenScene(UUserWidget& Widget, AActor& CameraActor)
{
	if (!IsModalOpen())
	{
		WatchScene(CameraActor);
		OpenModal(&Widget, InteractAction);
	}
}

void ARootPlayerController::CloseModal()
{
	if (!IsModalOpen())
	{
		return;
	}

	if (!ModalWidget->IsA<URootDialogueWidget>())
	{
		URootUIMotion::CloseWindows(*ModalWidget, RootLeavingZOrder);
	}
	// 마지막 말을 넘겨서 끝난 장면은 소리 없이 닫음
	const URootDialogueWidget* Dialogue = Cast<URootDialogueWidget>(ModalWidget);
	if (ModalToggleAction && !(Dialogue && Dialogue->IsSceneOver()))
	{
		// 다른 창으로 바로 넘어갈 때는 여는 소리만 들리게 함
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (!IsModalOpen())
			{
				URootAudioSubsystem::Play(this, ERootSound::WindowClose, 0.7f);
			}
		}));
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

void ARootPlayerController::ShowNotice(const FText& Title, const FText& Text)
{
	// 창 안의 버튼을 누르는 도중에 그 창을 없애지 않도록 다음 프레임에 바꿈
	GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, Title, Text]()
	{
		CloseModal();
		URootPromptWidget* Notice = CreateWidget<URootPromptWidget>(this, URootPromptWidget::StaticClass());
		Notice->Notify(Title, Text, LOCTEXT("NoticeConfirm", "알겠어요"), [this]() { CloseModal(); });
		OpenModal(Notice, InteractAction);
	}));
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

void ARootPlayerController::ShowBannerTo(const APawn* TargetPawn, ERootBanner Kind, const FText& Title, const FText& Detail)
{
	const ARootPlayerController* PlayerController =
		TargetPawn ? Cast<ARootPlayerController>(TargetPawn->GetController()) : nullptr;
	if (PlayerController && PlayerController->HudWidget)
	{
		PlayerController->HudWidget->ShowBanner(Kind, Title, Detail);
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
	ReopenLevel();
#endif
}

void ARootPlayerController::PlayEnding()
{
#if !UE_BUILD_SHIPPING
	ShowEnding();
#endif
}

void ARootPlayerController::WakeTitan()
{
#if !UE_BUILD_SHIPPING
	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		for (const ARootPowerLine* PowerLine : TActorRange<ARootPowerLine>(GetWorld()))
		{
			RootGameMode->RestorePower(PowerLine->GetPowerId());
		}
	}
#endif
}

void ARootPlayerController::ResetAchievements()
{
#if !UE_BUILD_SHIPPING
	URootAchievements::Get(*this).Reset();
#endif
}

#undef LOCTEXT_NAMESPACE
