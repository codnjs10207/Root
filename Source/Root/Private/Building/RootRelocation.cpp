#include "Building/RootRelocation.h"

#include "Building/RootBuilding.h"
#include "Building/RootBuildZone.h"
#include "Building/RootCabinInterior.h"
#include "Building/RootCommunicator.h"
#include "Components/MeshComponent.h"
#include "Components/SceneComponent.h"
#include "Dungeon/RootPortal.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Farming/RootFarmGrid.h"
#include "Farming/RootFarmTile.h"
#include "GameFramework/Pawn.h"
#include "Pet/RootPet.h"

namespace
{
	// 중심에서 이보다 멀리 뻗은 액터는 지형으로 보고 옮기지 않음
	constexpr double RootMaxRelocateExtent = 800.0;

	// 도착 지점이 이 안에 있으면 그 출입구 앞에 놓은 것으로 봄
	constexpr float RootPortalArrivalDistance = 500.0f;

	// 크기를 뺀 위치와 회전. 크기가 다른 액터끼리도 간격이 그대로 유지됨
	FTransform GetRigidTransform(const FTransform& Transform)
	{
		return FTransform(Transform.GetRotation(), Transform.GetLocation());
	}

	void MoveActor(AActor& Actor, const FTransform& NewTransform)
	{
		// 에디터에서 놓은 장식은 Static이라 게임 중에 옮기려면 먼저 바꿔야 함
		if (USceneComponent* RootComponent = Actor.GetRootComponent())
		{
			RootComponent->SetMobility(EComponentMobility::Movable);
			Actor.SetActorTransform(NewTransform, false, nullptr, ETeleportType::TeleportPhysics);
		}
	}
}

AActor* RootRelocation::GetWhole(AActor* Part)
{
	return Part && Part->IsA<ARootFarmTile>() && Part->GetOwner() ? Part->GetOwner() : Part;
}

bool RootRelocation::CanRelocate(const AActor& Target)
{
	if (Target.IsHidden() || !ARootBuildZone::AllowsBuildingAt(Target.GetWorld(), Target.GetActorLocation()))
	{
		return false;
	}

	if (Target.IsA<ARootBuilding>() || Target.IsA<ARootFarmGrid>() || Target.IsA<ARootPet>())
	{
		return true;
	}

	// 집의 벽과 통신기는 늘 제자리에 있음
	if (Target.IsA<ARootCabinInterior>() || Target.IsA<ARootCommunicator>())
	{
		return false;
	}

	if (Target.IsA<APawn>() || !Target.FindComponentByClass<UMeshComponent>())
	{
		return false;
	}

	FVector Origin;
	FVector Extent;
	Target.GetActorBounds(true, Origin, Extent);
	return Extent.GetMax() <= RootMaxRelocateExtent;
}

TArray<AActor*> RootRelocation::GetLinkedActors(const AActor& Target)
{
	TArray<AActor*> LinkedActors;
	for (AActor* Child : Target.Children)
	{
		if (Child)
		{
			LinkedActors.Add(Child);
		}
	}

	// 던전에서 돌아올 때도 옮긴 출입구 앞에 도착하게 함
	if (Target.IsA<ARootPortal>())
	{
		for (const ARootPortal* Portal : TActorRange<ARootPortal>(Target.GetWorld()))
		{
			AActor* Arrival = Portal->GetDestination();
			if (Portal != &Target && Arrival && Arrival->GetDistanceTo(&Target) <= RootPortalArrivalDistance)
			{
				LinkedActors.AddUnique(Arrival);
			}
		}
	}

	return LinkedActors;
}

FTransform RootRelocation::GetLinkedTransform(const AActor& Linked, const AActor& Target, const FTransform& NewTransform)
{
	const FTransform Offset = Linked.GetActorTransform().GetRelativeTransform(GetRigidTransform(Target.GetActorTransform()));
	return Offset * GetRigidTransform(NewTransform);
}

void RootRelocation::MoveTo(AActor& Target, const FTransform& NewTransform)
{
	// Target이 움직이면 간격을 잴 수 없으므로 자리를 모두 구한 뒤에 옮김
	const TArray<AActor*> LinkedActors = GetLinkedActors(Target);
	TArray<FTransform> LinkedTransforms;
	for (const AActor* Linked : LinkedActors)
	{
		LinkedTransforms.Add(GetLinkedTransform(*Linked, Target, NewTransform));
	}

	MoveActor(Target, NewTransform);
	for (int32 Index = 0; Index < LinkedActors.Num(); ++Index)
	{
		MoveActor(*LinkedActors[Index], LinkedTransforms[Index]);
	}
}
