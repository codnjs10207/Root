#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootPhotoSkyWidget.generated.h"

class UHorizontalBox;
class UProgressBar;
class URootButton;
class URootWeatherData;
class USlider;
class UTextBlock;

// 사진 모드에서 날씨와 시각을 고르는 판. 고른 하늘은 사진에만 쓰이고 게임의 날씨와 시각은 그대로임
UCLASS()
class ROOT_API URootPhotoSkyWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 맑음이면 Weather가 nullptr
	TFunction<void(int32 Minute, URootWeatherData* Weather)> OnChanged;

protected:
	virtual void NativeOnInitialized() override;

private:
	// 아직 못 만난 비밀 날씨는 넣지 않음
	void FindWeathers();
	void AddRow(UHorizontalBox& Row, const FText& Name);
	UWidget* CreateWeatherRow();
	UWidget* CreateTimeRow();

	void SelectWeather(int32 Index);
	void SelectMinute(int32 NewMinute);

	// 게임의 지금 날씨와 시각으로 되돌림
	void SelectNow();
	void UpdateControls();
	void NotifyChanged();

	UFUNCTION()
	void HandleTimeChanged(float Value);

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootWeatherData>> Weathers;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> WeatherButtons;

	UPROPERTY(Transient)
	TObjectPtr<USlider> TimeSlider;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> TimeBar;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TimeText;

	int32 WeatherIndex = 0;
	int32 Minute = 0;
};
