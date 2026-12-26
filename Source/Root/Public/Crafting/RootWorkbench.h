#pragma once

#include "CoreMinimal.h"
#include "Building/RootBuilding.h"
#include "Interaction/RootInteractable.h"
#include "RootWorkbench.generated.h"

class ARootCharacter;
class URootMapMarkerComponent;
class URootMenuWidget;
class URootRecipeData;

// 아이템을 만들고 농사 도구를 강화하는 작업대. 맵에 놓거나 건축으로 지음
UCLASS()
class ROOT_API ARootWorkbench : public ARootBuilding, public IRootInteractable
{
	GENERATED_BODY()

public:
	ARootWorkbench();

	virtual void Interact(APawn* Interactor) override;
	virtual FText GetInteractionText(const APawn* Interactor) const override;

	// 조합법 하나를 메뉴에 더함. 제련기의 장신구도 같은 방식으로 만듦
	static void AddRecipe(URootMenuWidget& Menu, const URootRecipeData& Recipe, ARootCharacter& User);

protected:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Map")
	TObjectPtr<URootMapMarkerComponent> MapMarker;

	UPROPERTY(EditDefaultsOnly, Category = "Crafting")
	TArray<TObjectPtr<URootRecipeData>> Recipes;

private:
	void BuildMenu(URootMenuWidget& Menu, ARootCharacter* User) const;
	static void Craft(const URootRecipeData& Recipe, const ARootCharacter& User);
};
