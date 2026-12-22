#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "RootInteractionComponent.generated.h"

class APawn;
class UMaterialInterface;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootFocusChangedSignature, AActor*, NewFocus);

// 주변의 IRootInteractable 중 카메라가 향한 대상 하나를 골라 상호작용
UCLASS(ClassGroup = (Root), meta = (BlueprintSpawnableComponent))
class ROOT_API URootInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootInteractionComponent();

	void TryInteract();

	UFUNCTION(BlueprintPure, Category = "Interaction")
	AActor* GetFocusedActor() const { return FocusedActor.Get(); }

	// 지금 E키로 할 수 있는 행동. 대상이 없으면 빈 문구
	FText GetPromptText() const;

	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FRootFocusChangedSignature OnFocusChanged;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (ClampMin = "0", Units = "cm"))
	float InteractionRadius = 200.0f;

	// 카메라 방향과의 최소 내적. 1에 가까울수록 정면만 선택
	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (ClampMin = "-1", ClampMax = "1"))
	float MinFacingDot = 0.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (ClampMin = "0.01", Units = "s"))
	float FocusUpdateInterval = 0.1f;

	// 고른 대상 위에 덧씌우는 반투명 머티리얼
	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	TObjectPtr<UMaterialInterface> HighlightMaterial;

private:
	void UpdateFocus();
	void SetHighlighted(const AActor* Target, bool bHighlighted) const;
	AActor* FindBestTarget(const APawn* Pawn) const;

	TWeakObjectPtr<AActor> FocusedActor;
	FTimerHandle FocusTimerHandle;
};
