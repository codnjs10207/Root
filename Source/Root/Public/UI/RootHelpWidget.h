#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootHelpWidget.generated.h"

class URootButton;
class UVerticalBox;

// 게임의 기능을 주제별로 설명하는 도움말. 설정 창의 도움말 탭에 들어감
UCLASS()
class ROOT_API URootHelpWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;

private:
	void ShowTopic(int32 TopicIndex);

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> TopicButtons;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Page;
};
