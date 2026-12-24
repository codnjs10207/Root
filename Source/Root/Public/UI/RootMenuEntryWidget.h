#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootMenuEntryWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UTexture2D;

// 메뉴의 한 줄. 이름과 설명을 보여 주고, 누르면 정해 둔 동작을 실행
UCLASS(Abstract)
class ROOT_API URootMenuEntryWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// Description이 비어 있으면 설명 줄을, Icon이 없으면 그림 자리를 숨김
	void SetEntry(const FText& Name, const FText& Detail, const FText& Description, UTexture2D* Icon, bool bAvailable,
		TFunction<void()> NewOnClicked);

protected:
	virtual void NativeOnInitialized() override;

	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UButton> EntryButton;

	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UTextBlock> DetailText;

	// 아이템 설명처럼 긴 글. 위젯에 없으면 설명을 표시하지 않음
	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> DescriptionText;

	// 글 왼쪽에 붙는 아이콘의 크기
	UPROPERTY(EditDefaultsOnly, Category = "Menu", meta = (ClampMin = "1"))
	float IconSize = 48.0f;

private:
	// 버튼 안의 글 왼쪽에 아이콘 자리를 끼워 넣음
	void CreateIconImage();

	UFUNCTION()
	void HandleClicked();

	UPROPERTY(Transient)
	TObjectPtr<UImage> IconImage;

	TFunction<void()> OnClicked;
};
