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

	// 집 안의 구역인지 확인
	static bool IsIndoorsAt(const UWorld* World, const FVector& Point);

	// 집이 넓어질 때마다 호출. 구역의 절반 크기를 받음
	void SetIndoorArea(const FVector& HalfSize);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<UBoxComponent> Area;

private:
	bool bIndoors = false;
};
