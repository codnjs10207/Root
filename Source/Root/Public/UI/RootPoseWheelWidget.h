#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootPoseWheelWidget.generated.h"

class UCanvasPanel;
class UImage;
class UTextBlock;
class UTexture2D;

// 사진 모드에서 포즈를 고르는 둥근 판. 주인공을 가리지 않게 옆에 열림.
// 마우스가 있는 쪽의 칸이 밝아지고, 누르면 정해짐. 맨 아래 칸은 포즈를 푸는 자리
UCLASS()
class ROOT_API URootPoseWheelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	URootPoseWheelWidget(const FObjectInitializer& ObjectInitializer);

	// 지금 하고 있는 포즈를 밝혀 둠. 포즈를 하지 않았으면 INDEX_NONE. 주인공이 오른쪽에 있으면 bOnLeft로 왼쪽에 엶
	void Open(int32 PoseIndex, bool bOnLeft);

	// 마우스가 가리키는 포즈. 푸는 칸이면 INDEX_NONE, 가운데로 돌아오면 Open에 준 포즈
	TFunction<void(int32)> OnPointed;
	TFunction<void(int32)> OnChosen;

	// 칸이 아닌 곳을 눌러 그만둠
	TFunction<void()> OnCancelled;

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	// 칸은 바로 위에서 시작해 시계 방향으로 셈
	static int32 GetCellCount();
	static int32 GetPoseAt(int32 Cell);
	static int32 GetCellOf(int32 PoseIndex);

	int32 FindCell(const FGeometry& Geometry, const FPointerEvent& MouseEvent) const;
	void PointAt(int32 Cell);

	UPROPERTY()
	TObjectPtr<UTexture2D> WheelTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> ChosenTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> CrossTexture;

	UPROPERTY()
	TArray<TObjectPtr<UTexture2D>> PoseTextures;

	UPROPERTY(Transient)
	TObjectPtr<UCanvasPanel> WheelCanvas;

	UPROPERTY(Transient)
	TObjectPtr<UImage> ChosenImage;

	UPROPERTY(Transient)
	TObjectPtr<UTextBlock> NameText;

	// 화면 가운데에서 판의 가운데까지. 왼쪽이면 음수
	double WheelShift = 0.0;
	double WheelScale = 1.0;

	int32 StartCell = 0;
	int32 PointedCell = 0;
};
