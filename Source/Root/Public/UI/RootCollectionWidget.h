#pragma once

#include "Blueprint/UserWidget.h"
#include "CoreMinimal.h"
#include "RootCollectionWidget.generated.h"

class UBorder;
class UImage;
class UProgressBar;
class URootButton;
class URootCollectionComponent;
class UScrollBox;
class UTextBlock;
class UTexture2D;
class UVerticalBox;
class UWrapBox;
struct FRootCollectionEntry;
struct FRootCollectionSection;
struct FStreamableHandle;

// 일지의 도감. 모으지 못한 것은 검은 실루엣이고, 새로 모은 것은 화면에 보일 때 한 번 밝혀짐
UCLASS()
class ROOT_API URootCollectionWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootCollectionWidget(const FObjectInitializer& ObjectInitializer);

	// 이 위젯을 담은 스크롤 상자. 화면에 보이는 칸만 밝히는 데 씀
	void SetViewport(const UScrollBox& NewViewport);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	struct FReveal
	{
		TWeakObjectPtr<UBorder> Panel;
		TWeakObjectPtr<UImage> Icon;
		FName Id;
		int32 SectionIndex = 0;
		float Time = 0.0f;
		bool bStarted = false;
	};

	// 누르면 펼쳐지는 소제목 하나. 소제목이 없으면 Cells만 있음
	struct FSection
	{
		TWeakObjectPtr<UWrapBox> Cells;
		TWeakObjectPtr<URootButton> Header;
		TWeakObjectPtr<UImage> Arrow;
		TWeakObjectPtr<UTextBlock> NewText;
	};

	void ShowPage(int32 NewPageIndex);

	// 그림을 모두 불러온 뒤에 칸을 만듦
	void FillPage();
	UWidget& CreateHeader(const FRootCollectionSection& Section, int32 SectionIndex);
	bool IsOpen(int32 SectionIndex) const;
	void ToggleSection(int32 SectionIndex);

	// 펼쳤으면 칸을 만들고 접었으면 지움
	void UpdateSection(int32 SectionIndex);

	// 아직 밝혀지는 것을 못 본 새것의 수를 소제목에 적음
	void UpdateNewCount(int32 SectionIndex);
	UWidget& CreateCell(const FRootCollectionEntry& Entry, int32 SectionIndex);
	bool IsInView(const UBorder& Panel) const;

	URootCollectionComponent* GetCollection() const;

	// 지금 보는 쪽의 소제목들. 데이터가 없으면 nullptr
	const TArray<FRootCollectionSection>* GetSections() const;

	UPROPERTY()
	TObjectPtr<UTexture2D> ArrowTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> NewMarkTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> SummaryText;

	UPROPERTY(Transient)
	TObjectPtr<UProgressBar> SummaryBar;

	UPROPERTY(Transient)
	TObjectPtr<UWrapBox> PageRow;

	UPROPERTY(Transient)
	TArray<TObjectPtr<URootButton>> PageButtons;

	UPROPERTY(Transient)
	TObjectPtr<UVerticalBox> CellList;

	TWeakObjectPtr<const UScrollBox> Viewport;
	TSharedPtr<FStreamableHandle> LoadHandle;
	TArray<FSection> Sections;
	TArray<FReveal> Reveals;

	// 처음 상태와 다르게 펼치거나 접은 소제목. X는 쪽, Y는 소제목의 순서
	TSet<FIntPoint> ToggledSections;
	float NextRevealDelay = 0.0f;
	int32 PageIndex = 0;
};
