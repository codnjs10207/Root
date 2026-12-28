#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Save/RootSaveSlots.h"
#include "RootSavesWidget.generated.h"

class ARootPlayerController;
class UEditableText;
class UHorizontalBox;
class URootButton;
class USizeBox;
class UTextBlock;
class UTexture2D;
class UVerticalBox;

// 타이틀에서 여는 세이브 창. 세이브를 골라 이어 하거나, 농장 이름을 짓고 새로 시작함
UCLASS()
class ROOT_API URootSavesWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootSavesWidget(const FObjectInitializer& ObjectInitializer);

	// 화면에 추가하기 전에 호출. 참이면 목록 대신 새 농장의 이름부터 물음
	void SetStartsNewGame(bool bNewStartsNewGame) { bStartsNewGame = bNewStartsNewGame; }
	void SetOnClosed(TFunction<void()> NewOnClosed) { OnClosed = MoveTemp(NewOnClosed); }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	// 마우스를 올린 세이브에만 "이어 하기"를 보여 줌
	struct FCard
	{
		TWeakObjectPtr<URootButton> Button;
		TWeakObjectPtr<UTextBlock> Hint;
	};

	void ShowList();
	void ShowNewGame();
	void ShowRename(const FRootSaveSummary& Save);
	void ShowDelete(const FRootSaveSummary& Save);

	// 창을 비우고 제목 줄을 만듦. OnBack은 ESC를 누르거나 돌아갈 때의 동작
	UHorizontalBox* StartPage(const FText& Title, float Width, TFunction<void()> OnBack);
	void AddCard(UVerticalBox& List, const FRootSaveSummary& Save, UTexture2D* Portrait);
	void AddNameField(const FString& Name, const FText& Note, TFunction<void(const FString&)> OnConfirm);

	// AddNameField 다음에 호출. 이름이 너무 길면 확인 버튼이 꺼짐
	void AddNameButtons(const FText& ConfirmText);
	void AddSkipIntroBox();
	void ToggleSkipIntro();
	UHorizontalBox* AddButtonLine();
	UTextBlock* AddNote(const FText& Text);
	void FocusLater(UWidget& Target);

	// 화면이 어두워지면 이 창을 치우고 게임을 시작
	void StartInDark(TFunction<void(ARootPlayerController&)> Start);
	void Close();

	TArray<UTexture2D*> TakePortraits(const TArray<FRootSaveSummary>& Saves) const;
	static FText DescribeRecord(const FRootSaveSummary& Save);

	UFUNCTION()
	void HandleNameChanged(const FText& Text);

	UFUNCTION()
	void HandleNameCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	void ConfirmName();
	bool IsNameTooLong() const;

	UPROPERTY()
	TObjectPtr<UTexture2D> CoinTexture;

	UPROPERTY(Transient)
	TObjectPtr<USizeBox> WindowBox;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Column;

	// 이름을 묻는 동안에만 있음
	UPROPERTY(Transient)
	TObjectPtr<UEditableText> NameField;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameNote;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> NameButton;

	// 새로 시작할 때에만 있음
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SkipIntroMark;

	TArray<FCard> Cards;
	TFunction<void()> OnClosed;
	TFunction<void()> BackAction;
	TFunction<void(const FString&)> NameAction;
	bool bStartsNewGame = false;
	bool bSkipIntro = false;
};
