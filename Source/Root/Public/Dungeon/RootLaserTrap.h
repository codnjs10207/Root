#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "RootLaserTrap.generated.h"

class UBoxComponent;
class UPointLightComponent;
class UStaticMeshComponent;

// 일정한 간격으로 켜지고 꺼지는 레이저. 켜진 동안 닿은 플레이어에게 피해를 줌
UCLASS()
class ROOT_API ARootLaserTrap : public AActor
{
	GENERATED_BODY()

public:
	ARootLaserTrap();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trap")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trap")
	TObjectPtr<UBoxComponent> DamageArea;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trap")
	TObjectPtr<UStaticMeshComponent> Beam;

	// 레이저 양 끝의 발사 장치. 렌즈가 바닥에서 50cm 높이에 있음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trap")
	TObjectPtr<UStaticMeshComponent> StartPost;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trap")
	TObjectPtr<UStaticMeshComponent> EndPost;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Trap")
	TObjectPtr<UPointLightComponent> BeamLight;

	// 액터의 앞쪽(X축)으로 뻗는 길이
	UPROPERTY(EditAnywhere, Category = "Trap", meta = (ClampMin = "10", Units = "cm"))
	float Length = 400.0f;

	UPROPERTY(EditAnywhere, Category = "Trap", meta = (ClampMin = "0.1", Units = "s"))
	float OnDuration = 1.5f;

	// 0이면 항상 켜져 있음
	UPROPERTY(EditAnywhere, Category = "Trap", meta = (ClampMin = "0", Units = "s"))
	float OffDuration = 1.5f;

	UPROPERTY(EditAnywhere, Category = "Trap", meta = (ClampMin = "0"))
	float Damage = 15.0f;

	// 닿아 있는 동안 피해를 주는 간격
	UPROPERTY(EditAnywhere, Category = "Trap", meta = (ClampMin = "0.1", Units = "s"))
	float DamageInterval = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Trap")
	FLinearColor ActiveColor = FLinearColor(1.0f, 0.04f, 0.02f);

	UPROPERTY(EditDefaultsOnly, Category = "Trap")
	FLinearColor InactiveColor = FLinearColor(0.06f, 0.004f, 0.002f);

private:
	void ShowBeam(bool bVisible);
	void SetBeamActive(bool bNewActive);
	void DamagePlayers();

	FTimerHandle ToggleTimerHandle;
	FTimerHandle DamageTimerHandle;
};
