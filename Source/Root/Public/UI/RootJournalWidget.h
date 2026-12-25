#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootJournalWidget.generated.h"

class ARootGameState;
class UBorder;
class URootButton;
class UScrollBox;
class UTextBlock;
struct FRootCommission;

// 퀘스트와 의뢰를 탭으로 나눠 보는 일지. 디자이너 없이 C++에서 모두 만듦
UCLASS()
class ROOT_API URootJournalWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

private:
	enum class ETab : uint8
	{
		Quest,
		Commission,
		Count
	};

	void ShowTab(ETab NewTab);
	void ShowQuests();
	void ShowCommissions();
	void AddCommission(const FRootCommission& Commission);

	// 의뢰를 처음 받은 뒤 한 번만 보이는 안내. 마지막 단계 다음에는 닫힘
	void ShowGuideStep(int32 Step);

	void AddHeader(const FText& Text);
	void AddText(const FText& Text, const FLinearColor& Color);
	void AddToPage(UWidget& Widget, float BottomPadding);

	ARootGameState* GetRootGameState() const;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DayText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> TabButtons;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> Page;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> GuidePanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GuideText;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> GuideButton;

	int32 GuideStep = 0;
};
