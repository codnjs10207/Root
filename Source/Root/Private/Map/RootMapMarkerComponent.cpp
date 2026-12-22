#include "Map/RootMapMarkerComponent.h"

#include "GameFramework/Actor.h"

URootMapMarkerComponent::URootMapMarkerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void URootMapMarkerComponent::SetMarker(const FText& NewLabel, const FLinearColor& NewColor)
{
	Label = NewLabel;
	Color = NewColor;
}

bool URootMapMarkerComponent::IsShown() const
{
	const AActor* Owner = GetOwner();
	return Owner && !Owner->IsHidden();
}
