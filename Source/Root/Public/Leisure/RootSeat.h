#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootSeat.generated.h"

class ARootActivitySpot;
class UBoxComponent;
class USoundBase;

// 앉을 수 있는 자리. 의자의 모양은 방에 붙어 있고 이 액터는 앉는 일만 맡음
// 엉덩이가 닿는 면의 가운데에 놓고, 앉으면 볼 쪽으로 +X를 돌림
UCLASS()
class ROOT_API ARootSeat : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootSeat();

	virtual bool CanInteract(const APawn* Interactor) const override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// 앉으면 들려줄 곡. 일어나면 멈춤
	void SetMusic(USoundBase* NewMusic) { Music = NewMusic; }

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Seat")
	TObjectPtr<UBoxComponent> Trigger;

	UPROPERTY(EditAnywhere, Category = "Seat")
	FText PromptText;

	// 앉은 채로 할 수 있는 일. 비워 두면 앉기만 함
	UPROPERTY(EditAnywhere, Category = "Seat")
	TObjectPtr<ARootActivitySpot> Activity;

	UPROPERTY(EditAnywhere, Category = "Seat")
	TObjectPtr<USoundBase> Music;

private:
	bool CanDoActivity(const APawn& Sitter) const;
};
