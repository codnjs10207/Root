#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "RootMailWidget.generated.h"

class UBorder;
class URootMailComponent;
class UScrollBox;
class UVerticalBox;

// 우체통 창. 왼쪽은 새것부터 늘어놓은 편지 목록, 오른쪽은 고른 편지의 내용
UCLASS()
class ROOT_API URootMailWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

private:
	URootMailComponent* GetMail() const;
	UWidget* CreateTitleRow();
	UWidget* CreateLetterRow(int32 Index);

	void RefreshList();
	void ShowLetter(int32 Index);
	void ShowEmptyPage();
	void AddGift(int32 Index);
	void TakeGift(int32 Index);

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> LetterList;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Page;

	int32 OpenIndex = INDEX_NONE;
	bool bGiftFailed = false;
};
