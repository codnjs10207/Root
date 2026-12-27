#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootTitleWidget.generated.h"

class UImage;
class URootButton;
class UTextBlock;
class UTexture2D;
class UVerticalBox;

// 게임을 켜면 처음 나오는 화면. 디자이너 없이 C++에서 모두 만듦
UCLASS()
class ROOT_API URootTitleWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootTitleWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	// 마우스를 올리면 뒤에 크림색 붓 자국이 칠해지고 왼쪽에 태엽이 돎. 누르면 잠깐 청록색이 됨
	struct FMenuItem
	{
		TWeakObjectPtr<URootButton> Button;
		TWeakObjectPtr<UImage> Gear;
		TWeakObjectPtr<UImage> Brush;
		TWeakObjectPtr<UTextBlock> Label;
		float Highlight = 0.0f;
		float Press = 0.0f;
	};

	void ApplyHighlight(const FMenuItem& Item) const;
	void ClearMenu();
	void ShowMainMenu();
	void OpenSettings();

	// 세이브 목록을 열거나, 새 농장의 이름을 물음
	void OpenSaves(bool bNewGame);

	// 메뉴와 로고가 없는 곳을 누르면 그 자리의 이스터에그가 나옴
	UFUNCTION()
	void HandleSceneClicked();

	// 로고의 태엽은 많이 누르면 아무 낌새 없이 뒤로 날아가 구름 속으로 사라짐
	// 이 화면은 타이틀에 올 때마다 새로 만들어지므로 다시 오면 제자리에 있음
	UFUNCTION()
	void HandleLogoGearClicked();
	void UpdateLogoGear(float DeltaTime);

	void AddMenuButton(const FText& Text, TFunction<void()> OnPressed);

	UPROPERTY()
	TObjectPtr<UTexture2D> LogoTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> LogoGearTexture;

	// 왼쪽이 어둡고 오른쪽으로 갈수록 투명해지는 그림
	UPROPERTY()
	TObjectPtr<UTexture2D> ShadeTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> GearTexture;

	// 청록색 붓 자국 위에 놓는 크림색 태엽
	UPROPERTY()
	TObjectPtr<UTexture2D> LightGearTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> BrushTexture;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Menu;

	UPROPERTY(Transient)
	TObjectPtr<UImage> LogoGear;

	int32 LogoGearHits = 0;

	// 날아가기 시작한 뒤의 시간(초). 음수면 붙어 있음
	float LogoGearFlyAge = -1.0f;

	TArray<FMenuItem> MenuItems;

	// 누른 색이 보이도록 동작을 잠깐 뒤에 실행. 기다리는 동안에는 다른 메뉴를 받지 않음
	TFunction<void()> PendingAction;
	TWeakObjectPtr<URootButton> PendingButton;
	float PendingTime = 0.0f;
};
