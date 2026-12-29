#pragma once

#include "CoreMinimal.h"
#include "Components/DecalComponent.h"
#include "RootAttackWarning.generated.h"

class UMaterialInstanceDynamic;
struct FRootAttackArea;

enum class ERootWarningColor : uint8
{
	// 재질의 기본 색
	Attack,

	// 피할 필요가 없는 초록색
	Repair
};

// 공격이 닿을 자리를 바닥에 붉게 보여 줌. 테두리는 처음부터 닿는 범위 그대로이고, 안쪽이 차올라 테두리에 닿는 순간 공격이 터짐
UCLASS()
class ROOT_API URootAttackWarning : public UDecalComponent
{
	GENERATED_BODY()

public:
	URootAttackWarning();

	// Duration초 동안 차오른 뒤 Linger초 더 머물다가 사라짐
	void Show(const FRootAttackArea& Area, float Duration, float Linger = 0.0f, ERootWarningColor Color = ERootWarningColor::Attack);

	// 다 차오르기 전에 끊겼을 때, 지금 모습에서 바로 사라지기 시작함
	void Hide();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Material;

	float ElapsedTime = 0.0f;
	float FillTime = 1.0f;
	float LingerTime = 0.0f;
};
