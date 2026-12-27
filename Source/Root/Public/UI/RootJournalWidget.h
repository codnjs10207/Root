#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootJournalWidget.generated.h"

class ARootGameState;
class UBorder;
class UImage;
class URootButton;
class URootCollectionWidget;
class URootErrandComponent;
class URootMemoryComponent;
class URootQuestComponent;
class URootQuestData;
class UScrollBox;
class USizeBox;
class UTextBlock;
class UTexture2D;
class UVerticalBox;
enum class ERootAchievementGroup : uint8;
struct FRootAchievement;
struct FRootCommission;

// 퀘스트, 의뢰, 도감, 도전과제를 창 위의 서류철 탭으로 나눠 보는 일지. 디자이너 없이 C++에서 모두 만듦
UCLASS()
class ROOT_API URootJournalWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootJournalWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

private:
	enum class ETab : uint8
	{
		Quest,
		Commission,
		Collection,
		Achievement,
		Count
	};

	void ShowTab(ETab NewTab);
	static FText GetTabName(ETab Tab);
	void ShowQuests();

	// 퀘스트 하나의 칸. 마치고 돌아갈 곳이 있으면 ReturnText를 적고 초록색 테두리를 두름
	void AddQuest(const URootQuestData& Quest, const FText& Tag, const FLinearColor& TagColor, const FText& ReturnText = FText::GetEmpty());

	// 제목을 누르면 펼쳐지고 접힘
	void AddCompletedQuests(const TArray<const URootQuestData*>& CompletedQuests);
	void UpdateCompletedQuests();
	UWidget& CreateObjective(const FText& Text, int32 Progress, int32 Goal) const;

	// 완료한 퀘스트나 숨은 이야기처럼 한마디만 적는 작은 칸
	UWidget& CreateRecord(const FText& Text, const FLinearColor& Color, bool bChecked = false) const;
	void AddGrid(const TArray<UWidget*>& Cells, int32 Columns);

	// 아직 못 본 것은 ???로 보여 줌
	void ShowSecrets(const URootQuestComponent& Quests);
	void ShowErrands(const URootErrandComponent& Errands);
	// 거신이 깨어난 뒤에만 보임. 아직 못 찾은 기억은 ???
	void ShowMemories(const URootMemoryComponent& Memories);
	void ShowCommissions();
	void AddCommission(const FRootCommission& Commission);
	void ShowCollection();
	void ShowAchievements();
	void ShowAchievementGroup(ERootAchievementGroup Group);

	// 이룬 것은 밝게, 아직인 것은 흐리게 보여 줌
	UWidget& CreateAchievement(const FRootAchievement& Achievement) const;

	// 의뢰를 처음 받은 뒤 한 번만 보이는 안내. 마지막 단계 다음에는 닫힘
	void ShowGuideStep(int32 Step);

	void AddHeader(const FText& Text);
	void AddText(const FText& Text, const FLinearColor& Color);
	void AddToPage(UWidget& Widget, float BottomPadding);

	ARootGameState* GetRootGameState() const;

	UPROPERTY()
	TObjectPtr<UTexture2D> LockTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> CheckTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> ArrowTexture;

	UPROPERTY(Transient)
	TObjectPtr<UImage> CompletedArrow;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> CompletedList;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DayText;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> TabButtons;

	// 고른 탭이 더 크므로 버튼마다 높이를 정하는 상자
	UPROPERTY(Transient)
	TArray<TObjectPtr<USizeBox>> TabBoxes;

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> Page;

	// 도감 탭을 처음 열 때 만듦
	UPROPERTY(Transient)
	TObjectPtr<URootCollectionWidget> CollectionWidget;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> GroupButtons;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> AchievementList;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> GuidePanel;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GuideText;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> GuideButton;

	// 도전과제 탭에서 고른 묶음. 처음에는 첫 번째 묶음
	ERootAchievementGroup AchievementGroup{};

	int32 GuideStep = 0;
	bool bCompletedOpen = false;
};
