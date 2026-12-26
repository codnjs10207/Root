#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootItemPickup.generated.h"

class URootInventoryComponent;
class URootItemData;
class URootWeaponData;
struct FRootItemStack;
class UMaterialInterface;
class UStaticMesh;
class USphereComponent;
class UStaticMeshComponent;

// 바닥에 놓인 아이템. E키로 주우면 인벤토리에 들어감
UCLASS()
class ROOT_API ARootItemPickup : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootItemPickup();

	// 적이나 광석이 있던 자리에 아이템을 떨어뜨림
	static void SpawnDrop(const AActor* Source, const FRootItemStack& Stack);
	static void SpawnDropAt(UWorld* World, const FRootItemStack& Stack, const FVector& Location);

	bool IsDropped() const { return bDropped; }
	FRootItemStack GetStack() const;

	// 들어가는 만큼 옮기고, 다 옮겼으면 액터를 없앰. 옮긴 개수를 반환
	int32 TransferTo(URootInventoryComponent& Inventory);

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// 남은 개수가 0이면 액터를 없앰
	void RestoreCount(int32 SavedCount);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<USphereComponent> TouchArea;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup")
	TObjectPtr<URootItemData> Item;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Pickup", meta = (ClampMin = "1"))
	int32 Count = 1;

private:
	void PickUp(APawn* Interactor);

	// 멀리서도 보이도록 무기를 등급 색의 빛기둥 위에 띄움
	void ShowAsTreasure(const URootWeaponData& Weapon);

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> PlaceholderMesh;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMesh> BeamMesh;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInterface> BeamMaterial;

	// 맵에 놓은 것이 아니라 게임 중에 떨어진 아이템인지 여부
	bool bDropped = false;
};
