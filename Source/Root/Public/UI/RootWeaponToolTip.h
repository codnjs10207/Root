#pragma once

#include "CoreMinimal.h"

class ARootPlayerState;
class URootItemData;
class UWidget;
class UWidgetTree;

// 무기에 커서를 대면 뜨는 스테이터스 창
namespace RootWeaponToolTip
{
	// Owner의 강화 단계와 공격력 스킬을 반영함. Weapon에는 WeaponData가 있어야 함
	UWidget* Create(UWidgetTree& WidgetTree, const URootItemData& Weapon, const ARootPlayerState* Owner);
}
