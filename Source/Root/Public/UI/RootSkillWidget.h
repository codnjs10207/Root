#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "RootSkillWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class URootButton;
class URootPromptWidget;
class URootSkillComponent;
class UTextBlock;
class UTexture2D;
class UVerticalBox;
class UWidget;
enum class ERootSkill : uint8;

// 스킬 창에서 아이콘 뒤에 깔리는 LED 덩굴과 톱니. 찍은 스킬로 가는 덩굴은 전구에 불이 들어오고, 톱니는 단계만큼 늘어남
UCLASS()
class ROOT_API URootSkillMachineWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootSkillMachineWidget(const FObjectInitializer& ObjectInitializer);

	// Bend 쪽으로 휘는 덩굴. 처음에는 시들어 있음. IsHidden은 틀에 가려져 잎과 전구를 달지 않을 자리인지 알려 줌
	void AddVine(const FVector2D& Start, const FVector2D& Bend, const FVector2D& End, bool bTrunk,
		TFunctionRef<bool(const FVector2D&)> IsHidden);
	void SetVineLit(int32 VineIndex, bool bLit);

	// 둥근 틀에 톱니를 두를 자리를 더하고 그 번호를 반환. 처음에는 톱니가 없음
	int32 AddGear(const FVector2D& Center, float Radius, float Scale);
	void SetTeeth(int32 GearIndex, int32 Teeth);

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;

private:
	struct FLeaf
	{
		FVector2f Position;
		float Angle;
		float Length;
	};

	struct FBulb
	{
		// 줄기에서 전구로 가는 꼭지가 시작하는 자리
		FVector2f Root;
		FVector2f Position;
		float Size;
	};

	struct FVine
	{
		TArray<FVector2f> Stem;

		// 줄기를 감고 도는 가는 덩굴
		TArray<FVector2f> Strand;
		TArray<FLeaf> Leaves;
		TArray<FBulb> Bulbs;
		bool bTrunk = false;
		bool bLit = false;
	};

	struct FGear
	{
		FVector2f Center;
		float Radius;
		float Scale;
		int32 Teeth;
	};

	UPROPERTY()
	FSlateBrush ToothBrush;

	UPROPERTY()
	FSlateBrush LeafBrush;

	UPROPERTY()
	FSlateBrush DryLeafBrush;

	UPROPERTY()
	FSlateBrush BulbBrush;

	UPROPERTY()
	FSlateBrush DarkBulbBrush;

	TArray<FVine> Vines;
	TArray<FGear> Gears;
};

// 스킬을 마인드맵으로 보여 주는 창. 아이콘을 누르면 오른쪽에 설명이 나오고, 코인을 내면 처음으로 되돌림.
// 디자이너 없이 C++에서 모두 만듦
UCLASS()
class ROOT_API URootSkillWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootSkillWidget(const FObjectInitializer& ObjectInitializer);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	// 스킬 목록(GetSkillInfos)과 같은 순서
	struct FSkillNode
	{
		URootButton* Button = nullptr;
		UImage* Icon = nullptr;
		UTextBlock* NameText = nullptr;
		UTextBlock* RankText = nullptr;
		int32 VineIndex = INDEX_NONE;
		int32 GearIndex = INDEX_NONE;
	};

	URootSkillComponent* GetSkills() const;

	void CreateHeader(UCanvasPanel& Canvas);
	void CreateMap(UCanvasPanel& Canvas);
	void CreateSkillNode(UCanvasPanel& Map, int32 SkillIndex);
	void CreateDetail(UCanvasPanel& Canvas);
	void CreateFooter(UCanvasPanel& Canvas);

	// 이름은 왼쪽, 값은 오른쪽에 놓인 설명 한 줄
	UWidget* AddFact(UVerticalBox& Column, UTextBlock*& OutName, UTextBlock*& OutValue);

	void Select(int32 SkillIndex);
	void LearnSelected();
	void AskReset();

	// 레벨, 단계, 초기화 값을 화면에 옮김
	void Refresh();
	void RefreshDetail(const URootSkillComponent& Skills);

	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> SkillIcons;

	// 찍지 않은 스킬과 찍은 스킬의 둥근 틀. 고른 스킬은 안쪽이 청록색
	UPROPERTY()
	TObjectPtr<UTexture2D> DimFrame;

	UPROPERTY()
	TObjectPtr<UTexture2D> LearnedFrame;

	UPROPERTY()
	TObjectPtr<UTexture2D> SelectedDimFrame;

	UPROPERTY()
	TObjectPtr<UTexture2D> SelectedLearnedFrame;

	// 갈래의 이름판
	UPROPERTY()
	TObjectPtr<UTexture2D> DimPlate;

	UPROPERTY()
	TObjectPtr<UTexture2D> LitPlate;

	UPROPERTY(Transient)
	TObjectPtr<URootSkillMachineWidget> Machine;

	// 설명 칸의 큰 아이콘에 두르는 톱니
	UPROPERTY(Transient)
	TObjectPtr<URootSkillMachineWidget> DetailMachine;

	UPROPERTY(Transient)
	TObjectPtr<URootPromptWidget> Prompt;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> LearnButton;

	UPROPERTY(Transient)
	TObjectPtr<URootButton> ResetButton;

	// 아래의 위젯은 모두 WidgetTree가 가지고 있어 창이 있는 동안 사라지지 않음
	TArray<FSkillNode> Nodes;
	TArray<UBorder*> BranchPlates;
	TArray<UTextBlock*> BranchNames;
	UTextBlock* LevelText = nullptr;
	UTextBlock* PointText = nullptr;
	UTextBlock* ExperienceText = nullptr;

	// 고른 스킬이 없을 때만 보이는 안내와, 골랐을 때의 설명
	UWidget* DetailHint = nullptr;
	UWidget* DetailContent = nullptr;
	UImage* DetailFrame = nullptr;
	UImage* DetailIcon = nullptr;
	UTextBlock* DetailName = nullptr;
	UTextBlock* DetailBranch = nullptr;
	UTextBlock* DetailBody = nullptr;
	UTextBlock* RankText = nullptr;
	UTextBlock* BonusName = nullptr;
	UTextBlock* BonusText = nullptr;
	UWidget* NextRow = nullptr;
	UTextBlock* NextText = nullptr;
	UWidget* TeaRow = nullptr;
	UTextBlock* TeaText = nullptr;

	int32 HubGear = INDEX_NONE;
	int32 DetailGear = INDEX_NONE;
	int32 SelectedIndex = INDEX_NONE;
};
