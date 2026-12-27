#pragma once

#include "CoreMinimal.h"
#include "InputCoreTypes.h"

class UInputMappingContext;

// 설정 창에서 바꿀 수 있는 키. 순서대로 설정 창에 나옴
enum class ERootKey : uint8
{
	Forward,
	Back,
	Left,
	Right,
	Jump,
	Dash,
	Interact,
	Attack,
	Guard,
	QuickSwitch,
	UseItem,
	CallPet,
	Bag,
	Skill,
	Build,
	Journal,
	Map,
	Minimap,
	Bonds,
	Photo,
	Shot,
	View,
	Controls,
	Slot1,
	Slot2,
	Slot3,
	Slot4,
	Count
};

// 플레이어가 바꾼 키를 읽고 씀. 바꾼 것만 URootUserSettings에 저장하고 나머지는 기본 키를 씀
class ROOT_API FRootKeys
{
public:
	static FKey Get(ERootKey Key);

	// 다른 동작이 쓰던 키면 두 동작의 키를 맞바꾸고, 그 동작을 반환. 겹치지 않았으면 Count
	static ERootKey Set(ERootKey Key, const FKey& NewKey);

	// 창 닫기나 대사 넘기기로 정해진 키, 마우스 이동, 게임패드는 고를 수 없음
	static bool CanUse(const FKey& Key);

	// 설정 창에 보이는 동작의 이름과, 화면에 보이는 키의 이름
	static FText GetActionName(ERootKey Key);
	static FText GetKeyName(ERootKey Key);

	// 글 속의 {Interact} 같은 이름을 지금의 키로 바꿈. 이름은 ERootKey와 같음
	// 키마다 받침이 다르므로 "{Interact}를"이 아니라 "{Interact} 키를"로 적을 것
	static FText Describe(const FText& Pattern);

	// 기본 키로 만든 입력 에셋을 복사해 지금의 키로 바꿈
	static UInputMappingContext* CreateContext(const UInputMappingContext& Source, UObject& Outer);

	// 키를 바꾸거나 기본값으로 되돌리면 불림
	static FSimpleMulticastDelegate& OnChanged();
};
