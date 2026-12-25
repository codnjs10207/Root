#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootWeaponData.generated.h"

class UAnimMontage;
class UStaticMesh;

// 무기 강화 한 단계
USTRUCT(BlueprintType)
struct FRootWeaponTier
{
	GENERATED_BODY()

	// 이 단계로 올리는 재료. 첫 단계는 비워 둠
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TArray<FRootItemStack> Cost;

	// 이 단계로 올리다 실패할 확률. 실패하면 재료만 사라지고 단계는 그대로임
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0", ClampMax = "1"))
	float FailChance = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	float AttackDamage = 20.0f;

	// 광석을 직접 부술 때 아이템마다 더 얻는 개수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0"))
	int32 MiningBonus = 0;

	// 비워 두면 기본 공격 모션 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UAnimMontage> AttackMontage;
};

// 무기 하나의 성능. 이름과 아이콘은 이 무기를 가리키는 아이템 데이터에 있음
UCLASS(BlueprintType)
class ROOT_API URootWeaponData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// 팔에 차는 모습
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TObjectPtr<UStaticMesh> Mesh;

	// 첫 항목이 강화하지 않은 상태
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	TArray<FRootWeaponTier> Tiers;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0.1", Units = "s"))
	float AttackInterval = 0.6f;

	// 캐릭터 중심에서 공격 구체 중심까지의 거리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0", Units = "cm"))
	float AttackReach = 90.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "1", Units = "cm"))
	float AttackRadius = 80.0f;
};
