#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootTitleWidget.generated.h"

class UTexture2D;
class UVerticalBox;

// 게임을 켜면 처음 나오는 화면. 디자이너 없이 C++에서 모두 만듦
UCLASS()
class ROOT_API URootTitleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootTitleWidget(const FObjectInitializer& ObjectInitializer);

	// 0이면 저장이 없는 것. 화면에 추가하기 전에 호출
	void SetSavedDay(int32 NewSavedDay) { SavedDay = NewSavedDay; }

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;

private:
	void ShowMainMenu();

	// 저장이 있을 때 새로 시작하기 전에 한 번 더 물음
	void ShowRestartMenu();
	void OpenSettings();
	void AddMenuButton(const FText& Text, TFunction<void()> OnPressed);

	UPROPERTY()
	TObjectPtr<UTexture2D> LogoTexture;

	// 왼쪽이 어둡고 오른쪽으로 갈수록 투명해지는 그림
	UPROPERTY()
	TObjectPtr<UTexture2D> ShadeTexture;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Menu;

	int32 SavedDay = 0;
};
