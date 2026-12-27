#pragma once

#include "Components/ActorComponent.h"
#include "CoreMinimal.h"
#include "RootTalkCameraComponent.generated.h"

class USpringArmComponent;

// 대화하는 동안 카메라를 플레이어의 어깨 옆으로 옮겨, 플레이어의 머리가 상대의 얼굴을 가리지 않게 함
UCLASS(ClassGroup = (Root))
class ROOT_API URootTalkCameraComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootTalkCameraComponent();

	void Begin(const AActor& Partner);
	void End();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

private:
	// 카메라가 벽이나 가구에 밀리지 않는 어깨와 각도를 고름
	void ChooseView(double PartnerYaw, float NearSide);
	double MeasureClearance(double Yaw, float Shoulder) const;
	FVector GetFaceLocation() const;
	void AimAtPartner(float DeltaTime);

	// 1인칭이면 카메라를 옮기지 않고 상대의 얼굴만 바라봄
	bool IsFirstPerson() const;
	void LookAtFace(float DeltaTime);

	UPROPERTY(Transient)
	TObjectPtr<USpringArmComponent> SpringArm;

	TWeakObjectPtr<const AActor> TalkingTo;

	// 대화하지 않을 때의 거리와 위치
	float DefaultLength = 0.0f;
	FVector DefaultOffset = FVector::ZeroVector;

	// 플레이어의 왼쪽 어깨 너머로 보면 1, 오른쪽이면 -1
	float Side = 1.0f;

	// 두 사람을 잇는 선에서 옆으로 비켜 보는 각도
	float SideAngle = 0.0f;

	// 상대의 액터 위치에서 얼굴까지의 높이
	double FaceHeight = 0.0;
};
