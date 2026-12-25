#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootMapWidget.generated.h"

class ARootMapArea;
class UPanelWidget;
class URootButton;
class URootMapView;
class UTextBlock;
class UVerticalBox;

// M키 지도 창. 구역의 실제 모습 위에 표시를 찍고, 오른쪽에 표시 고르기와 자라는 작물을 보여 줌
UCLASS()
class ROOT_API URootMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetOnClosed(TFunction<void()> InOnClosed) { OnClosed = MoveTemp(InOnClosed); }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void CreateSide(UVerticalBox& Column);

	// 지도가 있는 구역마다 탭 하나. 지금 있는 구역이 맨 앞에 옴
	void CreateAreaTabs();
	void ShowArea(int32 AreaIndex);

	void RefreshSide();
	void RefreshCrops();

	UPROPERTY(Transient)
	TObjectPtr<UPanelWidget> TabRow;

	UPROPERTY(Transient)
	TObjectPtr<URootMapView> View;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AreaText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StatusText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> CropList;

	UPROPERTY(Transient)
	TArray<TObjectPtr<ARootMapArea>> Areas;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> AreaButtons;

	// ERootMapPinType 순서
	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> TypeButtons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> TypeCounts;

	TFunction<void()> OnClosed;
	float RefreshTime = 0.0f;
};
