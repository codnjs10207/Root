#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "RootMapMarkerComponent.generated.h"

// 붙은 액터를 지도에 표시. 다른 액터에도 BP에서 추가할 수 있음
UCLASS(ClassGroup = (Root), meta = (BlueprintSpawnableComponent))
class ROOT_API URootMapMarkerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	URootMapMarkerComponent();

	void SetMarker(const FText& NewLabel, const FLinearColor& NewColor);
	void SetColor(const FLinearColor& NewColor) { Color = NewColor; }

	const FText& GetLabel() const { return Label; }
	const FLinearColor& GetColor() const { return Color; }

	// 떠난 상인처럼 숨겨진 액터는 지도에도 나오지 않음
	bool IsShown() const;

protected:
	UPROPERTY(EditAnywhere, Category = "Map")
	FText Label;

	UPROPERTY(EditAnywhere, Category = "Map")
	FLinearColor Color = FLinearColor::White;
};
