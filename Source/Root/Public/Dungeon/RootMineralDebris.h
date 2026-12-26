#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootMineralDebris.generated.h"

class URootEmitterComponent;
class URootMineralBreakData;

// 광석에서 튀어 바닥에 구르다가 스스로 사라지는 조각과 먼지. 소리는 내지 않음
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootMineralDebris : public AActor
{
	GENERATED_BODY()

public:
	ARootMineralDebris();

	// FloorLocation은 광석이 놓인 바닥, Direction은 조각이 튀는 쪽. bShattered면 사방으로 크게 부서짐
	static void Spawn(UWorld& World, const URootMineralBreakData& Data, const FVector& FloorLocation, const FVector& Direction, bool bShattered);

protected:
	virtual void BeginPlay() override;

private:
	// BeginPlay보다 먼저 호출
	void Configure(const URootMineralBreakData& Data, bool bShattered);

	UPROPERTY()
	TArray<TObjectPtr<URootEmitterComponent>> Pieces;

	UPROPERTY()
	TObjectPtr<URootEmitterComponent> Dust;
};
