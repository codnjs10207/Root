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
		{ TEXT("Plant"), 0.34f }, { TEXT("Water"), 0.62f }, { TEXT("Harvest"), 0.30f }, { TEXT("PickUp"), 0.21f }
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

	// 윤활유통을 기울이고 세우는 때와 각도. 손의 자세를 만든 pour.py와 같은 값이어야 손과 통이 맞음
	constexpr float RootPourStart = 0.32f;
	constexpr float RootPourEnd = 1.16f;
	constexpr float RootPourAngle = 41.0f;
	constexpr float RootPourLiftAngle = 10.0f;

	// 통이 몸의 오른쪽에 있어 안쪽으로 돌려 드는 각도와, 작물 위를 좌우로 쓸어 주는 각도
	constexpr float RootPourInwardYaw = 14.0f;
	constexpr float RootPourSweepYaw = 20.0f;

	// 1초에 떨어지는 방울의 수와 줄기 속도의 범위(cm/s)
	constexpr float RootStreamRate = 1300.0f;
	constexpr float RootStreamLife = 0.5f;

	// 구멍 14개의 한 곳에서 다음 방울이 나올 때까지의 두 배. 이보다 먼저 나온 것과는 잇지 않음
	constexpr float RootStreamStretch = 2.0f * 14.0f / RootStreamRate;
	constexpr float RootStreamGravity = 980.0f;
	constexpr double RootStreamMinSpeed = 25.0;
	constexpr double RootStreamMaxSpeed = 230.0;

	// 바닥에 닿은 방울 가운데 튀어 오르는 비율
	constexpr float RootSplashChance = 0.55f;
	const FName RootWorkHandBone(TEXT("hand_r"));

	// SM_OilCan에서 구멍 뚫린 꼭지의 자리와, 꼭지가 위를 보는 각도
	const FVector RootSpoutTip(38.6, 0.0, 9.5);
	const FRotator RootSpoutRotation(38.0f, 0.0f, 0.0f);

	// 가운데 하나와 두 겹의 원을 이루는 구멍. 바깥쪽 구멍일수록 줄기가 벌어짐
	TArray<FTransform> MakeSpoutHoles()
	{
		TArray<FTransform> Holes = { FTransform::Identity };
		const auto AddCircle = [&Holes](int32 Count, float Radius, float Spread)
		{
			for (int32 Index = 0; Index < Count; ++Index)
			{
				const float Angle = UE_TWO_PI * Index / Count;
				const FVector Side(0.0, FMath::Cos(Angle), FMath::Sin(Angle));
				const FVector Direction = FVector::ForwardVector + Side * FMath::Tan(FMath::DegreesToRadians(Spread));
				Holes.Emplace(Direction.Rotation(), Side * Radius);
			}
		};
		AddCircle(5, 1.5f, 9.0f);
		AddCircle(8, 2.9f, 17.0f);
		return Holes;
	}

	// Start부터 Length초 동안 0에서 1로 부드럽게 바뀜
	float EaseFrom(float Start, float Length, float Time)
	{
		return FMath::SmoothStep(Start, Start + Length, Time);
	}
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
	static ConstructorHelpers::FObjectFinder<UStaticMesh> CylinderFinder(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> OilFinder(TEXT("/Game/Root/Art/Effect/M_Oil.M_Oil"));
	OilCanMesh = OilCanFinder.Object;
	DropMesh = SphereFinder.Object;
	StreamMesh = CylinderFinder.Object;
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
	const float FloorOffset = -GetCharacter().GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 9.0f;

	USceneComponent* Spout = NewObject<USceneComponent>(GetOwner());
	Spout->SetupAttachment(OilCan);
	Spout->SetRelativeLocationAndRotation(RootSpoutTip, RootSpoutRotation);
	Spout->RegisterComponent();

	Stream = NewObject<URootEmitterComponent>(GetOwner());
	Stream->SetStaticMesh(StreamMesh);
	Stream->SetupAttachment(GetOwner()->GetRootComponent());
	Stream->SetAbsolute(true, true, true);
	Stream->Source = Spout;

	FRootEmitterSettings& Settings = Stream->Settings;
	Settings.Material = OilMaterial;
	Settings.Nozzles = MakeSpoutHoles();
	Settings.Count = FMath::CeilToInt32(RootStreamRate * RootStreamLife);
	Settings.YawSpread = 0.0f;
	Settings.PitchSpread = 0.0f;
	Settings.Gravity = RootStreamGravity;
	Settings.Life = RootStreamLife;

	Settings.AlignAxis = FVector::UpVector;
	Settings.StretchTime = RootStreamStretch;
	Settings.StartScale = FVector(0.0048f, 0.0048f, 0.05f);
	Settings.EndScale = FVector(0.0036f, 0.0036f, 0.05f);
	Settings.bStopAtFloor = true;
	Settings.FloorOffset = FloorOffset;

	Splash = NewObject<URootEmitterComponent>(GetOwner());
	Splash->SetStaticMesh(DropMesh);
	Splash->SetupAttachment(GetOwner()->GetRootComponent());
	Splash->SetAbsolute(true, true, true);

	FRootEmitterSettings& SplashSettings = Splash->Settings;
	SplashSettings.Material = OilMaterial;
	SplashSettings.Nozzles = { FTransform(FRotator(90.0f, 0.0f, 0.0f)) };
	SplashSettings.Count = 110;
	SplashSettings.MinSpeed = 45.0f;
	SplashSettings.MaxSpeed = 115.0f;
	SplashSettings.YawSpread = 28.0f;
	SplashSettings.PitchSpread = 28.0f;
	SplashSettings.Life = 0.24f;
	SplashSettings.bStopAtFloor = true;
	SplashSettings.FloorOffset = FloorOffset;
	SplashSettings.StartScale = FVector(0.0055f);
	SplashSettings.EndScale = FVector(0.0035f);
	Splash->RegisterComponent();

	Stream->OnLanded = [this](const FVector& Location)
	{
		if (Splash && FMath::FRand() < RootSplashChance)
		{
			Splash->EmitAt(Location);
		}
	};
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

	WorkTarget = Target;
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
		// 살짝 뒤로 젖혀 들었다가 기울이고, 다 뿌리면 다시 세움
		const float Lift = EaseFrom(0.0f, 0.18f, MotionTime) * (1.0f - EaseFrom(0.18f, 0.16f, MotionTime));
		const float Tilt = EaseFrom(0.18f, 0.16f, MotionTime) - EaseFrom(RootPourEnd - 0.04f, 0.18f, MotionTime);
		const float Raised = EaseFrom(0.0f, 0.26f, MotionTime) - EaseFrom(RootPourEnd, 0.30f, MotionTime);

		// 뿌리는 동안 왼쪽에서 오른쪽으로, 다시 왼쪽으로 한 번 오감
		const float Along = FMath::Clamp((MotionTime - RootPourStart) / (RootPourEnd - RootPourStart), 0.0f, 1.0f);
		const float Sweep = FMath::Cos(Along * UE_TWO_PI) * EaseFrom(0.10f, 0.20f, MotionTime) * (1.0f - EaseFrom(RootPourEnd, 0.25f, MotionTime));

		OilCan->SetWorldRotation(FRotator(RootPourLiftAngle * Lift - RootPourAngle * Tilt,
			GetCharacter().GetActorRotation().Yaw - RootPourInwardYaw * Raised - RootPourSweepYaw * Sweep, 0.0f));

		const bool bFlowing = MotionTime > RootPourStart && MotionTime < RootPourEnd;
		if (bFlowing)
		{
			Stream->Settings.MinSpeed = Stream->Settings.MaxSpeed = SolveStreamSpeed();
		}
		Stream->SetEmitting(bFlowing);
	}
}

float URootWorkMotionComponent::SolveStreamSpeed() const
{
	const FVector Tip = Stream->Source->GetComponentLocation();
	const FVector Direction = Stream->Source->GetForwardVector();
	const double Forward = FMath::Max(Direction.Size2D(), 0.1);
	const double Distance = FVector::Dist2D(Tip, WorkTarget);

	// 포물선이 Distance만큼 나아갔을 때 바닥 높이가 되는 속도
	const double Floor = GetOwner()->GetActorLocation().Z + Stream->Settings.FloorOffset;
	const double Drop = FMath::Max(Tip.Z - Floor + Distance * Direction.Z / Forward, 1.0);
	const double Speed = Distance / Forward * FMath::Sqrt(RootStreamGravity / (2.0 * Drop));
	return static_cast<float>(FMath::Clamp(Speed, RootStreamMinSpeed, RootStreamMaxSpeed));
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
