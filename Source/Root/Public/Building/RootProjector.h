#pragma once

#include "Building/RootFurniture.h"
#include "CoreMinimal.h"
#include "Interaction/RootInteractable.h"
#include "RootProjector.generated.h"

// 집에 놓는 기억 영사기. 주민들과 본 이야기를 다시 보여 줌
UCLASS()
class ROOT_API ARootProjector : public ARootFurniture, public IRootInteractable
{
	GENERATED_BODY()

public:
	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;
};
