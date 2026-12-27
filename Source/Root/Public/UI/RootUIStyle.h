#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "RootUIStyle.generated.h"

class UBorder;
class UButton;
class UCanvasPanel;
class UFontFace;
class UImage;
class UProgressBar;
class UScrollBox;
class USlider;
class UTextBlock;
class UTexture2D;
class UUserWidget;
class UWidget;
class UWidgetTree;
struct FSlateBrush;
struct FSlateFontInfo;

// 모든 창이 함께 쓰는 스팀펑크 모양. 위젯을 처음 만들 때 한 번 입히고, 그림이 없으면 디자이너의 모습을 그대로 둠
UCLASS()
class ROOT_API URootUIStyle : public UObject
{
	GENERATED_BODY()

public:
	URootUIStyle();

	static FLinearColor GetTextColor();
	static FLinearColor GetTitleColor();

	// 위젯의 모든 글을 본문 글꼴로 바꿈. 크기는 디자이너에서 정한 값을 그대로 씀
	static void ApplyFonts(const UWidgetTree& WidgetTree);

	static void ApplyText(UTextBlock& Text);

	// 위젯 없이 직접 그리는 글에 쓰는 본문 글꼴
	static FSlateFontInfo GetFont(int32 FontSize);

	// 디자이너 없이 C++에서 만드는 창의 글
	static UTextBlock* CreateText(UWidgetTree& WidgetTree, const FText& Text, int32 FontSize);
	static void ApplyTitle(UTextBlock& Text);

	// Content를 감싼 Border를 톱니 틀 창으로 바꿈
	static void ApplyWindow(const UWidget& Content);

	// Widget에 놓인 톱니 틀 창. 안에 든 다른 위젯의 창은 넣지 않음
	static TArray<UBorder*> FindWindows(const UUserWidget& Widget);

	// Content를 감싼 Border를 아이템 칸으로 바꿈
	static void ApplySlot(const UWidget& Content);

	// 내용을 넣은 톱니 틀 창과 아이템 칸을 새로 만듦
	static UBorder* CreateWindow(UWidgetTree& WidgetTree, UWidget& Content);
	static UBorder* CreateSlot(UWidgetTree& WidgetTree, UWidget& Content);

	// 가는 테두리를 두른 단색 판
	static UBorder* CreatePanel(UWidgetTree& WidgetTree, UWidget& Content, const FLinearColor& FillColor,
		const FLinearColor& OutlineColor, float CornerRadius, const FMargin& Padding);
	static void SetPanelColors(UBorder& Panel, const FLinearColor& FillColor, const FLinearColor& OutlineColor, float CornerRadius,
		float OutlineWidth = 2.0f);

	// UImage::SetDesiredSizeOverride는 화면에 오르기 전에는 무시되므로 브러시의 크기를 바꿈
	static void SetImageSize(UImage& Image, const FVector2D& Size);

	// 큰 그림의 한 부분만 보여 줌. Region은 그림 전체를 1로 본 자리. 그림이 없으면 자리만 차지함
	static void SetImageRegion(UImage& Image, UTexture2D* Texture, const FBox2f& Region, const FVector2D& Size);

	// 그림이 없으면 자리만 차지함
	static UImage* CreateImage(UWidgetTree& WidgetTree, UTexture2D* Texture, float Size);

	// 커서를 대면 뜨는 설명. Body가 비어 있으면 제목만 보임
	static UWidget* CreateToolTip(UWidgetTree& WidgetTree, const FText& Title, const FText& Body);

	// 작은 판과, 키 이름을 담는 버튼 모양의 판
	static void ApplyPlate(UBorder& Border);
	static void ApplyKeyPlate(UBorder& Border);

	// bHighlighted면 마우스를 올린 것처럼 밝은 그림을 씀. 소리와 움직임도 함께 연결
	static void ApplyButton(UButton& Button, bool bHighlighted = false);
	static void ApplyProgressBar(UProgressBar& Bar);

	static constexpr float ScrollBarWidth = 8.0f;

	// 금색 스크롤 막대. Gap은 내용과 막대 사이의 빈틈
	static void ApplyScrollBar(UScrollBox& Scroll, float Gap);

	// 엔진의 버튼이 기본으로 두는 안쪽 여백을 없앰. 좁은 줄에 여러 개를 놓을 때 씀
	static void ClearButtonPadding(UButton& Button);

	// 창 위로 튀어나온 서류철 탭. ApplyButton을 거친 버튼의 그림만 바꿈
	static void ApplyTab(UButton& Button, bool bSelected);

	// 손잡이만 그림. 채워지는 막대는 뒤에 진행 막대를 따로 놓아야 함
	static void ApplySlider(USlider& Slider);

	// 캔버스에 놓인 위젯을 작은 판으로 감쌈. 판의 크기는 내용에 맞춰짐
	static void WrapInPlate(UWidgetTree& WidgetTree, const UWidget& Content);

	// WrapInPlate로 감싼 판을 반환. 감싸지 않았으면 위젯 자신을 반환
	static UWidget& GetPlate(UWidget& Content);

	// 캔버스의 다른 위젯 뒤에 작은 판을 놓음
	static void AddPlateBehind(UWidgetTree& WidgetTree, UCanvasPanel& Canvas, const FVector2D& Position, const FVector2D& Size);

	// 화면 전체를 덮는 이야기 화면의 가운데에 창을 놓음. 캔버스의 첫 위젯은 어두운 배경이어야 함
	static void AddStoryWindow(UWidgetTree& WidgetTree, UCanvasPanel& Canvas);

private:
	UPROPERTY()
	TObjectPtr<UFontFace> FontFace;

	// 창의 제목과 이름에 쓰는 거친 붓글씨
	UPROPERTY()
	TObjectPtr<UFontFace> TitleFontFace;

	UPROPERTY()
	TObjectPtr<UTexture2D> WindowTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> PlateTexture;

	// 글 한두 줄을 감싸는 판. 작은 크기에서 복잡해 보이지 않게 모서리 장식이 없음
	UPROPERTY()
	TObjectPtr<UTexture2D> SmallPlateTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> SlotTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> ButtonTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> ButtonHoverTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> TabTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> TabHoverTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> TabOnTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> BarBackTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> BarFillTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> SliderThumbTexture;
};
