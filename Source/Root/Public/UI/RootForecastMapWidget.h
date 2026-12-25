#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Weather/RootForecast.h"
#include "RootForecastMapWidget.generated.h"

class UTexture2D;

// 거신이 내일까지 걸어갈 길을 계산하는 그림. 등고선 위에 길을 조금씩 그려 나감
UCLASS()
class ROOT_API URootForecastMapWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootForecastMapWidget(const FObjectInitializer& ObjectInitializer);

	// 등고선의 모양은 Seed로 정해져 같은 날에는 늘 같음
	void SetForecast(const FRootForecast& Today, const FRootForecast& Tomorrow, int32 Seed);

	// 머무는 날에 이름을 보여 줄 지역. 맑은 고원이면 nullptr
	void SetSettledRegion(URootWeatherData* Region) { SettledRegion = Region; }

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	UPROPERTY()
	TObjectPtr<UTexture2D> TitanTexture;

	UPROPERTY(Transient)
	TObjectPtr<URootWeatherData> SettledRegion;

	FRootForecast Forecast;
	float PreviousHeading = 0.0f;
	int32 ContourSeed = 0;

	// 그림을 연 뒤 지난 시간(초)
	float ElapsedTime = 0.0f;
};
