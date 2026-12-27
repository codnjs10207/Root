#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootStatusWidget.generated.h"

class UCanvasPanel;
class UHorizontalBox;
class UImage;
class UProgressBar;
class URootWeatherData;
class UTextBlock;
class UTexture2D;
class UWidget;

// 화면 왼쪽 위의 상태 표시. 해와 달이 도는 시계, 날짜, 날씨, 내구도, 배터리와 함께 다니는 펫을 보여 줌
UCLASS()
class ROOT_API URootStatusWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootStatusWidget(const FObjectInitializer& ObjectInitializer);

	// 맑은 날은 nullptr
	void SetWeather(const URootWeatherData* Weather);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void CreatePlate(UCanvasPanel& Canvas);
	void CreateClock(UCanvasPanel& Canvas);
	void CreatePets(UCanvasPanel& Canvas);

	// 그림이 앞에 붙은 막대 한 줄
	UWidget& CreateBar(UTexture2D* Icon, const FLinearColor& Color, TObjectPtr<UProgressBar>& OutBar) const;

	// 분이 바뀔 때만 고침
	void UpdateClock();
	void UpdateSky(float Minute, float Sunrise, float Sunset);
	void UpdateBars();
	void UpdatePets();

	UPROPERTY()
	TObjectPtr<UTexture2D> FrameTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> NightTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> DayTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> DuskTexture;

	// 해가 위, 달이 아래에 있는 그림. 시각에 맞춰 돌림
	UPROPERTY()
	TObjectPtr<UTexture2D> OrbitTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> LandTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> ClearTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> HealthTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> BatteryTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> PortraitTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> EmptyPortraitTexture;

	UPROPERTY(Transient)
	TObjectPtr<UImage> DaySky;

	UPROPERTY(Transient)
	TObjectPtr<UImage> DuskSky;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Orbit;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DayText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TimeText;

	UPROPERTY(Transient)
	TObjectPtr<UImage> WeatherIcon;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> WeatherText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> BatteryBar;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> PetRow;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> PetFrames;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> PetIcons;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UTextBlock>> PetNames;

	int32 ShownDay = 0;
	int32 ShownMinute = INDEX_NONE;
};
