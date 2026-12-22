#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootFarmTile.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class URootCropData;
class URootWeatherData;
class UStaticMesh;
class UStaticMeshComponent;
struct FRootWeatherCropEffect;

// 회로 기판 한 칸. E키로 심기, 물 주기, 수확을 상황에 맞게 실행
UCLASS()
class ROOT_API ARootFarmTile : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	static constexpr float TileSize = 100.0f;

	ARootFarmTile();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farming")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farming")
	TObjectPtr<UStaticMeshComponent> Ground;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farming")
	TObjectPtr<UStaticMeshComponent> CropMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Farming")
	FLinearColor DryColor = FLinearColor(0.25f, 0.12f, 0.05f);

	UPROPERTY(EditDefaultsOnly, Category = "Farming")
	FLinearColor WateredColor = FLinearColor(0.02f, 0.08f, 0.2f);

private:
	enum class ETileAction : uint8
	{
		None,
		Plant,
		Water,
		Harvest
	};

	ETileAction GetAvailableAction(const APawn* Interactor) const;
	bool IsMature() const;

	// 오늘 날씨가 심은 작물에 주는 영향. 없으면 nullptr
	const FRootWeatherCropEffect* GetWeatherEffect() const;
	bool IsGrowthStopped() const;

	void Plant(APawn* Interactor);
	void Harvest(APawn* Interactor);
	void SetWatered(bool bNewWatered);
	void UpdateCropVisual();

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	UPROPERTY(Transient)
	TObjectPtr<URootCropData> Crop;

	// 물을 준 채로 보낸 날의 수
	int32 GrownDays = 0;

	bool bWatered = false;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> PlaceholderCropMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> PlaceholderMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> GroundMaterial;
};
