#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootTravelWidget.generated.h"

class UImage;
class UProgressBar;
class UTextBlock;
class UTexture2D;

// 하늘선으로 이동하는 동안의 화면. 로딩 바가 다 차면 어두워지고 OnArrived를 부름
UCLASS()
class ROOT_API URootTravelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootTravelWidget(const FObjectInitializer& ObjectInitializer);

	// 화면에 추가하기 전에 호출. IsReady가 true가 될 때까지는 바가 끝까지 차지 않음
	void Start(const FText& Destination, TFunction<bool()> InIsReady, TFunction<void()> InOnArrived);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	void ShowProgress(float Progress);

	UPROPERTY()
	TObjectPtr<UTexture2D> PictureTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> ShipTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PercentText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> Bar;

	// 로딩 바 위를 지나가는 하늘선
	UPROPERTY(Transient)
	TObjectPtr<UImage> Ship;

	// 다 도착하면 화면을 덮는 검은 판
	UPROPERTY(Transient)
	TObjectPtr<UImage> Curtain;

	TFunction<bool()> IsReady;
	TFunction<void()> OnArrived;
	float ElapsedTime = 0.0f;
	float CurtainTime = 0.0f;
	bool bFilled = false;
};
