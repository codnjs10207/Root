#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootStormEffect.generated.h"

class UDirectionalLightComponent;
class USoundBase;

// 뇌우 동안 불규칙하게 번개를 번쩍임. 카메라를 따라다니므로 자식 BP에 비 이펙트를 붙이면 됨
UCLASS()
class ROOT_API ARootStormEffect : public AActor
{
	GENERATED_BODY()

public:
	ARootStormEffect();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Storm")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Storm")
	TObjectPtr<UDirectionalLightComponent> LightningLight;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.5", Units = "s"))
	float MinLightningInterval = 5.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.5", Units = "s"))
	float MaxLightningInterval = 14.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0.05", Units = "s"))
	float FlashDuration = 0.35f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm", meta = (ClampMin = "0"))
	float FlashIntensity = 15.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Storm")
	TObjectPtr<USoundBase> ThunderSound;

private:
	void FollowCamera();
	void ScheduleLightning();
	void StartFlash();

	float TimeUntilLightning = 0.0f;
	float FlashTimeLeft = 0.0f;
};
