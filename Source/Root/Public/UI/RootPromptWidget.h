#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootPromptWidget.generated.h"

class UImage;
class UProgressBar;
class URootButton;
class URootItemData;
class USlider;
class UTextBlock;
class UWidget;

// 다른 창 위에 겹쳐 뜨는 작은 창. 개수를 고르거나, 확인과 취소를 고름
UCLASS()
class ROOT_API URootPromptWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void Ask(const FText& Title, const FText& Detail, const FText& ConfirmLabel, TFunction<void()> OnConfirmed,
		TFunction<void()> OnCancelled = nullptr);

	// 확인만 누를 수 있는 안내
	void Notify(const FText& Title, const FText& Detail, const FText& ConfirmLabel, TFunction<void()> OnConfirmed);

	// 1부터 MaxAmount까지 고름. UnitPrice가 0이면 값을 보여 주지 않음
	void AskAmount(const URootItemData& Item, const FText& Title, int32 MaxAmount, int32 UnitPrice, const FText& ConfirmLabel,
		TFunction<void(int32)> OnConfirmed);

protected:
	virtual void NativeOnInitialized() override;

private:
	void Open(const FText& Title, const FText& ConfirmLabel);
	void SetAmount(int32 NewAmount);
	void Confirm();
	void Cancel();

	UFUNCTION()
	void HandleSliderChanged(float Value);

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> AmountText;

	UPROPERTY(Transient)
	TObjectPtr<UImage> ItemImage;

	UPROPERTY(Transient)
	TObjectPtr<USlider> AmountSlider;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> AmountBar;

	// 개수를 고를 때만 보이는 부분
	UPROPERTY(Transient)
	TObjectPtr<UWidget> AmountPanel;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> ConfirmButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> CancelButton;

	TFunction<void(int32)> ConfirmAction;
	TFunction<void()> CancelAction;
	int32 Amount = 1;
	int32 MaxAmount = 1;
	int32 UnitPrice = 0;
	bool bAskingAmount = false;
};
