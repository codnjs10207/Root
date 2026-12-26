#pragma once

#include "CoreMinimal.h"
#include "Weather/RootWeatherEffect.h"
#include "RootAuroraEffect.generated.h"

class UStaticMeshComponent;

// 오로라. 밤하늘에 빛의 장막이 흔들림
UCLASS()
class ROOT_API ARootAuroraEffect : public ARootWeatherEffect
{
	GENERATED_BODY()

public:
	ARootAuroraEffect();

	virtual void Tick(float DeltaTime) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Aurora")
	TArray<TObjectPtr<UStaticMeshComponent>> Curtains;
};
