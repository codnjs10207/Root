#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RootPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class URootEndingWidget;
class URootHudWidget;
class URootInventoryWidget;
class URootMapWidget;
class URootMenuWidget;
class URootPrologueWidget;
class URootSleepComponent;
class UUserWidget;
struct FInputActionInstance;

UCLASS()
class ROOT_API ARootPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ARootPlayerController();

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
	UInputAction* GetSystemAction() const { return SystemAction; }

	URootSleepComponent* GetSleepComponent() const { return SleepComponent; }

	void ToggleInventory();
	void ToggleMap();

	// 목록 창을 엶. BuildContent는 항목을 누를 때마다 다시 불림
	// ToggleAction은 다시 누르면 창을 닫는 키. 비워 두면 상호작용(E) 키
	void OpenMenu(const FText& Title, TFunction<void(URootMenuWidget&)> BuildContent, const UInputAction* ToggleAction = nullptr);
	void OpenSystemMenu();
	void ShowPrologue();
	void ShowEnding();

	// 마우스로 조작하는 창. 하나만 열 수 있고, 열린 동안 캐릭터 조작을 멈춤
	// ToggleAction이 없는 창(프롤로그, 엔딩)은 키로 닫히지 않고 창 안의 버튼으로만 닫힘
	void OpenModal(UUserWidget* Widget, const UInputAction* ToggleAction = nullptr);
	void CloseModal();
	bool IsModalOpen() const { return ModalWidget != nullptr; }

	// TargetPawn을 조종하는 플레이어의 화면에 알림을 표시
	static void ShowMessageTo(const APawn* TargetPawn, const FText& Message);

	// 콘솔 명령. 연출 없이 하루를 넘기는 테스트용
	UFUNCTION(Exec)
	void NextDay();

	// 콘솔 명령. 날짜는 그대로 두고 날씨만 바꾸는 테스트용
	UFUNCTION(Exec)
	void NextWeather();

	// 콘솔 명령. 이 맵의 저장을 지우고 처음부터 다시 시작
	UFUNCTION(Exec)
	void ResetSave();

	// 콘솔 명령. 동력선을 복구하지 않고 엔딩 장면만 보는 테스트용
	UFUNCTION(Exec)
	void PlayEnding();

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

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> SystemAction;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootHudWidget> HudWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootInventoryWidget> InventoryWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootMenuWidget> MenuWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootEndingWidget> EndingWidgetClass;

	// 엔딩 창이 뜨기 전에 거신의 얼굴만 보여 주는 시간(초)
	UPROPERTY(EditDefaultsOnly, Category = "UI", meta = (ClampMin = "0.1"))
	float EndingViewTime = 8.0f;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootPrologueWidget> PrologueWidgetClass;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<URootMapWidget> MapWidgetClass;

private:
	void CreateWidgets();
	void OpenEndingWidget();

	// 거신의 얼굴을 보던 화면을 캐릭터로 되돌림
	void ReturnViewToPawn();

	// 창이 열린 동안에는 캐릭터의 입력이 꺼지므로 닫는 키는 컨트롤러가 받음
	void HandleToggleAction(const FInputActionInstance& Instance);
	void HandleCloseKey();

	UPROPERTY(Transient)
	TObjectPtr<URootHudWidget> HudWidget;

	UPROPERTY(Transient)
	TObjectPtr<URootInventoryWidget> InventoryWidget;

	UPROPERTY(Transient)
	TObjectPtr<URootMapWidget> MapWidget;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ModalWidget;

	FTimerHandle EndingTimer;

	// 다시 누르면 ModalWidget을 닫는 키
	UPROPERTY(Transient)
	TObjectPtr<const UInputAction> ModalToggleAction;

	// 창을 연 바로 그 입력이 창을 다시 닫지 않도록 기억
	uint64 ModalOpenedFrame = 0;
};
