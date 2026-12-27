#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "Player/RootAppearanceComponent.h"
#include "RootPlayerState.generated.h"

class URootArmoryComponent;
class URootBatteryComponent;
class URootBuildableData;
class URootCollectionComponent;
class URootInventoryComponent;
class URootLeisureComponent;
class URootSkillComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootCoinsChangedSignature, int32, NewCoins);
DECLARE_MULTICAST_DELEGATE_OneParam(FRootCoinsMovedSignature, int32);

UCLASS()
class ROOT_API ARootPlayerState : public APlayerState
{
	GENERATED_BODY()

public:
	ARootPlayerState();

	UFUNCTION(BlueprintPure, Category = "Inventory")
	URootInventoryComponent* GetInventory() const { return Inventory; }

	UFUNCTION(BlueprintPure, Category = "Battery")
	URootBatteryComponent* GetBattery() const { return Battery; }

	URootSkillComponent* GetSkills() const { return Skills; }

	URootArmoryComponent* GetArmory() const { return Armory; }

	URootLeisureComponent* GetLeisure() const { return Leisure; }

	URootCollectionComponent* GetCollection() const { return Collection; }

	// 강화하지 않은 농사 도구는 0
	int32 GetToolTier() const { return ToolTier; }
	void SetToolTier(int32 NewToolTier) { ToolTier = NewToolTier; }

	UFUNCTION(BlueprintPure, Category = "Coins")
	int32 GetCoins() const { return Coins; }

	void AddCoins(int32 Amount);

	// 모자라면 하나도 쓰지 않고 false 반환
	bool SpendCoins(int32 Amount);

	void RestoreCoins(int32 SavedCoins);

	// 사 두고 아직 놓지 않은 가구
	int32 GetFurnitureCount(const URootBuildableData* Furniture) const;
	const TMap<TObjectPtr<URootBuildableData>, int32>& GetFurniture() const { return OwnedFurniture; }

	// Count가 음수면 뺌. 가진 것보다 많이 뺄 수 없음
	void AddFurniture(URootBuildableData* Furniture, int32 Count);
	void RestoreFurniture(const TMap<TObjectPtr<URootBuildableData>, int32>& SavedFurniture) { OwnedFurniture = SavedFurniture; }

	// 여러 펫을 데리고 다닐 때의 안내를 이미 보았는지
	bool HasSeenCompanionNotice() const { return bSeenCompanionNotice; }
	void SetSeenCompanionNotice(bool bNewSeen) { bSeenCompanionNotice = bNewSeen; }

	const FRootAppearance& GetAppearance() const { return Appearance; }
	void SetAppearance(const FRootAppearance& NewAppearance);

	FSimpleMulticastDelegate OnAppearanceChanged;

	UPROPERTY(BlueprintAssignable, Category = "Coins")
	FRootCoinsChangedSignature OnCoinsChanged;

	// 벌거나 쓴 만큼. OnCoinsChanged보다 먼저 불리고, 저장을 불러올 때는 불리지 않음
	FRootCoinsMovedSignature OnCoinsMoved;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<URootInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battery")
	TObjectPtr<URootBatteryComponent> Battery;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Skill")
	TObjectPtr<URootSkillComponent> Skills;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	TObjectPtr<URootArmoryComponent> Armory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Leisure")
	TObjectPtr<URootLeisureComponent> Leisure;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Collection")
	TObjectPtr<URootCollectionComponent> Collection;

private:
	void SetCoins(int32 NewCoins);

	// 톱니 코인
	UPROPERTY(Transient)
	int32 Coins = 0;

	UPROPERTY(Transient)
	TMap<TObjectPtr<URootBuildableData>, int32> OwnedFurniture;

	UPROPERTY(Transient)
	FRootAppearance Appearance;

	int32 ToolTier = 0;
	bool bSeenCompanionNotice = false;
};
