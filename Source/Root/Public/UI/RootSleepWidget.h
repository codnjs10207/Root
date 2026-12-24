#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootSleepWidget.generated.h"

class UImage;
class UTextBlock;

// 수면 연출 화면. 위젯 블루프린트에 같은 이름의 위젯을 만들면 자동으로 연결됨
UCLASS(Abstract)
class ROOT_API URootSleepWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetDay(int32 Day);

	// Opacity: 화면 전체의 불투명도(0~1), ElapsedTime: 수면을 시작한 뒤 지난 시간(초)
	void UpdateTransition(float Opacity, float ElapsedTime);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "Sleep", meta = (BindWidget))
	TObjectPtr<UTextBlock> DayText;

	// 빠르게 도는 톱니바퀴 시계
	UPROPERTY(BlueprintReadOnly, Category = "Sleep", meta = (BindWidgetOptional))
	TObjectPtr<UImage> GearImage;

	UPROPERTY(EditDefaultsOnly, Category = "Sleep", meta = (Units = "deg"))
	float GearDegreesPerSecond = 360.0f;
};
