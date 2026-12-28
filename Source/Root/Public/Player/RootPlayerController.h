#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RootPlayerController.generated.h"

enum class ERootBanner : uint8;
enum class ERootSkyPlace : uint8;
class ARootPet;
class UInputAction;
class UInputMappingContext;
class URootEndingWidget;
class URootGuideWidget;
class URootHudWidget;
class URootPhotoModeWidget;
class URootPhotoNoticeWidget;
class URootQuickSlotWidget;
class URootMinimapWidget;
class URootMenuWidget;
class URootSleepComponent;
class UUserWidget;
struct FInputActionInstance;
struct FRootSaveSummary;

UCLASS()
class ROOT_API ARootPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ARootPlayerController();

	// 맵을 다시 열 때 타이틀을 건너뛰게 하는 옵션의 이름
	static const FString SkipTitleOption;

	UInputAction* GetMoveAction() const { return MoveAction; }
	UInputAction* GetLookAction() const { return LookAction; }
	UInputAction* GetMouseLookAction() const { return MouseLookAction; }
	UInputAction* GetJumpAction() const { return JumpAction; }
	UInputAction* GetInteractAction() const { return InteractAction; }
	UInputAction* GetQuickSwitchAction() const { return QuickSwitchAction; }
	UInputAction* GetInventoryAction() const { return InventoryAction; }
	UInputAction* GetAttackAction() const { return AttackAction; }
	UInputAction* GetGuardAction() const { return GuardAction; }
	UInputAction* GetDashAction() const { return DashAction; }
	UInputAction* GetUseItemAction() const { return UseItemAction; }
	UInputAction* GetCallPetAction() const { return CallPetAction; }
	UInputAction* GetBuildAction() const { return BuildAction; }
	UInputAction* GetSkillAction() const { return SkillAction; }
	UInputAction* GetJournalAction() const { return JournalAction; }
	UInputAction* GetMapAction() const { return MapAction; }

	URootSleepComponent* GetSleepComponent() const { return SleepComponent; }

	void OpenBag();
	void OpenMap();

	// 이동 중 화면을 보여 주는 동안 맵을 불러오고, 다 되면 그곳의 선착장으로 옮김. 게임 속의 시간은 흐르지 않음
	// ArrivalNotice가 있으면 떠밀려 온 것. 항해로 세지 않고 도착한 뒤 까닭을 안내 창으로 알림
	void StartVoyage(ERootSkyPlace Destination, const FText& ArrivalNotice = FText::GetEmpty());

	// 화면이 어두워진 동안 Move를 부르고 다시 밝아짐. 이미 지나가는 중이면 아무것도 하지 않고 false
	static bool PassThroughDark(APawn& Traveler, TFunction<void()> Move);

	// 집, 건물 안에 있는지
	bool IsIndoors() const { return bWasIndoors; }

	// 목록 창을 엶. BuildContent는 항목을 누를 때마다 다시 불림
	// ToggleAction은 다시 누르면 창을 닫는 키. 비워 두면 상호작용(E) 키
	void OpenMenu(const FText& Title, TFunction<void(URootMenuWidget&)> BuildContent, const UInputAction* ToggleAction = nullptr);
	void OpenSystemMenu();
	void OpenSettings();

	// 펫의 이름을 짓는 창. 열려 있던 창은 닫음
	void OpenPetName(ARootPet& Pet);

	// 게임을 멈추고 카메라만 움직여 사진을 찍는 화면을 엶. 조작이 막힌 때에는 열지 않음
	void OpenPhotoMode();

	// 지금 화면을 찍어 앨범에 넣음. bWithInterface면 창과 HUD까지 보이는 그대로 찍음
	void TakePhoto(bool bWithInterface);

	void ShowTitle();

	// 타이틀에서 고른 대로 시작. 타이틀 뒤에 불러 둔 세이브가 아니면 맵을 다시 엶
	void StartNewGame(const FString& FarmName, bool bSkipIntro);
	void ContinueGame(const FRootSaveSummary& Save);
	void ShowGuide();

	// 새로 시작할 때 거신들의 이야기부터 농장에 내려서기까지를 보여 줌
	void ShowIntro();
	void FinishIntro();
	void ShowEnding();

	// 화면이 어두워진 뒤에 게임을 끝냄
	void LeaveGame();

	// 마우스로 조작하는 창. 하나만 열 수 있고, 열린 동안 캐릭터 조작을 멈춤
	// ToggleAction이 없는 창(프롤로그, 엔딩)은 키로 닫히지 않고 창 안의 버튼으로만 닫힘
	void OpenModal(UUserWidget* Widget, const UInputAction* ToggleAction = nullptr);
	void CloseModal();

	// 카메라가 달린 액터의 눈으로 보면서 창을 엶. 창을 닫으면 캐릭터의 시점으로 돌아옴
	void OpenScene(UUserWidget& Widget, AActor& CameraActor);
	// 확인 버튼만 있는 안내 창. 열려 있던 창은 닫음
	void ShowNotice(const FText& Title, const FText& Text);
	bool IsModalOpen() const { return ModalWidget != nullptr; }

	// 타이틀이나 엔딩처럼 캐릭터가 아닌 곳을 비추는 동안 true
	bool IsWatchingScene() const { return bWatchingScene; }

	// TargetPawn을 조종하는 플레이어의 화면에 알림을 표시
	static void ShowMessageTo(const APawn* TargetPawn, const FText& Message);

	// 퀘스트 완료처럼 크게 알릴 일. 창이 열려 있거나 자는 중이면 끝난 뒤에 나타남
	static void ShowBannerTo(const APawn* TargetPawn, ERootBanner Kind, const FText& Title, const FText& Detail);

	// 콘솔 명령. 연출 없이 하루를 넘기는 테스트용
	UFUNCTION(Exec)
	void NextDay();

	// 콘솔 명령. 날짜는 그대로 두고 날씨만 바꾸는 테스트용
	UFUNCTION(Exec)
	void NextWeather();

	// 콘솔 명령. 지금 쓰는 세이브를 지우고 처음 화면으로 돌아감
	UFUNCTION(Exec)
	void ResetSave();

	// 콘솔 명령. 동력선을 복구하지 않고 엔딩 장면만 보는 테스트용
	UFUNCTION(Exec)
	void PlayEnding();

	// 콘솔 명령. 동력선을 모두 복구해 거신을 깨우는 테스트용
	UFUNCTION(Exec)
	void WakeTitan();

	// 콘솔 명령. 모든 세이브가 함께 쓰는 도전과제를 처음으로 되돌리는 테스트용
	UFUNCTION(Exec)
	void ResetAchievements();

	virtual bool InputKey(const FInputKeyEventArgs& Params) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Sleep")
	TObjectPtr<URootSleepComponent> SleepComponent;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> DefaultMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> LookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputMappingContext> MouseLookMappingContext;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MouseLookAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JumpAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> QuickSwitchAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> InventoryAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> GuardAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> DashAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> UseItemAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> CallPetAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> BuildAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SkillAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> JournalAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> MapAction;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootHudWidget> HudWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootMenuWidget> MenuWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootEndingWidget> EndingWidgetClass;

	// 엔딩 창이 뜨기 전에 거신의 얼굴만 보여 주는 시간(초)
	UPROPERTY(EditDefaultsOnly, Category = "UI", meta = (ClampMin = "0.1"))
	float EndingViewTime = 8.0f;

private:
	void CreateWidgets();

	// 설정에서 정한 키로 입력을 다시 연결
	void ApplyKeys();
	void BindDirectKeys();
	void FinishPassage();

	// 창과 HUD까지 모두 어두워진 동안 Change를 부르고 BrightenTime 동안 다시 밝아짐
	void ChangeInDark(TFunction<void()> Change, float BrightenTime = 0.5f);
	void ShowVoyage(ERootSkyPlace Destination, const FText& ArrivalNotice);
	void FinishVoyage(ERootSkyPlace Destination, const FText& ArrivalNotice);

	// 축제를 준비하는 동안 광장에 있으면 농장으로 돌려보냄. 돌려보내기 시작했으면 true
	bool LeaveClosedPlaza();
	void StartIntro();
	void StartEnding();
	void OpenEndingWidget();

	void LeaveTitle();
	void ReopenLevel(const FString& Options = FString());

	// 맵을 다시 열거나 게임을 끝내기 전에 음악을 줄임
	void QuietMusic();

	// HUD를 숨기고 카메라가 달린 액터의 눈으로 봄
	void WatchScene(AActor& CameraActor);

	// 장면을 보던 화면을 캐릭터로 되돌림
	void ReturnViewToPawn();

	// 지금 있는 곳에 맞춰 배경음과 안개를 바꿈
	void UpdateSurroundings();

	// 새로 이룬 도전과제를 화면에 알림
	void UpdateAchievements();
	void ToggleControls();
	void ToggleMinimap();
	void ToggleBonds();
	void SelectQuickSlot(int32 SlotIndex);

	void ToggleView();
	void TogglePhotoMode();
	void TakeScreenshot() { TakePhoto(true); }

	// 멈춘 게임과 시점, HUD를 되돌림. 창은 CloseModal이 치움
	void LeavePhotoMode(URootPhotoModeWidget& PhotoMode);
	void ShowHud(bool bShown);

	// 창이 열린 동안에는 캐릭터의 입력이 꺼지므로 닫는 키는 컨트롤러가 받음
	void HandleToggleAction(const FInputActionInstance& Instance);

	// 맨 위의 창이나 건축을 끝내고, 끝낼 것이 없으면 시스템 메뉴를 엶
	void HandleEscapeKey();

	// 대화 창에서 다음 말로 넘기거나 선물을 건넴
	void HandleConfirmKey();

	// 대화 창에서 점프 키로 말을 넘김
	void HandleSkipKeyPressed();
	void HandleSkipKeyRepeated();

	// DefaultMappingContext를 복사해 설정에서 정한 키로 바꾼 것
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> KeyContext;

	UPROPERTY(Transient)
	TObjectPtr<URootHudWidget> HudWidget;

	UPROPERTY(Transient)
	TObjectPtr<URootQuickSlotWidget> QuickSlotWidget;

	UPROPERTY(Transient)
	TObjectPtr<URootMinimapWidget> MinimapWidget;

	UPROPERTY(Transient)
	TObjectPtr<URootGuideWidget> GuideWidget;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ModalWidget;

	UPROPERTY(Transient)
	TObjectPtr<URootPhotoNoticeWidget> PhotoNotice;

	FTimerHandle EndingTimer;
	FTimerHandle SurroundingsTimer;
	FTimerHandle PassageTimer;

	// 화면이 다 어두워지면 할 일. 비어 있으면 지나가는 중이 아님
	TFunction<void()> PassageMove;
	bool bWatchingScene = false;

	// 인트로는 장면에 맞춘 음악을 따로 틀어 줌
	bool bWatchingIntro = false;
	bool bWasInDungeon = false;
	bool bWasInHeartRoom = false;
	bool bWasDungeonSky = false;
	bool bWasIndoors = false;

	// 마지막으로 화면에 띄운 장소 이름. 던전에서 나가면 비움
	FText ShownPlaceName;

	// 축제 알림을 확인한 날. 하루에 한 번만 알림
	int32 CheckedFestivalDay = 0;

	// 다시 누르면 ModalWidget을 닫는 키
	UPROPERTY(Transient)
	TObjectPtr<const UInputAction> ModalToggleAction;

	// 창을 연 바로 그 입력이 창을 다시 닫지 않도록 기억
	uint64 ModalOpenedFrame = 0;
};
