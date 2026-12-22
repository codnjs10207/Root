#pragma once

#include "CoreMinimal.h"
#include "Combat/RootEnemy.h"
#include "RootAcidNest.generated.h"

class ARootAcidProjectile;

// 움직이지 않고 멀리서 금속 산을 뱉는 둥지
UCLASS()
class ROOT_API ARootAcidNest : public ARootEnemy
{
	GENERATED_BODY()

public:
	ARootAcidNest();

protected:
	virtual void PerformAttack(APawn* Target) override;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TSubclassOf<ARootAcidProjectile> ProjectileClass;
};
