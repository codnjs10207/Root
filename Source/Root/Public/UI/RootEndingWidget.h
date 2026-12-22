#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootEndingWidget.generated.h"

class UButton;

// 모든 동력선을 복구했을 때의 엔딩 화면. 닫으면 제한 없이 계속 플레이
UCLASS(Abstract)
class ROOT_API URootEndingWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "Ending", meta = (BindWidget))
	TObjectPtr<UButton> ContinueButton;

private:
	UFUNCTION()
	void HandleContinueClicked();
};
