#include "Interaction/RootInteractionComponent.h"

#include "Building/RootDoor.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/MeshComponent.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/HitResult.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interaction/RootInteractable.h"
#include "Leisure/RootSeat.h"
#include "Materials/MaterialInterface.h"
#include "Pet/RootPet.h"
#include "Player/RootCharacter.h"
#include "Player/RootViewComponent.h"
#include "TimerManager.h"

namespace
{
	// 이보다 가까우면 발밑으로 보고 방향을 따지지 않음
	constexpr float RootIgnoreFacingDistance = 60.0f;

	// 점수에서 거리가 차지하는 비중
	constexpr float RootDistanceWeight = 0.5f;

	// 문이나 의자를 똑바로 보고 있다고 치는 최소 내적. 좌우 약 25도
	constexpr float RootLookingDot = 0.9f;

	// 1인칭에서 눈높이에서 내려다보는 만큼 더 멀리 봄
	constexpr float RootAimedExtraReach = 40.0f;
	constexpr float RootAimedRadius = 14.0f;

	// 1인칭에서 점이 가리키는 것이 없을 때는 이만큼 정면에 있는 것만 고름. 좌우 약 45도
	constexpr float RootAimedMinDot = 0.7f;
}

URootInteractionComponent::URootInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootInteractionComponent::BeginPlay()
{
	Super::BeginPlay();

	GetWorld()->GetTimerManager().SetTimer(
		FocusTimerHandle, this, &URootInteractionComponent::UpdateFocus, FocusUpdateInterval, true);
}

void URootInteractionComponent::TryInteract()
{
	UpdateFocus();

	APawn* Pawn = Cast<APawn>(GetOwner());
	IRootInteractable* Interactable = Cast<IRootInteractable>(FocusedActor.Get());
	if (!Pawn || !Interactable)
	{
		return;
	}

	Interactable->Interact(Pawn);

	// 상호작용으로 대상이 사라졌을 수 있음
	UpdateFocus();
}

void URootInteractionComponent::UpdateFocus()
{
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (!Pawn || !Pawn->IsLocallyControlled())
	{
		return;
	}

	// 창이나 장면이 떠 있어 조작이 막힌 동안에는 안내와 강조도 감춤
	AActor* NewFocus = bSuspended || !Pawn->InputEnabled() ? nullptr : FindBestTarget(Pawn);

	if (FocusedActor.Get() != NewFocus)
	{
		SetOverlay(FocusedActor.Get(), nullptr);
		SetOverlay(NewFocus, HighlightMaterial);
		FocusedActor = NewFocus;
		OnFocusChanged.Broadcast(NewFocus);
	}
}

FText URootInteractionComponent::GetPromptText() const
{
	const IRootInteractable* Interactable = Cast<IRootInteractable>(FocusedActor.Get());
	return Interactable ? Interactable->GetInteractionText(Cast<APawn>(GetOwner())) : FText::GetEmpty();
}

void URootInteractionComponent::SetSuspended(bool bNewSuspended)
{
	bSuspended = bNewSuspended;
	UpdateFocus();
}

void URootInteractionComponent::SetOverlay(const AActor* Target, UMaterialInterface* Overlay)
{
	if (!Target)
	{
		return;
	}

	TInlineComponentArray<UMeshComponent*> MeshComponents(Target);
	for (UMeshComponent* MeshComponent : MeshComponents)
	{
		// 연기나 물방울 같은 입자는 강조하지 않음
		if (MeshComponent->IsA<URootEmitterComponent>())
		{
			continue;
		}

		MeshComponent->SetOverlayMaterial(Overlay);
	}
}

AActor* URootInteractionComponent::FindAimedTarget(const ARootCharacter& Character) const
{
	const FVector Eye = Character.GetView()->GetEyeLocation();
	const FVector End = Eye + Character.GetView()->GetEyeDirection() * (InteractionRadius + RootAimedExtraReach);
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootAimedTarget), false, &Character);

	// 작물이나 떨어진 아이템처럼 작은 것은 점에서 조금 벗어나도 고름
	for (const float Radius : { 0.0f, RootAimedRadius })
	{
		TArray<FHitResult> Hits;
		if (Radius > 0.0f)
		{
			GetWorld()->SweepMultiByChannel(Hits, Eye, End, FQuat::Identity, ECC_Visibility, FCollisionShape::MakeSphere(Radius), QueryParams);
		}
		else
		{
			GetWorld()->LineTraceMultiByChannel(Hits, Eye, End, ECC_Visibility, QueryParams);
		}
		for (const FHitResult& Hit : Hits)
		{
			const IRootInteractable* Interactable = Cast<IRootInteractable>(Hit.GetActor());
			if (Interactable && Interactable->CanInteract(&Character))
			{
				return Hit.GetActor();
			}
		}
	}
	return nullptr;
}

AActor* URootInteractionComponent::FindBestTarget(const APawn* Pawn) const
{
	const FVector Origin = Pawn->GetActorLocation();

	// 1인칭에서는 화면 가운데의 점이 가리키는 것이 먼저
	const ARootCharacter* Character = Cast<ARootCharacter>(Pawn);
	const bool bFirstPerson = Character && Character->IsFirstPerson();
	if (bFirstPerson)
	{
		if (AActor* Aimed = FindAimedTarget(*Character))
		{
			return Aimed;
		}
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootInteraction), false, Pawn);
	GetWorld()->OverlapMultiByChannel(Overlaps, Origin, FQuat::Identity, ECC_Visibility,
		FCollisionShape::MakeSphere(InteractionRadius), QueryParams);

	const FVector ViewDirection = FRotator(0.0f, Pawn->GetControlRotation().Yaw, 0.0f).Vector();

	AActor* BestActor = nullptr;
	float BestScore = -MAX_flt;
	AActor* FixedActor = nullptr;
	float FixedScore = -MAX_flt;

	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Candidate = Overlap.GetActor();
		const IRootInteractable* Interactable = Cast<IRootInteractable>(Candidate);
		if (!Interactable || !Interactable->CanInteract(Pawn))
		{
			continue;
		}

		const FVector ToCandidate = Candidate->GetActorLocation() - Origin;
		const float Distance = static_cast<float>(ToCandidate.Size2D());
		const float ViewDot = static_cast<float>(ViewDirection | ToCandidate.GetSafeNormal2D());
		const float FacingDot = Distance < RootIgnoreFacingDistance ? 1.0f : ViewDot;
		if (FacingDot < (bFirstPerson ? RootAimedMinDot : MinFacingDot))
		{
			continue;
		}

		const float Score = FacingDot - RootDistanceWeight * Distance / FMath::Max(InteractionRadius, 1.0f);
		if (Score > BestScore)
		{
			BestScore = Score;
			BestActor = Candidate;
		}
		if (ViewDot >= RootLookingDot && Score > FixedScore && (Candidate->IsA<ARootDoor>() || Candidate->IsA<ARootSeat>()))
		{
			FixedScore = Score;
			FixedActor = Candidate;
		}
	}

	// 펫은 발밑까지 따라와 점수가 높으므로, 문이나 의자를 보고 있으면 양보함
	return FixedActor && BestActor->IsA<ARootPet>() ? FixedActor : BestActor;
}
