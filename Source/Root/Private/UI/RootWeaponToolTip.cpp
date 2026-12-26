#include "UI/RootWeaponToolTip.h"

#include "Blueprint/WidgetTree.h"
#include "Combat/RootArmoryComponent.h"
#include "Combat/RootWeaponData.h"
#include "Components/Border.h"
#include "Components/HorizontalBox.h"
#include "Components/HorizontalBoxSlot.h"
#include "Components/ProgressBar.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Core/RootPlayerState.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Skill/RootSkillComponent.h"
#include "UI/RootUIStyle.h"

#define LOCTEXT_NAMESPACE "RootWeaponToolTip"

namespace
{
	// 막대가 가득 차는 값
	constexpr float RootMaxShownDamage = 100.0f;
	constexpr float RootMaxShownSpeed = 3.0f;
	constexpr float RootMaxShownRange = 350.0f;
	constexpr float RootMaxShownMining = 4.0f;

	constexpr float RootStatNameWidth = 110.0f;
	constexpr float RootStatBarWidth = 150.0f;
	constexpr float RootStatBarHeight = 10.0f;
	constexpr float RootWeaponTipWidth = 380.0f;

	const FLinearColor RootWeaponNoteColor = FLinearColor::FromSRGBColor(FColor(190, 172, 140));

	USizeBox* MakeSized(UWidgetTree& WidgetTree, UWidget& Content, float Width)
	{
		USizeBox* Box = WidgetTree.ConstructWidget<USizeBox>();
		Box->SetWidthOverride(Width);
		Box->SetContent(&Content);
		return Box;
	}

	void AddStat(UWidgetTree& WidgetTree, UVerticalBox& Column, const FText& Name, const FText& Value, float Ratio, const FLinearColor& Color)
	{
		UHorizontalBox* Row = WidgetTree.ConstructWidget<UHorizontalBox>();
		Row->AddChildToHorizontalBox(MakeSized(WidgetTree, *URootUIStyle::CreateText(WidgetTree, Name, 15), RootStatNameWidth));

		UProgressBar* Bar = WidgetTree.ConstructWidget<UProgressBar>();
		Bar->SetPercent(FMath::Clamp(Ratio, 0.0f, 1.0f));
		Bar->SetFillColorAndOpacity(Color);
		USizeBox* BarBox = MakeSized(WidgetTree, *Bar, RootStatBarWidth);
		BarBox->SetHeightOverride(RootStatBarHeight);
		Row->AddChildToHorizontalBox(BarBox)->SetVerticalAlignment(VAlign_Center);

		UTextBlock* ValueText = URootUIStyle::CreateText(WidgetTree, Value, 15);
		URootUIStyle::ApplyTitle(*ValueText);
		Row->AddChildToHorizontalBox(ValueText)->SetPadding(FMargin(14.0f, 0.0f, 0.0f, 0.0f));
		Column.AddChildToVerticalBox(Row)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	}

	void AddNote(UWidgetTree& WidgetTree, UVerticalBox& Column, const FText& Text)
	{
		UTextBlock* Note = URootUIStyle::CreateText(WidgetTree, Text, 14);
		Note->SetColorAndOpacity(FSlateColor(RootWeaponNoteColor));
		Note->SetWrapTextAt(RootWeaponTipWidth);
		Column.AddChildToVerticalBox(Note)->SetPadding(FMargin(0.0f, 8.0f, 0.0f, 0.0f));
	}

	// 특기가 없는 무기는 빈 글
	FText DescribeSpecial(const URootWeaponData& Data)
	{
		TArray<FText> Lines;
		FNumberFormattingOptions OneDigit;
		OneDigit.SetMaximumFractionalDigits(1);
		if (Data.CriticalChance > 0.0f)
		{
			Lines.Add(FText::Format(LOCTEXT("Critical", "치명타: {0} 확률로 피해 {1}배"), FText::AsPercent(Data.CriticalChance),
				FText::AsNumber(Data.CriticalScale, &OneDigit)));
		}
		if (Data.Knockback > 0.0f)
		{
			Lines.Add(LOCTEXT("Knockback", "밀치기: 맞은 적이 뒤로 밀려납니다"));
		}
		if (Data.SlowTime > 0.0f)
		{
			Lines.Add(FText::Format(LOCTEXT("Slow", "서리: 맞은 적이 {0}초 동안 {1} 느려집니다"),
				FText::AsNumber(Data.SlowTime, &OneDigit), FText::AsPercent(1.0f - Data.SlowScale)));
		}
		if (Data.ChainCount > 0)
		{
			Lines.Add(FText::Format(LOCTEXT("Chain", "연쇄 번개: 가까운 적 {0}마리에게 피해의 {1}가 옮겨 갑니다"),
				FText::AsNumber(Data.ChainCount), FText::AsPercent(Data.ChainDamageScale)));
		}
		if (Data.ShotRange > 0.0f)
		{
			Lines.Add(LOCTEXT("Shot", "사격: 걸으면서 쏘고, 앞에 있는 적을 알아서 겨눕니다"));
		}
		return FText::Join(FText::FromString(TEXT("\n")), Lines);
	}
}

UWidget* RootWeaponToolTip::Create(UWidgetTree& WidgetTree, const URootItemData& Weapon, const ARootPlayerState* Owner)
{
	const FRootWeaponTier* Tier = Owner ? Owner->GetArmory()->GetTier(&Weapon) : nullptr;
	if (!Tier)
	{
		return URootUIStyle::CreateToolTip(WidgetTree, Weapon.DisplayName, Weapon.Description);
	}

	const URootWeaponData& Data = *Weapon.WeaponData;
	const int32 TierIndex = Owner->GetArmory()->GetTierIndex(&Weapon);
	UVerticalBox* Column = WidgetTree.ConstructWidget<UVerticalBox>();
	UTextBlock* Title = URootUIStyle::CreateText(WidgetTree, TierIndex > 0
		? FText::Format(LOCTEXT("Upgraded", "{0} +{1}"), Weapon.DisplayName, FText::AsNumber(TierIndex))
		: Weapon.DisplayName, 20);
	URootUIStyle::ApplyTitle(*Title);
	Column->AddChildToVerticalBox(Title);
	UTextBlock* RankText = URootUIStyle::CreateText(WidgetTree, FText::Format(LOCTEXT("Rank", "{0} 무기"), Data.GetRankName()), 14);
	RankText->SetColorAndOpacity(FSlateColor(Data.GetRankColor()));
	Column->AddChildToVerticalBox(RankText)->SetPadding(FMargin(0.0f, 4.0f, 0.0f, 0.0f));
	AddNote(WidgetTree, *Column, Weapon.Description);

	// 실제로 맞을 때와 같이 스킬의 퍼센트를 곱함
	const float SkillBonus = Owner->GetSkills()->GetBonus(ERootSkill::AttackPower);
	const float Damage = Tier->AttackDamage * (1.0f + SkillBonus);
	const FText DamageNumber = FText::AsNumber(FMath::RoundToInt32(Damage));
	AddStat(WidgetTree, *Column, LOCTEXT("Damage", "공격력"), SkillBonus > 0.0f
		? FText::Format(LOCTEXT("DamageWithSkill", "{0} (스킬 +{1})"), DamageNumber, FText::AsPercent(SkillBonus))
		: DamageNumber, Damage / RootMaxShownDamage, FLinearColor(0.8f, 0.1f, 0.1f));

	FNumberFormattingOptions OneDigit;
	OneDigit.SetMaximumFractionalDigits(1);
	const float Speed = 1.0f / Data.AttackInterval;
	AddStat(WidgetTree, *Column, LOCTEXT("Speed", "공격 속도"),
		FText::Format(LOCTEXT("SpeedValue", "{0}회/초"), FText::AsNumber(Speed, &OneDigit)), Speed / RootMaxShownSpeed,
		FLinearColor(1.0f, 0.75f, 0.1f));

	const float Range = Data.ShotRange > 0.0f ? Data.ShotRange : Data.AttackReach + Data.AttackRadius;
	AddStat(WidgetTree, *Column, LOCTEXT("Range", "공격 거리"),
		FText::Format(LOCTEXT("RangeValue", "{0}m"), FText::AsNumber(Range / 100.0f, &OneDigit)), Range / RootMaxShownRange,
		FLinearColor(0.2f, 0.65f, 0.85f));
	AddStat(WidgetTree, *Column, LOCTEXT("Mining", "채굴 보너스"),
		FText::Format(LOCTEXT("MiningValue", "+{0}"), FText::AsNumber(Tier->MiningBonus)), Tier->MiningBonus / RootMaxShownMining,
		FLinearColor(0.25f, 0.7f, 0.2f));

	const FText Special = DescribeSpecial(Data);
	if (!Special.IsEmpty())
	{
		UTextBlock* SpecialText = URootUIStyle::CreateText(WidgetTree, Special, 15);
		SpecialText->SetColorAndOpacity(FSlateColor(Data.GetRankColor()));
		SpecialText->SetWrapTextAt(RootWeaponTipWidth);
		Column->AddChildToVerticalBox(SpecialText)->SetPadding(FMargin(0.0f, 10.0f, 0.0f, 0.0f));
	}

	if (const FRootWeaponTier* NextTier = Owner->GetArmory()->GetNextTier(&Weapon))
	{
		AddNote(WidgetTree, *Column, FText::Format(LOCTEXT("Next", "다음 단계: 공격력 {0}, 성공 확률 {1}\n재료: {2}"),
			FText::AsNumber(NextTier->AttackDamage), FText::AsPercent(1.0f - NextTier->FailChance),
			URootInventoryComponent::DescribeItems(NextTier->Cost)));
	}

	return URootUIStyle::CreatePanel(WidgetTree, *Column, FLinearColor::FromSRGBColor(FColor(24, 17, 12, 240)),
		FLinearColor::FromSRGBColor(FColor(190, 140, 70)), 2.0f, FMargin(18.0f, 14.0f));
}

#undef LOCTEXT_NAMESPACE
