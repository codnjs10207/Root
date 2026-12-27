#include "Player/RootPlayerBody.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/Character.h"
#include "ReferenceSkeleton.h"

namespace
{
	// 손목에서 손바닥 가운데까지
	constexpr float RootPalmDistance = 8.0f;
}

USkeletalMeshComponent* RootPlayerBody::FindVisible(const ACharacter& Character)
{
	TInlineComponentArray<USkeletalMeshComponent*> Bodies;
	Character.GetComponents(Bodies);
	for (USkeletalMeshComponent* Body : Bodies)
	{
		if (Body != Character.GetMesh() && Body->GetBoneIndex(TEXT("lowerarm_r")) != INDEX_NONE)
		{
			return Body;
		}
	}

	return Character.GetMesh();
}

FTransform RootPlayerBody::GetReferenceTransform(const FReferenceSkeleton& Skeleton, int32 BoneIndex)
{
	FTransform Result = FTransform::Identity;
	for (int32 Index = BoneIndex; Index != INDEX_NONE; Index = Skeleton.GetParentIndex(Index))
	{
		Result *= Skeleton.GetRefBonePose()[Index];
	}

	return Result;
}

FVector RootPlayerBody::GetPalmOffset(const USkeletalMeshComponent& Body)
{
	const USkeletalMesh* Mesh = Body.GetSkeletalMeshAsset();
	if (!Mesh)
	{
		return FVector::ZeroVector;
	}

	// 뼈의 축은 메시마다 다르므로 아래팔이 뻗은 쪽으로 구함
	const FReferenceSkeleton& Skeleton = Mesh->GetRefSkeleton();
	const FTransform Hand = GetReferenceTransform(Skeleton, Skeleton.FindBoneIndex(TEXT("hand_r")));
	const FTransform Forearm = GetReferenceTransform(Skeleton, Skeleton.FindBoneIndex(TEXT("lowerarm_r")));
	const FVector Direction = (Hand.GetLocation() - Forearm.GetLocation()).GetSafeNormal();
	return Hand.InverseTransformPosition(Hand.GetLocation() + Direction * RootPalmDistance);
}

RootPlayerBody::FHiddenItems RootPlayerBody::HideHeldItems(const USkeletalMeshComponent& Body)
{
	FHiddenItems Items;
	TArray<USceneComponent*> Children;
	Body.GetChildrenComponents(true, Children);
	for (USceneComponent* Child : Children)
	{
		// 머리와 등의 장식은 그대로 두고 팔에 붙은 것만 숨김
		const FString Socket = Child->GetAttachSocketName().ToString();
		UStaticMeshComponent* Item = Cast<UStaticMeshComponent>(Child);
		if (Item && Item->GetVisibleFlag() && (Socket.StartsWith(TEXT("hand_")) || Socket.StartsWith(TEXT("lowerarm_"))))
		{
			Item->SetVisibility(false, true);
			Items.Add(Item);
		}
	}
	return Items;
}

void RootPlayerBody::ShowHeldItems(FHiddenItems& Items)
{
	for (const TWeakObjectPtr<UPrimitiveComponent>& Item : Items)
	{
		if (Item.IsValid())
		{
			Item->SetVisibility(true, true);
		}
	}
	Items.Reset();
}
