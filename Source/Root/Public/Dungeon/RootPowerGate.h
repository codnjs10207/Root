#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootPowerGate.generated.h"

class UStaticMeshComponent;

// 같은 PowerId의 동력선이나 회로 퍼즐이 복구되면 열려 새 구역을 여는 문
UCLASS()
class ROOT_API ARootPowerGate : public AActor
{
	GENERATED_BODY()

public:
	ARootPowerGate();

	virtual void Tick(float DeltaTime) override;

	// 동력이 들어와 열렸거나 열리는 중인지 확인
	bool IsPowered() const;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<UStaticMeshComponent> Door;

	UPROPERTY(EditAnywhere, Category = "Power")
	FName PowerId;

	// 열렸을 때 문이 움직이는 거리와 방향
	UPROPERTY(EditAnywhere, Category = "Power")
	FVector OpenOffset = FVector(0.0f, 0.0f, 320.0f);

	UPROPERTY(EditAnywhere, Category = "Power", meta = (ClampMin = "0.1", Units = "s"))
	float OpenDuration = 2.0f;

private:
	UFUNCTION()
	void HandlePowerRestored(FName RestoredId);

	FVector ClosedLocation = FVector::ZeroVector;
	float OpenRatio = 0.0f;
};
