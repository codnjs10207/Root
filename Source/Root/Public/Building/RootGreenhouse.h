#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "Interaction/RootInteractable.h"
#include "RootGreenhouse.generated.h"

class ARootFarmTile;
class ARootPlayerState;
class UPointLightComponent;
class UStaticMesh;
class URootMenuWidget;
class URootWeatherData;

// 온실의 크기 하나. X가 앞뒤, Y가 좌우이고 문은 +X에 있음
USTRUCT(BlueprintType)
struct FRootGreenhouseStage
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Greenhouse")
	FIntPoint SizeInTiles = FIntPoint(5, 5);

	// 안에 있는 밭의 칸 수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Greenhouse")
	FIntPoint FarmTiles = FIntPoint(3, 3);

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Greenhouse")
	TObjectPtr<UStaticMesh> FrameMesh;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Greenhouse")
	TObjectPtr<UStaticMesh> GlassMesh;

	// 이 단계로 넓히는 데 드는 재료
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Greenhouse")
	TArray<FRootItemStack> Cost;
};

// 걸어서 드나드는 유리 온실. 안의 밭은 날씨의 영향을 받지 않고, 밤에는 천장의 등이 켜짐
UCLASS()
class ROOT_API ARootGreenhouse : public ARootBuilding, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootGreenhouse();

	// 바깥의 문 앞에서만 반응해 안의 밭을 돌볼 때 방해하지 않음
	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	virtual int32 GetSavedStage() const override { return Stage; }
	virtual void RestoreSavedStage(int32 SavedStage) override;
	virtual TArray<FRootFarmTileState> GetTileStates() const override;
	virtual void RestoreTileStates(const TArray<FRootFarmTileState>& States) override;
	virtual TArray<FRootItemStack> GetRefund() const override;
	virtual FIntPoint GetSizeInTiles() const override { return Stages[Stage].SizeInTiles; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Greenhouse")
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Greenhouse")
	TArray<TObjectPtr<UPointLightComponent>> Lamps;

	UPROPERTY(EditDefaultsOnly, Category = "Greenhouse")
	TArray<FRootGreenhouseStage> Stages;

private:
	void BuildMenu(URootMenuWidget& Menu, const ARootPlayerState& User);
	void Upgrade(const ARootPlayerState& User);

	// 늘어난 크기를 반영하고 Pawn을 문 앞으로 옮김
	void Widen(APawn* Pawn);

	// 넓어질 자리에 다른 건물이 없는지 확인
	bool HasRoomFor(const FRootGreenhouseStage& NextStage) const;

	// 단계에 맞는 메시와 등을 놓고 밭을 새로 만듦. 심어 둔 작물은 같은 줄과 칸으로 옮김
	void ApplyStage();
	void ApplyLamps();
	void ProtectCrops();

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UFUNCTION()
	void HandleNightChanged(bool bNewNight);

	UPROPERTY(EditDefaultsOnly, Category = "Greenhouse")
	TSubclassOf<ARootFarmTile> TileClass;

	// 행 우선 순서. Row * FarmTiles.Y + Column
	UPROPERTY(Transient)
	TArray<TObjectPtr<ARootFarmTile>> Tiles;

	// Tiles를 만들 때의 칸 수
	FIntPoint BuiltTiles = FIntPoint::ZeroValue;
	int32 Stage = 0;
	bool bNight = false;
};
