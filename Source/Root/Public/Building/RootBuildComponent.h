#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootBuildComponent.generated.h"

class APawn;
class ARootPlayerState;
class UMaterialInstanceDynamic;
class UMaterialInterface;
class URootBuildableData;
class URootInventoryComponent;
class URootMenuWidget;
class UStaticMeshComponent;
struct FHitResult;

// 플레이어의 건축. 메뉴에서 건물을 고르면 그리드에 맞춘 미리보기를 보며 설치
UCLASS(ClassGroup = (Root))
class ROOT_API URootBuildComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootBuildComponent();

	void OpenMenu();

	bool IsBuilding() const { return Mode != EMode::None; }

	// 건축 중 조작. 좌클릭, R, 우클릭에 연결
	void Confirm();
	void Rotate();
	void Cancel();

	// 건축 중 화면에 보여 줄 조작 안내. 건축 중이 아니면 빈 문구
	FText GetPromptText() const;

protected:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	UPROPERTY(EditDefaultsOnly, Category = "Building")
	TArray<TObjectPtr<URootBuildableData>> Buildables;

	UPROPERTY(EditDefaultsOnly, Category = "Building", meta = (ClampMin = "100", Units = "cm"))
	float BuildDistance = 1500.0f;

private:
	enum class EMode : uint8
	{
		None,
		Place,
		Demolish
	};

	APawn* GetPawn() const;
	URootInventoryComponent* GetInventory() const;

	void BuildMenu(URootMenuWidget& Menu);
	void StartPlacing(URootBuildableData* Data);
	void StartDemolishing();

	void Place();
	void Demolish();

	bool TraceView(FHitResult& OutHit) const;
	void UpdatePreview();
	bool CanPlaceAt(const FTransform& Transform) const;

	UPROPERTY(Transient)
	TObjectPtr<URootBuildableData> SelectedData;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Preview;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PreviewMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> PreviewBaseMaterial;

	FTransform PlacementTransform;
	EMode Mode = EMode::None;
	int32 RotationStep = 0;
	bool bCanPlace = false;
};
