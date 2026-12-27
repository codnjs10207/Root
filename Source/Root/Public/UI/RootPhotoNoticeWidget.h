#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootPhotoNoticeWidget.generated.h"

class UBorder;
class UImage;
class UTextBlock;
class UTexture2D;

// 사진을 찍으면 화면이 잠깐 번쩍이고 왼쪽 아래에 인화지 한 장이 나타남
UCLASS()
class ROOT_API URootPhotoNoticeWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowPhoto(UTexture2D& Photo);

	// 이어서 찍는 사진에 앞의 알림이 담기지 않게 바로 숨김
	void HideNow();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void ApplyTime();
	void HandleSaveFailed(int32 PhotoId);

	UPROPERTY(Transient)
	TObjectPtr<UImage> Flash;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> Card;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Picture;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NoteText;

	float ShownTime = 0.0f;
	FDelegateHandle SaveFailedHandle;
};
