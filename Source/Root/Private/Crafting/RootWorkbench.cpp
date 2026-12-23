#include "Crafting/RootWorkbench.h"

#include "Combat/RootCombatComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "Crafting/RootRecipeData.h"
#include "Engine/StaticMesh.h"
#include "Farming/RootFarmToolComponent.h"
#include "Inventory/RootItemData.h"
#include "Map/RootMapMarkerComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootQuestComponent.h"
#include "UI/RootMenuWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootWorkbench"

ARootWorkbench::ARootWorkbench()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> WorkbenchMesh(TEXT("/Game/Root/Art/Props/SM_Workbench.SM_Workbench"));
	Mesh->SetStaticMesh(WorkbenchMesh.Object);
	Mesh->SetRelativeScale3D(FVector::OneVector);
	Mesh->SetRelativeLocation(FVector::ZeroVector);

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

	Menu.AddHeader(FText::Format(LOCTEXT("UpgradeHeader", "무기 강화 (현재 {0}단계)"),
		FText::AsNumber(RootPlayerState->GetWeaponTier())));
	if (const FRootWeaponTier* NextTier = User->GetCombat()->GetNextWeaponTier())
	{
		Menu.AddEntry(NextTier->DisplayName, URootInventoryComponent::DescribeItems(NextTier->Cost),
			Inventory->HasItems(NextTier->Cost),
			[WeakUser]()
			{
				if (WeakUser.IsValid())
				{
					WeakUser->GetCombat()->UpgradeWeapon();
				}
			});
	}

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
		if (!Recipe || Recipe->Result.IsEmpty())
		{
			continue;
		}

		Menu.AddEntry(
			FText::Format(LOCTEXT("Result", "{0} {1}개"), Recipe->Result.Item->DisplayName, FText::AsNumber(Recipe->Result.Count)),
			URootInventoryComponent::DescribeItems(Recipe->Ingredients),
			Inventory->HasItems(Recipe->Ingredients) && Inventory->HasSpaceFor(Recipe->Result.Item, Recipe->Result.Count),
			[WeakUser, Recipe]()
			{
				if (WeakUser.IsValid())
				{
					Craft(*Recipe, *WeakUser);
				}
			});
	}
}

void ARootWorkbench::Craft(const URootRecipeData& Recipe, const ARootCharacter& User)
{
	const ARootPlayerState* RootPlayerState = User.GetPlayerState<ARootPlayerState>();
	URootInventoryComponent* Inventory = RootPlayerState ? RootPlayerState->GetInventory() : nullptr;
	if (Inventory && Inventory->HasSpaceFor(Recipe.Result.Item, Recipe.Result.Count)
		&& Inventory->RemoveItems(Recipe.Ingredients))
	{
		Inventory->AddItem(Recipe.Result.Item, Recipe.Result.Count);
		URootQuestComponent::Report(&User, ERootQuestGoal::Craft, Recipe.Result.Item, Recipe.Result.Count);
	}
}

#undef LOCTEXT_NAMESPACE
