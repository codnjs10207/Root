#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootAirship.generated.h"

class UStaticMeshComponent;

// 떠돌이 상인이 타고 오는 비행선. 상인이 있는 동안 곁에 떠 있음
UCLASS()
class ROOT_API ARootAirship : public AActor
{
	GENERATED_BODY()

public:
	ARootAirship();

	virtual void Tick(float DeltaTime) override;

	// 상인이 떠나면 모습을 감추고 움직임도 멈춤
	void SetPresent(bool bPresent);

	// 잠깐 떠오르며 프로펠러를 빠르게 돌림. 이미 떠오르는 중이면 그대로 둠
	void Cheer() { CheerElapsed = FMath::Max(CheerElapsed, 0.0f); }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Airship")
	TObjectPtr<USceneComponent> SceneRoot;

	// 떠다니며 흔들리는 부분. 모든 메시가 여기에 붙음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Airship")
	TObjectPtr<UStaticMeshComponent> Hull;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Airship")
	TArray<TObjectPtr<UStaticMeshComponent>> Propellers;

	// 위아래로 흔들리는 높이
	UPROPERTY(EditDefaultsOnly, Category = "Airship", meta = (ClampMin = "0", Units = "cm"))
	float BobHeight = 14.0f;

	// 한 번 흔들리는 데 걸리는 시간
	UPROPERTY(EditDefaultsOnly, Category = "Airship", meta = (ClampMin = "0.5", Units = "s"))
	float BobPeriod = 7.0f;

	// 프로펠러가 1초에 도는 각도
	UPROPERTY(EditDefaultsOnly, Category = "Airship", meta = (Units = "deg"))
	float PropellerSpeed = 260.0f;

private:
	float SwayTime = 0.0f;

	// Cheer를 부른 뒤의 시간(초). 음수면 평소대로 떠 있음
	float CheerElapsed = -1.0f;
	float PropellerAngle = 0.0f;
};
