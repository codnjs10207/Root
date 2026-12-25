#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootMapArea.generated.h"

class UBoxComponent;
class USceneCaptureComponent2D;
class UTexture2D;

// 지도 한 장이 보여 주는 구역. 농장과 던전에 하나씩 놓음
UCLASS()
class ROOT_API ARootMapArea : public AActor
{
	GENERATED_BODY()

public:
	ARootMapArea();

	// Location을 담은 구역. 없으면 nullptr
	static ARootMapArea* FindAt(const UWorld* World, const FVector& Location);

	bool ContainsLocation(const FVector& Location) const;

	// 지도 왼쪽 위가 (0, 0), 오른쪽 아래가 (1, 1). 월드의 +X가 지도의 위쪽
	FVector2D GetMapPosition(const FVector& Location) const;

	// X가 지도의 세로, Y가 가로 길이(cm)
	const FVector2D& GetSize() const { return Size; }

	const FText& GetAreaName() const { return AreaName; }

	// 건물 안의 구역. 밤에도 바깥처럼 화면을 밝히지 않음
	bool IsIndoors() const { return bIndoors; }

	// MapTexture를 지정했으면 그 그림, 아니면 CapturePicture로 찍은 그림. 둘 다 없으면 nullptr
	UTexture2D* GetMapTexture() const { return MapTexture ? MapTexture : Picture; }

	// 미니맵처럼 작게 보여 줄 때 자글거리지 않도록 줄여 둔 그림
	UTexture2D* GetSmallMapTexture() const { return MapTexture ? MapTexture : SmallPicture; }

	// 지금 모습을 위에서 내려다보고 찍음. 마지막으로 찍은 지 MaxAge초가 지나지 않았으면 그대로 둠
	// Viewer는 천장의 높이를 재는 자리. 구역 밖에 있으면 구역의 가운데에서 잼
	void CapturePicture(const FVector& Viewer, float MaxAge = 0.0f);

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

	UPROPERTY(EditAnywhere, Category = "Map")
	bool bIndoors = false;

	// 직접 그린 그림. 비워 두면 게임 안의 모습을 찍어서 사용
	UPROPERTY(EditAnywhere, Category = "Map")
	TObjectPtr<UTexture2D> MapTexture;

	// 그림을 찍는 카메라. 필요할 때만 한 장씩 찍음
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<USceneCaptureComponent2D> Camera;

private:
	// 카메라를 둘 높이. 천장이 있으면 그 아래로 내려 방 안이 보이게 함
	double FindCameraHeight(const FVector& Viewer) const;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> Picture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> SmallPicture;

	double PictureTime = -1.0;
};
