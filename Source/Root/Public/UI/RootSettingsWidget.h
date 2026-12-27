#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Core/RootKeys.h"
#include "GenericPlatform/GenericWindow.h"
#include "RootSettingsWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UImage;
class UProgressBar;
class URootButton;
class USlider;
class UTextBlock;
class UTexture2D;
class UVerticalBox;
class UWidgetSwitcher;

// 소리, 화면, 조작, 게임, 도움말을 탭으로 나눈 설정 창. 디자이너 없이 C++에서 모두 만듦
UCLASS()
class ROOT_API URootSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootSettingsWidget(const FObjectInitializer& ObjectInitializer);

	// 닫기를 눌렀을 때 할 일. 화면에 추가하기 전에 호출
	void SetOnClosed(TFunction<void()> NewOnClosed) { OnClosed = MoveTemp(NewOnClosed); }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	// 설정 값 하나를 0에서 1로 바꿔 다루는 슬라이더
	struct FSliderRow
	{
		USlider* Slider = nullptr;
		UProgressBar* Bar = nullptr;
		UTextBlock* ValueText = nullptr;
		TFunction<float()> GetValue;
		TFunction<void(float)> SetValue;
		TFunction<FText()> Describe;
	};

	// 여러 버튼 중 하나를 고르는 줄
	struct FChoiceRow
	{
		TArray<URootButton*> Buttons;
		TFunction<int32()> GetIndex;
	};

	// 누르면 켜지고 꺼지는 스위치
	struct FSwitchRow
	{
		UBorder* Track = nullptr;
		UImage* Knob = nullptr;
		UTextBlock* StateText = nullptr;
		bool* Value = nullptr;
	};

	// 커서를 올리면 밝아지고 아래에 설명이 나오는 줄
	struct FRowPanel
	{
		UBorder* Panel = nullptr;
		UImage* Mark = nullptr;
		FText Description;
	};

	struct FTabButton
	{
		URootButton* Button = nullptr;
		UImage* Icon = nullptr;
		UTextBlock* Label = nullptr;
	};

	UVerticalBox* AddTab(UVerticalBox& TabColumn, const FText& Name, UTexture2D* Icon, bool bScrolls);
	void ShowTab(int32 TabIndex);

	// 이름을 왼쪽에 둔 줄을 만듦. 조작할 것은 돌려받은 상자에 이어서 넣음
	UBorder* CreateRow(const FText& Name, const FText& Description, float Height, UHorizontalBox*& OutContent);
	UHorizontalBox* AddRow(UVerticalBox& Column, const FText& Name, const FText& Description);

	// 여러 칸을 담는 어두운 틀을 줄의 오른쪽에 놓음
	UHorizontalBox* AddTray(UHorizontalBox& Row);

	void AddHeader(UVerticalBox& Column, const FText& Text);

	// First부터 Last까지의 동작과 키를 한 줄에 두 개씩 놓음
	void AddKeys(UVerticalBox& Column, const FText& Name, ERootKey First, ERootKey Last);
	void AddSlider(UVerticalBox& Column, const FText& Name, const FText& Description, TFunction<float()> GetValue,
		TFunction<void(float)> SetValue, TFunction<FText()> Describe);
	void AddVolume(UVerticalBox& Column, const FText& Name, const FText& Description, float& Volume);
	void AddChoices(UVerticalBox& Column, const FText& Name, const FText& Description, const TArray<FText>& Choices,
		TFunction<int32()> GetIndex, TFunction<void(int32)> OnChosen);
	void AddSwitch(UVerticalBox& Column, const FText& Name, const FText& Description, bool& bValue);

	void CreateSoundTab(UVerticalBox& Column);
	void CreateScreenTab(UVerticalBox& Column);
	void CreateVideoRows(UVerticalBox& Column);
	void CreateControlTab(UVerticalBox& Column);
	void CreateGameTab(UVerticalBox& Column);

	// 저장된 값을 화면에 옮김
	void Refresh();
	void RefreshSlider(const FSliderRow& Row) const;
	void ApplyVolume() const;

	// 커서가 있는 줄을 밝히고 아래의 설명을 바꿈
	void UpdateHoveredRow();
	void SetHoveredRow(int32 RowIndex);

	// 지금 열린 탭의 값만 기본값으로 되돌림
	void ResetTab();

	// 고른 창 모드와 해상도는 적용을 눌러야 바뀌고, 유지를 누르지 않으면 잠시 뒤 되돌아감
	void SelectWindowMode(EWindowMode::Type WindowMode);
	void StepResolution(int32 Step);
	void ApplyVideo();
	void KeepVideo();
	void RevertVideo();
	void RefreshVideo();
	bool IsCheckingVideo() const { return VideoTimeLeft > 0.0f; }

	// 버튼을 누른 뒤 다음에 누르는 키나 마우스 버튼을 그 동작의 키로 정함
	void StartKeyChange(ERootKey Key);
	void FinishKeyChange(const FKey& NewKey);
	void CancelKeyChange();
	void RefreshKeys();
	bool IsChangingKey() const { return ChangingKey != ERootKey::Count; }

	UFUNCTION()
	void HandleSliderChanged(float Value);

	UPROPERTY(Transient)
	TObjectPtr<UWidgetSwitcher> Pages;

	UPROPERTY()
	TObjectPtr<UTexture2D> SoundIcon;

	UPROPERTY()
	TObjectPtr<UTexture2D> ScreenIcon;

	UPROPERTY()
	TObjectPtr<UTexture2D> ControlIcon;

	UPROPERTY()
	TObjectPtr<UTexture2D> GameIcon;

	UPROPERTY()
	TObjectPtr<UTexture2D> HelpIcon;

	// 제목 옆의 줄과 스위치의 불
	UPROPERTY()
	TObjectPtr<UTexture2D> DividerTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> LampOnTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> LampOffTexture;

	// 위젯은 모두 WidgetTree가 가지고 있어 창이 있는 동안 사라지지 않음
	TArray<FSliderRow> SliderRows;
	TArray<FChoiceRow> ChoiceRows;
	TArray<FSwitchRow> SwitchRows;
	TArray<FRowPanel> RowPanels;
	TArray<FTabButton> TabButtons;
	int32 HoveredRow = INDEX_NONE;

	// ERootKey의 순서
	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> KeyButtons;

	// 창 아래의 설명. 커서가 있는 줄이나 키를 바꾸는 방법을 알려 줌
	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> FootText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> ResolutionText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> VideoNote;

	// 적용하거나 유지할지 고를 때만 보이는 줄
	UPROPERTY(Transient)
	TObjectPtr<UBorder> VideoCheckRow;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> SmallerButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> LargerButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> ApplyVideoButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> KeepVideoButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> RevertVideoButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> ResetButton;

	TFunction<void()> OnClosed;
	bool bRefreshing = false;

	ERootKey ChangingKey = ERootKey::Count;

	// 고르고 아직 적용하지 않은 값
	EWindowMode::Type SelectedWindowMode = EWindowMode::WindowedFullscreen;
	FIntPoint SelectedResolution = FIntPoint::ZeroValue;

	// 적용하기 전의 값과, 되돌아가기까지 남은 시간(초)
	EWindowMode::Type PreviousWindowMode = EWindowMode::WindowedFullscreen;
	FIntPoint PreviousResolution = FIntPoint::ZeroValue;
	float VideoTimeLeft = 0.0f;
};
