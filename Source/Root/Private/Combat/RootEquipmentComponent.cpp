#include "Combat/RootEquipmentComponent.h"

#include "Combat/RootCombatComponent.h"
#include "Combat/RootWeaponData.h"
#include "Combat/RootWeaponTrail.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ReferenceSkeleton.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerBody.h"
#include "Player/RootViewComponent.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RootFieldOpenSpeed = 7.0f;
	// 막의 무늬와 테두리는 면이 겹쳐 있어 바탕보다 진하게 보임
	constexpr float RootFieldOpacity = 0.16f;
	constexpr float RootArcOpacity = 0.4f;
	constexpr float RootEffectGlow = 1.6f;

	// 맞기 조금 전, 팔이 앞으로 나오는 순간부터 궤적을 보여 줌
	constexpr float RootArcLead = 0.12f;

	// 날의 궤적은 맞은 뒤 이만큼 더 그림
	constexpr float RootBladeFollow = 0.10f;

	// 1인칭에서는 궤적이 눈앞을 덮으므로 옅게 함
	constexpr float RootViewTrailScale = 0.35f;
	constexpr float RootBladeGlow = 2.6f;

	constexpr float RootHoldBlendInSpeed = 12.0f;
	constexpr float RootHoldBlendOutSpeed = 5.0f;

	const FName RootOpacityParameter(TEXT("Opacity"));
}

URootEquipmentComponent::URootEquipmentComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> CutterFinder(TEXT("/Game/Root/Art/Props/SM_PlasmaCutter.SM_PlasmaCutter"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ShieldFinder(TEXT("/Game/Root/Art/Props/SM_EMShield.SM_EMShield"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> ArcFinder(TEXT("/Game/Root/Art/Props/SM_CutterArc.SM_CutterArc"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> FieldFinder(TEXT("/Game/Root/Art/Props/SM_ShieldField.SM_ShieldField"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EquipmentFinder(TEXT("/Game/Root/Art/Props/M_Facility2.M_Facility2"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> EffectFinder(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	CutterMesh = CutterFinder.Object;
	ShieldMesh = ShieldFinder.Object;
	ArcMesh = ArcFinder.Object;
	FieldMesh = FieldFinder.Object;
	EquipmentMaterial = EquipmentFinder.Object;
	EffectMaterial = EffectFinder.Object;
}

void URootEquipmentComponent::BeginPlay()
{
	Super::BeginPlay();

	if (USkeletalMeshComponent* Body = RootPlayerBody::FindVisible(*CastChecked<ACharacter>(GetOwner())))
	{
		Cutter = AttachToForearm(*Body, CutterMesh, TEXT("r"), false, 0.75f, CutterOffset, CutterScale);
		CreateHeldMesh(*Body);
		Shield = AttachToForearm(*Body, ShieldMesh, TEXT("l"), true, 0.5f, ShieldOffset, ShieldScale);
	}

	Arc = CreateEffect(ArcMesh, ArcMaterial);
	Field = CreateEffect(FieldMesh, FieldMaterial);
	Trail = NewObject<URootWeaponTrail>(GetOwner());
	Trail->SetupAttachment(GetOwner()->GetRootComponent());
	Trail->RegisterComponent();
	Field->SetRelativeLocation(FVector(70.0f, 0.0f, 0.0f));

	if (URootCombatComponent* Combat = GetOwner()->FindComponentByClass<URootCombatComponent>())
	{
		Combat->OnAttackStarted.AddUObject(this, &URootEquipmentComponent::HandleAttackStarted);
		Combat->OnGuardChanged.AddUObject(this, &URootEquipmentComponent::HandleGuardChanged);
	}

	// 무기를 먼저 고르고 나서 시작하기도 함
	if (Weapon)
	{
		ShowWeapon(Weapon);
	}
}

UStaticMeshComponent* URootEquipmentComponent::AttachToForearm(USkeletalMeshComponent& Body, UStaticMesh* Mesh, const TCHAR* Side,
	bool bFaceOutward, float AlongArm, float Offset, float Scale)
{
	const FName ArmBone(*FString::Printf(TEXT("lowerarm_%s"), Side));
	const FName HandBone(*FString::Printf(TEXT("hand_%s"), Side));
	const USkeletalMesh* BodyMesh = Body.GetSkeletalMeshAsset();
	if (!BodyMesh || !Mesh)
	{
		return nullptr;
	}

	const FReferenceSkeleton& Skeleton = BodyMesh->GetRefSkeleton();
	const int32 ArmIndex = Skeleton.FindBoneIndex(ArmBone);
	const int32 HandIndex = Skeleton.FindBoneIndex(HandBone);
	if (ArmIndex == INDEX_NONE || HandIndex == INDEX_NONE)
	{
		return nullptr;
	}

	// 뼈마다 축의 방향이 다르므로, 기본 자세의 팔꿈치와 손목 위치로 방향을 정함
	const FTransform ArmTransform = RootPlayerBody::GetReferenceTransform(Skeleton, ArmIndex);
	const FVector Elbow = ArmTransform.GetLocation();
	const FVector Wrist = RootPlayerBody::GetReferenceTransform(Skeleton, HandIndex).GetLocation();
	const FVector Along = (Wrist - Elbow).GetSafeNormal();
	const FVector Outward = FVector::VectorPlaneProject(FVector::UpVector, Along).GetSafeNormal();
	const FMatrix Rotation = bFaceOutward
		? FRotationMatrix::MakeFromXZ(Outward, Along)
		: FRotationMatrix::MakeFromXZ(Along, Outward);
	const FTransform Desired(Rotation.ToQuat(), FMath::Lerp(Elbow, Wrist, AlongArm) + Outward * Offset, FVector(Scale));

	UStaticMeshComponent* Component = CreateMesh(Mesh, &Body, ArmBone);
	Component->SetMaterial(0, EquipmentMaterial);
	Component->SetRelativeTransform(Desired.GetRelativeTransform(ArmTransform));
	return Component;
}

void URootEquipmentComponent::CreateHeldMesh(USkeletalMeshComponent& Body)
{
	const FName HandBone(TEXT("hand_r"));
	const USkeletalMesh* BodyMesh = Body.GetSkeletalMeshAsset();
	const int32 HandIndex = BodyMesh ? BodyMesh->GetRefSkeleton().FindBoneIndex(HandBone) : INDEX_NONE;
	const int32 ArmIndex = BodyMesh ? BodyMesh->GetRefSkeleton().FindBoneIndex(TEXT("lowerarm_r")) : INDEX_NONE;
	if (HandIndex == INDEX_NONE || ArmIndex == INDEX_NONE)
	{
		return;
	}

	HandReference = RootPlayerBody::GetReferenceTransform(BodyMesh->GetRefSkeleton(), HandIndex);
	const FVector Wrist = HandReference.GetLocation();
	const FVector Elbow = RootPlayerBody::GetReferenceTransform(BodyMesh->GetRefSkeleton(), ArmIndex).GetLocation();
	const FVector Forward = Body.GetComponentTransform().InverseTransformVectorNoScale(GetOwner()->GetActorForwardVector());
	GripAlong = (Wrist - Elbow).GetSafeNormal();
	GripForward = FVector::VectorPlaneProject(Forward, GripAlong).GetSafeNormal();

	// 몸의 가운데가 원점이므로 손목에서 원점을 보는 쪽이 안쪽
	FVector Inward = FVector::CrossProduct(GripForward, GripAlong);
	if (FVector::DotProduct(Inward, FVector(Wrist.X, Wrist.Y, 0.0f)) > 0.0f)
	{
		Inward = -Inward;
	}
	GripLocation = Wrist + GripAlong * GripOffset.X + GripForward * GripOffset.Y + Inward * GripOffset.Z;

	Held = CreateMesh(nullptr, &Body, HandBone);
}

void URootEquipmentComponent::SetHoldAngle(float Angle)
{
	if (Held && Weapon)
	{
		Held->SetRelativeTransform(GetHoldTransform(Angle));
	}
}

const URootWeaponData* URootEquipmentComponent::GetVisibleWeapon() const
{
	const UStaticMeshComponent* Component = Weapon && Weapon->bHeldInHand ? Held.Get() : Cutter.Get();
	return Component && Component->GetVisibleFlag() && Component->GetStaticMesh() ? Weapon.Get() : nullptr;
}

FTransform URootEquipmentComponent::GetHoldTransform(float Angle) const
{
	float Sin = 0.0f;
	float Cos = 0.0f;
	FMath::SinCos(&Sin, &Cos, FMath::DegreesToRadians(Angle));
	const FVector Tip = GripAlong * Cos + GripForward * Sin;

	// 휘두르는 무기는 날(+X)이 바깥을, 총은 손잡이(-X)가 손바닥을 향함
	const FVector Edge = GripAlong * Sin - GripForward * Cos;
	const FTransform Desired(FRotationMatrix::MakeFromZX(Tip, Weapon && Weapon->ShotRange > 0.0f ? -Edge : Edge).ToQuat(), GripLocation);
	return Desired.GetRelativeTransform(HandReference);
}

UStaticMeshComponent* URootEquipmentComponent::CreateMesh(UStaticMesh* Mesh, USceneComponent* Parent, FName Socket)
{
	UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(GetOwner());
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetStaticMesh(Mesh);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetCanEverAffectNavigation(false);
	Component->SetupAttachment(Parent, Socket);
	Component->RegisterComponent();
	return Component;
}

UStaticMeshComponent* URootEquipmentComponent::CreateEffect(UStaticMesh* Mesh, TObjectPtr<UMaterialInstanceDynamic>& OutMaterial)
{
	UStaticMeshComponent* Component = CreateMesh(Mesh, GetOwner()->GetRootComponent(), NAME_None);
	Component->SetCastShadow(false);
	Component->SetVisibility(false);

	OutMaterial = Component->CreateDynamicMaterialInstance(0, EffectMaterial);
	if (OutMaterial)
	{
		OutMaterial->SetVectorParameterValue(TEXT("Color"), EffectColor);
		OutMaterial->SetScalarParameterValue(TEXT("Glow"), RootEffectGlow);
	}

	return Component;
}

void URootEquipmentComponent::ShowWeapon(const URootWeaponData* NewWeapon)
{
	Weapon = NewWeapon;
	SwingAlpha = 0.0f;
	SwingTimeLeft = 0.0f;

	const bool bHeld = Weapon && Weapon->bHeldInHand;
	if (Cutter)
	{
		Cutter->SetStaticMesh(Weapon && !bHeld ? Weapon->Mesh.Get() : nullptr);
	}
	if (Held)
	{
		Held->SetStaticMesh(bHeld ? Weapon->Mesh.Get() : nullptr);
		SetHoldAngle(bHeld ? Weapon->HoldAngle : 0.0f);
	}
	if (ArcMaterial)
	{
		ArcMaterial->SetVectorParameterValue(TEXT("Color"), Weapon ? Weapon->EffectColor : EffectColor);
	}
}

void URootEquipmentComponent::SetEquipmentVisible(bool bVisible)
{
	for (UStaticMeshComponent* Component : { Cutter.Get(), Held.Get(), Shield.Get() })
	{
		if (Component)
		{
			Component->SetVisibility(bVisible);
		}
	}
}

void URootEquipmentComponent::SetHeldVisible(bool bVisible)
{
	if (Held)
	{
		Held->SetVisibility(bVisible);
	}
}

void URootEquipmentComponent::HandleAttackStarted(const FRootAttackMotion& Motion)
{
	SwingTimeLeft = Motion.SwingTime;
	ArcTimeLeft = ArcDuration + FMath::Max(Motion.HitDelay - RootArcLead, 0.0f);
	StartTrail(Motion);
	SetComponentTickEnabled(true);
}

void URootEquipmentComponent::StartTrail(const FRootAttackMotion& Motion)
{
	if (!Held || !Weapon || !Weapon->bHeldInHand || Weapon->ShotRange > 0.0f || Weapon->ArcScale <= 0.0f)
	{
		return;
	}

	const ARootCharacter* Character = Cast<ARootCharacter>(GetOwner());
	const UStaticMeshComponent* Copy = Character && Character->IsFirstPerson() ? Character->GetView()->FindHandCopy(*Held) : nullptr;
	const float Delay = FMath::Max(Motion.HitDelay - RootArcLead, 0.0f);
	Trail->Follow(Copy ? *Copy : *Held, Weapon->EffectColor * (Copy ? RootBladeGlow * RootViewTrailScale : RootBladeGlow), Delay, Motion.HitDelay + RootBladeFollow - Delay);
}

void URootEquipmentComponent::HandleGuardChanged(bool bGuarding)
{
	bFieldOpen = bGuarding;
	SetComponentTickEnabled(true);
}

void URootEquipmentComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	UpdateHold(DeltaTime);
	UpdateArc(DeltaTime);

	FieldAlpha = FMath::FInterpConstantTo(FieldAlpha, bFieldOpen ? 1.0f : 0.0f, DeltaTime, RootFieldOpenSpeed);
	Field->SetVisibility(FieldAlpha > 0.0f);
	Field->SetRelativeScale3D(FVector(FMath::Max(FieldAlpha, 0.01f)));
	if (FieldMaterial)
	{
		FieldMaterial->SetScalarParameterValue(RootOpacityParameter, RootFieldOpacity * FieldAlpha);
	}

	if (ArcTimeLeft <= 0.0f && SwingTimeLeft <= 0.0f && SwingAlpha <= 0.0f && FieldAlpha == (bFieldOpen ? 1.0f : 0.0f))
	{
		SetComponentTickEnabled(false);
	}
}

void URootEquipmentComponent::UpdateHold(float DeltaTime)
{
	SwingTimeLeft = FMath::Max(SwingTimeLeft - DeltaTime, 0.0f);
	const bool bSwinging = SwingTimeLeft > 0.0f;
	SwingAlpha = FMath::FInterpConstantTo(SwingAlpha, bSwinging ? 1.0f : 0.0f, DeltaTime,
		bSwinging ? RootHoldBlendInSpeed : RootHoldBlendOutSpeed);
	if (Weapon && Weapon->bHeldInHand)
	{
		SetHoldAngle(FMath::InterpEaseInOut(Weapon->HoldAngle, Weapon->AttackHoldAngle, SwingAlpha, 2.0f));
	}
}

void URootEquipmentComponent::UpdateArc(float DeltaTime)
{
	// 궤적은 오른쪽에서 왼쪽으로 쓸고 지나가며 옅어짐
	const float Scale = Weapon ? Weapon->ArcScale : 1.0f;
	ArcTimeLeft = FMath::Max(ArcTimeLeft - DeltaTime, 0.0f);
	const float Progress = FMath::Max(1.0f - ArcTimeLeft / ArcDuration, 0.0f);
	const bool bOnArm = !Weapon || !Weapon->bHeldInHand;
	Arc->SetVisibility(bOnArm && Scale > 0.0f && ArcTimeLeft > 0.0f && ArcTimeLeft <= ArcDuration);
	Arc->SetRelativeRotation(FRotator(0.0f, FMath::Lerp(55.0f, -55.0f, Progress), Weapon ? Weapon->ArcTilt : -18.0f));
	Arc->SetRelativeScale3D(FVector(FMath::Max(Scale, 0.01f)));
	if (ArcMaterial)
	{
		ArcMaterial->SetScalarParameterValue(RootOpacityParameter, RootArcOpacity * (1.0f - FMath::Square(Progress)));
	}
}
