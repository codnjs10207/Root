#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootChainBolt.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMeshComponent;

// 번개 창에 맞은 적에게서 다른 적에게 옮겨 가는 번개. 잠깐 번쩍이고 사라짐
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootChainBolt : public AActor
{
	GENERATED_BODY()

public:
	ARootChainBolt();

	static void Spawn(const UObject* Source, const FVector& From, const FVector& To, const FLinearColor& Color);

	virtual void Tick(float DeltaSeconds) override;

private:
	void Stretch(const FVector& From, const FVector& To, const FLinearColor& Color);

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Bolt;

	UPROPERTY()
	TObjectPtr<UPointLightComponent> Light;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> BoltMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;
};
