#pragma once

#include "Building/RootFurniture.h"
#include "CoreMinimal.h"
#include "Interaction/RootInteractable.h"
#include "RootPhotoFrame.generated.h"

class UTexture2D;

// 집 안의 벽에 거는 액자. 찍은 사진을 골라 걸고 언제든 바꿀 수 있음
// 메시의 재질 칸 1이 사진 자리이고, 사진의 크기는 RootBuildableData의 PictureSize
UCLASS()
class ROOT_API ARootPhotoFrame : public ARootFurniture, public IRootInteractable
{
	GENERATED_BODY()

public:
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// 걸어 둔 사진의 번호를 저장함
	virtual int32 GetSavedStage() const override { return PhotoId; }
	virtual void RestoreSavedStage(int32 SavedStage) override { SetPhoto(SavedStage); }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	// INDEX_NONE이면 사진을 뺌
	void SetPhoto(int32 NewPhotoId);

	// nullptr이면 빈 종이를 보여 줌
	void ShowPicture(UTexture2D* Picture);
	void HandlePhotoDeleted(int32 DeletedPhotoId);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> PictureMaterial;

	int32 PhotoId = INDEX_NONE;
	FDelegateHandle DeletedHandle;
};
