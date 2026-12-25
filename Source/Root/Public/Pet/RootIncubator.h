#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "Interaction/RootInteractable.h"
#include "RootIncubator.generated.h"

class ARootPlayerState;
class UPointLightComponent;
class URootItemData;
class URootMenuWidget;

// 던전에서 얻은 알을 품어 펫으로 깨우는 부화기. 날짜가 바뀔 때마다 하루씩 자람
UCLASS()
class ROOT_API ARootIncubator : public ARootBuilding, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootIncubator();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	virtual TArray<FRootItemStack> GetStoredItems() const override;
	virtual void RestoreStoredItems(const TArray<FRootItemStack>& Items) override;

	// 알을 품은 날 수
	virtual int32 GetSavedStage() const override { return Egg ? DaysPassed : INDEX_NONE; }
	virtual void RestoreSavedStage(int32 SavedStage) override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Incubator")
	TObjectPtr<UStaticMeshComponent> Glass;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Incubator")
	TObjectPtr<UStaticMeshComponent> EggMesh;

	// 알을 데우는 불빛. 깨어날 때가 되면 더 밝아짐
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Incubator")
	TObjectPtr<UPointLightComponent> WarmLight;

private:
	int32 GetDaysLeft() const;
	void BuildMenu(URootMenuWidget& Menu, const ARootPlayerState& User);
	void InsertEgg(const ARootPlayerState& User, URootItemData& NewEgg);
	void TakeEgg(const ARootPlayerState& User);
	void Hatch(const APawn& User);
	void UpdateEgg();

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	UPROPERTY(Transient)
	TObjectPtr<URootItemData> Egg;

	int32 DaysPassed = 0;
};
