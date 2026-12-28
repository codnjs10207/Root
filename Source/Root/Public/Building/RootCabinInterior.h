#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuildableData.h"
#include "GameFramework/Actor.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootCabinInterior.generated.h"

class ARootBuildZone;
class ARootCommunicator;
class ARootDoor;
class ARootMirror;
class ARootPlayerState;
class UInstancedStaticMeshComponent;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class UPointLightComponent;
class UStaticMesh;

// 집의 증축 단계 하나
USTRUCT(BlueprintType)
struct FRootCabinStage
{
	GENERATED_BODY()

	// 200cm 바닥 조각의 수. X가 앞뒤, Y가 좌우
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cabin")
	FIntPoint Tiles = FIntPoint(3, 4);

	// 이 단계로 넓히는 데 드는 재료와 코인
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cabin")
	TArray<FRootItemStack> Cost;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Cabin", meta = (ClampMin = "0"))
	int32 Coins = 0;
};

// 오두막의 안쪽. L_CabinInside에 하나 놓으면 단계에 맞춰 방을 만듦. 액터의 위치가 방 바닥의 가운데
UCLASS()
class ROOT_API ARootCabinInterior : public AActor
{
	GENERATED_BODY()

public:
	ARootCabinInterior();

	static ARootCabinInterior* Find(const UWorld* World);

	bool Contains(const AActor& Target) const;

	ARootDoor* GetDoor() const { return Door; }

	int32 GetStage() const { return Stage; }
	void RestoreStage(int32 SavedStage);

	const FRootCabinStage& GetStageData(int32 Index) const { return Stages[Index]; }

	// 더 넓힐 수 없으면 nullptr
	const FRootCabinStage* GetNextStage() const { return Stages.IsValidIndex(Stage + 1) ? &Stages[Stage + 1] : nullptr; }
	bool CanUpgrade(const ARootPlayerState& User) const;
	bool Upgrade(ARootPlayerState& User);

	// 거울의 자리. 집 안의 가운데에서 잰 값이라 집을 넓혀도 그대로 씀
	bool IsMirrorMoved() const;
	FTransform GetMirrorPlacement() const;
	void SetMirrorPlacement(const FTransform& Placement);

	// 바라본 벽에 물건을 걸 자리. Bounds는 물건의 메시 크기. 자리는 늘 구해 주고, 창이나 문에 가리면 false 반환
	bool FindWallMount(const FVector& Point, const FVector& Normal, const FBox& Bounds, FTransform& OutPlacement) const;

	// 벽지나 바닥을 바르고 전에 있던 것을 반환. nullptr을 바르면 처음 모습으로 돌아감
	URootBuildableData* SetSurface(ERootRoomSurface Surface, URootBuildableData* NewData);
	URootBuildableData* GetSurface(ERootRoomSurface Surface) const;

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cabin")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(EditAnywhere, Category = "Cabin")
	TArray<FRootCabinStage> Stages;

private:
	// 방을 이루는 조각의 종류. 메시 이름은 생성자의 순서와 같음
	enum class EPiece : uint8
	{
		Floor,
		Wall,
		PipeWall,
		WindowWall,
		WindowPane,
		DoorWall,
		Post,
		Ceiling,
		Beam,
		Lamp,
		Count
	};

	// 방 안에서 보는 네 벽. 뒷벽은 -X쪽, 왼쪽 벽은 -Y쪽
	enum class EWall : uint8
	{
		Back,
		Front,
		Left,
		Right,
		Count
	};

	static constexpr int32 MaxLampCount = 3;

	void BuildRoom();
	void AddPiece(EPiece Piece, const FVector& Location, float Yaw);

	int32 GetWallTileCount(EWall Wall) const;
	EPiece GetWallPiece(EWall Wall, int32 Index) const;

	// 벽의 가운데 바닥. +X가 방 안쪽
	FTransform GetWallFrame(EWall Wall) const;
	FTransform GetWallPieceTransform(EWall Wall, int32 Index) const;

	void CoverWallPiece(EPiece Piece, const FTransform& PieceTransform);
	void CoverWith(UInstancedStaticMeshComponent& Cover, const URootBuildableData* Data);

	// 집이 넓어져 밀려난 벽에 걸린 것을 다시 걺. 걸 수 없게 된 것은 내 가구로 돌아감
	void RehangWallItems(ARootPlayerState& User);
	void PlaceFixtures();
	FVector2D GetHalfSize() const;
	FTransform GetDefaultMirrorPlacement() const;

	// 창밖이 어두워지면 창으로 드는 빛과 창밖 하늘의 밝기를 줄임
	UFUNCTION()
	void HandleNightChanged(bool bNewNight);

	UPROPERTY(VisibleAnywhere, Category = "Cabin")
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> Pieces;

	UPROPERTY(VisibleAnywhere, Category = "Cabin")
	TArray<TObjectPtr<UPointLightComponent>> LampLights;

	// 벽과 바닥 위에 얇게 덧씌우는 면. 바른 것이 없으면 숨김
	UPROPERTY(VisibleAnywhere, Category = "Cabin")
	TObjectPtr<UInstancedStaticMeshComponent> WallCover;

	UPROPERTY(VisibleAnywhere, Category = "Cabin")
	TObjectPtr<UInstancedStaticMeshComponent> FloorCover;

	// Pattern, Origin, FloorAmount, Roughness 파라미터가 있어야 함
	UPROPERTY(EditDefaultsOnly, Category = "Cabin")
	TObjectPtr<UMaterialInterface> SurfaceMaterial;

	UPROPERTY(Transient)
	TObjectPtr<URootBuildableData> Wallpaper;

	UPROPERTY(Transient)
	TObjectPtr<URootBuildableData> Flooring;

	UPROPERTY(VisibleAnywhere, Category = "Cabin")
	TObjectPtr<UPointLightComponent> WindowLight;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> WindowSky;

	UPROPERTY(Transient)
	TObjectPtr<ARootDoor> Door;

	UPROPERTY(Transient)
	TObjectPtr<ARootCommunicator> Communicator;

	UPROPERTY(Transient)
	TObjectPtr<ARootMirror> Mirror;

	UPROPERTY(Transient)
	TObjectPtr<ARootBuildZone> BuildZone;

	int32 Stage = 0;
};
