#pragma once

#include "CoreMinimal.h"
#include "UObject/WeakObjectPtrTemplates.h"

class ACharacter;
class UPrimitiveComponent;
class USkeletalMeshComponent;
struct FReferenceSkeleton;

// 주인공의 몸에 무기나 장식을 붙일 때 함께 쓰는 함수
namespace RootPlayerBody
{
	using FHiddenItems = TArray<TWeakObjectPtr<UPrimitiveComponent>>;

	// 숨긴 마네킹이 아니라 그 자세를 따라 하는 눈에 보이는 몸을 찾음
	ROOT_API USkeletalMeshComponent* FindVisible(const ACharacter& Character);

	// 기본 자세에서 뼈의 위치와 방향을 메시 기준으로 구함
	ROOT_API FTransform GetReferenceTransform(const FReferenceSkeleton& Skeleton, int32 BoneIndex);

	// 오른손 손바닥 가운데의 위치. hand_r 뼈를 기준으로 잼
	ROOT_API FVector GetPalmOffset(const USkeletalMeshComponent& Body);

	// 자세가 잘 보이도록 손에 든 무기와 방패, 먹을 것을 숨김. 돌려준 목록을 ShowHeldItems에 넘기면 다시 보임
	ROOT_API FHiddenItems HideHeldItems(const USkeletalMeshComponent& Body);
	ROOT_API void ShowHeldItems(FHiddenItems& Items);
}
