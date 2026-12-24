#include "Combat/RootEquipmentComponent.h"

#include "Combat/RootCombatComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "ReferenceSkeleton.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RootFieldOpenSpeed = 7.0f;
	// 막의 무늬와 테두리는 면이 겹쳐 있어 바탕보다 진하게 보임
	constexpr float RootFieldOpacity = 0.16f;
	constexpr float RootArcOpacity = 0.9f;
	constexpr float RootEffectGlow = 1.6f;

	// 팔이 앞으로 나오는 순간부터 궤적을 보여 줌
	constexpr float RootArcDelay = 0.08f;

	const FName RootOpacityParameter(TEXT("Opacity"));

	// 기본 자세에서 뼈의 위치와 방향을 메시 기준으로 구함
	FTransform GetReferenceTransform(const FReferenceSkeleton& Skeleton, int32 BoneIndex)
	{
		FTransform Result = FTransform::Identity;
		for (int32 Index = BoneIndex; Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index))
		{
			Result *= Skeleton.GetRefBonePose()[Index];
		}

		return Result;
	}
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

	if (USkeletalMeshComponent* Body = FindVisibleBody())
	{
		AttachToForearm(*Body, CutterMesh, TEXT("r"), false, 0.75f, CutterOffset, CutterScale);
		AttachToForearm(*Body, ShieldMesh, TEXT("l"), true, 0.5f, ShieldOffset, ShieldScale);
	}

	Arc = CreateEffect(ArcMesh, ArcMaterial);
	Field = CreateEffect(FieldMesh, FieldMaterial);
	Field->SetRelativeLocation(FVector(70.0f, 0.0f, 0.0f));

	if (URootCombatComponent* Combat = GetOwner()->FindComponentByClass<URootCombatComponent>())
	{
		Combat->OnAttackStarted.AddUObject(this, &URootEquipmentComponent::HandleAttackStarted);
		Combat->OnGuardChanged.AddUObject(this, &URootEquipmentComponent::HandleGuardChanged);
	}
}

USkeletalMeshComponent* URootEquipmentComponent::FindVisibleBody() const
{
	const ACharacter* Character = CastChecked<ACharacter>(GetOwner());

	TInlineComponentArray<USkeletalMeshComponent*> Bodies;
	Character->GetComponents(Bodies);
	for (USkeletalMeshComponent* Body : Bodies)
	{
		if (Body != Character->GetMesh() && Body->GetBoneIndex(TEXT("lowerarm_r")) != INDEX_NONE)
		{
			return Body;
		}
	}

	return Character->GetMesh();
}

void URootEquipmentComponent::AttachToForearm(USkeletalMeshComponent& Body, UStaticMesh* Mesh, const TCHAR* Side,
	bool bFaceOutward, float AlongArm, float Offset, float Scale)
{
	const FName ArmBone(*FString::Printf(TEXT("lowerarm_%s"), Side));
	const FName HandBone(*FString::Printf(TEXT("hand_%s"), Side));
	const USkeletalMesh* BodyMesh = Body.GetSkeletalMeshAsset();
	if (!BodyMesh || !Mesh)
	{
		return;
	}

	const FReferenceSkeleton& Skeleton = BodyMesh->GetRefSkeleton();
	const int32 ArmIndex = Skeleton.FindBoneIndex(ArmBone);
	const int32 HandIndex = Skeleton.FindBoneIndex(HandBone);
	if (ArmIndex == INDEX_NONE || HandIndex == INDEX_NONE)
	{
		return;
	}

	// 뼈마다 축의 방향이 다르므로, 기본 자세의 팔꿈치와 손목 위치로 방향을 정함
	const FTransform ArmTransform = GetReferenceTransform(Skeleton, ArmIndex);
	const FVector Elbow = ArmTransform.GetLocation();
	const FVector Wrist = GetReferenceTransform(Skeleton, HandIndex).GetLocation();
	const FVector Along = (Wrist - Elbow).GetSafeNormal();
	const FVector Outward = FVector::VectorPlaneProject(FVector::UpVector, Along).GetSafeNormal();
	const FMatrix Rotation = bFaceOutward
		? FRotationMatrix::MakeFromXZ(Outward, Along)
		: FRotationMatrix::MakeFromXZ(Along, Outward);
	const FTransform Desired(Rotation.ToQuat(), FMath::Lerp(Elbow, Wrist, AlongArm) + Outward * Offset, FVector(Scale));

	UStaticMeshComponent* Component = CreateMesh(Mesh, &Body, ArmBone);
	Component->SetMaterial(0, EquipmentMaterial);
	Component->SetRelativeTransform(Desired.GetRelativeTransform(ArmTransform));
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

void URootEquipmentComponent::HandleAttackStarted()
{
	ArcTimeLeft = ArcDuration + RootArcDelay;
	SetComponentTickEnabled(true);
}

void URootEquipmentComponent::HandleGuardChanged(bool bGuarding)
{
	bFieldOpen = bGuarding;
	SetComponentTickEnabled(true);
}

void URootEquipmentComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	// 궤적은 오른쪽에서 왼쪽으로 쓸고 지나가며 옅어짐
	ArcTimeLeft = FMath::Max(ArcTimeLeft - DeltaTime, 0.0f);
	const float ArcProgress = FMath::Max(1.0f - ArcTimeLeft / ArcDuration, 0.0f);
	Arc->SetVisibility(ArcTimeLeft > 0.0f && ArcTimeLeft <= ArcDuration);
	Arc->SetRelativeRotation(FRotator(0.0f, FMath::Lerp(55.0f, -55.0f, ArcProgress), -18.0f));
	if (ArcMaterial)
	{
		ArcMaterial->SetScalarParameterValue(RootOpacityParameter, RootArcOpacity * (1.0f - FMath::Square(ArcProgress)));
	}

	FieldAlpha = FMath::FInterpConstantTo(FieldAlpha, bFieldOpen ? 1.0f : 0.0f, DeltaTime, RootFieldOpenSpeed);
	Field->SetVisibility(FieldAlpha > 0.0f);
	Field->SetRelativeScale3D(FVector(FMath::Max(FieldAlpha, 0.01f)));
	if (FieldMaterial)
	{
		FieldMaterial->SetScalarParameterValue(RootOpacityParameter, RootFieldOpacity * FieldAlpha);
	}

	if (ArcTimeLeft <= 0.0f && FieldAlpha == (bFieldOpen ? 1.0f : 0.0f))
	{
		SetComponentTickEnabled(false);
	}
}
