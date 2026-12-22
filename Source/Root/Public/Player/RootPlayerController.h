#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RootPlayerController.generated.h"

class UInputAction;
class UInputMappingContext;

UCLASS()
class ROOT_API ARootPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	UInputAction* GetMoveAction() const { return MoveAction; }
	UInputAction* GetLookAction() const { return LookAction; }
	UInputAction* GetMouseLookAction() const { return MouseLookAction; }
	UInputAction* GetInteractAction() const { return InteractAction; }
	UInputAction* GetQuickSwitchAction() const { return QuickSwitchAction; }

	// 콘솔 명령. 침대를 만들기 전까지 하루를 넘기는 테스트용
	UFUNCTION(Exec)
	void NextDay();

protected:
	virtual void BeginPlay() override;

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
