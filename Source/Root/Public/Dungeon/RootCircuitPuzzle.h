#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootCircuitPuzzle.generated.h"

class ARootCircuitNode;

// 연결된 조각이 모두 정답 방향이 되면 PowerId를 복구해 문을 엶
UCLASS()
class ROOT_API ARootCircuitPuzzle : public AActor
{
	GENERATED_BODY()

public:
	ARootCircuitPuzzle();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Circuit")
	FName PowerId;

	UPROPERTY(EditInstanceOnly, Category = "Circuit")
	TArray<TObjectPtr<ARootCircuitNode>> Nodes;

private:
	void HandleNodeRotated();

	UFUNCTION()
	void HandlePowerRestored(FName RestoredId);
};
