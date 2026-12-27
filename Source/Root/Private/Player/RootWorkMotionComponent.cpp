#include "Player/RootWorkMotionComponent.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Animation/AnimSequenceBase.h"
#include "Combat/RootCombatComponent.h"
#include "Combat/RootEquipmentComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Leisure/RootSitComponent.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerBody.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	struct FRootWorkMotionInfo
	{
		const TCHAR* Name;

		// 동작에서 손이 닿는 순간(초)
		float HitTime;
	};

	const FRootWorkMotionInfo RootWorkMotions[] =
	{
		{ TEXT("Plant"), 0.34f }, { TEXT("Water"), 0.45f }, { TEXT("Harvest"), 0.30f }, { TEXT("PickUp"), 0.21f }
	};
	static_assert(UE_ARRAY_COUNT(RootWorkMotions) == static_cast<int32>(ERootWorkMotion::Count));

	// ABP_Unarmed의 슬롯. 걷는 동안에는 상체만 움직여 발이 미끄러지지 않게 함
	const FName RootWorkBodySlot(TEXT("DefaultSlot"));
	const FName RootWorkUpperSlot(TEXT("UpperBody"));
	constexpr float RootWorkBlendIn = 0.08f;
	constexpr float RootWorkBlendOut = 0.18f;
	constexpr float RootWorkTurnSpeed = 900.0f;
	constexpr double RootWorkMinTurnDistance = 20.0;
	constexpr double RootWorkStandingSpeed = 60.0;

	// 윤활유통을 기울이고 세우는 때와 각도
	constexpr float RootPourStart = 0.20f;
	constexpr float RootPourEnd = 0.72f;
	constexpr float RootPourBlend = 0.16f;
	constexpr float RootPourAngle = 62.0f;
	const FName RootWorkHandBone(TEXT("hand_r"));

	// SM_OilCan에서 주둥이 끝의 자리
	const FVector RootSpoutTip(21.4, 0.0, 15.5);
}

URootWorkMotionComponent::URootWorkMotionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	for (const FRootWorkMotionInfo& Info : RootWorkMotions)
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Characters/RootPlayer/A_RootPlayer_%s.A_RootPlayer_%s"), Info.Name, Info.Name);
		Animations.Add(ConstructorHelpers::FObjectFinderOptional<UAnimSequenceBase>(*Path).Get());
	}

	static ConstructorHelpers::FObjectFinder<UStaticMesh> OilCanFinder(TEXT("/Game/Root/Art/Props/SM_OilCan.SM_OilCan"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> SphereFinder(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OilFinder(TEXT("/Game/Root/Art/Effect/M_Oil.M_Oil"));
	OilCanMesh = OilCanFinder.Object;
	DropMesh = SphereFinder.Object;
	OilMaterial = OilFinder.Object;
}

void URootWorkMotionComponent::BeginPlay()
{
	Super::BeginPlay();

	USkeletalMeshComponent* Body = RootPlayerBody::FindVisible(GetCharacter());
	if (!Body || !OilCanMesh)
	{
		return;
	}

	OilCan = NewObject<UStaticMeshComponent>(GetOwner());
	OilCan->SetStaticMesh(OilCanMesh);
	OilCan->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	OilCan->SetCanEverAffectNavigation(false);
	OilCan->SetupAttachment(Body, RootWorkHandBone);
	OilCan->SetRelativeLocation(RootPlayerBody::GetPalmOffset(*Body));
	OilCan->SetUsingAbsoluteRotation(true);
	OilCan->SetVisibility(false);
	OilCan->RegisterComponent();
	CreateStream();
}

void URootWorkMotionComponent::CreateStream()
{
	Stream = NewObject<URootEmitterComponent>(GetOwner());
	Stream->SetStaticMesh(DropMesh);
	Stream->SetupAttachment(OilCan);
	Stream->SetRelativeLocation(RootSpoutTip);

	FRootEmitterSettings& Settings = Stream->Settings;
	Settings.Material = OilMaterial;
	Settings.Count = 52;
	Settings.MinSpeed = 80.0f;
	Settings.MaxSpeed = 80.0f;
	Settings.YawSpread = 0.0f;
	Settings.PitchSpread = 0.0f;
	Settings.Gravity = 980.0f;
	Settings.Life = 0.5f;

	// 떨어질수록 길고 가늘어지는 방울이 서로 겹쳐 한 줄기의 실로 보임
	Settings.AlignAxis = FVector::ForwardVector;
	Settings.StartScale = FVector(0.05f, 0.018f, 0.018f);
	Settings.EndScale = FVector(0.24f, 0.012f, 0.012f);
	Settings.bStopAtFloor = true;
	Settings.FloorOffset = -GetCharacter().GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 8.0f;
	Stream->RegisterComponent();
}

void URootWorkMotionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(HitTimer);
	GetWorld()->GetTimerManager().ClearTimer(HeldTimer);
	Super::EndPlay(EndPlayReason);
}

ARootCharacter& URootWorkMotionComponent::GetCharacter() const
{
	return *CastChecked<ARootCharacter>(GetOwner());
}

void URootWorkMotionComponent::Perform(APawn* Worker, ERootWorkMotion Motion, const FVector& Target, TFunction<void()> Action)
{
	URootWorkMotionComponent* WorkMotion = Worker ? Worker->FindComponentByClass<URootWorkMotionComponent>() : nullptr;
	if (WorkMotion && WorkMotion->PendingAction)
	{
		return;
	}

	if (!WorkMotion || !WorkMotion->Start(Motion, Target))
	{
		Action();
		return;
	}
	WorkMotion->PendingAction = MoveTemp(Action);
}

bool URootWorkMotionComponent::CanStart() const
{
	const ARootCharacter& Character = GetCharacter();
	return !Character.GetSitting()->IsSitting() && !Character.GetCombat()->IsBusy()
		&& Character.GetCharacterMovement()->IsMovingOnGround();
}

bool URootWorkMotionComponent::Start(ERootWorkMotion Motion, const FVector& Target)
{
	ARootCharacter& Character = GetCharacter();
	UAnimSequenceBase* Animation = Animations[static_cast<int32>(Motion)];
	UAnimInstance* AnimInstance = Character.GetMesh()->GetAnimInstance();
	if (!Animation || !AnimInstance || !CanStart())
	{
		return false;
	}

	const UCharacterMovementComponent* Movement = Character.GetCharacterMovement();
	bFullBody = Movement->Velocity.Size2D() < RootWorkStandingSpeed && Movement->GetCurrentAcceleration().IsNearlyZero();

	const FVector ToTarget = Target - Character.GetActorLocation();
	TargetYaw = ToTarget.Size2D() > RootWorkMinTurnDistance ? ToTarget.Rotation().Yaw : Character.GetActorRotation().Yaw;

	AnimInstance->SetRootMotionMode(ERootMotionMode::IgnoreRootMotion);
	Montage = AnimInstance->PlaySlotAnimationAsDynamicMontage(Animation, bFullBody ? RootWorkBodySlot : RootWorkUpperSlot,
		RootWorkBlendIn, RootWorkBlendOut, MotionRate);
	if (!Montage.IsValid())
	{
		return false;
	}

	CurrentMotion = Motion;
	MotionTime = 0.0f;
	GetWorld()->GetTimerManager().ClearTimer(HeldTimer);
	if (URootEquipmentComponent* Equipment = Character.FindComponentByClass<URootEquipmentComponent>())
	{
		Equipment->SetHeldVisible(false);
	}
	SetComponentTickEnabled(true);
	GetWorld()->GetTimerManager().SetTimer(HitTimer, this, &URootWorkMotionComponent::HandleHit,
		RootWorkMotions[static_cast<int32>(Motion)].HitTime / MotionRate, false);
	return true;
}

float URootWorkMotionComponent::GetProgress(float HitProgress) const
{
	if (CurrentMotion == ERootWorkMotion::Count || !Montage.IsValid())
	{
		return -1.0f;
	}

	const float HitTime = RootWorkMotions[static_cast<int32>(CurrentMotion)].HitTime;
	return MotionTime < HitTime ? MotionTime / HitTime * HitProgress
		: FMath::Lerp(HitProgress, 1.0f, FMath::Clamp((MotionTime - HitTime) / FMath::Max(Montage->GetPlayLength() - HitTime, 0.1f), 0.0f, 1.0f));
}

void URootWorkMotionComponent::HandleHit()
{
	// 일을 하다가 다음 일을 시작할 수도 있으므로 먼저 비움
	const TFunction<void()> Action = MoveTemp(PendingAction);
	PendingAction = nullptr;
	if (Action)
	{
		Action();
	}
}

void URootWorkMotionComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ARootCharacter& Character = GetCharacter();
	UAnimInstance* AnimInstance = Character.GetMesh()->GetAnimInstance();
	MotionTime += DeltaTime * MotionRate;

	// 공격이나 앉기가 동작을 밀어냈으면 여기서 끝냄
	if (!AnimInstance || !Montage.IsValid() || !AnimInstance->Montage_IsPlaying(Montage.Get()))
	{
		Finish();
		return;
	}

	if (bFullBody)
	{
		// 걷기 시작하면 남은 동작을 기다리지 않음
		if (!Character.GetCharacterMovement()->GetCurrentAcceleration().IsNearlyZero())
		{
			AnimInstance->Montage_Stop(RootWorkBlendOut, Montage.Get());
			Finish();
			return;
		}

		// 1인칭에서는 몸을 돌리면 시점과 어긋나므로 보던 쪽을 그대로 봄
		if (!Character.IsFirstPerson())
		{
			const FRotator Rotation = Character.GetActorRotation();
			Character.SetActorRotation(FRotator(0.0f, FMath::FixedTurn(Rotation.Yaw, TargetYaw, RootWorkTurnSpeed * DeltaTime), 0.0f));
		}
	}

	UpdateOilCan();
}

void URootWorkMotionComponent::UpdateOilCan()
{
	if (!OilCan)
	{
		return;
	}

	const bool bPouring = CurrentMotion == ERootWorkMotion::Water && !GetCharacter().GetSitting()->HasTreat();
	OilCan->SetVisibility(bPouring);
	if (bPouring)
	{
		const float Tilt = FMath::SmoothStep(RootPourStart, RootPourStart + RootPourBlend, MotionTime)
			- FMath::SmoothStep(RootPourEnd, RootPourEnd + RootPourBlend, MotionTime);
		OilCan->SetWorldRotation(FRotator(-RootPourAngle * Tilt, GetCharacter().GetActorRotation().Yaw, 0.0f));
		Stream->SetEmitting(Tilt > 0.9f);
	}
}

void URootWorkMotionComponent::Finish()
{
	CurrentMotion = ERootWorkMotion::Count;
	Montage = nullptr;
	SetComponentTickEnabled(false);
	if (OilCan)
	{
		OilCan->SetVisibility(false);
		Stream->SetEmitting(false);
	}

	// 팔이 내려온 뒤에 다시 들게 함. 바로 공격하면 기다리지 않음
	if (GetCharacter().GetCombat()->IsBusy())
	{
		ShowHeld();
	}
	else
	{
		GetWorld()->GetTimerManager().SetTimer(HeldTimer, this, &URootWorkMotionComponent::ShowHeld, RootWorkBlendOut, false);
	}
}

void URootWorkMotionComponent::ShowHeld()
{
	// 앉아 있는 동안에는 장비를 숨긴 채로 둠
	const ARootCharacter& Character = GetCharacter();
	URootEquipmentComponent* Equipment = Character.FindComponentByClass<URootEquipmentComponent>();
	if (Equipment && !Character.GetSitting()->IsSitting())
	{
		Equipment->SetHeldVisible(true);
	}
}
