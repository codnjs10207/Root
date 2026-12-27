#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootQuestTrackerWidget.generated.h"

class ARootGameState;
class UImage;
class UTextBlock;
class UTexture2D;
class UVerticalBox;
class UWidget;

// 화면 오른쪽 위의 퀘스트 표시. 진행 중인 퀘스트의 할 일과, 일지와 호감도 창을 여는 키를 보여 줌
UCLASS()
class ROOT_API URootQuestTrackerWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootQuestTrackerWidget(const FObjectInitializer& ObjectInitializer);

	// 퀘스트, 첫걸음 안내, 거신의 기억이 바뀔 때 호출
	void Refresh();

	// 설정에서 키를 바꿨을 때 호출
	void UpdateKeys();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// 할 일 한 줄. Goal이 0이면 세지 않는 일이라 숫자를 적지 않음
	struct FTask
	{
		FText Text;
		int32 Progress = 0;
		int32 Goal = 0;

		bool IsDone() const { return Goal > 0 && Progress >= Goal; }
	};

	const ARootGameState* GetRootGameState() const;

	// 보여 줄 일이 없으면 OutTasks가 비어 있음
	void FindTasks(const ARootGameState& RootGameState, FText& OutTitle, TArray<FTask>& OutTasks) const;
	void ShowTasks(const FText& Title, const TArray<FTask>& Tasks);
	UWidget& CreateTaskRow(const FTask& Task) const;

	// 그림과 오른쪽 아래의 키 이름
	UWidget& CreateShortcut(UTexture2D* Texture, TObjectPtr<UImage>& OutIcon, TObjectPtr<UTextBlock>& OutKeyText) const;
	void UpdateQuestMark();

	UPROPERTY()
	TObjectPtr<UTexture2D> QuestTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> NewQuestTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> BondTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> CheckTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> LineTexture;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> Plate;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TitleText;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> TaskRows;

	UPROPERTY(Transient)
	TObjectPtr<UImage> QuestMark;

	UPROPERTY(Transient)
	TObjectPtr<UImage> BondMark;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> QuestKeyText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> BondKeyText;

	// 지금 화면에 나온 일. 새로 끝낸 줄만 튀게 할 때 견줌
	TArray<FTask> ShownTasks;
	float QuestHopTime = 0.0f;
};
