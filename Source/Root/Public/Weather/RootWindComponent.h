#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "RootWindComponent.generated.h"

class URootWeatherData;

// 바람이 부는 날씨에 바깥에 서 있는 플레이어를 바람 쪽으로 밀어냄. 플레이어 캐릭터에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootWindComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootWindComponent();

	// 시간에 따라 약해졌다 세지는 돌풍의 세기. 0.3에서 1 사이
	static float GetGust(float Time);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

	// 바람이 불어오는 쪽의 이 거리 안에 벽이 있으면 밀리지 않음
	UPROPERTY(EditDefaultsOnly, Category = "Wind", meta = (ClampMin = "0", Units = "cm"))
	float ShelterDistance = 350.0f;

	// 머리 위 이 높이 안에 막힌 것이 있으면 실내로 봄
	UPROPERTY(EditDefaultsOnly, Category = "Wind", meta = (ClampMin = "0", Units = "cm"))
	float RoofCheckHeight = 3000.0f;

private:
	// 걸어 다니는 중이고, 자거나 앉거나 이야기 장면을 보고 있지 않은지 확인
	bool CanBePushed() const;
	bool IsSheltered() const;

	// 밀려날 자리에 디딜 바닥이 있는지 확인해 낭떠러지로 떨어지지 않게 함
	bool HasFloorAt(const FVector& Location) const;

	UFUNCTION()
	void HandleWeatherChanged(URootWeatherData* NewWeather);

	FVector WindVelocity = FVector::ZeroVector;
};
