#include "Leisure/RootSitComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Audio/RootAudioSubsystem.h"
#include "Combat/RootCombatComponent.h"
#include "Combat/RootEquipmentComponent.h"
#include "Combat/RootHealthComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Leisure/RootSeat.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerBody.h"
#include "Player/RootPlayerController.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootSitComponent"

namespace
{
	const FName RootSitSlot(TEXT("DefaultSlot"));
	const FName RootHoldBone(TEXT("hand_r"));
	constexpr float RootSitBlendTime = 0.25f;
	constexpr int32 RootSitLoopCount = 100000;

	// 벤치의 충돌이 허리까지 감싸므로, 카메라가 몸속으로 끌려오지 않게 기준을 머리 높이로 올림
	constexpr double RootSitCameraHeight = 35.0;

	void SetCameraHeight(const ARootCharacter& Character, double Height)
	{
		if (USpringArmComponent* SpringArm = Character.FindComponentByClass<USpringArmComponent>())
		{
			SpringArm->TargetOffset.Z = Height;
		}
	}

	// 손목에서 손바닥 가운데까지
	constexpr float RootPalmDistance = 8.0f;

	// 손바닥 가운데의 위치. 손목뼈를 기준으로 잼
	FVector GetPalmOffset(const USkeletalMeshComponent& Body)
	{
		const USkeletalMesh* Mesh = Body.GetSkeletalMeshAsset();
		if (!Mesh)
		{
			return FVector::ZeroVector;
		}

		// 뼈의 축은 메시마다 다르므로 아래팔이 뻗은 쪽으로 구함
		const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
		const FTransform Hand = RootPlayerBody::GetReferenceTransform(Skeleton, Skeleton.FindBoneIndex(RootHoldBone));
		const FTransform Forearm = RootPlayerBody::GetReferenceTransform(Skeleton, Skeleton.FindBoneIndex(TEXT("lowerarm_r")));
		const FVector Direction = (Hand.GetLocation() - Forearm.GetLocation()).GetSafeNormal();
		return Hand.InverseTransformPosition(Hand.GetLocation() + Direction * RootPalmDistance);
	}

	UAnimSequenceBase* FindPlayerAnimation(const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Characters/RootPlayer/%s.%s"), Name, Name);
		return ConstructorHelpers::FObjectFinderOptional<UAnimSequenceBase>(*Path).Get();
	}
}

URootSitComponent::URootSitComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	SitAnimation = FindPlayerAnimation(TEXT("A_RootPlayer_Sit"));
	DrinkAnimation = FindPlayerAnimation(TEXT("A_RootPlayer_Drink"));
	PianoAnimation = FindPlayerAnimation(TEXT("A_RootPlayer_Piano"));
}

URootSitComponent* URootSitComponent::Find(const AActor* Owner)
{
	return Owner ? Owner->FindComponentByClass<URootSitComponent>() : nullptr;
}

void URootSitComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearAllTimersForObject(this);
	Super::EndPlay(EndPlayReason);
}

ARootCharacter& URootSitComponent::GetCharacter() const
{
	return *CastChecked<ARootCharacter>(GetOwner());
}

void URootSitComponent::Sit(ARootSeat& NewSeat)
{
	ARootCharacter& Character = GetCharacter();
	if (IsSitting() || Character.GetCharacterMovement()->IsFalling())
	{
		return;
	}

	Character.GetCombat()->SetGuarding(false);
	Character.GetCharacterMovement()->StopMovementImmediately();
	// ABP_Unarmed는 떨어지는 동안에만 발을 바닥에 맞추지 않음. 그대로 두면 발판이나 의자에 발이 걸려 몸이 떠오름
	Character.GetCharacterMovement()->SetMovementMode(MOVE_Falling);
	Character.GetCharacterMovement()->SetComponentTickEnabled(false);
	StandTransform = Character.GetActorTransform();
	Seat = &NewSeat;

	// 의자와 겹쳐 앉으므로 밀려나지 않게 함
	Character.SetActorEnableCollision(false);
	const float HalfHeight = Character.GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	Character.SetActorLocationAndRotation(NewSeat.GetActorLocation() + FVector(0.0, 0.0, HalfHeight - SitHeight),
		FRotator(0.0, NewSeat.GetActorRotation().Yaw, 0.0), false, nullptr, ETeleportType::TeleportPhysics);

	if (URootEquipmentComponent* Equipment = Character.FindComponentByClass<URootEquipmentComponent>())
	{
		Equipment->SetEquipmentVisible(false);
	}
	SetCameraHeight(Character, RootSitCameraHeight);
	if (HeldMesh)
	{
		// 마실 때 찻잔의 손잡이가 얼굴을 파고들지 않게 오른손 쪽으로 돌림
		HeldMesh->SetWorldRotation(FRotator(0.0, NewSeat.GetActorRotation().Yaw + 90.0, 0.0));
	}
	PlayLoop(SitAnimation);
}

void URootSitComponent::StandUp()
{
	if (!IsSitting())
	{
		return;
	}

	EndSitting();
	GetCharacter().SetActorLocationAndRotation(StandTransform.GetLocation(), StandTransform.GetRotation(), false, nullptr,
		ETeleportType::TeleportPhysics);
}

void URootSitComponent::HandleTeleported()
{
	if (IsSitting())
	{
		EndSitting();
	}
}

void URootSitComponent::EndSitting()
{
	ARootCharacter& Character = GetCharacter();
	Seat = nullptr;
	GetWorld()->GetTimerManager().ClearTimer(PoseTimer);
	if (GetWorld()->GetTimerManager().IsTimerActive(ConsumeTimer))
	{
		FinishConsume();
	}

	SetCameraHeight(Character, 0.0);
	Character.SetActorEnableCollision(true);
	Character.GetCharacterMovement()->SetComponentTickEnabled(true);
	Character.GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	if (UAnimInstance* AnimInstance = Character.GetMesh()->GetAnimInstance())
	{
		AnimInstance->StopSlotAnimation(RootSitBlendTime, RootSitSlot);
	}
	if (URootEquipmentComponent* Equipment = Character.FindComponentByClass<URootEquipmentComponent>())
	{
		Equipment->SetEquipmentVisible(true);
	}
	if (URootAudioSubsystem* Audio = GetWorld()->GetSubsystem<URootAudioSubsystem>())
	{
		Audio->StopPerformance();
	}
}

void URootSitComponent::PlayLoop(UAnimSequenceBase* Animation) const
{
	UAnimInstance* AnimInstance = GetCharacter().GetMesh()->GetAnimInstance();
	if (AnimInstance && Animation)
	{
		AnimInstance->PlaySlotAnimationAsDynamicMontage(Animation, RootSitSlot, RootSitBlendTime, RootSitBlendTime, 1.0f, RootSitLoopCount);
	}
}

void URootSitComponent::ReturnToSitPose() const
{
	if (IsSitting())
	{
		PlayLoop(SitAnimation);
	}
}

void URootSitComponent::PlaySeated(UAnimSequenceBase* Animation, float Duration)
{
	if (IsSitting() && Animation && Duration > 0.0f)
	{
		PlayLoop(Animation);
		GetWorld()->GetTimerManager().SetTimer(PoseTimer, this, &URootSitComponent::ReturnToSitPose, Duration, false);
	}
}

void URootSitComponent::HoldTreat(const FRootTreat& NewTreat)
{
	ClearTreat();
	Treat = NewTreat;
	bHasTreat = true;
	if (!Treat.HeldMesh)
	{
		return;
	}

	ARootCharacter& Character = GetCharacter();
	USkeletalMeshComponent* Body = RootPlayerBody::FindVisible(Character);
	HeldMesh = NewObject<UStaticMeshComponent>(&Character);
	HeldMesh->SetStaticMesh(Treat.HeldMesh);
	HeldMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeldMesh->SetupAttachment(Body, RootHoldBone);
	HeldMesh->SetRelativeLocation(GetPalmOffset(*Body));
	// 손이 어떻게 돌아가도 차가 쏟아져 보이지 않게 늘 똑바로 세움
	HeldMesh->SetUsingAbsoluteRotation(true);
	HeldMesh->RegisterComponent();
}

void URootSitComponent::Consume()
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (!bHasTreat || Timers.IsTimerActive(ConsumeTimer))
	{
		return;
	}

	URootAudioSubsystem::Play(this, Treat.bDrink ? ERootSound::Sip : ERootSound::Bite, 0.8f, 0.05f);
	if (!IsSitting() || !DrinkAnimation)
	{
		FinishConsume();
		return;
	}

	const float Duration = DrinkAnimation->GetPlayLength() - RootSitBlendTime;
	PlaySeated(DrinkAnimation, Duration);
	Timers.SetTimer(ConsumeTimer, this, &URootSitComponent::FinishConsume, Duration, false);
}

void URootSitComponent::FinishConsume()
{
	GetWorld()->GetTimerManager().ClearTimer(ConsumeTimer);
	const FRootTreat Finished = Treat;
	ClearTreat();

	ARootCharacter& Character = GetCharacter();
	const ARootPlayerState* RootPlayerState = Character.GetPlayerState<ARootPlayerState>();
	if (!RootPlayerState)
	{
		return;
	}

	Character.GetHealth()->Heal(Finished.HealAmount);
	RootPlayerState->GetBattery()->Charge(Finished.BatteryCharge);
	FText Effect = LOCTEXT("Tasty", "맛있게 먹고 기운이 났습니다");
	if (Finished.Tea != ERootTea::None)
	{
		RootPlayerState->GetLeisure()->DrinkTea(Finished.Tea);
		Effect = RootPlayerState->GetLeisure()->DescribeTea();
	}
	ARootPlayerController::ShowMessageTo(&Character, FText::Format(LOCTEXT("Finished", "{0}: {1}"), Finished.Name, Effect));
}

void URootSitComponent::ClearTreat()
{
	bHasTreat = false;
	Treat = FRootTreat();
	if (HeldMesh)
	{
		HeldMesh->DestroyComponent();
		HeldMesh = nullptr;
	}
}

#undef LOCTEXT_NAMESPACE
