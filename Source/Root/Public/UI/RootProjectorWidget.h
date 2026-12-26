#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "Resident/RootResidentData.h"
#include "RootProjectorWidget.generated.h"

class UImage;
class URootAffinityComponent;
class UScrollBox;
class UTextBlock;
struct FRootBond;

// 기억 영사기 창. 왼쪽에서 필름을 고르면 오른쪽의 화면에 그때의 이야기가 한 마디씩 나옴
UCLASS()
class ROOT_API URootProjectorWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	const URootAffinityComponent* GetAffinity() const;
	UWidget* CreateTitleRow();
	UWidget* CreateScreen();
	void ShowFilms();

	// 한 사람의 이야기를 목록에 더함. 본 이야기가 없으면 아무것도 넣지 않음
	void AddFilms(URootResidentData* Resident, const FRootBond* Bond);

	// 고른 대답과 그에 대한 말까지 그때 그대로 이어 붙임
	void Play(const FRootBond& Bond, int32 StoryIndex);
	static TArray<FRootTalkLine> MakeFilm(const FRootBond& Bond, int32 StoryIndex);
	void ShowLine();
	void Move(int32 Step);

	UPROPERTY(Transient)
	TObjectPtr<UScrollBox> FilmList;

	UPROPERTY(Transient)
	TObjectPtr<UImage> FaceImage;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StoryText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LineText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> CountText;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> ButtonRow;

	UPROPERTY(Transient)
	TObjectPtr<URootResidentData> Star;

	UPROPERTY(Transient)
	TArray<FRootTalkLine> Lines;

	int32 LineIndex = 0;
};
