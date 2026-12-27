#pragma once

#include "CoreMinimal.h"
#include "TimerManager.h"
#include "Weather/RootShootingStarComponent.h"
#include "Weather/RootWeatherEffect.h"
#include "RootMeteorEffect.generated.h"

class ARootMineral;

// 유성우. 밤하늘에 별똥별이 떨어지고, 아침에는 농장에 떨어진 운석을 캘 수 있음
UCLASS()
class ROOT_API ARootMeteorEffect : public ARootWeatherEffect
{
	GENERATED_BODY()

public:
	ARootMeteorEffect();

	virtual void Tick(float DeltaTime) override;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	// 하늘을 긋는 별똥별. Count만큼 되풀이됨
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Meteor")
	TObjectPtr<URootShootingStarComponent> Streaks;

	UPROPERTY(EditDefaultsOnly, Category = "Meteor", meta = (ClampMin = "0"))
	float StreakGlow = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Meteor")
	FLinearColor StreakColor = FLinearColor(0.45f, 0.74f, 1.0f);

	// 별똥별 하나가 떨어지는 시간
	UPROPERTY(EditDefaultsOnly, Category = "Meteor", meta = (ClampMin = "0.1", Units = "s"))
	float StreakDuration = 1.1f;

	// 하나가 사라진 뒤 같은 것이 다시 나올 때까지의 가장 긴 시간
	UPROPERTY(EditDefaultsOnly, Category = "Meteor", meta = (ClampMin = "0", Units = "s"))
	float MaxStreakWait = 2.5f;

	// 운석이 떨어지는 자리와 베이스캠프 사이의 거리
	UPROPERTY(EditDefaultsOnly, Category = "Meteor")
	FVector2D FallDistanceRange = FVector2D(500.0, 1900.0);

private:
	struct FStreak
	{
		// 시작하는 자리는 이 액터에서 떨어진 거리
		FRootShootingStar Path;

		// 0보다 작으면 아직 나타나기 전
		float Age = 0.0f;
	};

	void RestartStreak(FStreak& Streak) const;
	void UpdateStreaks(float DeltaTime);

	// 저장을 불러온 뒤에도 자리가 같도록 날짜로 정한 난수를 씀
	void PlaceMeteorites();
	bool FindFallSpot(FRandomStream& Random, const FVector& Center, const TArray<FVector>& Spots, FVector& OutLocation) const;

	TArray<FStreak> StreakStates;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ARootMineral>> Meteorites;

	FTimerHandle PlaceTimerHandle;
};
