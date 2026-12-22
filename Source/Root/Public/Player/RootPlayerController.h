#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RootPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;
class URootSleepComponent;

UCLASS()
class ROOT_API ARootPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ARootPlayerController();

	UInputAction* GetMoveAction() const { return MoveAction; }
	UInputAction* GetLookAction() const { return LookAction; }
	UInputAction* GetMouseLookAction() const { return MouseLookAction; }
	UInputAction* GetInteractAction() const { return InteractAction; }
	UInputAction* GetQuickSwitchAction() const { return QuickSwitchAction; }

	URootSleepComponent* GetSleepComponent() const { return SleepComponent; }

	// 콘솔 명령. 연출 없이 하루를 넘기는 테스트용
	UFUNCTION(Exec)
	void NextDay();

	// 콘솔 명령. 날짜는 그대로 두고 날씨만 바꾸는 테스트용
	UFUNCTION(Exec)
	void NextWeather();

protected:
	virtual void BeginPlay() override;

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
	TObjectPtr<UInputAction> InteractAction;

	UPROPERTY(EditDefaultsOnly, Category = "Input")
	TObjectPtr<UInputAction> QuickSwitchAction;
};
