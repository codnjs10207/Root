#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interaction/RootInteractable.h"
#include "RootMirror.generated.h"

class UAnimSequenceBase;
class UCameraComponent;
class UPointLightComponent;
class UStaticMeshComponent;

// 집에 있는 전신 거울. 앞에 서서 몸 색과 장식을 고름. 통신기처럼 옮기거나 철거할 수 없음
UCLASS()
class ROOT_API ARootMirror : public AActor, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootMirror();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// 캐릭터를 거울 앞에 세우고 방 안쪽에서 비춤. 창을 닫으면 컨트롤러가 화면을 되돌림
	void StartLook(APlayerController& Viewer);
	void EndLook(APlayerController& Viewer);

	// 0이면 카메라를 정면으로 봄
	void TurnViewer(APawn& Viewer, float Yaw) const;

	// 새 모습을 뽐내는 포즈를 한 번 잡고 Idle 자세로 돌아감
	void PlayPose(const APlayerController& Viewer) const;

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mirror")
	TObjectPtr<UStaticMeshComponent> Mesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mirror")
	TObjectPtr<UCameraComponent> LookCamera;

	// 꾸미는 동안에만 켜는 불빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Mirror")
	TObjectPtr<UPointLightComponent> LookLight;

	// 주인공의 움직임을 정하는 마네킹 뼈대의 동작
	UPROPERTY(EditDefaultsOnly, Category = "Mirror")
	TObjectPtr<UAnimSequenceBase> PoseAnimation;

private:
	// 창을 닫은 뒤 숨겨 둔 가구를 다시 보이게 할 때를 기다림
	FTimerHandle HiddenTimer;
};
