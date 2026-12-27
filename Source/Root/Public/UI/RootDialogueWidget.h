#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "Resident/RootResidentData.h"
#include "RootDialogueWidget.generated.h"

class ARootPlayerState;
class ARootResident;
class ARootTitan;
class UAudioComponent;
class UBorder;
class UHorizontalBox;
class UImage;
class URootAffinityComponent;
class URootButton;
class URootItemGridWidget;
class URootItemTileWidget;
class UTextBlock;
class UTexture2D;

// 주민과 마주 선 동안의 창. 아래에 말풍선과 얼굴이 있고, 선물할 때는 가방과 선물 칸으로 바뀜
UCLASS()
class ROOT_API URootDialogueWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootDialogueWidget(const FObjectInitializer& ObjectInitializer);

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

	// 점프 키와 스페이스바. 꾹 누르고 있으면(bRepeat) 버튼을 골라야 하는 말이 나올 때까지 계속 넘김
	void HandleSkipKey(bool bRepeat);

	// 정해진 장면의 마지막 말까지 넘겨서 끝남
	bool IsSceneOver() const { return OnSceneFinished && !Lines.IsValidIndex(LineIndex); }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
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

	// 찍는 중이면 끝까지 보여 주고, 다 찍혔으면 다음 말로 넘김. 고를 것이 있으면 버튼을 눌러야 넘어감
	void Advance();
	void Choose(int32 Choice);
	bool IsChoosing() const;

	// 글자를 하나씩 찍음. bVoice면 말소리를 함께 냄
	void StartTyping(const FText& Text, bool bVoice);
	void FinishTyping();
	void Speak(int32 LetterIndex);

	// 울리던 말소리를 바로 멈춤
	void StopVoice();
	bool IsTyping() const { return TypedCount < TypingLine.Len(); }
	void UpdateTyping(float DeltaTime);

	// 얼굴 위로 하트가 떠오름
	void ShowHearts(int32 Count);
	void UpdateHearts(float DeltaTime);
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

	UPROPERTY()
	TObjectPtr<UTexture2D> HeartTexture;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UImage>> HeartImages;

	// 음수면 떠오르지 않는 중
	float HeartTime = -1.0f;
	int32 HeartCount = 0;

	FText FullLine;

	// 찍는 도중에 낱말이 다음 줄로 넘어가지 않도록 줄을 미리 나눈 글
	FString TypingLine;
	int32 TypedCount = 0;

	// 다음 글자를 찍을 때까지 남은 시간
	float TypingDelay = 0.0f;

	// 지금 낱말에서 찍은 음절의 수
	int32 SyllableCount = 0;
	bool bTypingHangul = true;
	bool bTypingVoice = false;

	// 아직 울리고 있을 수 있는 말소리
	TArray<TWeakObjectPtr<UAudioComponent>> Voices;

	// 스페이스바로 마지막에 넘긴 시각
	double LastSkipTime = 0.0;

	TWeakObjectPtr<ARootResident> Resident;
	TWeakObjectPtr<ARootTitan> Titan;
	TArray<FRootTalkLine> Lines;
	TArray<int32> PickedChoices;
	TFunction<void()> OnSceneFinished;
	int32 LineIndex = 0;
	EMode Mode = EMode::Menu;
	ERootFace CurrentFace = ERootFace::Normal;
};
