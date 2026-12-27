#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "RootCharacter.generated.h"

class UCameraComponent;
class URootAppearanceComponent;
class URootBuildComponent;
class URootCombatComponent;
class URootEquipmentComponent;
class URootFarmToolComponent;
class URootHealthComponent;
class URootInteractionComponent;
class URootWeatherData;
class URootWindComponent;
class URootWorkMotionComponent;
class URootSitComponent;
class URootTalkCameraComponent;
class URootViewComponent;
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
	const URootAppearanceComponent* GetAppearance() const { return Appearance; }
	URootFarmToolComponent* GetFarmTool() const { return FarmTool; }
	URootSitComponent* GetSitting() const { return Sitting; }
	URootTalkCameraComponent* GetTalkCamera() const { return TalkCamera; }
	URootViewComponent* GetView() const { return View; }
	const URootEquipmentComponent* GetEquipment() const { return Equipment; }
	const URootWorkMotionComponent* GetWorkMotion() const { return WorkMotion; }

	bool IsFirstPerson() const;

	// 웅덩이처럼 Source 안에 있는 동안 이동 속도를 바꿈. 겹치면 가장 느린 것을 적용
	void SetSpeedModifier(const AActor* Source, float Scale);
	void ClearSpeedModifier(const AActor* Source);

	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser) override;

	virtual void PossessedBy(AController* NewController) override;
	virtual void TeleportSucceeded(bool bIsATest) override;
	virtual void OnJumped_Implementation() override;
	virtual void Landed(const FHitResult& Hit) override;
	virtual void DisableInput(APlayerController* PlayerController) override;

	// 1인칭에서는 몸이 늘 보는 쪽을 향함
	virtual void FaceRotation(FRotator NewControlRotation, float DeltaTime = 0.0f) override;

protected:
	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<USpringArmComponent> SpringArm;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<UCameraComponent> Camera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<URootTalkCameraComponent> TalkCamera;

	// 1인칭과 3인칭 전환
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
	TObjectPtr<URootViewComponent> View;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Interaction")
	TObjectPtr<URootInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<URootHealthComponent> Health;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<URootCombatComponent> Combat;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<URootEquipmentComponent> Equipment;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Appearance")
	TObjectPtr<URootAppearanceComponent> Appearance;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<URootBuildComponent> Build;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farming")
	TObjectPtr<URootFarmToolComponent> FarmTool;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Leisure")
	TObjectPtr<URootSitComponent> Sitting;

	// 강풍에 밀리는 일
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weather")
	TObjectPtr<URootWindComponent> Wind;

	// 심기, 물 주기, 수확, 줍기 동작
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farming")
	TObjectPtr<URootWorkMotionComponent> WorkMotion;

	// 이만큼 걸을 때마다 발소리가 한 번 남
	UPROPERTY(EditDefaultsOnly, Category = "Audio", meta = (ClampMin = "10", Units = "cm"))
	float FootstepDistance = 165.0f;

private:
	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
	void Interact();
	void QuickSwitch();
	void OpenBag();
	void Attack();
	void StartGuard();
	void StopGuard();
	void Dash();
	void UseConsumable();
	void CallPets();
	void OpenBuildMenu();
	void OpenSkillMenu();
	void OpenJournal();
	void OpenMap();

	// 스킬, 웅덩이, 날씨에 맞춰 이동 속도와 바닥의 미끄러운 정도를 다시 계산
	void UpdateMovement();

	// 퀵슬롯에서 고른 무기를 팔에 보여 줌
	void UpdateWeapon();

	// 디딘 발 뒤로 먼지를 일으킴
	void ShowStepDust();

	// 거울에서 고른 색과 장식을 보여 줌
	void UpdateAppearance();

	void HandleHealthDepleted(AController* Killer);

	UFUNCTION()
	void HandleMovementUpdated(float DeltaSeconds, FVector OldLocation, FVector OldVelocity);

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	TMap<TWeakObjectPtr<const AActor>, float> SpeedModifiers;
	float WalkedDistance = 0.0f;
	bool bLeftStep = false;
};
