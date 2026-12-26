#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootDoor.generated.h"

class UBoxComponent;

// 집의 안과 밖을 잇는 문. 문의 모양은 벽에 붙어 있고 이 액터는 드나드는 일만 맡음
UCLASS()
class ROOT_API ARootDoor : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootDoor();

	// 문이 +X를 보고, 드나든 사람은 그 앞에 +X를 보며 나타남
	static ARootDoor* Spawn(AActor& Owner, const FTransform& RelativeTransform, const FText& Prompt);

	void SetOtherSide(ARootDoor* NewOtherSide) { OtherSide = NewOtherSide; }
	FName GetBuildingId() const { return BuildingId; }
	void SetStandDistance(float NewStandDistance) { StandDistance = NewStandDistance; }

	// 이 문 앞에 서게 함
	void PlaceInFront(APawn& Visitor) const;

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override { return PromptText; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Door")
	TObjectPtr<UBoxComponent> Trigger;

	// 드나들면 나타날 곳의 문. 코드로 만들지 않고 맵에 놓은 문은 여기에 지정
	UPROPERTY(EditInstanceOnly, Category = "Door")
	TObjectPtr<ARootDoor> OtherSide;

	UPROPERTY(EditInstanceOnly, Category = "Door")
	FText PromptText;

	// 들어가면 퀘스트에 알릴 건물의 이름. 광장 건물의 바깥문에만 지정
	UPROPERTY(EditInstanceOnly, Category = "Door")
	FName BuildingId;

	// 드나든 사람이 서는 곳까지의 거리. 방 안쪽 문은 등 뒤의 벽에 카메라가 붙지 않게 더 멀리 둠
	UPROPERTY(EditInstanceOnly, Category = "Door", meta = (Units = "cm"))
	float StandDistance = 90.0f;
};
