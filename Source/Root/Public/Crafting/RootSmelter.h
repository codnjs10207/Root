#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "Interaction/RootInteractable.h"
#include "RootSmelter.generated.h"

class ARootPlayerState;
class UPointLightComponent;
class URootItemData;
class URootMenuWidget;

// 무기를 강화하는 제련기. 강화는 실패할 수 있고, 실패하면 재료만 사라짐
UCLASS()
class ROOT_API ARootSmelter : public ARootBuilding, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootSmelter();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

protected:
	// 아궁이의 불빛
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Smelter")
	TObjectPtr<UPointLightComponent> FireLight;

private:
	void BuildMenu(URootMenuWidget& Menu, const ARootPlayerState& User) const;
	void Upgrade(const ARootPlayerState& User, URootItemData& Weapon) const;
};
