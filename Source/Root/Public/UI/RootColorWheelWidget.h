#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootColorWheelWidget.generated.h"

class UBorder;
class UCanvasPanel;
class UImage;
class UTexture2D;

// 바깥 고리에서 색조를, 안쪽 원에서 진하기와 밝기를 끌어서 고르는 창
UCLASS()
class ROOT_API URootColorWheelWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	// 여는 순간의 색. 창 위의 왼쪽 칸에 남아 있어 누르면 되돌아감
	void SetInitialColor(const FColor& Color);

	// 끄는 동안 계속 불림
	TFunction<void(const FColor&)> OnColorChanged;

	// 마우스를 놓아 색을 정했을 때 불림
	TFunction<void()> OnColorPicked;

	TFunction<void()> OnClosed;

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseCaptureLost(const FCaptureLostEvent& CaptureLostEvent) override;

private:
	enum class EPart : uint8
	{
		None,
		Ring,
		Disc
	};

	UWidget* CreateHeader();
	UImage* CreateChip(const FColor& Color) const;
	UBorder* CreateHandle(UCanvasPanel& Canvas, float Size) const;

	// 원의 가운데를 0, 고리의 바깥쪽을 1로 하는 위치. 아래쪽이 +Y
	FVector2D GetWheelPosition(const FPointerEvent& MouseEvent) const;
	void Pick(const FVector2D& Position);

	void ShowColor(const FColor& Color);
	void PaintRing();
	void PaintDisc();
	void UpdateHandles();
	FColor GetColor() const;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> RingTexture;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> DiscTexture;

	UPROPERTY(Transient)
	TObjectPtr<UImage> RingImage;

	UPROPERTY(Transient)
	TObjectPtr<UImage> OldChip;

	UPROPERTY(Transient)
	TObjectPtr<UImage> NewChip;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> RingHandle;

	UPROPERTY(Transient)
	TObjectPtr<UBorder> DiscHandle;

	FColor InitialColor = FColor::White;

	// 색조는 0~360, 진하기와 밝기는 0~1. 검정이나 흰색을 골라도 색조가 남도록 따로 기억함
	float Hue = 0.0f;
	float Saturation = 0.0f;
	float Brightness = 1.0f;

	EPart DraggedPart = EPart::None;
};
