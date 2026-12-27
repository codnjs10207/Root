#pragma once

#include "CoreMinimal.h"
#include "Player/RootPlayerBody.h"
#include "UObject/Object.h"
#include "RootPhotoPoser.generated.h"

class ACharacter;
class UAnimSequenceBase;
class USkeletalMeshComponent;

struct FRootPhotoPose
{
	// A_RootPlayer_Photo와 T_UI_Pose 뒤에 붙는 에셋 이름
	const TCHAR* Asset;
	FText Name;
};

// 사진 모드에서 멈춰 있는 주인공에게 포즈를 시킴. 눈에 보이는 몸에만 자세를 입히므로 숨은 마네킹과 이동은 그대로임
UCLASS()
class ROOT_API URootPhotoPoser : public UObject
{
	GENERATED_BODY()

public:
	URootPhotoPoser();

	static const TArray<FRootPhotoPose>& GetPoses();

	// 처음 부르기 전에 한 번 호출
	void SetHero(const ACharacter& Hero);

	// GetPoses의 순서. INDEX_NONE이면 원래 자세로 돌아감
	void ShowPose(int32 PoseIndex);

private:
	// 게임이 멈춘 동안에는 몸이 스스로 자세를 새로 고치지 않음
	void RefreshBody() const;

	UPROPERTY()
	TArray<TObjectPtr<UAnimSequenceBase>> Animations;

	TWeakObjectPtr<USkeletalMeshComponent> Body;
	RootPlayerBody::FHiddenItems HiddenItems;
	int32 ShownPose = INDEX_NONE;
};
