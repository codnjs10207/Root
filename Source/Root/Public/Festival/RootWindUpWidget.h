#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "RootWindUpWidget.generated.h"

class UImage;
class UTextBlock;

// 태엽 감기. 움직이는 바늘을 초록 칸에서 멈추는 일을 몇 번 되풀이함
UCLASS()
class ROOT_API URootWindUpWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 화면에 추가하기 전에 호출. OnFinished는 얼마나 잘 감았는지를 0~1로 받음
	void Setup(const FText& NewTitle, TFunction<void(float)> NewOnFinished);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	void StopNeedle();
	void StartTurn();

	// 바늘의 자리. 0이면 왼쪽 끝, 1이면 오른쪽 끝
	float GetNeedlePosition() const;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> HintText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Zone;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Needle;

	TFunction<void(float)> OnFinished;
	FText Title;
	float ZoneCenter = 0.5f;
	float SwingTime = 0.0f;
	float Total = 0.0f;
	int32 Turn = 0;

	// 멈춘 바늘을 보여 주는 동안 남은 시간. 0이면 바늘이 움직이는 중
	float PauseTime = 0.0f;
};
