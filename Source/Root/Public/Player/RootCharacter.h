#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RootCharacter.generated.h"

class UCameraComponent;
class URootBuildComponent;
class URootCombatComponent;
class URootEquipmentComponent;
class URootFarmToolComponent;
class URootHealthComponent;
class URootInteractionComponent;
class URootWeatherData;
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
	URootFarmToolComponent* GetFarmTool() const { return FarmTool; }

	// 웅덩이처럼 Source 안에 있는 동안 이동 속도를 바꿈. 겹치면 가장 느린 것을 적용
	void SetSpeedModifier(const AActor* Source, float Scale);
	void ClearSpeedModifier(const AActor* Source);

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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<URootEquipmentComponent> Equipment;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<URootBuildComponent> Build;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farming")
	TObjectPtr<URootFarmToolComponent> FarmTool;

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
	void OpenJournal();
	void ToggleMap();
	void OpenSystemMenu();

	// 스킬, 웅덩이, 날씨에 맞춰 이동 속도와 바닥의 미끄러운 정도를 다시 계산
	void UpdateMovement();

	void HandleHealthDepleted(AController* Killer);

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	TMap<TWeakObjectPtr<const AActor>, float> SpeedModifiers;
};
