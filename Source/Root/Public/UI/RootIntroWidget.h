#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootIntroWidget.generated.h"

class UImage;
class UOverlay;
class USizeBox;
class UTextBlock;
class UTexture2D;

// 인트로를 보는 동안의 화면. 위아래의 검은 띠, 아래 띠의 자막, 마지막의 제목 로고
UCLASS()
class ROOT_API URootIntroWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootIntroWidget(const FObjectInitializer& ObjectInitializer);

	void SetCaption(const FText& Caption);
	void SetCaptionOpacity(float Opacity);

	// 0이면 안 보이고 1이면 다 떠오름
	void SetLogo(float Progress);

	void SetSkipOpacity(float Opacity);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<USizeBox>> Bars;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CaptionText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SkipText;

	UPROPERTY(Transient)
	TObjectPtr<UOverlay> Logo;

	UPROPERTY(Transient)
	TObjectPtr<UImage> LogoGear;

	UPROPERTY()
	TObjectPtr<UTexture2D> LogoTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> LogoGearTexture;

	float BarHeight = -1.0f;
};
