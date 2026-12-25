#include "Resident/RootResidentAnimInstance.h"

#include "Animation/AnimInstanceProxy.h"
#include "Animation/AnimNodeBase.h"
#include "Animation/AnimSequenceBase.h"
#include "AnimationRuntime.h"

namespace
{
	constexpr float RootResidentBlendTime = 0.3f;
}

// 자세는 다른 스레드에서 계산되므로 값을 미리 복사해 둠
struct FRootResidentAnimProxy : public FAnimInstanceProxy
{
	explicit FRootResidentAnimProxy(UAnimInstance* Instance)
		: FAnimInstanceProxy(Instance)
	{
	}

protected:
	virtual void PreUpdate(UAnimInstance* InAnimInstance, float DeltaSeconds) override
	{
		FAnimInstanceProxy::PreUpdate(InAnimInstance, DeltaSeconds);

		const URootResidentAnimInstance* Instance = CastChecked<URootResidentAnimInstance>(InAnimInstance);
		Current = Instance->Current;
		Previous = Instance->Previous;
		CurrentTime = Instance->CurrentTime;
		PreviousTime = Instance->PreviousTime;
		Blend = Instance->Blend;
	}

	virtual bool Evaluate(FPoseContext& Output) override
	{
		if (!Current)
		{
			Output.ResetToRefPose();
			return true;
		}
		if (!Previous || Blend >= 1.0f)
		{
			Sample(*Current, CurrentTime, Output);
			return true;
		}

		FPoseContext CurrentPose(Output);
		FPoseContext PreviousPose(Output);
		Sample(*Current, CurrentTime, CurrentPose);
		Sample(*Previous, PreviousTime, PreviousPose);
		const FAnimationPoseData CurrentData(CurrentPose);
		const FAnimationPoseData PreviousData(PreviousPose);
		FAnimationPoseData OutputData(Output);
		FAnimationRuntime::BlendTwoPosesTogether(CurrentData, PreviousData, FMath::SmoothStep(0.0f, 1.0f, Blend), OutputData);
		return true;
	}

private:
	static void Sample(const UAnimSequenceBase& Animation, float Time, FPoseContext& Pose)
	{
		Pose.ResetToRefPose();
		FAnimationPoseData PoseData(Pose);
		Animation.GetAnimationPose(PoseData, FAnimExtractContext(static_cast<double>(Time), false));
	}

	const UAnimSequenceBase* Current = nullptr;
	const UAnimSequenceBase* Previous = nullptr;
	float CurrentTime = 0.0f;
	float PreviousTime = 0.0f;
	float Blend = 1.0f;
};

FAnimInstanceProxy* URootResidentAnimInstance::CreateAnimInstanceProxy()
{
	return new FRootResidentAnimProxy(this);
}

void URootResidentAnimInstance::Play(UAnimSequenceBase* Animation, bool bLoop, float PlayRate)
{
	CurrentRate = PlayRate;
	if (!Animation || (Animation == Current && bLoop && bCurrentLoops))
	{
		return;
	}

	Previous = Current;
	PreviousTime = CurrentTime;
	Blend = Previous ? 0.0f : 1.0f;
	Current = Animation;
	CurrentTime = 0.0f;
	bCurrentLoops = bLoop;
}

void URootResidentAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	// 앞의 동작은 멈춘 자세에서 섞임
	Blend = FMath::Min(Blend + DeltaSeconds / RootResidentBlendTime, 1.0f);
	if (Current)
	{
		const float Length = FMath::Max(Current->GetPlayLength(), UE_KINDA_SMALL_NUMBER);
		CurrentTime += DeltaSeconds * CurrentRate;
		CurrentTime = bCurrentLoops ? FMath::Fmod(CurrentTime, Length) : FMath::Min(CurrentTime, Length);
	}
}
