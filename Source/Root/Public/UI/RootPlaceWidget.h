#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootPlaceWidget.generated.h"

class UImage;
class UTextBlock;

// 새로운 장소에 도착하면 화면 위쪽에 서서히 나타났다 사라지는 이름
UCLASS()
class ROOT_API URootPlaceWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 다른 이름이 떠 있으면 그 이름이 사라진 뒤에 나타남
	void ShowPlace(const FText& PlaceName);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	UImage* CreateShape(const FVector2D& Size) const;
	void BeginShow(const FText& PlaceName);
	void ApplyAppearance();

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(Transient)
	TObjectPtr<UImage> LeftLine;

	UPROPERTY(Transient)
	TObjectPtr<UImage> RightLine;

	FText NextPlaceName;

	// 안 보이면 0, 다 나타나면 1
	float Appearance = 0.0f;

	// 다 나타난 뒤에 머무는 시간. 0이면 사라지는 중
	float HoldTimeLeft = 0.0f;
};
