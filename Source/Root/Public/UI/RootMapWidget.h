#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "RootMapWidget.generated.h"

class ARootMapArea;
class UCanvasPanel;
class UImage;
class UTextBlock;

// 플레이어가 있는 구역의 지도. 열려 있는 동안 표시를 계속 갱신
UCLASS(Abstract)
class ROOT_API URootMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 지도를 열 때 호출
	void Refresh();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	UPROPERTY(BlueprintReadOnly, Category = "Map", meta = (BindWidget))
	TObjectPtr<UTextBlock> AreaText;

	// 지도 배경. MapTexture가 없는 구역에서는 디자이너에서 정한 모습 그대로 표시
	UPROPERTY(BlueprintReadOnly, Category = "Map", meta = (BindWidget))
	TObjectPtr<UImage> MapImage;

	// 표시를 올리는 판. MapImage와 크기와 위치가 같아야 함
	UPROPERTY(BlueprintReadOnly, Category = "Map", meta = (BindWidget))
	TObjectPtr<UCanvasPanel> MapCanvas;

	UPROPERTY(EditDefaultsOnly, Category = "Map", meta = (ClampMin = "1"))
	int32 MarkerFontSize = 14;

	UPROPERTY(EditDefaultsOnly, Category = "Map")
	FLinearColor PlayerColor = FLinearColor(0.2f, 1.0f, 1.0f);

private:
	void UpdateMarkers();

	// Index번째 표시를 반환. 없으면 새로 만듦
	UTextBlock* GetMarkerText(int32 Index);
	UTextBlock* AddMarkerText();
	static void PlaceMarker(UTextBlock& MarkerText, const FVector2D& MapPosition);

	UPROPERTY(Transient)
	TObjectPtr<ARootMapArea> Area;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> MarkerTexts;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PlayerText;

	// 디자이너에서 정한 배경
	UPROPERTY(Transient)
	FSlateBrush DefaultBrush;
};
