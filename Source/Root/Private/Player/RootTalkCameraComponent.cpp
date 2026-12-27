#include "Player/RootTalkCameraComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/SpringArmComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootViewComponent.h"

namespace
{
	constexpr float RootTalkArmLength = 250.0f;

	// 두 사람을 잇는 선에서 옆으로 비켜 보는 각도. 뒤가 막혀 있으면 다음 각도로 더 비켜 봄
	constexpr float RootTalkSideAngles[] = { 32.0f, 50.0f, 68.0f, 85.0f };

	// 카메라까지 이만큼 트여 있으면 더 비켜 보지 않음
	constexpr double RootTalkClearDistance = 200.0;
	constexpr double RootTalkHiddenFaceScale = 0.1;

	// 얼굴이 화면 가운데에서 옆으로 벗어나도 되는 각도. 화면의 절반은 45도
	constexpr double RootTalkMaxFaceYaw = 34.0;

	// 상대의 얼굴을 화면 가운데보다 이만큼 위에 둠. 대화창이 화면 아래쪽을 가림
	constexpr double RootTalkFaceAngle = 9.0;
	constexpr double RootTalkMinPitch = -14.0;
	constexpr double RootTalkMaxPitch = 14.0;

	// 머리끝에서 얼굴 가운데까지
	constexpr double RootTalkFaceDepth = 22.0;

	// 화면에서 플레이어를 가장자리로, 상대를 가운데로 보내는 거리
	constexpr double RootTalkSideOffset = 45.0;
	constexpr double RootTalkHeight = 45.0;
	constexpr float RootTalkBlendSpeed = 6.0f;
}

URootTalkCameraComponent::URootTalkCameraComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

void URootTalkCameraComponent::BeginPlay()
{
	Super::BeginPlay();

	SpringArm = GetOwner()->FindComponentByClass<USpringArmComponent>();
	check(SpringArm);
	DefaultLength = SpringArm->TargetArmLength;
	DefaultOffset = SpringArm->SocketOffset;
}

void URootTalkCameraComponent::Begin(const AActor& Partner)
{
	const APawn* Pawn = CastChecked<APawn>(GetOwner());
	const double PartnerYaw = (Partner.GetActorLocation() - Pawn->GetActorLocation()).Rotation().Yaw;

	TalkingTo = &Partner;

	const USkeletalMeshComponent* Body = Partner.FindComponentByClass<USkeletalMeshComponent>();
	const FBox Bounds = Body && Body->GetSkeletalMeshAsset() ? Body->Bounds.GetBox() : Partner.GetComponentsBoundingBox();
	FaceHeight = Bounds.Max.Z - Partner.GetActorLocation().Z - RootTalkFaceDepth;

	// 지금 보고 있던 쪽에서 가까운 어깨를 먼저 봄
	ChooseView(PartnerYaw, FMath::FindDeltaAngleDegrees(PartnerYaw, Pawn->GetControlRotation().Yaw) >= 0.0 ? 1.0f : -1.0f);
	SetComponentTickEnabled(true);
}

void URootTalkCameraComponent::End()
{
	TalkingTo = nullptr;
}

void URootTalkCameraComponent::ChooseView(double PartnerYaw, float NearSide)
{
	double BestDistance = -1.0;
	for (const float Angle : RootTalkSideAngles)
	{
		for (const float Shoulder : { NearSide, -NearSide })
		{
			const double Distance = MeasureClearance(PartnerYaw + Shoulder * Angle, Shoulder);
			if (Distance > BestDistance)
			{
				BestDistance = Distance;
				Side = Shoulder;
				SideAngle = Angle;
			}
			if (BestDistance >= RootTalkClearDistance)
			{
				return;
			}
		}
	}
}

double URootTalkCameraComponent::MeasureClearance(double Yaw, float Shoulder) const
{
	// 스프링암이 카메라를 당길 때와 같은 방법으로 잼
	const FVector Start = SpringArm->GetComponentLocation() + SpringArm->TargetOffset;
	const FVector End = Start + FRotator(0.0, Yaw, 0.0).RotateVector(FVector(-RootTalkArmLength, -Shoulder * RootTalkSideOffset, RootTalkHeight));
	FHitResult Hit;
	const bool bBlocked = GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, SpringArm->ProbeChannel,
		FCollisionShape::MakeSphere(SpringArm->ProbeSize), FCollisionQueryParams(SCENE_QUERY_STAT(RootTalkCamera), false, GetOwner()));
	const FVector Eye = bBlocked ? Hit.Location : End;
	const double Distance = FVector::Dist(Start, Eye);

	// 얼굴이 화면 옆으로 나가거나 기둥, 커튼에 가리는 자리는 다른 자리가 모두 막혔을 때만 씀
	const FVector Face = GetFaceLocation();
	const bool bFaceOutside = FMath::Abs(FMath::FindDeltaAngleDegrees(Yaw, (Face - Eye).Rotation().Yaw)) > RootTalkMaxFaceYaw;
	FCollisionQueryParams SightParams(SCENE_QUERY_STAT(RootTalkSight), true, GetOwner());
	SightParams.AddIgnoredActor(TalkingTo.Get());
	const bool bFaceHidden = GetWorld()->LineTraceTestByChannel(Eye, Face, ECC_Visibility, SightParams);
	return bFaceOutside || bFaceHidden ? Distance * RootTalkHiddenFaceScale : Distance;
}

void URootTalkCameraComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	const bool bTalking = TalkingTo.IsValid();
	if (IsFirstPerson())
	{
		if (bTalking)
		{
			LookAtFace(DeltaTime);
		}
		else
		{
			SetComponentTickEnabled(false);
		}
		return;
	}

	const float Length = bTalking ? RootTalkArmLength : DefaultLength;
	const FVector Offset = bTalking ? FVector(0.0, -Side * RootTalkSideOffset, RootTalkHeight) : DefaultOffset;
	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, Length, DeltaTime, RootTalkBlendSpeed);
	SpringArm->SocketOffset = FMath::VInterpTo(SpringArm->SocketOffset, Offset, DeltaTime, RootTalkBlendSpeed);

	if (bTalking)
	{
		AimAtPartner(DeltaTime);
	}
	else if (FMath::IsNearlyEqual(SpringArm->TargetArmLength, Length, 0.5f) && SpringArm->SocketOffset.Equals(Offset, 0.5))
	{
		SpringArm->TargetArmLength = Length;
		SpringArm->SocketOffset = Offset;
		SetComponentTickEnabled(false);
	}
}

FVector URootTalkCameraComponent::GetFaceLocation() const
{
	return TalkingTo->GetActorLocation() + FVector(0.0, 0.0, FaceHeight);
}

bool URootTalkCameraComponent::IsFirstPerson() const
{
	const ARootCharacter* Character = Cast<ARootCharacter>(GetOwner());
	return Character && Character->IsFirstPerson();
}

void URootTalkCameraComponent::LookAtFace(float DeltaTime)
{
	const ARootCharacter* Character = CastChecked<ARootCharacter>(GetOwner());
	if (AController* Controller = Character->GetController())
	{
		FRotator Target = (GetFaceLocation() - Character->GetView()->GetEyeLocation()).Rotation();
		Target.Pitch -= RootTalkFaceAngle;
		Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), Target, DeltaTime, RootTalkBlendSpeed));
	}
}

void URootTalkCameraComponent::AimAtPartner(float DeltaTime)
{
	const APawn* Pawn = CastChecked<APawn>(GetOwner());
	AController* Controller = Pawn->GetController();
	if (!Controller)
	{
		return;
	}

	const double PartnerYaw = (TalkingTo->GetActorLocation() - Pawn->GetActorLocation()).Rotation().Yaw;

	// 뒤가 막혀 카메라가 가까워지거나 상대의 키가 커도 얼굴이 화면 안에 남도록 올려다봄
	const FVector Face = GetFaceLocation();
	const double Rise = Face.Z - (SpringArm->GetComponentLocation().Z + SpringArm->SocketOffset.Z);
	const double Distance = FMath::Max(FVector::Dist2D(SpringArm->GetSocketLocation(USpringArmComponent::SocketName), Face), 1.0);
	const double Pitch = FMath::Clamp(FMath::RadiansToDegrees(FMath::Atan2(Rise, Distance)) - RootTalkFaceAngle, RootTalkMinPitch, RootTalkMaxPitch);
	const FRotator Target(Pitch, PartnerYaw + Side * SideAngle, 0.0);
	Controller->SetControlRotation(FMath::RInterpTo(Controller->GetControlRotation(), Target, DeltaTime, RootTalkBlendSpeed));
}
