#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Inventory/RootInventoryComponent.h"
#include "RootWeaponData.generated.h"

class UAnimMontage;
class UAnimSequenceBase;
class USoundBase;
class UStaticMesh;

UENUM(BlueprintType)
enum class ERootWeaponRank : uint8
{
	Common,
	Rare,
	Legendary
};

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

// 공격 한 번의 모션. 시간은 모두 재생을 시작한 순간부터 잼
USTRUCT(BlueprintType)
struct FRootAttackMotion
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motion")
	TObjectPtr<UAnimSequenceBase> Animation;

	// 모션 앞부분의 준비 동작을 건너뛰는 시간
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motion", meta = (ClampMin = "0", Units = "s"))
	float Start = 0.2f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motion", meta = (ClampMin = "0.1"))
	float Rate = 1.2f;

	// 공격을 시작한 뒤 실제로 맞기까지의 시간. 모션의 휘두르는 순간에 맞춤
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motion", meta = (ClampMin = "0.01", Units = "s"))
	float HitDelay = 0.2f;

	// 휘두르는 동안 바라보는 방향을 고정하고 걸음을 늦추는 시간
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Motion", meta = (ClampMin = "0.05", Units = "s"))
	float SwingTime = 0.38f;
};

// 무기 하나의 성능. 이름과 아이콘은 이 무기를 가리키는 아이템 데이터에 있음
UCLASS(BlueprintType)
class ROOT_API URootWeaponData : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	FText GetRankName() const;
	FLinearColor GetRankColor() const;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	ERootWeaponRank Rank = ERootWeaponRank::Common;

	// 팔에 차거나 손에 쥔 모습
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

	// 이만큼 멀리 리벳을 쏨. 0이면 AttackReach와 AttackRadius로 가까이 있는 적을 때림
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon", meta = (ClampMin = "0", Units = "cm"))
	float ShotRange = 0.0f;

	// 모션을 비워 두면 기본 공격 모션과 시간을 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon")
	FRootAttackMotion Motion;

	// 체크하면 팔에 차지 않고 오른손에 쥠. 메시의 원점은 손잡이, +Z는 날이나 총구의 끝이어야 함
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hold")
	bool bHeldInHand = false;

	// 아래팔을 뻗은 방향에서 무기의 끝을 앞으로 세운 각도
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hold", meta = (EditCondition = "bHeldInHand", Units = "deg"))
	float HoldAngle = 90.0f;

	// 휘두르는 동안의 HoldAngle
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hold", meta = (EditCondition = "bHeldInHand", Units = "deg"))
	float AttackHoldAngle = 75.0f;

	// 궤적과 맞은 적이 빛나는 색
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	FLinearColor EffectColor = FLinearColor(0.08f, 0.45f, 1.0f);

	// 휘두를 때 남는 궤적의 크기. 0이면 보이지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect", meta = (ClampMin = "0"))
	float ArcScale = 1.0f;

	// 궤적이 기운 각도. -90에 가까울수록 위에서 아래로 내리침
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect", meta = (Units = "deg"))
	float ArcTilt = -18.0f;

	// 비워 두면 기본 휘두르는 소리 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<USoundBase> AttackSound;

	// 맞을 때 기본 타격음에 더해지는 소리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Effect")
	TObjectPtr<USoundBase> HitSound;

	// 피해가 CriticalScale배가 될 확률
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special", meta = (ClampMin = "0", ClampMax = "1"))
	float CriticalChance = 0.0f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special", meta = (ClampMin = "1"))
	float CriticalScale = 2.0f;

	// 맞은 적을 밀어내는 속도
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special", meta = (ClampMin = "0", Units = "cm/s"))
	float Knockback = 0.0f;

	// 맞은 적을 느리게 하는 시간. 0이면 느려지지 않음
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special", meta = (ClampMin = "0", Units = "s"))
	float SlowTime = 0.0f;

	// 느려진 적의 이동과 공격 속도의 비율
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special", meta = (ClampMin = "0.1", ClampMax = "1"))
	float SlowScale = 0.5f;

	// 맞은 적에게서 번개가 옮겨 가는 다른 적의 수
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special", meta = (ClampMin = "0"))
	int32 ChainCount = 0;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special", meta = (ClampMin = "0", Units = "cm"))
	float ChainRadius = 450.0f;

	// 옮겨 간 번개가 주는 피해의 비율
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Special", meta = (ClampMin = "0"))
	float ChainDamageScale = 0.6f;
};
