#include "Player/RootPlayerBody.h"

#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "ReferenceSkeleton.h"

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
