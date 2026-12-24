#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootBuildZone.generated.h"

class UBoxComponent;

// 건물을 지을 수 있는 구역. 맵에 하나라도 있으면 그 안에서만 지을 수 있음
UCLASS()
class ROOT_API ARootBuildZone : public AActor
{
	GENERATED_BODY()

public:
	ARootBuildZone();

	bool ContainsPoint(const FVector& Point) const;

	// 맵에 구역이 없으면 어디든 true
	static bool AllowsBuildingAt(const UWorld* World, const FVector& Point);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<UBoxComponent> Area;
};
