#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootMapArea.generated.h"

class UBoxComponent;
class UTexture2D;

// 지도 한 장이 보여 주는 구역. 농장과 던전에 하나씩 놓음
UCLASS()
class ROOT_API ARootMapArea : public AActor
{
	GENERATED_BODY()

public:
	ARootMapArea();

	bool ContainsLocation(const FVector& Location) const;

	// 지도 왼쪽 위가 (0, 0), 오른쪽 아래가 (1, 1). 월드의 +X가 지도의 위쪽
	FVector2D GetMapPosition(const FVector& Location) const;

	const FText& GetAreaName() const { return AreaName; }
	UTexture2D* GetMapTexture() const { return MapTexture; }

protected:
	virtual void OnConstruction(const FTransform& Transform) override;

	// 에디터에서 구역의 크기를 보여 주는 선
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<UBoxComponent> Bounds;

	UPROPERTY(EditAnywhere, Category = "Map")
	FText AreaName;

	// 액터 위치를 중앙으로 하는 X, Y 길이. 지도 그림과 같은 비율이어야 함
	UPROPERTY(EditAnywhere, Category = "Map", meta = (ClampMin = "100"))
	FVector2D Size = FVector2D(8000.0, 8000.0);

	// 위에서 내려다본 그림. 비워 두면 WBP_Map의 기본 배경을 사용
	UPROPERTY(EditAnywhere, Category = "Map")
	TObjectPtr<UTexture2D> MapTexture;
};
