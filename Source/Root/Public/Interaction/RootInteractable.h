#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "RootInteractable.generated.h"

class APawn;

UINTERFACE(MinimalAPI, meta = (CannotImplementInterfaceInBlueprint))
class URootInteractable : public UInterface
{
	GENERATED_BODY()
};

// E키로 작동하는 액터가 구현하는 인터페이스 (아이템, 작물, 침대 등)
class ROOT_API IRootInteractable
{
	GENERATED_BODY()

public:
	virtual bool CanInteract(const APawn* Interactor) const { return true; }
	virtual void Interact(APawn* Interactor) = 0;

	// UI에 표시할 문구 (예: "태엽 뭉치 줍기")
	virtual FText GetInteractionText(const APawn* Interactor) const = 0;
};
