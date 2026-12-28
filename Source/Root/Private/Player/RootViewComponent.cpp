#include "Player/RootViewComponent.h"

#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Building/RootBuildComponent.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Combat/RootCombatComponent.h"
#include "Combat/RootEquipmentComponent.h"
#include "Combat/RootWeaponData.h"
#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootUserSettings.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/HitResult.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "Leisure/RootSitComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerBody.h"
#include "Player/RootWorkMotionComponent.h"
#include "ReferenceSkeleton.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	// ERootHandClip의 순서. A_RootPlayer_First 뒤에 붙는 이름
	const TCHAR* const RootHandClipNames[] =
	{
		TEXT("Hold"), TEXT("Gun"), TEXT("Rest"), TEXT("Slash"), TEXT("Smash"), TEXT("Thrust"), TEXT("Shoot"), TEXT("Punch"),
		TEXT("Water"), TEXT("Plant"), TEXT("Harvest"), TEXT("PickUp"), TEXT("Treat"), TEXT("Drink"), TEXT("Guard"), TEXT("Arm")
	};
	static_assert(UE_ARRAY_COUNT(RootHandClipNames) == static_cast<int32>(ERootHandClip::Count));

	// 손동작은 모두 이 시각에 때리거나 손이 닿음
	constexpr float RootHandHitTime = 0.4f;

	// 몸의 메시 공간에서 두 눈 사이의 자리. 손동작을 이 자리에서 보며 만들었음 (view1/src/clips.py)
	const FVector RootEyeSpot(0.0, 5.0, 128.0);
	const FName RootEyeBone(TEXT("head"));

	// 고개를 숙이고 들 때 눈이 목을 중심으로 돌게 하는 거리
	constexpr double RootEyeForward = 8.0;

	// 카메라가 이보다 가까우면 머리 속이 보이므로 몸을 숨김
	constexpr float RootHeadClearance = 60.0f;

	// 3인칭에서 벽에 밀린 카메라가 이보다 가까우면 등의 태엽과 몸속이 보임. 다시 보이는 거리는 깜박이지 않게 조금 더 멂
	constexpr double RootBodyHideDistance = 85.0;
	constexpr double RootBodyShowDistance = 100.0;
	constexpr float RootSeatedEyeSpeed = 10.0f;
	constexpr float RootViewSwitchFadeTime = 0.35f;
	constexpr float RootOutsideDistance = 280.0f;
	constexpr float RootOutsideRadius = 12.0f;

	// 손동작이 바뀔 때 이어지는 시간
	constexpr float RootAttackBlendTime = 0.05f;
	constexpr float RootHandBlendTime = 0.16f;

	// 이보다 세워 드는 창은 1인칭에서 화면을 가리므로 앞으로 눕혀 들고 찌름
	constexpr float RootSpearHoldAngle = 120.0f;
	constexpr float RootSpearViewAngle = 20.0f;

	// 궤적이 이보다 기운 무기는 위에서 내리침
	constexpr float RootSmashTilt = -50.0f;

	constexpr float RootLowerSpeed = 8.0f;
	constexpr float RootRaiseSpeed = 5.0f;
	constexpr double RootLowerDistance = 38.0;
	constexpr double RootLowerPitch = 18.0;

	// 걸을 때 손이 흔들리는 폭(cm)과, 한 걸음의 길이
	constexpr double RootStepSway = 0.9;
	constexpr double RootStepBob = 0.7;
	constexpr double RootStepLength = 165.0;
	constexpr double RootViewWalkSpeed = 300.0;
	constexpr double RootBreathBob = 0.18;

	// 시점을 1초에 1도 돌릴 때마다 손이 늦게 따라오는 각도
	constexpr double RootSwayAmount = 0.006;
	constexpr double RootMaxSway = 3.5;
	constexpr float RootSwaySpeed = 9.0f;
	constexpr double RootFallScale = 0.006;
	constexpr double RootMaxFall = 4.0;

	bool IsHandItem(const USceneComponent& Component)
	{
		const FString Socket = Component.GetAttachSocketName().ToString();
		return Component.IsA<UStaticMeshComponent>() && !Component.IsA<URootEmitterComponent>()
			&& (Socket.StartsWith(TEXT("hand_")) || Socket.StartsWith(TEXT("lowerarm_")));
	}

	bool IsSpear(const URootWeaponData& Weapon)
	{
		return Weapon.bHeldInHand && Weapon.HoldAngle > RootSpearHoldAngle;
	}

	void MakeHandPart(UPrimitiveComponent& Part)
	{
		Part.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part.SetCanEverAffectNavigation(false);
		Part.SetOnlyOwnerSee(true);
		Part.SetCastShadow(false);
		Part.SetFirstPersonPrimitiveType(EFirstPersonPrimitiveType::FirstPerson);
	}
}

URootViewComponent::URootViewComponent()
{
	PrimaryComponentTick.bCanEverTick = true;

	for (const TCHAR* Name : RootHandClipNames)
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Characters/RootPlayer/A_RootPlayer_First%s.A_RootPlayer_First%s"), Name, Name);
		Clips.Add(ConstructorHelpers::FObjectFinderOptional<UAnimSequence>(*Path).Get());
	}
}

ARootCharacter& URootViewComponent::GetCharacter() const
{
	return *CastChecked<ARootCharacter>(GetOwner());
}

void URootViewComponent::BeginPlay()
{
	Super::BeginPlay();

	ARootCharacter& Character = GetCharacter();
	SpringArm = Character.FindComponentByClass<USpringArmComponent>();
	Camera = Character.FindComponentByClass<UCameraComponent>();
	Body = RootPlayerBody::FindVisible(Character);
	check(SpringArm && Camera && Body);
	DefaultLength = SpringArm->TargetArmLength;
	DefaultOffset = SpringArm->SocketOffset;
	bDefaultLag = SpringArm->bEnableCameraLag;
	DefaultTickOption = Body->VisibilityBasedAnimTickOption;

	CreateHands();
	Character.GetCombat()->OnAttackStarted.AddUObject(this, &URootViewComponent::HandleAttackStarted);
}

void URootViewComponent::CreateHands()
{
	USkeletalMesh* Mesh = Body->GetSkeletalMeshAsset();
	if (!Mesh || !Mesh->GetSkeleton())
	{
		return;
	}

	Hands = NewObject<UPoseableMeshComponent>(GetOwner());
	Hands->SetSkinnedAssetAndUpdate(Mesh);
	MakeHandPart(*Hands);
	Hands->SetForcedLOD(1);
	// 뼈를 직접 움직이므로 손이 화면에 있는데도 그리지 않는 일이 없게 넉넉히 잡음
	Hands->SetBoundsScale(3.0f);
	Hands->SetupAttachment(Camera);
	Hands->RegisterComponent();
	Hands->SetVisibility(false);

	// 어깨 아래의 뼈만 움직이고 나머지는 기준 자세 그대로 둠
	const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
	Hands->BoneSpaceTransforms = Skeleton.GetRefBonePose();
	const int32 Shoulders[] = { Skeleton.FindBoneIndex(TEXT("clavicle_l")), Skeleton.FindBoneIndex(TEXT("clavicle_r")) };
	for (int32 Bone = 0; Bone < Skeleton.GetNum(); ++Bone)
	{
		if (Skeleton.BoneIsChildOf(Bone, Shoulders[0]) || Skeleton.BoneIsChildOf(Bone, Shoulders[1]))
		{
			HandBones.Add(Bone);
			SkeletonBones.Add(Mesh->GetSkeleton()->GetSkeletonBoneIndexFromMeshBoneIndex(Mesh, Bone));
		}
	}

	// 눈이 머리 속에 있으므로 1인칭 몸에는 머리가 없음
	const int32 Neck = Skeleton.FindBoneIndex(TEXT("neck_01"));
	if (Neck != INDEX_NONE)
	{
		Hands->BoneSpaceTransforms[Neck].SetScale3D(FVector(UE_KINDA_SMALL_NUMBER));
	}

	Camera->SetEnableFirstPersonScale(true);
	Camera->SetFirstPersonScale(HandDepthScale);
}

void URootViewComponent::ChangeView(APlayerController& Player, AActor& Target, float Duration)
{
	const ARootCharacter* Character = Player.GetPawn<ARootCharacter>();
	if (Character && Character->GetView()->IsFirstPerson() && Player.PlayerCameraManager)
	{
		Player.SetViewTarget(&Target);
		Player.PlayerCameraManager->StartCameraFade(1.0f, 0.0f, RootViewSwitchFadeTime, FLinearColor::Black);
		return;
	}
	Player.SetViewTargetWithBlend(&Target, Duration, VTBlend_EaseInOut, 2.0f);
}

void URootViewComponent::Toggle()
{
	URootUserSettings& Settings = URootUserSettings::Get();
	Settings.bFirstPerson = !Settings.bFirstPerson;
	Settings.SaveSettings();
}

void URootViewComponent::ShowWholeBody(bool bShow)
{
	bWholeBody = bShow;
}

void URootViewComponent::SetCameraHeight(double Height)
{
	CameraHeight = Height;
	if (ViewAlpha <= 0.0f)
	{
		SpringArm->TargetOffset.Z = Height;
	}
}

FVector URootViewComponent::GetEyeLocation() const
{
	return Camera->GetComponentLocation();
}

FVector URootViewComponent::GetEyeDirection() const
{
	return GetCharacter().GetControlRotation().Vector();
}

FVector URootViewComponent::GetPointFromEye(const FVector& Offset) const
{
	return GetEyeLocation() + GetCharacter().GetControlRotation().RotateVector(Offset);
}

FVector URootViewComponent::FindOutsideLocation(const FRotator& Rotation) const
{
	const FVector Start = GetOwner()->GetActorLocation() + FindEyeOffset();
	const FVector End = Start - Rotation.Vector() * RootOutsideDistance;
	FHitResult Hit;
	const bool bBlocked = GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Camera,
		FCollisionShape::MakeSphere(RootOutsideRadius), FCollisionQueryParams(SCENE_QUERY_STAT(RootOutside), false, GetOwner()));
	return bBlocked ? Hit.Location : End;
}

void URootViewComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (!GetCharacter().IsLocallyControlled())
	{
		return;
	}

	AttackTime += DeltaTime;
	UpdateView(DeltaTime);
	if (bHandsShown && Hands)
	{
		UpdateHands(DeltaTime);
	}
}

void URootViewComponent::SetFirstPerson(bool bNewFirstPerson)
{
	bFirstPerson = bNewFirstPerson;

	// 1인칭에서는 보는 쪽으로 몸이 돌아감 (ARootCharacter::FaceRotation)
	GetCharacter().GetCharacterMovement()->bOrientRotationToMovement = !bFirstPerson;
	SpringArm->bEnableCameraLag = !bFirstPerson && bDefaultLag;
	if (bFirstPerson)
	{
		EyeOffset = FindEyeOffset();
	}
}

void URootViewComponent::UpdateView(float DeltaTime)
{
	// 설정 창에서 바꾼 것도 여기서 반영
	const bool bWanted = URootUserSettings::Get().bFirstPerson && !bWholeBody;
	if (bWanted != bFirstPerson)
	{
		SetFirstPerson(bWanted);
	}

	// 3인칭으로 있는 동안에는 대화 카메라가 거리를 바꾸므로 건드리지 않음
	const float TargetAlpha = bFirstPerson ? 1.0f : 0.0f;
	const bool bMoving = ViewAlpha != TargetAlpha;
	if (!bMoving && !bFirstPerson)
	{
		bStarted = true;
		const double Distance = FVector::Distance(Camera->GetComponentLocation(), SpringArm->GetComponentLocation() + SpringArm->TargetOffset);
		const bool bTooClose = Distance < (bBodyHidden ? RootBodyShowDistance : RootBodyHideDistance);
		if (bTooClose != bBodyHidden)
		{
			HideBody(bTooClose);
		}
		return;
	}

	// 처음 시작할 때는 고른 시점에서 바로 시작함
	ViewAlpha = bStarted ? FMath::FInterpConstantTo(ViewAlpha, TargetAlpha, DeltaTime, 1.0f / BlendTime) : TargetAlpha;
	bStarted = true;

	if (GetCharacter().GetSitting()->IsSitting())
	{
		EyeOffset = FMath::VInterpTo(EyeOffset, FindEyeOffset(), DeltaTime, RootSeatedEyeSpeed);
	}
	else
	{
		EyeOffset = FindEyeOffset();
	}

	const float Alpha = FMath::SmoothStep(0.0f, 1.0f, ViewAlpha);
	SpringArm->TargetArmLength = FMath::Lerp(DefaultLength, 0.0f, Alpha);
	SpringArm->SocketOffset = FMath::Lerp(DefaultOffset, FVector(RootEyeForward, 0.0, 0.0), Alpha);
	SpringArm->TargetOffset = FMath::Lerp(FVector(0.0, 0.0, CameraHeight), EyeOffset, Alpha);
	ShowHands(SpringArm->TargetArmLength < RootHeadClearance);
}

FVector URootViewComponent::FindEyeOffset() const
{
	const FVector Center = GetOwner()->GetActorLocation();
	const FTransform& BodyTransform = Body->GetComponentTransform();
	if (!GetCharacter().GetSitting()->IsSitting())
	{
		return FVector(0.0, 0.0, BodyTransform.TransformPosition(RootEyeSpot).Z - Center.Z);
	}

	// 앉으면 머리가 낮아지고 앞뒤로도 움직이므로 뼈를 따라감
	const FReferenceSkeleton& Skeleton = Body->GetSkeletalMeshAsset()->GetRefSkeleton();
	const FVector HeadRest = RootPlayerBody::GetReferenceTransform(Skeleton, Skeleton.FindBoneIndex(RootEyeBone)).GetLocation();
	const double AboveHead = (RootEyeSpot.Z - HeadRest.Z) * BodyTransform.GetScale3D().Z;
	return Body->GetSocketLocation(RootEyeBone) + FVector(0.0, 0.0, AboveHead) - Center;
}

void URootViewComponent::ShowHands(bool bShow)
{
	if (bShow == bHandsShown || !Hands)
	{
		return;
	}
	bHandsShown = bShow;
	HideBody(bShow);

	// 손은 화면 아래에서 올라옴
	Lowering = 1.0f;
	ShownClip = ERootHandClip::Count;
	LastView = GetCharacter().GetControlRotation();
	Hands->SetVisibility(bShow);
	if (!bShow)
	{
		for (const FRootHandItem& Item : Items)
		{
			ReturnEmitters(Item);
			Item.Copy->SetVisibility(false);
		}
	}
}

void URootViewComponent::HideBody(bool bHide)
{
	bBodyHidden = bHide;

	// 화면에 그리지 않는 동안에도 그림자와 앉은 머리의 높이가 동작을 따라가게 함
	Body->VisibilityBasedAnimTickOption = bHide ? EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones : DefaultTickOption;

	TArray<USceneComponent*> Parts;
	Body->GetChildrenComponents(true, Parts);
	Parts.Add(Body);
	for (USceneComponent* Part : Parts)
	{
		if (UPrimitiveComponent* Primitive = Cast<UPrimitiveComponent>(Part))
		{
			Primitive->SetOwnerNoSee(bHide);
			// 꺼 둔 물건의 그림자까지 나타나지 않게, 보이던 것만 그림자를 남김
			Primitive->SetCastHiddenShadow(bHide && Primitive->GetVisibleFlag());
		}
	}
}

void URootViewComponent::HandleAttackStarted(const FRootAttackMotion& Motion)
{
	AttackTime = 0.0f;
	AttackHitDelay = Motion.HitDelay;
	AttackDuration = FMath::Max(Motion.SwingTime, Motion.HitDelay + 0.05f);
	++AttackCount;
}

void URootViewComponent::UpdateHands(float DeltaTime)
{
	// 거울에서 고른 색은 원래 몸의 머티리얼에 있음
	for (int32 Index = 0; Index < Body->GetNumMaterials(); ++Index)
	{
		if (Hands->GetMaterial(Index) != Body->GetMaterial(Index))
		{
			Hands->SetMaterial(Index, Body->GetMaterial(Index));
		}
	}

	UpdateWeapon(DeltaTime);
	UpdateSway(DeltaTime);
	ApplyPose(DeltaTime);
	SyncItems();
}

void URootViewComponent::UpdateWeapon(float DeltaTime)
{
	const ARootCharacter& Character = GetCharacter();
	const URootSitComponent* Sitting = Character.GetSitting();
	const bool bWorking = Character.GetWorkMotion()->GetProgress(RootHandHitTime) >= 0.0f;
	const bool bAttacking = AttackTime < AttackDuration;

	// 차나 빵을 든 손에는 무기를 함께 들려 주지 않음
	const URootWeaponData* Weapon = Sitting->HasTreat() ? nullptr : Character.GetEquipment()->GetVisibleWeapon();
	if (bWorking || bAttacking)
	{
		ShownWeapon = Weapon;
	}

	// 앉아서 쉬거나, 집을 짓거나, 창을 보는 동안에는 손을 내림
	const bool bIdle = !Character.InputEnabled() || Character.GetBuild()->IsBuilding() || (Sitting->IsSitting() && !Sitting->HasTreat());
	const bool bLower = !bWorking && !bAttacking && (bIdle || ShownWeapon != Weapon);
	Lowering = FMath::FInterpConstantTo(Lowering, bLower ? 1.0f : 0.0f, DeltaTime, bLower ? RootLowerSpeed : RootRaiseSpeed);
	if (Lowering >= 1.0f)
	{
		ShownWeapon = Weapon;
	}
}

void URootViewComponent::UpdateSway(float DeltaTime)
{
	const ARootCharacter& Character = GetCharacter();
	const FRotator View = Character.GetControlRotation();
	const FRotator Turn = (View - LastView).GetNormalized();
	LastView = View;

	const double Scale = RootSwayAmount / FMath::Max(DeltaTime, UE_KINDA_SMALL_NUMBER);
	const FVector2D TargetSway(FMath::Clamp(-Turn.Yaw * Scale, -RootMaxSway, RootMaxSway),
		FMath::Clamp(-Turn.Pitch * Scale, -RootMaxSway, RootMaxSway));
	Sway = FMath::Vector2DInterpTo(Sway, TargetSway, DeltaTime, RootSwaySpeed);

	const UCharacterMovementComponent* Movement = Character.GetCharacterMovement();
	const double Speed = Movement->IsMovingOnGround() ? Character.GetVelocity().Size2D() : 0.0;
	StepPhase = FMath::Fmod(StepPhase + static_cast<float>(Speed * DeltaTime / RootStepLength * UE_PI), UE_TWO_PI);
	StepAlpha = FMath::FInterpTo(StepAlpha, static_cast<float>(FMath::Clamp(Speed / RootViewWalkSpeed, 0.0, 1.3)), DeltaTime, RootSwaySpeed);
	const double Fall = Movement->IsFalling() && !Character.GetSitting()->IsSitting() ? -Character.GetVelocity().Z * RootFallScale : 0.0;
	FallOffset = FMath::FInterpTo(FallOffset, static_cast<float>(FMath::Clamp(Fall, -RootMaxFall, RootMaxFall)), DeltaTime, RootSwaySpeed);

	// 눈이 카메라의 자리에 오도록 몸을 놓은 다음, 흔들리고 내려간 만큼 움직임. 메시는 +Y가 앞
	const FVector BodyScale = Body->GetComponentScale();
	const double Lowered = FMath::SmoothStep(0.0f, 1.0f, Lowering);
	const double Breath = FMath::Sin(GetWorld()->GetTimeSeconds() * 1.7) * RootBreathBob;
	const FVector Shift(0.0, FMath::Sin(StepPhase) * RootStepSway * StepAlpha,
		-FMath::Abs(FMath::Cos(StepPhase)) * RootStepBob * StepAlpha + Breath + FallOffset - Lowered * RootLowerDistance);
	const FRotator Tilt(Sway.Y - Lowered * RootLowerPitch, Sway.X, 0.0);
	const FTransform EyeToMesh(FRotator(0.0, -90.0, 0.0), FRotator(0.0, -90.0, 0.0).RotateVector(-RootEyeSpot * BodyScale), BodyScale);
	Hands->SetRelativeTransform(EyeToMesh * FTransform(Tilt, Shift));
}

ERootHandClip URootViewComponent::ChooseAttackClip() const
{
	if (!ShownWeapon)
	{
		return ERootHandClip::Punch;
	}
	if (ShownWeapon->ShotRange > 0.0f)
	{
		return ERootHandClip::Shoot;
	}
	if (IsSpear(*ShownWeapon))
	{
		return ERootHandClip::Thrust;
	}
	return ShownWeapon->ArcTilt < RootSmashTilt ? ERootHandClip::Smash : ERootHandClip::Slash;
}

ERootHandClip URootViewComponent::ChooseClip(float& OutTime) const
{
	const ARootCharacter& Character = GetCharacter();
	if (AttackTime < AttackDuration)
	{
		OutTime = AttackTime < AttackHitDelay ? AttackTime / AttackHitDelay * RootHandHitTime
			: FMath::GetMappedRangeValueClamped(FVector2f(AttackHitDelay, AttackDuration), FVector2f(RootHandHitTime, 1.0f), AttackTime);
		return ChooseAttackClip();
	}

	const URootWorkMotionComponent* WorkMotion = Character.GetWorkMotion();
	const float WorkTime = WorkMotion->GetProgress(RootHandHitTime);
	if (WorkTime >= 0.0f)
	{
		OutTime = WorkTime;
		switch (WorkMotion->GetCurrentMotion())
		{
		case ERootWorkMotion::Plant:
			return ERootHandClip::Plant;
		case ERootWorkMotion::Water:
			return ERootHandClip::Water;
		case ERootWorkMotion::Harvest:
			return ERootHandClip::Harvest;
		default:
			return ERootHandClip::PickUp;
		}
	}

	OutTime = 0.0f;
	const URootSitComponent* Sitting = Character.GetSitting();
	if (Sitting->HasTreat())
	{
		const float DrinkTime = Sitting->GetConsumeProgress();
		OutTime = FMath::Max(DrinkTime, 0.0f);
		return DrinkTime >= 0.0f ? ERootHandClip::Drink : ERootHandClip::Treat;
	}
	if (Character.GetCombat()->IsGuarding())
	{
		return ERootHandClip::Guard;
	}
	if (!ShownWeapon)
	{
		return ERootHandClip::Rest;
	}

	// 팔에 찬 커터는 손에 든 것보다 뒤에 있어 팔을 조금 더 내밀어야 보임
	if (!ShownWeapon->bHeldInHand)
	{
		return ERootHandClip::Arm;
	}
	return ShownWeapon->ShotRange > 0.0f || IsSpear(*ShownWeapon) ? ERootHandClip::Gun : ERootHandClip::Hold;
}

void URootViewComponent::SamplePose(ERootHandClip Clip, float Time, FHandPose& OutPose) const
{
	const UAnimSequence* Animation = Clips[static_cast<int32>(Clip)];
	const TArray<FTransform>& RestPose = Body->GetSkeletalMeshAsset()->GetRefSkeleton().GetRefBonePose();
	OutPose.Bones.SetNum(HandBones.Num());
	for (int32 Index = 0; Index < HandBones.Num(); ++Index)
	{
		OutPose.Bones[Index] = RestPose[HandBones[Index]];
		if (Animation && SkeletonBones[Index] != INDEX_NONE)
		{
			const FAnimExtractContext Context(static_cast<double>(Animation->GetPlayLength() * Time));
			Animation->GetBoneTransform(OutPose.Bones[Index], FSkeletonPoseBoneIndex(SkeletonBones[Index]), Context, false);
		}
	}
}

void URootViewComponent::ApplyPose(float DeltaTime)
{
	float Time = 0.0f;
	const ERootHandClip Clip = ChooseClip(Time);
	const bool bNewAttack = ShownAttack != AttackCount;
	if (Clip != ShownClip || bNewAttack)
	{
		// 처음 보일 때는 이어 갈 자세가 없음
		ClipBlend = ShownClip == ERootHandClip::Count ? 1.0f : 0.0f;
		ClipBlendTime = bNewAttack ? RootAttackBlendTime : RootHandBlendTime;
		PreviousPose = ShownPose;
		ShownClip = Clip;
		ShownAttack = AttackCount;
	}

	SamplePose(Clip, Time, ShownPose);
	ClipBlend = FMath::Min(ClipBlend + DeltaTime / ClipBlendTime, 1.0f);
	const float Alpha = FMath::SmoothStep(0.0f, 1.0f, ClipBlend);
	for (int32 Index = 0; Index < HandBones.Num(); ++Index)
	{
		if (Alpha < 1.0f && PreviousPose.Bones.IsValidIndex(Index))
		{
			FTransform Blended;
			Blended.Blend(PreviousPose.Bones[Index], ShownPose.Bones[Index], Alpha);
			ShownPose.Bones[Index] = Blended;
		}
		Hands->BoneSpaceTransforms[HandBones[Index]] = ShownPose.Bones[Index];
	}
	Hands->RefreshBoneTransforms();
}

const UStaticMeshComponent* URootViewComponent::FindHandCopy(const UStaticMeshComponent& Source) const
{
	const FRootHandItem* Item = Items.FindByPredicate([&Source](const FRootHandItem& Other) { return Other.Source.Get() == &Source; });
	return Item ? Item->Copy.Get() : nullptr;
}

void URootViewComponent::SyncItems()
{
	// 버린 찻잔처럼 없어진 물건을 치움
	for (int32 Index = Items.Num() - 1; Index >= 0; --Index)
	{
		if (!Items[Index].Source.IsValid())
		{
			Items[Index].Copy->DestroyComponent();
			Items.RemoveAt(Index);
		}
	}

	const UStaticMeshComponent* HeldWeapon = GetCharacter().GetEquipment()->GetHeldMesh();
	TArray<USceneComponent*> Children;
	Body->GetChildrenComponents(false, Children);
	for (USceneComponent* Child : Children)
	{
		if (!Child || !IsHandItem(*Child))
		{
			continue;
		}

		UStaticMeshComponent* Source = CastChecked<UStaticMeshComponent>(Child);
		FRootHandItem* Item = Items.FindByPredicate([Source](const FRootHandItem& Other) { return Other.Source.Get() == Source; });
		if (!Item)
		{
			Item = &Items.AddDefaulted_GetRef();
			Item->Source = Source;
			Item->Copy = NewObject<UStaticMeshComponent>(GetOwner());
			Item->Copy->SetMobility(EComponentMobility::Movable);
			MakeHandPart(*Item->Copy);
			Item->Copy->SetupAttachment(Hands, Source->GetAttachSocketName());
			Item->Copy->RegisterComponent();
		}
		// 1인칭으로 있는 동안 새로 들거나 내려놓은 것까지 맞춤
		Source->SetOwnerNoSee(true);
		Source->SetCastHiddenShadow(Source->GetVisibleFlag());
		SyncItem(*Item, Source == HeldWeapon);
	}
}

void URootViewComponent::SyncItem(FRootHandItem& Item, bool bWeapon) const
{
	const ARootCharacter& Character = GetCharacter();
	const UStaticMeshComponent& Source = *Item.Source;
	UStaticMeshComponent& Copy = *Item.Copy;

	// 무기를 바꾸는 동안에는 손이 다 내려갈 때까지 전의 무기를 그대로 들고 있음
	const bool bHandWeapon = bWeapon || Source.GetAttachSocketName() == TEXT("lowerarm_r");
	const bool bChangingWeapon = bHandWeapon && ShownWeapon != Character.GetEquipment()->GetVisibleWeapon();
	if (bChangingWeapon && !Character.GetSitting()->HasTreat())
	{
		return;
	}

	Copy.SetVisibility(Source.GetVisibleFlag() && !(bWeapon && !ShownWeapon));
	if (Copy.GetStaticMesh() != Source.GetStaticMesh())
	{
		Copy.EmptyOverrideMaterials();
		Copy.SetStaticMesh(Source.GetStaticMesh());
	}
	for (int32 Index = 0; Index < Source.GetNumMaterials(); ++Index)
	{
		if (Copy.GetMaterial(Index) != Source.GetMaterial(Index))
		{
			Copy.SetMaterial(Index, Source.GetMaterial(Index));
		}
	}

	if (bWeapon && ShownWeapon)
	{
		// 휘두르는 동안 무기를 눕히는 것은 3인칭 동작에 맞춘 것이라 쓰지 않음
		Copy.SetRelativeTransform(Character.GetEquipment()->GetHoldTransform(
			IsSpear(*ShownWeapon) ? RootSpearViewAngle : ShownWeapon->HoldAngle));
	}
	else if (Source.IsUsingAbsoluteRotation())
	{
		// 늘 똑바로 서 있는 윤활유통과 찻잔. 찻잔의 손잡이는 보는 쪽이 바뀌어도 오른손 쪽에 둠
		Copy.SetRelativeLocation(Source.GetRelativeLocation());
		Copy.SetUsingAbsoluteRotation(true);
		Copy.SetWorldRotation(&Source == Character.GetSitting()->GetHeldMesh()
			? FRotator(0.0, Character.GetControlRotation().Yaw + 90.0, 0.0) : Source.GetComponentRotation());
	}
	else
	{
		Copy.SetRelativeTransform(Source.GetRelativeTransform());
	}

	// 윤활유 줄기는 눈에 보이는 통의 주둥이에서 나오게 함. 줄기가 나오는 자리는 아무것도 없는 컴포넌트로 표시함
	const TArray<TObjectPtr<USceneComponent>> Children = Source.GetAttachChildren();
	for (USceneComponent* Child : Children)
	{
		URootEmitterComponent* Emitter = Cast<URootEmitterComponent>(Child);
		if (Emitter)
		{
			Emitter->SetOwnerNoSee(false);
		}
		if (Emitter || (Child && Child->GetClass() == USceneComponent::StaticClass()))
		{
			Child->AttachToComponent(&Copy, FAttachmentTransformRules::KeepRelativeTransform);
		}
	}
}

void URootViewComponent::ReturnEmitters(const FRootHandItem& Item) const
{
	const TArray<TObjectPtr<USceneComponent>> Children = Item.Copy->GetAttachChildren();
	for (USceneComponent* Child : Children)
	{
		if (Child && Item.Source.IsValid())
		{
			Child->AttachToComponent(Item.Source.Get(), FAttachmentTransformRules::KeepRelativeTransform);
		}
	}
}
