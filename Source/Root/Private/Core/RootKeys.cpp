#include "Core/RootKeys.h"

#include "Core/RootUserSettings.h"
#include "EnhancedActionKeyMapping.h"
#include "InputMappingContext.h"

#define LOCTEXT_NAMESPACE "RootKeys"

namespace
{
	struct FRootKeyInfo
	{
		// 설정 파일과 글 속에서 쓰는 이름
		FName Id;
		FText ActionName;
		FKey DefaultKey;
	};

	const FRootKeyInfo& GetInfo(ERootKey Key)
	{
		static const FRootKeyInfo Infos[] =
		{
			{ TEXT("Forward"), LOCTEXT("Forward", "앞으로"), EKeys::W },
			{ TEXT("Back"), LOCTEXT("Back", "뒤로"), EKeys::S },
			{ TEXT("Left"), LOCTEXT("Left", "왼쪽으로"), EKeys::A },
			{ TEXT("Right"), LOCTEXT("Right", "오른쪽으로"), EKeys::D },
			{ TEXT("Jump"), LOCTEXT("Jump", "점프, 대사 넘기기"), EKeys::SpaceBar },
			{ TEXT("Dash"), LOCTEXT("Dash", "대시"), EKeys::LeftShift },
			{ TEXT("Interact"), LOCTEXT("Interact", "상호작용"), EKeys::E },
			{ TEXT("Attack"), LOCTEXT("Attack", "공격"), EKeys::LeftMouseButton },
			{ TEXT("Guard"), LOCTEXT("Guard", "방패"), EKeys::RightMouseButton },
			{ TEXT("QuickSwitch"), LOCTEXT("QuickSwitch", "씨앗 바꾸기, 돌리기"), EKeys::R },
			{ TEXT("UseItem"), LOCTEXT("UseItem", "소모품 쓰기"), EKeys::Q },
			{ TEXT("CallPet"), LOCTEXT("CallPet", "펫 부르기"), EKeys::P },
			{ TEXT("Bag"), LOCTEXT("Bag", "가방"), EKeys::I },
			{ TEXT("Skill"), LOCTEXT("Skill", "스킬"), EKeys::K },
			{ TEXT("Build"), LOCTEXT("Build", "건축과 재배치"), EKeys::B },
			{ TEXT("Journal"), LOCTEXT("Journal", "퀘스트 일지"), EKeys::J },
			{ TEXT("Map"), LOCTEXT("Map", "큰 지도"), EKeys::M },
			{ TEXT("Minimap"), LOCTEXT("Minimap", "미니맵 켜고 끄기"), EKeys::N },
			{ TEXT("Bonds"), LOCTEXT("Bonds", "호감도"), EKeys::L },
			{ TEXT("Photo"), LOCTEXT("Photo", "사진 모드"), EKeys::C },
			{ TEXT("Shot"), LOCTEXT("Shot", "화면 그대로 찍기"), EKeys::F10 },
			{ TEXT("View"), LOCTEXT("View", "1인칭과 3인칭 바꾸기"), EKeys::V },
			{ TEXT("Controls"), LOCTEXT("Controls", "조작 표시"), EKeys::H },
			{ TEXT("Slot1"), LOCTEXT("Slot1", "첫째 무기"), EKeys::One },
			{ TEXT("Slot2"), LOCTEXT("Slot2", "둘째 무기"), EKeys::Two },
			{ TEXT("Slot3"), LOCTEXT("Slot3", "셋째 무기"), EKeys::Three },
			{ TEXT("Slot4"), LOCTEXT("Slot4", "넷째 무기"), EKeys::Four }
		};
		static_assert(UE_ARRAY_COUNT(Infos) == static_cast<int32>(ERootKey::Count));
		return Infos[static_cast<int32>(Key)];
	}

	// Filter에 맞는 첫 동작. 없으면 Count
	ERootKey FindKey(TFunctionRef<bool(ERootKey)> Filter)
	{
		for (int32 Index = 0; Index < static_cast<int32>(ERootKey::Count); ++Index)
		{
			if (Filter(static_cast<ERootKey>(Index)))
			{
				return static_cast<ERootKey>(Index);
			}
		}
		return ERootKey::Count;
	}

	void StoreKey(ERootKey Key, const FKey& NewKey)
	{
		const FRootKeyInfo& Info = GetInfo(Key);
		TMap<FName, FName>& ChangedKeys = URootUserSettings::Get().ChangedKeys;
		if (NewKey == Info.DefaultKey)
		{
			ChangedKeys.Remove(Info.Id);
		}
		else
		{
			ChangedKeys.Add(Info.Id, NewKey.GetFName());
		}
	}
}

FKey FRootKeys::Get(ERootKey Key)
{
	const FRootKeyInfo& Info = GetInfo(Key);
	if (const FName* ChangedName = URootUserSettings::Get().ChangedKeys.Find(Info.Id))
	{
		// 설정 파일을 직접 고쳐서 잘못된 이름이 들어 있으면 기본 키를 씀
		const FKey ChangedKey(*ChangedName);
		if (CanUse(ChangedKey))
		{
			return ChangedKey;
		}
	}
	return Info.DefaultKey;
}

ERootKey FRootKeys::Set(ERootKey Key, const FKey& NewKey)
{
	const FKey OldKey = Get(Key);
	if (OldKey == NewKey)
	{
		return ERootKey::Count;
	}

	const ERootKey SwappedKey = FindKey([&NewKey](ERootKey Other) { return Get(Other) == NewKey; });
	StoreKey(Key, NewKey);
	if (SwappedKey != ERootKey::Count)
	{
		StoreKey(SwappedKey, OldKey);
	}
	OnChanged().Broadcast();
	return SwappedKey;
}

bool FRootKeys::CanUse(const FKey& Key)
{
	static const FKey ReservedKeys[] =
	{
		EKeys::Escape, EKeys::Enter, EKeys::Tab, EKeys::Tilde, EKeys::F11, EKeys::LeftCommand, EKeys::RightCommand,
		EKeys::MouseScrollUp, EKeys::MouseScrollDown
	};
	return Key.IsValid() && Key.IsBindableInBlueprints() && !Key.IsAnalog() && !Key.IsGamepadKey() && !Key.IsTouch()
		&& !MakeArrayView(ReservedKeys).Contains(Key);
}

FText FRootKeys::GetActionName(ERootKey Key)
{
	return GetInfo(Key).ActionName;
}

FText FRootKeys::GetKeyName(ERootKey Key)
{
	static const TMap<FKey, FText> ShortNames =
	{
		{ EKeys::LeftMouseButton, LOCTEXT("LeftClick", "좌클릭") },
		{ EKeys::RightMouseButton, LOCTEXT("RightClick", "우클릭") },
		{ EKeys::MiddleMouseButton, LOCTEXT("MiddleClick", "휠 클릭") },
		{ EKeys::ThumbMouseButton, LOCTEXT("ThumbClick", "마우스 옆 1") },
		{ EKeys::ThumbMouseButton2, LOCTEXT("ThumbClick2", "마우스 옆 2") },
		{ EKeys::SpaceBar, INVTEXT("Space") },
		{ EKeys::LeftShift, INVTEXT("Shift") },
		{ EKeys::RightShift, LOCTEXT("RightShift", "오른쪽 Shift") },
		{ EKeys::LeftControl, INVTEXT("Ctrl") },
		{ EKeys::RightControl, LOCTEXT("RightControl", "오른쪽 Ctrl") },
		{ EKeys::LeftAlt, INVTEXT("Alt") },
		{ EKeys::RightAlt, LOCTEXT("RightAlt", "오른쪽 Alt") },
		{ EKeys::Up, LOCTEXT("UpArrow", "위 화살표") },
		{ EKeys::Down, LOCTEXT("DownArrow", "아래 화살표") },
		{ EKeys::Left, LOCTEXT("LeftArrow", "왼쪽 화살표") },
		{ EKeys::Right, LOCTEXT("RightArrow", "오른쪽 화살표") }
	};
	const FKey CurrentKey = Get(Key);
	const FText* ShortName = ShortNames.Find(CurrentKey);
	return ShortName ? *ShortName : CurrentKey.GetDisplayName(false);
}

FText FRootKeys::Describe(const FText& Pattern)
{
	FFormatNamedArguments Arguments;
	for (int32 Index = 0; Index < static_cast<int32>(ERootKey::Count); ++Index)
	{
		const ERootKey Key = static_cast<ERootKey>(Index);
		Arguments.Add(GetInfo(Key).Id.ToString(), GetKeyName(Key));
	}
	return FText::Format(Pattern, Arguments);
}

UInputMappingContext* FRootKeys::CreateContext(const UInputMappingContext& Source, UObject& Outer)
{
	UInputMappingContext* Context = DuplicateObject<UInputMappingContext>(&Source, &Outer);

	// 방향키처럼 목록에 없는 연결은 그대로 두되, 그 키를 다른 동작에 정했으면 지움
	TArray<TPair<const UInputAction*, FKey>> OverriddenMappings;
	for (int32 Index = 0; Index < Context->GetMappings().Num(); ++Index)
	{
		FEnhancedActionKeyMapping& Mapping = Context->GetMapping(Index);
		const FKey SourceKey = Mapping.Key;
		const ERootKey Key = FindKey([&SourceKey](ERootKey Other) { return GetInfo(Other).DefaultKey == SourceKey; });
		if (Key != ERootKey::Count)
		{
			Mapping.Key = Get(Key);
		}
		else if (FindKey([&SourceKey](ERootKey Other) { return Get(Other) == SourceKey; }) != ERootKey::Count)
		{
			OverriddenMappings.Emplace(Mapping.Action, SourceKey);
		}
	}
	for (const TPair<const UInputAction*, FKey>& Overridden : OverriddenMappings)
	{
		Context->UnmapKey(Overridden.Key, Overridden.Value);
	}
	return Context;
}

FSimpleMulticastDelegate& FRootKeys::OnChanged()
{
	static FSimpleMulticastDelegate Delegate;
	return Delegate;
}

#undef LOCTEXT_NAMESPACE
