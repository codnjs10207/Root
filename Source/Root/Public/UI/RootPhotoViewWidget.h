#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootPhotoViewWidget.generated.h"

class UImage;
class UTextBlock;

// 앨범에서 고른 사진을 화면 가득 보여 줌. 화살표 키로 넘기고, 아무 데나 누르거나 ESC로 닫음
UCLASS()
class ROOT_API URootPhotoViewWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowPhoto(int32 NewPhotoId);

	// 닫을 때 마지막으로 본 사진의 번호를 넘김
	TFunction<void(int32)> OnClosed;

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	// 1이면 더 예전 사진, -1이면 더 최근 사진
	void Step(int32 Count);
	void Close();

	UPROPERTY(Transient)
	TObjectPtr<UImage> Picture;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DateText;

	int32 PhotoId = INDEX_NONE;
};
