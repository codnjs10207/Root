#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootMinimapWidget.generated.h"

class ARootMapArea;
class UCanvasPanel;
class UImage;
class UTextBlock;
class UTexture2D;

// 화면 오른쪽 아래에서 플레이어 주변을 보여 주는 미니맵. 위쪽이 월드의 +X
UCLASS()
class ROOT_API URootMinimapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootMinimapWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void UpdateArea(const APawn& PlayerPawn);
	void UpdateMarkers(const APawn& PlayerPawn);
	UImage* GetMarker(int32 Index);

	UPROPERTY()
	TObjectPtr<UTexture2D> FrameTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> ArrowTexture;

	UPROPERTY(Transient)
	TObjectPtr<ARootMapArea> Area;

	UPROPERTY(Transient)
	TObjectPtr<UImage> MapImage;

	UPROPERTY(Transient)
	TObjectPtr<UImage> PlayerArrow;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> MarkerCanvas;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> Markers;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AreaText;
};
