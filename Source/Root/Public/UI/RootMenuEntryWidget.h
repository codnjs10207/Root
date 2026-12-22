#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootMenuEntryWidget.generated.h"

class UButton;
class UTextBlock;

// 메뉴의 한 줄. 이름과 설명을 보여 주고, 누르면 정해 둔 동작을 실행
UCLASS(Abstract)
class ROOT_API URootMenuEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetEntry(const FText& Name, const FText& Detail, bool bAvailable, TFunction<void()> NewOnClicked);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UButton> EntryButton;

	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UTextBlock> DetailText;

private:
	UFUNCTION()
	void HandleClicked();

	TFunction<void()> OnClicked;
};
