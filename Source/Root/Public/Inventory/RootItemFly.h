#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RootItemFly.generated.h"

class UMaterialInterface;
class URootItemData;
class UStaticMesh;
class UStaticMeshComponent;

// 얻은 아이템이 튀어 올랐다가 몸으로 빨려 들어가는 연출. 아이템은 이미 가방에 들어 있음
UCLASS(NotPlaceable, Transient)
class ROOT_API ARootItemFly : public AActor
{
	GENERATED_BODY()

public:
	ARootItemFly();

	static void Launch(APawn& Taker, const URootItemData* Item, int32 Count, const FVector& From);

	virtual void Tick(float DeltaSeconds) override;

private:
	struct FPiece
	{
		// 가운데에서 휘는 자리. 출발한 곳을 기준으로 잼
		FVector Bend = FVector::ZeroVector;
		FVector SpinAxis = FVector::UpVector;
		float Delay = 0.0f;
		bool bArrived = false;
	};

	void Setup(APawn& NewTaker, const URootItemData& Item, int32 PieceCount, float StartDelay);
	FQuat GetPieceRotation(const FPiece& Piece, float Age) const;

	UPROPERTY()
	TObjectPtr<UStaticMesh> IconMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> IconMaterial;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Meshes;

	TArray<FPiece> Pieces;
	TWeakObjectPtr<APawn> Taker;
	float ElapsedTime = 0.0f;
	float BaseScale = 1.0f;

	// 입체 모양이 없는 아이템은 아이콘을 카메라 쪽으로 세워 보여 줌
	bool bIcon = false;
};
