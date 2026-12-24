#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootMenuWidget.generated.h"

class UButton;
class UPanelWidget;
class URootMenuEntryWidget;
class UTextBlock;
class UTexture2D;

// 상점, 펫, 건축 등이 함께 쓰는 목록 창. 내용은 여는 쪽에서 채움
UCLASS(Abstract)
class ROOT_API URootMenuWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	using FBuildContent = TFunction<void(URootMenuWidget&)>;

	// 화면에 추가하기 전에 호출. NewBuildContent는 항목을 누를 때마다 다시 불려 목록을 새로 채움
	void SetContent(const FText& NewTitle, FBuildContent NewBuildContent);

	// NewBuildContent 안에서만 호출
	void AddHeader(const FText& Text);
	void AddText(const FText& Text);
	void AddEntry(const FText& Name, const FText& Detail, bool bAvailable, TFunction<void()> OnClicked,
		const FText& Description = FText::GetEmpty(), UTexture2D* Icon = nullptr);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UTextBlock> TitleText;

	// 항목이 많아질 수 있으므로 Scroll Box 권장
	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UPanelWidget> EntryList;

	UPROPERTY(BlueprintReadOnly, Category = "Menu", meta = (BindWidget))
	TObjectPtr<UButton> CloseButton;

	UPROPERTY(EditDefaultsOnly, Category = "Menu")
	TSubclassOf<URootMenuEntryWidget> EntryWidgetClass;

	// 제목 아래에 붙는 설명 글씨의 크기
	UPROPERTY(EditDefaultsOnly, Category = "Menu", meta = (ClampMin = "1"))
	int32 TextFontSize = 16;

private:
	void Refresh();

	UFUNCTION()
	void HandleCloseClicked();

	FText MenuTitle;
	FBuildContent BuildContent;
};
