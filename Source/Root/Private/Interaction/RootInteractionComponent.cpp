#include "Interaction/RootInteractionComponent.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "DrawDebugHelpers.h"
#include "Engine/Engine.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interaction/RootInteractable.h"
#include "TimerManager.h"

namespace
{
	// 이보다 가까우면 발밑으로 보고 방향을 따지지 않음
	constexpr float RootIgnoreFacingDistance = 60.0f;

	// 점수에서 거리가 차지하는 비중
	constexpr float RootDistanceWeight = 0.5f;

	constexpr int32 RootFocusDebugKey = 1001;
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

	AActor* NewFocus = FindBestTarget(Pawn);

	// 상호작용 UI를 만들기 전까지 쓰는 화면 표시
	if (const IRootInteractable* Interactable = Cast<IRootInteractable>(NewFocus))
	{
		if (GEngine)
		{
			GEngine->AddOnScreenDebugMessage(RootFocusDebugKey, FocusUpdateInterval * 2.0f, FColor::Cyan,
				FString::Printf(TEXT("[E] %s"), *Interactable->GetInteractionText(Pawn).ToString()));
		}

		FVector BoundsOrigin;
		FVector BoundsExtent;
		NewFocus->GetActorBounds(true, BoundsOrigin, BoundsExtent);
		DrawDebugBox(GetWorld(), BoundsOrigin, BoundsExtent, FColor::Cyan, false, FocusUpdateInterval * 1.5f);
	}

	if (FocusedActor.Get() != NewFocus)
	{
		FocusedActor = NewFocus;
		OnFocusChanged.Broadcast(NewFocus);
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
