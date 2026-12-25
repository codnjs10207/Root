#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "RootLeisureComponent.generated.h"

enum class ERootSkill : uint8;
class UStaticMesh;

// 마신 날 하루 동안 효과가 남는 찻집의 차
UENUM(BlueprintType)
enum class ERootTea : uint8
{
	None UMETA(DisplayName = "차가 아님"),
	Gear UMETA(DisplayName = "톱니 홍차 (이동 속도)"),
	Cloud UMETA(DisplayName = "구름 우유차 (배터리)"),
	Coal UMETA(DisplayName = "석탄 커피 (공격력)"),
	Star UMETA(DisplayName = "별꽃차 (유물 확률)"),
	Secret UMETA(DisplayName = "비밀 차 (날마다 다름)")
};

// 가게에서 사서 손에 들고, 자리에 앉아 먹거나 마시는 것
USTRUCT(BlueprintType)
struct FRootTreat
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Treat")
	FText Name;

	UPROPERTY(EditAnywhere, Category = "Treat")
	FText Description;

	UPROPERTY(EditAnywhere, Category = "Treat", meta = (ClampMin = "0"))
	int32 Price = 0;

	// 손에 들고 있는 동안의 모습. 원점이 바닥의 가운데인 메시를 사용
	UPROPERTY(EditAnywhere, Category = "Treat")
	TObjectPtr<UStaticMesh> HeldMesh;

	// 체크하면 "먹기" 대신 "마시기"로 표시
	UPROPERTY(EditAnywhere, Category = "Treat")
	bool bDrink = false;

	UPROPERTY(EditAnywhere, Category = "Treat")
	ERootTea Tea = ERootTea::None;

	UPROPERTY(EditAnywhere, Category = "Treat", meta = (ClampMin = "0"))
	float HealAmount = 0.0f;

	// 1이면 완전 충전
	UPROPERTY(EditAnywhere, Category = "Treat", meta = (ClampMin = "0", ClampMax = "1"))
	float BatteryCharge = 0.0f;
};

// 주민들의 건물에서 한 일. 그대로 저장됨
USTRUCT()
struct FRootLeisureState
{
	GENERATED_BODY()

	// 할 일의 이름별로 마지막으로 한 날
	UPROPERTY()
	TMap<FName, int32> DoneDays;

	UPROPERTY()
	ERootTea Tea = ERootTea::None;

	// 차를 마지막으로 마신 날. 0이면 마신 적이 없음
	UPROPERTY()
	int32 TeaDay = 0;
};

// 하루 한 번 하는 일과 오늘 마신 차의 효과. PlayerState에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootLeisureComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootLeisureComponent();

	bool IsDoneToday(FName ActivityId) const;
	void MarkDone(FName ActivityId);

	// 차는 하루에 한 잔만 마심
	bool HasDrunkToday() const;
	void DrinkTea(ERootTea Tea);

	// 오늘 마신 차가 올려 주는 만큼. 0.1이면 10%
	float GetTeaBonus(ERootSkill Skill) const;

	// 광석에서 유물이 나올 확률에 곱하는 값
	float GetRelicChanceScale() const;

	// 오늘 마신 차의 효과 (예: "오늘 하루 공격력 +15%"). 마시지 않았으면 빈 문구
	FText DescribeTea() const;

	const FRootLeisureState& GetState() const { return State; }
	void RestoreState(const FRootLeisureState& SavedState);

private:
	int32 GetToday() const;

	// 비밀 차는 날마다 다른 차의 효과를 냄. 오늘 마신 차가 없으면 None
	ERootTea GetEffect() const;
	float GetEffectScale() const;
	void NotifyChanged() const;

	UPROPERTY(Transient)
	FRootLeisureState State;
};
