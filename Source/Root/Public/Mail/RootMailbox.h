#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootMailbox.generated.h"

class URootMailComponent;
class URootMapMarkerComponent;
class UStaticMeshComponent;

// 집 문 옆의 우체통. 편지가 오면 기계 새가 앉아 기다리고, 안 읽은 편지가 있는 동안 느낌표가 떠 있음
UCLASS()
class ROOT_API ARootMailbox : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootMailbox();

	virtual void Tick(float DeltaSeconds) override;
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	virtual void BeginPlay() override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	TObjectPtr<UStaticMeshComponent> Mesh;

	// 발끝이 원점. 날개의 부모
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	TObjectPtr<UStaticMeshComponent> Bird;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	TObjectPtr<UStaticMeshComponent> LeftWing;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	TObjectPtr<UStaticMeshComponent> RightWing;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mail")
	TObjectPtr<UStaticMeshComponent> Bubble;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

private:
	// 앉아 있는 새가 가끔 하는 동작
	enum class EBirdMove : uint8
	{
		TiltHead,
		Shake,
		Hop,
		Look,
		Count
	};

	void Refresh();
	void AnimateIdle(float DeltaSeconds);
	void AnimateFlight(float DeltaSeconds);

	// 0이면 접은 날개, 1이면 활짝 편 날개. Flap은 펼친 날개를 위아래로 젓는 각도
	void PoseWings(float Spread, float Flap);
	void FaceBubbleToCamera(float Time);

	TWeakObjectPtr<URootMailComponent> Mail;
	EBirdMove Move = EBirdMove::Look;
	float IdleTime = 0.0f;
	float MoveTime = 0.0f;
	float MoveDuration = 0.0f;
	float NextMoveDelay = 1.5f;
	float NextSongDelay = 2.0f;
	float LookYaw = 0.0f;
	float FlightTime = 0.0f;
	bool bFlying = false;
};
