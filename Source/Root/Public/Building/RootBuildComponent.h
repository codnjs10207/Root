#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuildableData.h"
#include "Components/ActorComponent.h"
#include "RootBuildComponent.generated.h"

class APawn;
class ARootBuilding;
class ARootPlayerState;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMeshComponent;
class URootInventoryComponent;
class URootMenuWidget;
class URootRangePreviewComponent;
struct FCollisionQueryParams;
struct FHitResult;

// 플레이어의 건축. 메뉴에서 건물을 고르면 그리드에 맞춘 미리보기를 보며 설치하고, 이미 놓인 것은 철거하거나 옮김
UCLASS(ClassGroup = (Root))
class ROOT_API URootBuildComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootBuildComponent();

	void OpenMenu();

	bool IsBuilding() const { return Mode != EMode::None; }

	// 건축 중 조작. 좌클릭과 R에 연결
	void Confirm();
	void Rotate();

	// 하던 일을 그만두고 건축을 끝냄. 옮기던 것은 원래 자리에 그대로 남음
	void Cancel();

	// 옮길 자리를 고르는 중이면 대상 고르기로 돌아가고, 아니면 건축을 끝냄. 우클릭에 연결
	void GoBack();

	// 건축 중 화면에 보여 줄 조작 안내. 건축 중이 아니면 빈 문구
	FText GetPromptText() const;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditDefaultsOnly, Category = "Building")
	TArray<TObjectPtr<URootBuildableData>> Buildables;

	UPROPERTY(EditDefaultsOnly, Category = "Building", meta = (ClampMin = "100", Units = "cm"))
	float BuildDistance = 1500.0f;

	// 미리보기와 대상 강조에 쓰는 반투명 머티리얼. Color와 Opacity 파라미터가 있어야 함
	UPROPERTY(EditDefaultsOnly, Category = "Building")
	TObjectPtr<UMaterialInterface> OverlayMaterial;

private:
	enum class EMode : uint8
	{
		None,
		Place,
		Demolish,

		// 옮길 대상을 고르는 중
		SelectTarget,

		// 고른 대상을 놓을 자리를 정하는 중
		Relocate
	};

	// 바닥에서 차지하는 자리
	struct FFootprint
	{
		// 놓을 위치에서 본 중심과 절반 크기
		FVector2D Center = FVector2D::ZeroVector;
		FVector2D HalfSize = FVector2D::ZeroVector;

		// 바닥에서 꼭대기까지의 높이
		double Height = 0.0;

		// 칸에 맞춰 놓는 것만 1 이상. 0이면 자유롭게 놓음
		FIntPoint Tiles = FIntPoint::ZeroValue;

		// 몸이 닿아도 되는 낮은 것
		bool bIgnorePawns = false;
	};

	APawn* GetPawn() const;
	URootInventoryComponent* GetInventory() const;

	void BuildMenu(URootMenuWidget& Menu);
	void AddFurnitureEntries(URootMenuWidget& Menu);
	void AddModeEntry(URootMenuWidget& Menu, const FText& Name, const FText& Detail, EMode NewMode);
	void StartMode(EMode NewMode);
	void StartPlacing(URootBuildableData* Data);
	void SetFurnitureFootprint(const URootBuildableData& Data);

	// 벽지와 바닥은 놓지 않고 고르자마자 바름. NewData가 nullptr이면 바른 것을 떼어 냄
	void ApplySurface(ERootRoomSurface Surface, URootBuildableData* NewData);
	void StartRelocating();

	void Place();
	void Demolish();
	void Relocate();

	bool GetView(FVector& OutLocation, FVector& OutDirection) const;
	bool TraceView(FHitResult& OutHit) const;

	// 집 안에서 벽이나 다른 가구의 옆면을 바라보면 그 앞의 바닥을 대신 씀
	void DropToFloorIndoors(FHitResult& InOutHit) const;

	// 놓거나 옮기는 중인 것의 데이터. 데이터가 없는 것이면 nullptr
	const URootBuildableData* GetHeldData() const;
	bool IsHoldingWallItem() const;

	// 바라본 벽에 걸 자리를 구함. 앞을 가린 가구는 지나쳐 봄. 벽을 보고 있지 않으면 false
	bool FindWallPlacement(FTransform& OutPlacement, bool& bOutClear) const;
	bool CanHangAt(const FTransform& Transform, const FBox& Bounds) const;

	// 옮기는 중인 대상은 자기 자신이나 함께 움직일 것에 막히지 않게 함
	void IgnoreHeldActors(FCollisionQueryParams& QueryParams) const;

	AActor* FindTarget() const;

	// 선 위에서 가장 먼저 고를 수 있는 것. OutBlocking을 주면 시야를 막는 것에서 멈추고 그 자리를 알려 줌
	AActor* TraceTarget(const FVector& Start, const FVector& End, bool bVisibleFaces, FHitResult* OutBlocking) const;

	// 바라본 자리의 가까이에 있는 작거나 납작한 것
	AActor* FindTargetNear(const FVector& Location) const;
	bool CanTarget(const AActor* Candidate) const;
	void SetTarget(AActor* NewTarget);

	void AddPreview(const UMeshComponent& Source, const FTransform& Origin);

	// 살수기처럼 주변에 일하는 시설이면 닿는 칸도 함께 보여 줌
	void AddRangePreview(const ARootBuilding& Building);
	void ClearPreview();
	void SetPreviewVisible(bool bVisible);
	void UpdatePreview();
	void UpdateWallPreview();
	void ShowPreviewAtPlacement();
	void UpdateRangePreview(bool bVisible);

	FFootprint MeasureTarget() const;
	double GetHeightAboveFloor(const AActor& Actor) const;
	FVector SnapToGrid(const FVector& Location) const;
	bool CanPlaceAt(const FTransform& Transform) const;

	// 놓을 자리가 작물이 심긴 밭의 칸과 겹치는지 확인
	bool CoversCrop(const FTransform& Transform) const;

	// 들고 있는 건물. 짓는 중이면 클래스의 기본 객체
	const ARootBuilding* GetHeldBuilding() const;

	// Other가 살수기 밑의 자동 수확기처럼 들고 있는 것과 한 칸을 함께 쓸 수 있는 건물이면 true
	bool CanShareTileWith(const AActor* Other) const;

	// 집 안에 두는 것과 농장에 두는 것을 가림
	bool IsPlacementAllowedAt(const FVector& Location) const;
	bool CanArriveAt(const FTransform& TargetTransform) const;

	UPROPERTY(Transient)
	TObjectPtr<URootBuildableData> SelectedData;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UMeshComponent>> PreviewMeshes;

	UPROPERTY(Transient)
	TObjectPtr<URootRangePreviewComponent> RangePreview;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PreviewMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> TargetMaterial;

	// PreviewMeshes와 같은 순서. 놓을 위치에서 본 자리
	TArray<FTransform> PreviewOffsets;

	// 바라보고 있거나 옮기는 중인 액터
	TWeakObjectPtr<AActor> Target;

	FFootprint Footprint;

	// 옮기는 대상의 원래 자리. 새로 지을 때는 원점
	FTransform SourceTransform;
	FTransform PlacementTransform;

	// 바닥에서 액터 위치까지의 높이. 가운데가 기준점인 광석은 바닥보다 위에 있음
	double HeightOffset = 0.0;

	EMode Mode = EMode::None;
	float PlacementYaw = 0.0f;
	bool bCanPlace = false;
};
