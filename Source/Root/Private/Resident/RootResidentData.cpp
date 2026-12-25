#include "Resident/RootResidentData.h"

#include "Inventory/RootItemData.h"

namespace
{
	constexpr int32 RootFaceColumns = 4;
	constexpr int32 RootFaceRows = 2;
}

ERootGiftTaste URootResidentData::GetTaste(const URootItemData* Item) const
{
	if (LovedItems.Contains(Item))
	{
		return ERootGiftTaste::Love;
	}
	if (LikedItems.Contains(Item))
	{
		return ERootGiftTaste::Like;
	}
	return DislikedItems.Contains(Item) ? ERootGiftTaste::Dislike : ERootGiftTaste::Normal;
}

FBox2f URootResidentData::GetFaceUV(ERootFace Face)
{
	const int32 Index = static_cast<int32>(Face);
	const FVector2f Size(1.0f / RootFaceColumns, 1.0f / RootFaceRows);
	const FVector2f Min(Size.X * (Index % RootFaceColumns), Size.Y * (Index / RootFaceColumns));
	return FBox2f(Min, Min + Size);
}
