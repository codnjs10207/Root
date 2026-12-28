#include "Combat/RootHitReaction.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/MeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Effect/RootEffect.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RootRimTime = 0.13f;
	constexpr float RootReactionTime = 0.7f;

	// 재질이 노출을 상쇄하므로 낮과 던전에서 같은 밝기로 보임. 너무 밝으면 온몸이 하얗게 덮임
	constexpr float RootRimGlow = 5.0f;

	// 가장 크게 밀리는 거리(cm), 기우는 각도, 눌리는 비율
	constexpr float RootPushDistance = 20.0f;
	constexpr float RootPushAngle = 20.0f;
	constexpr float RootPushSquash = 0.2f;

	// 밀려나는 데 걸리는 시간
	constexpr float RootPushRise = 0.035f;
}

URootHitReaction::URootHitReaction()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> RimFinder(TEXT("/Game/Root/Art/Effect/M_Fx_Rim.M_Fx_Rim"));
	RimMaterial = RimFinder.Object;
}

void URootHitReaction::Play(AActor& Target, const FVector& Direction, const FLinearColor& Color, float Strength)
{
	URootHitReaction* Reaction = Target.FindComponentByClass<URootHitReaction>();
	if (!Reaction)
	{
		Reaction = NewObject<URootHitReaction>(&Target);
		Reaction->RegisterComponent();
	}
	Reaction->Start(Direction, Color, Strength);
}

void URootHitReaction::Start(const FVector& Direction, const FLinearColor& Color, float NewStrength)
{
	const ACharacter* Character = Cast<ACharacter>(GetOwner());
	USkeletalMeshComponent* Mesh = Character ? Character->GetMesh() : nullptr;
	if (!Body && Mesh && Mesh->GetSkeletalMeshAsset())
	{
		Body = Mesh;
		BodyRest = Body->GetRelativeTransform();
	}

	PushDirection = Direction.GetSafeNormal2D(UE_SMALL_NUMBER, GetOwner()->GetActorForwardVector());
	Strength = NewStrength;
	ElapsedTime = 0.0f;

	if (!Rim)
	{
		Rim = UMaterialInstanceDynamic::Create(RimMaterial, this);
	}
	if (Rim)
	{
		Rim->SetVectorParameterValue(TEXT("Color"), Color);
		Rim->SetScalarParameterValue(TEXT("Glow"), RootRimGlow);
		TInlineComponentArray<UMeshComponent*> Meshes(GetOwner());
		for (UMeshComponent* Part : Meshes)
		{
			// 다른 색으로 물들어 있던 것은 그 색을 그대로 둠
			if (!Part->IsA<UInstancedStaticMeshComponent>() && !Part->GetOverlayMaterial())
			{
				Part->SetOverlayMaterial(Rim);
			}
		}
		bRimShown = true;
	}
	UpdateRim();
	SetComponentTickEnabled(true);
}

void URootHitReaction::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	ElapsedTime += DeltaTime * ARootEffect::GetVisualSpeed(*GetOwner());
	UpdateRim();
	UpdateBody();
	if (ElapsedTime >= RootReactionTime)
	{
		SetComponentTickEnabled(false);
	}
}

void URootHitReaction::UpdateRim()
{
	if (!bRimShown)
	{
		return;
	}
	if (ElapsedTime >= RootRimTime)
	{
		ClearRim();
		return;
	}
	Rim->SetScalarParameterValue(TEXT("Opacity"), FMath::Pow(1.0f - ElapsedTime / RootRimTime, 1.3f));
}

void URootHitReaction::ClearRim()
{
	bRimShown = false;
	TInlineComponentArray<UMeshComponent*> Meshes(GetOwner());
	for (UMeshComponent* Part : Meshes)
	{
		if (Part->GetOverlayMaterial() == Rim)
		{
			Part->SetOverlayMaterial(nullptr);
		}
	}
}

void URootHitReaction::UpdateBody()
{
	if (!Body)
	{
		return;
	}
	if (ElapsedTime >= RootReactionTime)
	{
		Body->SetRelativeTransform(BodyRest);
		return;
	}

	// 빠르게 밀렸다가 흔들리며 돌아옴
	const float Rise = FMath::Min(ElapsedTime / RootPushRise, 1.0f) * Strength;
	const float Push = Rise * FMath::Exp(-ElapsedTime * 7.0f);
	const float Wobble = Rise * FMath::Exp(-ElapsedTime * 6.0f) * FMath::Cos(ElapsedTime * 15.0f);
	const float Squash = 1.0f - RootPushSquash * Rise * FMath::Exp(-ElapsedTime * 9.0f) * FMath::Cos(ElapsedTime * 22.0f);

	// 몸은 돌아서 있을 수 있으므로 밀리는 쪽을 액터 기준으로 바꿈. 눌린 만큼 옆으로 퍼짐
	const FVector Local = GetOwner()->GetActorTransform().InverseTransformVectorNoScale(PushDirection);
	const FQuat Tilt(FVector::CrossProduct(FVector::UpVector, Local).GetSafeNormal(), FMath::DegreesToRadians(RootPushAngle * Wobble));
	const float Widen = 1.0f / FMath::Sqrt(Squash);
	Body->SetRelativeTransform(FTransform(Tilt * BodyRest.GetRotation(), BodyRest.GetLocation() + Local * (RootPushDistance * Push),
		BodyRest.GetScale3D() * FVector(Widen, Widen, Squash)));
}
