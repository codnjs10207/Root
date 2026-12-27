#include "Photo/RootPhotoPoser.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Character.h"
#include "Player/RootPlayerBody.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPhotoPoser"

URootPhotoPoser::URootPhotoPoser()
{
	for (const FRootPhotoPose& Pose : GetPoses())
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Characters/RootPlayer/A_RootPlayer_Photo%s.A_RootPlayer_Photo%s"),
			Pose.Asset, Pose.Asset);
		Animations.Add(ConstructorHelpers::FObjectFinderOptional<UAnimSequenceBase>(*Path).Get());
	}
}

const TArray<FRootPhotoPose>& URootPhotoPoser::GetPoses()
{
	static const TArray<FRootPhotoPose> Poses =
	{
		{ TEXT("Wave"), LOCTEXT("Wave", "손 흔들기") },
		{ TEXT("Victory"), LOCTEXT("Victory", "브이") },
		{ TEXT("Cheer"), LOCTEXT("Cheer", "만세") },
		{ TEXT("Cheeks"), LOCTEXT("Cheeks", "꽃받침") },
		{ TEXT("ThumbsUp"), LOCTEXT("ThumbsUp", "엄지 척") },
		{ TEXT("HandsOnHips"), LOCTEXT("HandsOnHips", "허리에 손") },
		{ TEXT("Think"), LOCTEXT("Think", "생각하기") },
		{ TEXT("Jump"), LOCTEXT("Jump", "폴짝") },
		{ TEXT("Squat"), LOCTEXT("Squat", "쪼그려 앉기") },
		{ TEXT("Sit"), LOCTEXT("Sit", "다리 뻗고 앉기") },
		{ TEXT("Lie"), LOCTEXT("Lie", "엎드리기") }
	};
	return Poses;
}

void URootPhotoPoser::SetHero(const ACharacter& Hero)
{
	Body = RootPlayerBody::FindVisible(Hero);
}

void URootPhotoPoser::ShowPose(int32 PoseIndex)
{
	UAnimSequenceBase* Animation = Animations.IsValidIndex(PoseIndex) ? Animations[PoseIndex].Get() : nullptr;
	const int32 NewPose = Animation ? PoseIndex : INDEX_NONE;
	if (!Body.IsValid() || NewPose == ShownPose)
	{
		return;
	}

	if (ShownPose == INDEX_NONE)
	{
		HiddenItems = RootPlayerBody::HideHeldItems(*Body);
	}
	ShownPose = NewPose;
	if (Animation)
	{
		Body->PlayAnimation(Animation, false);
		Body->SetPosition(0.0f, false);
	}
	else
	{
		Body->SetAnimationMode(EAnimationMode::AnimationBlueprint);
		RootPlayerBody::ShowHeldItems(HiddenItems);
	}
	RefreshBody();
}

void URootPhotoPoser::RefreshBody() const
{
	Body->TickAnimation(0.0f, false);
	Body->RefreshBoneTransforms();
	Body->UpdateBounds();
	Body->MarkRenderTransformDirty();
	Body->MarkRenderDynamicDataDirty();
}

#undef LOCTEXT_NAMESPACE
