#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RootCharacter.generated.h"

class UCameraComponent;
class URootBuildComponent;
class URootCombatComponent;
class URootHealthComponent;
class URootInteractionComponent;
class USpringArmComponent;
struct FInputActionValue;

UCLASS()
class ROOT_API ARootCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	ARootCharacter();

	URootInteractionComponent* GetInteraction() const { return Interaction; }
	URootHealthComponent* GetHealth() const { return Health; }
	URootCombatComponent* GetCombat() const { return Combat; }
	URootBuildComponent* GetBuild() const { return Build; }

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	virtual void PossessedBy(AController* NewController) override;
	virtual void DisableInput(APlayerController* PlayerController) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<URootInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<URootHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<URootCombatComponent> Combat;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<URootBuildComponent> Build;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Interact();
	void QuickSwitch();
	void ToggleInventory();
	void Attack();
	void StartGuard();
	void StopGuard();
	void Dash();
	void UseConsumable();
	void CallPets();
	void OpenBuildMenu();
	void OpenSkillMenu();
	void ApplySkills();

	void HandleHealthDepleted(AController* Killer);

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);
};
