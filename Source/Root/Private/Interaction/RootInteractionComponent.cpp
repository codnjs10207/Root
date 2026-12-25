#include "Interaction/RootInteractionComponent.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Components/MeshComponent.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interaction/RootInteractable.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

namespace
{
	// 이보다 가까우면 발밑으로 보고 방향을 따지지 않음
	constexpr float RootIgnoreFacingDistance = 60.0f;

	// 점수에서 거리가 차지하는 비중
	constexpr float RootDistanceWeight = 0.5f;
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

AActor* URootInteractionComponent::FindBestTarget(const APawn* Pawn) const
{
	const FVector Origin = Pawn->GetActorLocation();

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootInteraction), false, Pawn);
	GetWorld()->OverlapMultiByChannel(Overlaps, Origin, FQuat::Identity, ECC_Visibility,
		FCollisionShape::MakeSphere(InteractionRadius), QueryParams);

	const FVector ViewDirection = FRotator(0.0f, Pawn->GetControlRotation().Yaw, 0.0f).Vector();

	AActor* BestActor = nullptr;
	float BestScore = -MAX_flt;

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
		const float FacingDot = Distance < RootIgnoreFacingDistance
			? 1.0f
			: static_cast<float>(ViewDirection | ToCandidate.GetSafeNormal2D());
		if (FacingDot < MinFacingDot)
		{
			continue;
		}

		const float Score = FacingDot - RootDistanceWeight * Distance / FMath::Max(InteractionRadius, 1.0f);
		if (Score > BestScore)
		{
			BestScore = Score;
			BestActor = Candidate;
		}
	}

	return BestActor;
}
