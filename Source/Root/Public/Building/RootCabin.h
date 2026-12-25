#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootCabin.generated.h"

class ARootDoor;
class UPointLightComponent;
class URootEmitterComponent;
class UStaticMeshComponent;

// 거신의 머리 위에 지은 오두막. 문이 +X를 봄
UCLASS()
class ROOT_API ARootCabin : public AActor
{
	GENERATED_BODY()

public:
	ARootCabin();

protected:
	virtual void BeginPlay() override;

	// 현관문 앞의 발판에 맞춘 자리
	UPROPERTY(EditDefaultsOnly, Category = "Cabin")
	FVector DoorOffset = FVector(210.0, 0.0, 110.0);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cabin")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 창문에서 새어 나오는 불빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cabin")
	TObjectPtr<UPointLightComponent> WindowLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cabin")
	TObjectPtr<URootEmitterComponent> Smoke;

private:
	// 집 안 맵이 늦게 불려도 문이 이어지도록 될 때까지 다시 시도
	void ConnectDoor();

	UPROPERTY(Transient)
	TObjectPtr<ARootDoor> Door;

	FTimerHandle ConnectTimer;

	// 창문의 불은 밤에만 켬
	UFUNCTION()
	void HandleNightChanged(bool bNewNight);
};
