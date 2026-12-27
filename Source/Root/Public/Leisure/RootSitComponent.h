#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "Engine/TimerHandle.h"
#include "Leisure/RootLeisureComponent.h"
#include "RootSitComponent.generated.h"

class ARootCharacter;
class ARootSeat;
class UAnimSequenceBase;
class UStaticMeshComponent;

// 플레이어가 의자에 앉고 일어나는 일과, 손에 든 차나 빵을 맡음. 플레이어 캐릭터에 붙음
UCLASS(ClassGroup = (Root))
class ROOT_API URootSitComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootSitComponent();

	static URootSitComponent* Find(const AActor* Owner);

	bool IsSitting() const { return Seat.IsValid(); }
	bool IsSittingOn(const ARootSeat& Other) const { return Seat.Get() == &Other; }
	void Sit(ARootSeat& NewSeat);

	// 앉기 전에 서 있던 곳으로 돌아감
	void StandUp();

	// 앉은 채로 다른 곳에 옮겨졌을 때 호출. 옮겨진 자리에 그대로 섬
	void HandleTeleported();

	// 앉은 채로 Duration초 동안 다른 동작을 함
	void PlaySeated(UAnimSequenceBase* Animation, float Duration);
	UAnimSequenceBase* GetPianoAnimation() const { return PianoAnimation; }

	bool HasTreat() const { return bHasTreat; }
	const FRootTreat& GetTreat() const { return Treat; }
	void HoldTreat(const FRootTreat& NewTreat);

	// 손에 든 것을 먹거나 마심. 서 있으면 바로 끝냄
	void Consume();

	// 앉아서 먹거나 마시는 동작의 시각(0에서 1). 먹고 있지 않으면 -1
	float GetConsumeProgress() const;
	const UStaticMeshComponent* GetHeldMesh() const { return HeldMesh; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> SitAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> DrinkAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> PianoAnimation;

	// SitAnimation에서 발바닥부터 엉덩이까지의 높이
	UPROPERTY(EditDefaultsOnly, Category = "Animation", meta = (Units = "cm"))
	float SitHeight = 45.0f;

private:
	ARootCharacter& GetCharacter() const;
	void PlayLoop(UAnimSequenceBase* Animation) const;
	void ReturnToSitPose() const;
	void EndSitting();
	void FinishConsume();
	void ClearTreat();

	TWeakObjectPtr<ARootSeat> Seat;
	FTransform StandTransform;

	UPROPERTY(Transient)
	FRootTreat Treat;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> HeldMesh;

	// 앉은 때(초)
	double SitStartTime = 0.0;
	bool bHasTreat = false;
	FTimerHandle PoseTimer;
	FTimerHandle ConsumeTimer;
};
