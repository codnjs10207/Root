#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RootCharacter.generated.h"

class UCameraComponent;
class URootInteractionComponent;
class USpringArmComponent;
struct FInputActionValue;

UCLASS()
class ROOT_API ARootCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ARootCharacter();

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<URootInteractionComponent> Interaction;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Interact();
	void QuickSwitch();
};
