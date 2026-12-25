#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "RootDecoration.generated.h"

// 기능 없이 농장을 꾸미는 건물들. 메시만 다르고, 건축 메뉴의 데이터(DA_Build_*)가 하나씩 고름

// 구리 난간과 톱니바퀴를 단 나무 울타리
UCLASS()
class ROOT_API ARootFence : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootFence();
};

// 톱니바퀴 다리로 받친 긴 의자
UCLASS()
class ROOT_API ARootBench : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootBench();
};

// 톱니바퀴 무늬를 단 붉은 깃발
UCLASS()
class ROOT_API ARootFlag : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootFlag();
};

// LED 넝쿨이 감긴 아치. 밑으로 지나다닐 수 있음
UCLASS()
class ROOT_API ARootGearArch : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootGearArch();
};

// 두 방향을 가리키는 나무 이정표
UCLASS()
class ROOT_API ARootSignpost : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootSignpost();
};

// 작은 톱니바퀴 꽃과 열매를 심은 나무 상자
UCLASS()
class ROOT_API ARootPlanter : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootPlanter();
};

// 바람에 도는 날개를 단 바람개비
UCLASS()
class ROOT_API ARootPinwheel : public ARootBuilding
{
	GENERATED_BODY()

public:
	ARootPinwheel();

	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Building")
	TObjectPtr<UStaticMeshComponent> Blades;

	// 날개가 1초에 도는 각도. 바람이 부는 것처럼 빨라졌다 느려짐
	UPROPERTY(EditDefaultsOnly, Category = "Building", meta = (Units = "deg"))
	float SpinSpeed = 75.0f;

private:
	float ElapsedTime = 0.0f;
};
