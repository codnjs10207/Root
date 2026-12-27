#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootAlbumWidget.generated.h"

enum class ERootPhotoSize : uint8;
class UImage;
class UOverlay;
class URootButton;
class URootPhotoViewWidget;
class UTextBlock;
class UTexture2D;
class UUniformGridPanel;
class UVerticalBox;

// 찍은 사진 목록. 통신기 화면 안에 넣으면 초록 화면 색의 앨범이 되고, SetPicker를 부르면 액자에 걸 사진을 고르는 창이 됨
UCLASS()
class ROOT_API URootAlbumWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 화면에 추가하기 전에 호출. 사진을 누르면 창을 닫지 않고 바로 OnPicked를 부름. 빼면 INDEX_NONE
	void SetPicker(int32 HungPhotoId, TFunction<void(int32)> OnPicked);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	// 통신기와 고르는 창은 짜임이 같고 색만 다름
	struct FColors
	{
		FLinearColor Fill;
		FLinearColor Line;
		FLinearColor ChosenFill;
		FLinearColor ChosenLine;
		FLinearColor Text;
		FLinearColor DimText;
	};

	bool IsPicker() const { return PickAction != nullptr; }
	FColors GetColors() const;
	int32 GetPageSize() const;

	// 목록에 없는 사진이면 첫 쪽
	int32 FindPage(int32 PhotoId) const;

	void CreateAlbum(UOverlay& Root);
	void CreatePicker();
	UWidget* CreateDetail();
	UWidget* CreatePageRow();
	UWidget* CreateTile(int32 PhotoId);
	UTextBlock* CreateColoredText(const FText& Text, int32 FontSize, bool bDim = false);

	// Image의 자리에 사진을 채움. 사진을 읽는 동안은 자리만 차지함
	void FillImage(UImage& Image, int32 PhotoId, ERootPhotoSize PhotoSize, const FVector2D& Size);

	void ShowPage();
	void TurnPage(int32 Step);
	void Choose(int32 PhotoId);
	void AskDelete();
	void OpenView();
	void CloseView(int32 LastPhotoId);
	void HandleDeleted(int32 PhotoId);

	UPROPERTY(Transient)
	TObjectPtr<UUniformGridPanel> Grid;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> EmptyText;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> PageText;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> PreviousButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> NextButton;

	// 고르는 창에는 없음
	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> Detail;

	UPROPERTY(Transient)
	TObjectPtr<UImage> DetailImage;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> DetailDate;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> DeleteButton;

	UPROPERTY(Transient)
	TObjectPtr<URootPhotoViewWidget> View;

	TFunction<void(int32)> PickAction;
	int32 ChosenPhotoId = INDEX_NONE;
	int32 PageIndex = 0;

	// 지우기를 한 번 눌러 다시 묻는 중
	bool bAskingDelete = false;
	FDelegateHandle DeletedHandle;
};
