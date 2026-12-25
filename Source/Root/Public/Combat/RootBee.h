#pragma once

#include "CoreMinimal.h"
#include "Combat/RootEnemy.h"
#include "RootBee.generated.h"

// 프로펠러로 떠다니는 태엽 벌. 뒤로 물러나며 힘을 모았다가 몸으로 들이받음
UCLASS()
class ROOT_API ARootBee : public ARootEnemy
{
	GENERATED_BODY()

public:
	ARootBee();

	virtual void Tick(float DeltaSeconds) override;

protected:
	virtual void PerformAttack(APawn* Target) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Enemy")
	TObjectPtr<UStaticMeshComponent> Rotor;

	// 들이받을 때 앞으로 튀어 나가는 속도
	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0", Units = "cm/s"))
	float LungeSpeed = 950.0f;

private:
	float ElapsedTime = 0.0f;

	// 몸이 앞으로 나간 정도. 힘을 모으면 -1, 들이받는 순간 1
	float Lunge = 0.0f;
};
