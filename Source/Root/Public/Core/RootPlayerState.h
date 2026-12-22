#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerState.h"
#include "RootPlayerState.generated.h"

class URootBatteryComponent;
class URootInventoryComponent;
class URootSkillComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FRootCoinsChangedSignature, int32, NewCoins);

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

	// 강화하지 않은 무기는 0
	int32 GetWeaponTier() const { return WeaponTier; }
	void SetWeaponTier(int32 NewWeaponTier) { WeaponTier = NewWeaponTier; }

	// 강화하지 않은 농사 도구는 0
	int32 GetToolTier() const { return ToolTier; }
	void SetToolTier(int32 NewToolTier) { ToolTier = NewToolTier; }

	UFUNCTION(BlueprintPure, Category = "Coins")
	int32 GetCoins() const { return Coins; }

	void AddCoins(int32 Amount);

	// 모자라면 하나도 쓰지 않고 false 반환
	bool SpendCoins(int32 Amount);

	void RestoreCoins(int32 SavedCoins);

	UPROPERTY(BlueprintAssignable, Category = "Coins")
	FRootCoinsChangedSignature OnCoinsChanged;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	TObjectPtr<URootInventoryComponent> Inventory;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Battery")
	TObjectPtr<URootBatteryComponent> Battery;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Skill")
	TObjectPtr<URootSkillComponent> Skills;

private:
	void SetCoins(int32 NewCoins);

	// 톱니 코인
	UPROPERTY(Transient)
	int32 Coins = 0;

	int32 WeaponTier = 0;
	int32 ToolTier = 0;
};
