#include "Crafting/RootWorkbench.h"

#include "Audio/RootAudioSubsystem.h"
#include "Core/RootPlayerState.h"
#include "Crafting/RootRecipeData.h"
#include "Farming/RootFarmToolComponent.h"
#include "Inventory/RootItemData.h"
#include "Map/RootMapMarkerComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootWorkbench"

ARootWorkbench::ARootWorkbench()
{
	SetBuildingArt(TEXT("SM_Workbench"), TEXT("M_Props"));

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "작업대"), FLinearColor(0.9f, 0.9f, 0.5f));
}

void ARootWorkbench::Interact(APawn* Interactor)
{
	ARootCharacter* User = Cast<ARootCharacter>(Interactor);
	ARootPlayerController* PlayerController = User ? Cast<ARootPlayerController>(User->GetController()) : nullptr;
	if (!PlayerController)
	{
		return;
	}

	PlayerController->OpenMenu(LOCTEXT("Title", "작업대"),
		[WeakThis = TWeakObjectPtr<ARootWorkbench>(this), WeakUser = TWeakObjectPtr<ARootCharacter>(User)](URootMenuWidget& Menu)
		{
			if (WeakThis.IsValid() && WeakUser.IsValid())
			{
				WeakThis->BuildMenu(Menu, WeakUser.Get());
			}
		});
}

FText ARootWorkbench::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Use", "작업대 사용하기");
}

void ARootWorkbench::BuildMenu(URootMenuWidget& Menu, ARootCharacter* User) const
{
	const ARootPlayerState* RootPlayerState = User->GetPlayerState<ARootPlayerState>();
	if (!RootPlayerState)
	{
		return;
	}

	const TWeakObjectPtr<ARootCharacter> WeakUser(User);
	const URootInventoryComponent* Inventory = RootPlayerState->GetInventory();

	Menu.AddHeader(FText::Format(LOCTEXT("ToolHeader", "농사 도구 강화 (현재 {0}단계)"),
		FText::AsNumber(RootPlayerState->GetToolTier())));
	if (const FRootFarmToolTier* NextTier = User->GetFarmTool()->GetNextTier())
	{
		Menu.AddEntry(NextTier->DisplayName, URootInventoryComponent::DescribeItems(NextTier->Cost),
			Inventory->HasItems(NextTier->Cost),
			[WeakUser]()
			{
				if (WeakUser.IsValid())
				{
					WeakUser->GetFarmTool()->Upgrade();
				}
			});
	}

	Menu.AddHeader(LOCTEXT("CraftHeader", "제작"));
	for (const URootRecipeData* Recipe : Recipes)
	{
		if (Recipe)
		{
			AddRecipe(Menu, *Recipe, *User);
		}
	}
}

void ARootWorkbench::AddRecipe(URootMenuWidget& Menu, const URootRecipeData& Recipe, ARootCharacter& User)
{
	const ARootPlayerState* RootPlayerState = User.GetPlayerState<ARootPlayerState>();
	if (!RootPlayerState || Recipe.Result.IsEmpty())
	{
		return;
	}

	const URootInventoryComponent* Inventory = RootPlayerState->GetInventory();
	const URootItemData* Item = Recipe.Result.Item;
	Menu.AddEntry(
		FText::Format(LOCTEXT("Result", "{0} {1}개"), Item->DisplayName, FText::AsNumber(Recipe.Result.Count)),
		URootInventoryComponent::DescribeItems(Recipe.Ingredients),
		Inventory->HasItems(Recipe.Ingredients) && Inventory->HasSpaceFor(Recipe.Result.Item, Recipe.Result.Count),
		[WeakUser = TWeakObjectPtr<ARootCharacter>(&User), WeakRecipe = TWeakObjectPtr<const URootRecipeData>(&Recipe)]()
		{
			if (WeakUser.IsValid() && WeakRecipe.IsValid())
			{
				Craft(*WeakRecipe, *WeakUser);
			}
		},
		FText::GetEmpty(), Item->Icon);
}

void ARootWorkbench::Craft(const URootRecipeData& Recipe, const ARootCharacter& User)
{
	const ARootPlayerState* RootPlayerState = User.GetPlayerState<ARootPlayerState>();
	URootInventoryComponent* Inventory = RootPlayerState ? RootPlayerState->GetInventory() : nullptr;
	if (Inventory && Inventory->HasSpaceFor(Recipe.Result.Item, Recipe.Result.Count)
		&& Inventory->RemoveItems(Recipe.Ingredients))
	{
		Inventory->AddItem(Recipe.Result.Item, Recipe.Result.Count);
		URootAudioSubsystem::Play(&User, ERootSound::Craft);
		URootQuestComponent::Report(&User, ERootQuestGoal::Craft, Recipe.Result.Item, Recipe.Result.Count);
	}
}

#undef LOCTEXT_NAMESPACE
