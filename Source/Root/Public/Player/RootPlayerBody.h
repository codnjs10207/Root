#pragma once

#include "CoreMinimal.h"

class ACharacter;
class USkeletalMeshComponent;
struct FReferenceSkeleton;

// 주인공의 몸에 무기나 장식을 붙일 때 함께 쓰는 함수
namespace RootPlayerBody
{
	// 숨긴 마네킹이 아니라 그 자세를 따라 하는 눈에 보이는 몸을 찾음
	ROOT_API USkeletalMeshComponent* FindVisible(const ACharacter& Character);

	// 기본 자세에서 뼈의 위치와 방향을 메시 기준으로 구함
	ROOT_API FTransform GetReferenceTransform(const FReferenceSkeleton& Skeleton, int32 BoneIndex);

	// 오른손 손바닥 가운데의 위치. hand_r 뼈를 기준으로 잼
	ROOT_API FVector GetPalmOffset(const USkeletalMeshComponent& Body);
}
