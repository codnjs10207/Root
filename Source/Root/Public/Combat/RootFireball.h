#pragma once

#include "CoreMinimal.h"
#include "Combat/RootAcidProjectile.h"
#include "RootFireball.generated.h"

class UPointLightComponent;
class URootEmitterComponent;

// 보일러 보스가 입에서 뱉는 불덩이
UCLASS()
class ROOT_API ARootFireball : public ARootAcidProjectile
{
	GENERATED_BODY()

public:
	ARootFireball();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<URootEmitterComponent> Flame;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Projectile")
	TObjectPtr<UPointLightComponent> Light;
};
