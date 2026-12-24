#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootCabin.generated.h"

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

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cabin")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 창문에서 새어 나오는 불빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cabin")
	TObjectPtr<UPointLightComponent> WindowLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cabin")
	TObjectPtr<URootEmitterComponent> Smoke;
};
