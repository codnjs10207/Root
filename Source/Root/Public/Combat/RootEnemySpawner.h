#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootEnemySpawner.generated.h"

class ARootEnemy;

// 놓은 자리에 적 하나를 만들고, 쓰러졌으면 다음 날 아침에 다시 만듦
UCLASS()
class ROOT_API ARootEnemySpawner : public AActor
{
	GENERATED_BODY()

public:
	ARootEnemySpawner();

protected:
	virtual void BeginPlay() override;

	UPROPERTY(EditAnywhere, Category = "Enemy")
	TSubclassOf<ARootEnemy> EnemyClass;

private:
	void SpawnIfMissing();

	UFUNCTION()
	void HandleDayChanged(int32 NewDay);

	TWeakObjectPtr<ARootEnemy> SpawnedEnemy;
};
