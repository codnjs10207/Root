#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootSettingsWidget.generated.h"

class UProgressBar;
class URootButton;
class USlider;
class UTextBlock;
class UVerticalBox;
class UWidgetSwitcher;

// 소리, 화면, 조작, 게임, 도움말을 탭으로 나눈 설정 창. 디자이너 없이 C++에서 모두 만듦
UCLASS()
class ROOT_API URootSettingsWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 닫기를 눌렀을 때 할 일. 화면에 추가하기 전에 호출
	void SetOnClosed(TFunction<void()> NewOnClosed) { OnClosed = MoveTemp(NewOnClosed); }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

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

	UVerticalBox* AddTab(UVerticalBox& TabColumn, const FText& Name);
	void ShowTab(int32 TabIndex);

	void AddHeader(UVerticalBox& Column, const FText& Text);
	void AddNote(UVerticalBox& Column, const FText& Text);
	void AddKeyRow(UVerticalBox& Column, const FText& Key, const FText& Text);
	void AddSlider(UVerticalBox& Column, const FText& Name, TFunction<float()> GetValue, TFunction<void(float)> SetValue,
		TFunction<FText()> Describe);
	void AddVolume(UVerticalBox& Column, const FText& Name, float& Volume);
	void AddChoices(UVerticalBox& Column, const FText& Name, const TArray<FText>& Choices, TFunction<int32()> GetIndex,
		TFunction<void(int32)> OnChosen);
	void AddSwitch(UVerticalBox& Column, const FText& Name, bool& bValue);

	void CreateSoundTab(UVerticalBox& Column);
	void CreateScreenTab(UVerticalBox& Column);
	void CreateControlTab(UVerticalBox& Column);
	void CreateGameTab(UVerticalBox& Column);

	// 저장된 값을 화면에 옮김
	void Refresh();
	void RefreshSlider(const FSliderRow& Row) const;
	void ApplyVolume() const;

	UFUNCTION()
	void HandleSliderChanged(float Value);

	UPROPERTY(Transient)
	TObjectPtr<UWidgetSwitcher> Pages;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> TabButtons;

	// 위젯은 모두 WidgetTree가 가지고 있어 창이 있는 동안 사라지지 않음
	TArray<FSliderRow> SliderRows;
	TArray<FChoiceRow> ChoiceRows;

	TFunction<void()> OnClosed;
	bool bRefreshing = false;
};
