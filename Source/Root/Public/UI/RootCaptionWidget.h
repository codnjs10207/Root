#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootCaptionWidget.generated.h"

class UTextBlock;

// 장면을 보는 동안 화면 아래에 나오는 한 줄 안내
UCLASS()
class ROOT_API URootCaptionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetCaption(const FText& Caption);

protected:
	virtual void NativeOnInitialized() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CaptionText;
};
