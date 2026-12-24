#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootPowerLine.generated.h"

class UPointLightComponent;
class URootMapMarkerComponent;
class UStaticMeshComponent;

// 끊어진 거신의 동력선. 재료를 써서 복구하면 같은 PowerId의 문이 열림
UCLASS()
class ROOT_API ARootPowerLine : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootPowerLine();

	virtual void OnConstruction(const FTransform& Transform) override;
	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// PowerId를 비워 두면 액터 이름을 사용
	FName GetPowerId() const { return PowerId.IsNone() ? GetFName() : PowerId; }

	// 맵에 동력선이 없으면 false
	static bool AreAllRestored(const UWorld* World);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 복구하기 전에만 보이는 끊어진 전선
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<UStaticMeshComponent> BrokenCable;

	// 복구한 뒤에만 보이는 이어진 전선
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<UStaticMeshComponent> RestoredCable;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Power")
	TObjectPtr<UPointLightComponent> StatusLight;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

	UPROPERTY(EditAnywhere, Category = "Power")
	FName PowerId;

	UPROPERTY(EditAnywhere, Category = "Power")
	TArray<FRootItemStack> RepairCost;

	UPROPERTY(EditDefaultsOnly, Category = "Power")
	FLinearColor BrokenColor = FLinearColor(0.6f, 0.03f, 0.01f);

	UPROPERTY(EditDefaultsOnly, Category = "Power")
	FLinearColor RestoredColor = FLinearColor(0.0f, 0.8f, 1.0f);

private:
	bool IsRestored() const;
	void ShowState(bool bRestored);
	void UpdateVisual();

	UFUNCTION()
	void HandlePowerRestored(FName RestoredId);
};
