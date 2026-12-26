#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootPortal.generated.h"

class URootMapMarkerComponent;
class URootSuctionComponent;
class UStaticMeshComponent;

// 거신 머리와 내부 던전을 잇는 출입구
UCLASS()
class ROOT_API ARootPortal : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootPortal();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	AActor* GetDestination() const { return Destination; }

	virtual void Tick(float DeltaSeconds) override;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<USceneComponent> SceneRoot;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 포털로 감겨 들어가는 청록빛과 보랏빛 바람 줄기, 고철 조각
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<URootSuctionComponent> CyanWind;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<URootSuctionComponent> VioletWind;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Portal")
	TObjectPtr<URootSuctionComponent> Scraps;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

	// 도착할 자리에 놓은 액터 (예: TargetPoint). 이 액터의 방향을 바라보며 도착
	UPROPERTY(EditInstanceOnly, Category = "Portal")
	TObjectPtr<AActor> Destination;

	// 안내 문구에 쓰는 이름 (예: "거신 내부")
	UPROPERTY(EditAnywhere, Category = "Portal")
	FText DestinationName;

private:
	void Transport(APawn& Traveler);

	// 카메라가 바람 줄기 속에 있거나 줄기가 플레이어를 가리는지
	bool IsBlockingView() const;
};
