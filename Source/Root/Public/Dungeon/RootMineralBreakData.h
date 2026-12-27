#pragma once

#include "CoreMinimal.h"
#include "Core/RootDataAsset.h"
#include "RootMineralBreakData.generated.h"

class USoundBase;
class UStaticMesh;

// 광석 한 종류가 금이 가고 부서지는 모습과 소리
UCLASS(BlueprintType)
class ROOT_API URootMineralBreakData : public URootDataAsset
{
	GENERATED_BODY()

public:
	// 내구도가 줄어드는 차례대로 바뀌는 모습. 원점은 원래 광석처럼 바닥에서 50cm 위
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Break")
	TArray<TObjectPtr<UStaticMesh>> CrackedMeshes;

	// 다 캔 자리에 다음 날까지 남는 부스러기
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Break")
	TObjectPtr<UStaticMesh> RubbleMesh;

	// 맞을 때마다 튀는 조각. 앞의 세 개까지 사용
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Break")
	TArray<TObjectPtr<UStaticMesh>> PieceMeshes;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Break")
	FLinearColor DustColor = FLinearColor(0.35f, 0.33f, 0.3f);

	// 금이 가서 모습이 바뀔 때의 소리
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Break")
	TObjectPtr<USoundBase> CrackSound;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Break")
	TObjectPtr<USoundBase> BreakSound;
};
