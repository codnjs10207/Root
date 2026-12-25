#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootEnemySpawner.generated.h"

class ARootEnemy;

// 놓은 자리에 적 하나를 만들고, 쓰러졌으면 다음 날 다시 만듦. 밤이 되면 하루를 기다리지 않고 나타나기도 함
UCLASS()
class ROOT_API ARootEnemySpawner : public AActor
{
	GENERATED_BODY()

public:
	ARootEnemySpawner();

	// 던전이 그날 놓을 자리를 고름. true면 지금 자리에 적을 만들고 false면 남아 있는 적을 치움
	void SetPresent(bool bNewPresent);

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	TSubclassOf<ARootEnemy> EnemyClass;

	// 쓰러진 적이 그날 밤에 다시 나타날 확률
	UPROPERTY(EditAnywhere, Category = "Enemy", meta = (ClampMin = "0", ClampMax = "1"))
	float NightRespawnChance = 0.5f;

private:
	void SpawnIfMissing();

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	UFUNCTION()
	void HandleNightChanged(bool bNewNight);

	TWeakObjectPtr<ARootEnemy> SpawnedEnemy;
	bool bPresent = true;
};
