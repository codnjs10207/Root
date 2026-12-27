#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootGuideWidget.generated.h"

class UBorder;
class UHorizontalBox;
class UImage;
class UTextBlock;
class UTexture2D;
class UVerticalBox;
class URootGuideComponent;
struct FRootGuideStep;

// URootGuideComponent의 할 일과 누를 키, 가야 할 방향을 화면 위에 보여 줌
// 조작 목록은 농사를 배우는 첫날에만 켜 두고, 조작 표시 키로 언제든지 켜고 끔
UCLASS()
class ROOT_API URootGuideWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootGuideWidget(const FObjectInitializer& ObjectInitializer);

	void ToggleControls();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	const URootGuideComponent* GetGuide() const;
	void ShowStep(const URootGuideComponent& Guide, const FRootGuideStep* NewStep);
	void UpdateTarget(const URootGuideComponent& Guide);

	// 조작 목록을 지금의 키로 채움
	void FillControls();
	void HandleKeysChanged();
	UBorder* AddPlate(const FAnchors& Anchors, const FVector2D& Alignment, const FVector2D& Position, UVerticalBox*& OutColumn);

	UPROPERTY(Transient)
	TObjectPtr<UBorder> StepPlate;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StepTitle;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StepKey;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> StepText;

	UPROPERTY(Transient)
	TObjectPtr<UHorizontalBox> TargetRow;

	UPROPERTY(Transient)
	TObjectPtr<UImage> TargetArrow;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> TargetText;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> ControlPlate;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> ControlColumn;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> ArrowTexture;

	// 지금 화면에 나온 단계. 모두 끝났으면 nullptr
	const FRootGuideStep* CurrentStep = nullptr;

	// 농사를 배우는 동안 켜 둔 조작 목록을 한 번만 끄기 위한 것
	bool bFarmControls = false;

	// 조작 목록을 켜 두었는지. 창이 열린 동안에는 켜 두었어도 숨음
	bool bShowControls = false;
};
