#include "Combat/RootWeaponData.h"

#define LOCTEXT_NAMESPACE "RootWeaponData"

FText URootWeaponData::GetRankName() const
{
	switch (Rank)
	{
	case ERootWeaponRank::Rare:
		return LOCTEXT("Rare", "희귀");
	case ERootWeaponRank::Legendary:
		return LOCTEXT("Legendary", "전설");
	default:
		return LOCTEXT("Common", "일반");
	}
}

FLinearColor URootWeaponData::GetRankColor() const
{
	switch (Rank)
	{
	case ERootWeaponRank::Rare:
		return FLinearColor(0.12f, 0.45f, 1.0f);
	case ERootWeaponRank::Legendary:
		return FLinearColor(1.0f, 0.42f, 0.04f);
	default:
		return FLinearColor(0.75f, 0.68f, 0.55f);
	}
}

#undef LOCTEXT_NAMESPACE
