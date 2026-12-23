#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootCircuitNode.generated.h"

class UStaticMeshComponent;

DECLARE_MULTICAST_DELEGATE(FRootCircuitNodeRotated);

// 회로 퍼즐의 조각. E키를 누를 때마다 90도 회전
UCLASS()
class ROOT_API ARootCircuitNode : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootCircuitNode();

	virtual bool CanInteract(const APawn* Interactor) const override { return !bLocked; }
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	bool IsAligned() const { return CurrentStep == CorrectStep; }

	// 퍼즐이 풀리면 정답 방향으로 맞추고 더 돌릴 수 없게 함
	void LockAligned();

	FRootCircuitNodeRotated OnRotated;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	TObjectPtr<USceneComponent> SceneRoot;

	// 움직이지 않는 받침대. 정답 방향에 빛나는 화살표가 있음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	TObjectPtr<UStaticMeshComponent> Base;

	// 전선이 이어지는 방향을 화살표로 보여 주는 회전판
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Circuit")
	TObjectPtr<UStaticMeshComponent> Wire;

	// 시작할 때 돌아가 있는 정도. 1이면 90도
	UPROPERTY(EditAnywhere, Category = "Circuit", meta = (ClampMin = "0", ClampMax = "3"))
	int32 StartStep = 1;

	UPROPERTY(EditAnywhere, Category = "Circuit", meta = (ClampMin = "0", ClampMax = "3"))
	int32 CorrectStep = 0;

	UPROPERTY(EditDefaultsOnly, Category = "Circuit")
	FLinearColor DisconnectedColor = FLinearColor(1.0f, 0.3f, 0.03f);

	UPROPERTY(EditDefaultsOnly, Category = "Circuit")
	FLinearColor ConnectedColor = FLinearColor(0.0f, 0.8f, 1.0f);

private:
	void SetStep(int32 NewStep);

	int32 CurrentStep = 0;
	bool bLocked = false;
};
