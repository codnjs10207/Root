#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootWorkMotionComponent.generated.h"

class ARootCharacter;
class UAnimMontage;
class UAnimSequenceBase;
class UMaterialInterface;
class URootEmitterComponent;
class UStaticMesh;
class UStaticMeshComponent;

// 순서는 RootWorkMotionComponent.cpp의 동작 표와 같아야 함
enum class ERootWorkMotion : uint8
{
	Plant,
	Water,
	Harvest,
	PickUp,
	Count
};

// 심기, 물 주기, 수확, 줍기의 짧은 동작. 손이 닿는 순간에 맞춰 일을 시킴
UCLASS(ClassGroup = (Root))
class ROOT_API URootWorkMotionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootWorkMotionComponent();

	// Worker가 Target을 보며 동작을 하고, 손이 닿을 때 Action을 부름.
	// 앉아 있거나 싸우는 중이라 동작을 할 수 없으면 바로 부르고, 앞의 일이 아직 끝나지 않았으면 무시함
	static void Perform(APawn* Worker, ERootWorkMotion Motion, const FVector& Target, TFunction<void()> Action);

	ERootWorkMotion GetCurrentMotion() const { return CurrentMotion; }

	// 0에서 시작해 손이 닿는 순간이 HitProgress, 끝이 1. 일하지 않으면 -1
	float GetProgress(float HitProgress) const;

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 윤활유를 줄 때만 손에 드는 윤활유통. 원점이 손잡이, +X가 주둥이
	UPROPERTY(EditDefaultsOnly, Category = "Work")
	TObjectPtr<UStaticMesh> OilCanMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Work", meta = (ClampMin = "0.1"))
	float MotionRate = 1.25f;

private:
	ARootCharacter& GetCharacter() const;
	bool CanStart() const;
	bool Start(ERootWorkMotion Motion, const FVector& Target);
	void HandleHit();
	void Finish();
	void ShowHeld();
	void UpdateOilCan();
	void CreateStream();

	// 지금 기울기에서 줄기가 WorkTarget에 떨어지는 속도
	float SolveStreamSpeed() const;

	UPROPERTY()
	TArray<TObjectPtr<UAnimSequenceBase>> Animations;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> OilCan;

	// 꼭지의 구멍마다 한 가닥씩 떨어지는 윤활유 줄기
	UPROPERTY(Transient)
	TObjectPtr<URootEmitterComponent> Stream;

	// 줄기가 바닥에 닿아 튀는 잔방울
	UPROPERTY(Transient)
	TObjectPtr<URootEmitterComponent> Splash;

	UPROPERTY()
	TObjectPtr<UStaticMesh> DropMesh;

	UPROPERTY()
	TObjectPtr<UStaticMesh> StreamMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> OilMaterial;

	TWeakObjectPtr<UAnimMontage> Montage;
	TFunction<void()> PendingAction;
	FTimerHandle HitTimer;
	FTimerHandle HeldTimer;
	ERootWorkMotion CurrentMotion = ERootWorkMotion::Count;
	FVector WorkTarget = FVector::ZeroVector;
	float TargetYaw = 0.0f;

	// 동작을 시작한 뒤 지난 시간. 재생 속도를 곱한 값
	float MotionTime = 0.0f;
	bool bFullBody = false;
};
