#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootHitReaction.generated.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMeshComponent;
class USkeletalMeshComponent;

// 맞은 것이 가장자리부터 달아오르고, 뼈대가 있는 적은 밀리며 눌렸다가 돌아오는 반응.
// 게임이 멈춘 동안에도 이펙트와 함께 천천히 움직임
UCLASS()
class ROOT_API URootHitReaction : public UActorComponent
{
	GENERATED_BODY()

public:
	URootHitReaction();

	// Direction은 밀리는 쪽, Strength는 1이 보통 타격
	static void Play(AActor& Target, const FVector& Direction, const FLinearColor& Color, float Strength);

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	void Start(const FVector& Direction, const FLinearColor& Color, float NewStrength);
	void UpdateRim();
	void UpdateBody();
	void ClearRim();

	UPROPERTY()
	TObjectPtr<UMaterialInterface> RimMaterial;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> Rim;

	// 밀리는 몸과 원래 자리
	UPROPERTY(Transient)
	TObjectPtr<USkeletalMeshComponent> Body;

	FTransform BodyRest;
	FVector PushDirection = FVector::ForwardVector;
	float Strength = 0.0f;
	float ElapsedTime = 0.0f;
	bool bRimShown = false;
};
