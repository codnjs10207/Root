#include "Crafting/RootSmelter.h"

#include "Audio/RootAudioSubsystem.h"
#include "Combat/RootArmoryComponent.h"
#include "Combat/RootWeaponData.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootPlayerState.h"
#include "Crafting/RootRecipeData.h"
#include "Crafting/RootWorkbench.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuWidget.h"

#define LOCTEXT_NAMESPACE "RootSmelter"

ARootSmelter::ARootSmelter()
{
	SetBuildingArt(TEXT("SM_Furnace"), TEXT("M_Home2"));

	FireLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("FireLight"));
	FireLight->SetupAttachment(Mesh);
	FireLight->SetRelativeLocation(FVector(72.0f, 0.0f, 42.0f));
	FireLight->SetLightColor(FLinearColor(1.0f, 0.35f, 0.08f));
	FireLight->SetIntensity(1500.0f);
	FireLight->SetAttenuationRadius(350.0f);
	FireLight->SetCastShadows(false);
}

void ARootSmelter::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	ARootPlayerState* User = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!PlayerController || !User)
	{
		return;
	}

	PlayerController->OpenMenu(LOCTEXT("Title", "제련기"),
		[WeakThis = TWeakObjectPtr<ARootSmelter>(this), WeakUser = TWeakObjectPtr<ARootPlayerState>(User)](URootMenuWidget& Menu)
		{
			if (WeakThis.IsValid() && WeakUser.IsValid())
			{
				WeakThis->BuildMenu(Menu, *WeakUser);
			}
		});
}

FText ARootSmelter::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Use", "제련기 사용하기");
}

void ARootSmelter::BuildMenu(URootMenuWidget& Menu, const ARootPlayerState& User) const
{
	const URootInventoryComponent* Inventory = User.GetInventory();
	const URootArmoryComponent* Armory = User.GetArmory();
	Menu.AddHeader(LOCTEXT("Header", "무기 강화"));
	Menu.AddText(LOCTEXT("Warning", "실패하면 재료가 모두 사라지고, 무기의 단계는 그대로 남습니다"));

	TArray<URootItemData*> Weapons;
	for (const FRootItemStack& Stack : Inventory->GetSlots())
	{
		if (!Stack.IsEmpty() && Stack.Item->WeaponData)
		{
			Weapons.AddUnique(Stack.Item.Get());
		}
	}
	if (Weapons.IsEmpty())
	{
		Menu.AddText(LOCTEXT("NoWeapon", "가방에 무기가 없습니다"));
	}

	for (URootItemData* Weapon : Weapons)
	{
		const FRootWeaponTier* Tier = Armory->GetTier(Weapon);
		const FRootWeaponTier* NextTier = Armory->GetNextTier(Weapon);
		const FText TierNumber = FText::AsNumber(Armory->GetTierIndex(Weapon));
		if (!Tier || !NextTier)
		{
			Menu.AddEntry(FText::Format(LOCTEXT("WeaponMax", "{0} +{1}"), Weapon->DisplayName, TierNumber),
				LOCTEXT("Max", "더 강화할 수 없음"), false, []() {}, FText::GetEmpty(), Weapon->Icon);
			continue;
		}

		Menu.AddEntry(
			FText::Format(LOCTEXT("WeaponNext", "{0} +{1}, 성공 확률 {2}"), Weapon->DisplayName,
				FText::AsNumber(Armory->GetTierIndex(Weapon) + 1), FText::AsPercent(1.0f - NextTier->FailChance)),
			URootInventoryComponent::DescribeItems(NextTier->Cost), Inventory->HasItems(NextTier->Cost),
			[WeakThis = TWeakObjectPtr<const ARootSmelter>(this), WeakUser = TWeakObjectPtr<const ARootPlayerState>(&User), Weapon]()
			{
				if (WeakThis.IsValid() && WeakUser.IsValid())
				{
					WeakThis->Upgrade(*WeakUser, *Weapon);
				}
			},
			FText::Format(LOCTEXT("Change", "공격력 {0}에서 {1}(으)로"), FText::AsNumber(Tier->AttackDamage), FText::AsNumber(NextTier->AttackDamage)),
			Weapon->Icon);
	}

	const ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>();
	ARootCharacter* Crafter = User.GetPawn<ARootCharacter>();
	if (!RootGameMode || !Crafter || RootGameMode->GetSmelterRecipes().IsEmpty())
	{
		return;
	}

	Menu.AddHeader(LOCTEXT("JewelryHeader", "세공"));
	for (const URootRecipeData* Recipe : RootGameMode->GetSmelterRecipes())
	{
		if (Recipe)
		{
			ARootWorkbench::AddRecipe(Menu, *Recipe, *Crafter);
		}
	}
}

void ARootSmelter::Upgrade(const ARootPlayerState& User, URootItemData& Weapon) const
{
	switch (User.GetArmory()->Upgrade(&Weapon))
	{
	case ERootUpgradeResult::Succeeded:
		URootAudioSubsystem::Play(this, ERootSound::Craft);
		ARootPlayerController::ShowMessageTo(User.GetPawn(), FText::Format(LOCTEXT("Succeeded", "강화 성공! {0} +{1}"),
			Weapon.DisplayName, FText::AsNumber(User.GetArmory()->GetTierIndex(&Weapon))));
		break;
	case ERootUpgradeResult::Failed:
		URootAudioSubsystem::Play(this, ERootSound::Hit);
		ARootPlayerController::ShowMessageTo(User.GetPawn(), LOCTEXT("Failed", "강화 실패. 재료가 모두 녹아 버렸습니다"));
		break;
	default:
		break;
	}
}

#undef LOCTEXT_NAMESPACE
