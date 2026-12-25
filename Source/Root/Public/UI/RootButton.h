#pragma once

#include "CoreMinimal.h"
#include "Components/Button.h"
#include "RootButton.generated.h"

class UTextBlock;
class UWidgetTree;

// 디자이너 없이 C++에서 만드는 창에 쓰는 버튼. 누르면 정해 둔 동작을 실행
UCLASS()
class ROOT_API URootButton : public UButton
{
	GENERATED_BODY()

public:
	static URootButton* Create(UWidgetTree& WidgetTree, const FText& Text, int32 FontSize, TFunction<void()> OnPressed);

	// 글자 대신 여러 위젯을 묶어 넣은 버튼
	static URootButton* CreateWithContent(UWidgetTree& WidgetTree, UWidget& Content, const FMargin& Padding, TFunction<void()> OnPressed);

	void SetText(const FText& Text);

	// 여러 개 중에 고른 버튼을 밝게 표시
	void SetSelected(bool bSelected);

private:
	UFUNCTION()
	void HandleClicked();

	// CreateWithContent로 만들었으면 nullptr
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> Label;

	TFunction<void()> Action;
};
