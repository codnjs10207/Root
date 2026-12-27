#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootPetNameWidget.generated.h"

class ARootPet;
class UEditableText;
class UImage;
class URootButton;
class UTextBlock;
class UTexture2D;

// 펫의 이름을 짓는 창. 돌보기 메뉴에서 열거나, 알에서 갓 태어났을 때 뜸
UCLASS()
class ROOT_API URootPetNameWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// HUD의 작은 액자에도 들어가는 길이
	static constexpr int32 MaxNameLength = 12;

	URootPetNameWidget(const FObjectInitializer& ObjectInitializer);

	// 화면에 추가하기 전에 호출
	void SetPet(ARootPet& NewPet);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	UWidget& CreateNameField();

	// 이름칸 옆의 주사위. 누르면 굴러가며 이름칸을 채움
	UWidget& CreateDice();
	void RollName();

	void Confirm();
	void Close();
	bool IsNameTooLong() const;

	UFUNCTION()
	void HandleNameChanged(const FText& Text);

	UFUNCTION()
	void HandleNameCommitted(const FText& Text, ETextCommit::Type CommitMethod);

	UPROPERTY()
	TObjectPtr<UTexture2D> PortraitTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> DiceTexture;

	UPROPERTY(Transient)
	TObjectPtr<UImage> PetIcon;

	UPROPERTY(Transient)
	TObjectPtr<UImage> Dice;

	UPROPERTY(Transient)
	TObjectPtr<UEditableText> NameField;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> LengthNote;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> ConfirmButton;

	TWeakObjectPtr<ARootPet> Pet;
	float DiceTimeLeft = 0.0f;
};
