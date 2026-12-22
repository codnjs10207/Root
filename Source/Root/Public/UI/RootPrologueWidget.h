#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootPrologueWidget.generated.h"

class UButton;
class UTextBlock;

// 새 게임을 시작할 때 한 번 보여 주는 이야기. 버튼을 누를 때마다 다음 장으로 넘어감
UCLASS(Abstract)
class ROOT_API URootPrologueWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootPrologueWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "Prologue", meta = (BindWidget))
	TObjectPtr<UTextBlock> StoryText;

	UPROPERTY(BlueprintReadOnly, Category = "Prologue", meta = (BindWidget))
	TObjectPtr<UButton> NextButton;

	UPROPERTY(EditDefaultsOnly, Category = "Prologue", meta = (MultiLine = "true"))
	TArray<FText> Pages;

private:
	// 남은 장이 없으면 창을 닫음
	void ShowPage(int32 NewPageIndex);

	UFUNCTION()
	void HandleNextClicked();

	int32 PageIndex = 0;
};
