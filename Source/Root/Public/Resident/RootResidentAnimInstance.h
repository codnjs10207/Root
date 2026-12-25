#pragma once

#include "Animation/AnimInstance.h"
#include "CoreMinimal.h"
#include "RootResidentAnimInstance.generated.h"

class UAnimSequenceBase;

// 주민의 동작을 자세가 튀지 않게 섞어서 바꿔 주는 애니메이션. 애니메이션 블루프린트 없이 사용
UCLASS(Transient)
class ROOT_API URootResidentAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	// 이미 재생 중인 동작이면 속도만 바꿈
	void Play(UAnimSequenceBase* Animation, bool bLoop, float PlayRate = 1.0f);

protected:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
	virtual FAnimInstanceProxy* CreateAnimInstanceProxy() override;

private:
	friend struct FRootResidentAnimProxy;

	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> Current;

	// Current로 바뀌는 동안 함께 섞는 앞의 동작
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequenceBase> Previous;

	float CurrentTime = 0.0f;
	float PreviousTime = 0.0f;
	float CurrentRate = 1.0f;

	// Current가 차지하는 비율
	float Blend = 1.0f;
	bool bCurrentLoops = true;
};
