#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "Resident/RootResidentData.h"
#include "RootDialogueWidget.generated.h"

class ARootPlayerState;
class ARootResident;
class ARootTitan;
class UBorder;
class UHorizontalBox;
class UImage;
class URootAffinityComponent;
class URootButton;
class URootItemGridWidget;
class URootItemTileWidget;
class UTextBlock;

// 주민과 마주 선 동안의 창. 아래에 말풍선과 얼굴이 있고, 선물할 때는 가방과 선물 칸으로 바뀜
UCLASS()
class ROOT_API URootDialogueWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 화면에 추가하기 전에 호출
	void SetResident(ARootResident* NewResident);

	// 주민 대신 거신의 얼굴을 보며 이야기함. 얼굴이 화면에 크게 보이므로 창에는 그림을 넣지 않음
	// 화면에 추가하기 전에 SetScene과 함께 호출
	void SetTitan(ARootTitan& NewTitan, URootResidentData& NewTitanData);

	// 정해진 말만 나누고 끝나는 장면. 화면에 추가하기 전에 호출하고, OnFinished에서 창을 닫음
	void SetScene(const TArray<FRootTalkLine>& NewLines, TFunction<void()> NewOnFinished);

	// 지금까지 고른 대답의 번호. 고른 순서
	const TArray<int32>& GetPickedChoices() const { return PickedChoices; }

	// E와 Enter. 다음 말로 넘기거나 선물을 건넴. 창을 닫아도 되면 false
	bool HandleInteractKey();
	void HandleConfirmKey();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;

private:
	enum class EMode : uint8
	{
		Menu,
		Lines,
		Gift
	};

	URootAffinityComponent* GetAffinity() const;
	ARootPlayerState* GetVisitor() const;
	URootResidentData* GetData() const;

	UWidget* CreateSpeech();
	UWidget* CreateGiftPanel();
	void SetMode(EMode NewMode);
	void ShowMenu();
	void StartLines(const TArray<FRootTalkLine>& NewLines);
	void ShowLine(const FRootTalkLine& Line);
	void NextLine();
	void Choose(int32 Choice);
	bool IsChoosing() const;
	void Close();

	void ShowGift();
	void PickGift(int32 SlotIndex);
	void ClearGift();
	void ConfirmGift();

	UPROPERTY(Transient)
	TObjectPtr<UWidget> SpeechPanel;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> SpeechWindow;

	UPROPERTY(Transient)
	TObjectPtr<UWidget> GiftPanel;

	UPROPERTY(Transient)
	TObjectPtr<UImage> FaceImage;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;

	// 고른 대답으로 호감도가 바뀌었을 때 이름 옆에 뜨는 글
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> MoodText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LineText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NextText;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> MenuRow;

	// 대답을 고르는 버튼. 고를 것이 있는 말에서만 보임
	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> ChoiceRow;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> GiftButton;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> GiftHintText;

	UPROPERTY(Transient)
	TObjectPtr<URootItemTileWidget> GiftTile;

	UPROPERTY(Transient)
	TObjectPtr<URootItemGridWidget> BagGrid;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> ConfirmButton;

	UPROPERTY(Transient)
	TObjectPtr<URootItemData> Gift;

	UPROPERTY(Transient)
	TObjectPtr<URootResidentData> TitanData;

	TWeakObjectPtr<ARootResident> Resident;
	TWeakObjectPtr<ARootTitan> Titan;
	TArray<FRootTalkLine> Lines;
	TArray<int32> PickedChoices;
	TFunction<void()> OnSceneFinished;
	int32 LineIndex = 0;
	EMode Mode = EMode::Menu;
	ERootFace CurrentFace = ERootFace::Normal;
};
