#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RootMapView.generated.h"

class AActor;
class ARootFarmTile;
class ARootMapArea;
class UTexture2D;

// 지도에서 따로 켜고 끌 수 있는 표시의 종류
enum class ERootMapPinType : uint8
{
	Facility,
	Crop,
	Mineral,
	Item,
	Pet,
	Quest,
	Decoration,
	Count
};

// 지도에 찍는 표시 하나
struct FRootMapPin
{
	ERootMapPinType Type = ERootMapPinType::Facility;

	// 구역의 왼쪽 위가 (0, 0), 오른쪽 아래가 (1, 1)
	FVector2D Position = FVector2D::ZeroVector;
	FText Name;

	// 커서를 대면 이름 아래에 나오는 설명
	TArray<FText> Details;
	TWeakObjectPtr<UTexture2D> Icon;

	// 큰 동그라미와 이름표로 보여 줌. 아니면 작은 점
	bool bMajor = false;
};

// 지도 그림과 표시를 그리는 판. 휠로 확대하고 끌어서 옮김
UCLASS()
class ROOT_API URootMapView : public UUserWidget
{
	GENERATED_BODY()

public:
	static constexpr int32 PinTypeCount = static_cast<int32>(ERootMapPinType::Count);

	URootMapView(const FObjectInitializer& ObjectInitializer);

	static FText GetTypeName(ERootMapPinType Type);
	static FLinearColor GetTypeColor(ERootMapPinType Type);

	// 보여 줄 구역을 바꾸고 전체가 보이도록 되돌림
	void ShowArea(ARootMapArea* NewArea);
	void Refresh();

	void SetTypeShown(ERootMapPinType Type, bool bShown) { TypeShown[static_cast<int32>(Type)] = bShown; }
	bool IsTypeShown(ERootMapPinType Type) const { return TypeShown[static_cast<int32>(Type)]; }
	int32 CountPins(ERootMapPinType Type) const;

protected:
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry, const FSlateRect& MyCullingRect,
		FSlateWindowElementList& OutDrawElements, int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseWheel(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;

private:
	// 지도 전체의 크기(픽셀). 확대한 만큼 커짐
	FVector2D GetPictureSize(const FVector2D& ViewSize) const;
	FVector2D ToView(const FVector2D& MapPosition, const FVector2D& ViewSize) const;
	void MoveCenter(const FVector2D& NewCenter, const FVector2D& ViewSize);

	FRootMapPin& AddPin(ERootMapPinType Type, const FVector& Location, const FText& Name, UTexture2D* Icon, bool bMajor);
	void AddActorPin(const AActor& Actor);
	void AddFieldPins();
	void AddQuestPin();
	const FRootMapPin* FindHoveredPin(const FVector2D& ViewSize) const;

	UPROPERTY()
	TObjectPtr<UTexture2D> ArrowTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> CompassTexture;

	UPROPERTY()
	TObjectPtr<UTexture2D> CabinIcon;

	UPROPERTY()
	TObjectPtr<UTexture2D> QuestIcon;

	UPROPERTY(Transient)
	TObjectPtr<ARootMapArea> Area;

	TArray<FRootMapPin> Pins;
	bool TypeShown[PinTypeCount];

	// 1이면 구역 전체가 보임
	double Zoom = 1.0;

	// 판의 가운데에 오는 지도의 자리
	FVector2D Center = FVector2D(0.5, 0.5);

	// 판 안의 커서. 커서가 밖에 있으면 비어 있음
	TOptional<FVector2D> Cursor;
	bool bDragging = false;
};
