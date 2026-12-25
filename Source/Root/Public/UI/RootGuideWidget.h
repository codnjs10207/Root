#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootGuideWidget.generated.h"

class UBorder;
class UTextBlock;
class UVerticalBox;

// 처음 하는 사람에게 할 일과 누를 키를 알려 줌. 첫날 밤을 보내면 할 일은 사라짐
// 조작 목록은 H 키로 언제든지 켜고 끔
UCLASS()
class ROOT_API URootGuideWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void ToggleControls();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	bool IsStepDone(int32 Step) const;
	void ShowStep(int32 NewStep);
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
	TObjectPtr<UBorder> ControlPlate;

	FVector StartLocation = FVector::ZeroVector;
	bool bHasStartLocation = false;

	// 모두 끝났으면 INDEX_NONE
	int32 CurrentStep = 0;
};
