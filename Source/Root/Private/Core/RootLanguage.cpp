#include "Core/RootLanguage.h"

#include "Internationalization/Culture.h"
#include "Internationalization/Internationalization.h"
#include "Internationalization/Text.h"
#include "Internationalization/TextLocalizationManager.h"
#include "Kismet/KismetInternationalizationLibrary.h"
#include "Misc/Crc.h"
#include "UObject/TextProperty.h"
#include "UObject/UnrealType.h"

namespace
{
	const TCHAR* const RootKorean = TEXT("ko");
	const TCHAR* const RootEnglish = TEXT("en");

	// build_locres.py가 쓰는 이름과 같아야 함
	const TCHAR* const RootDataNamespace = TEXT("RootData");

	bool HasHangul(const FString& Text)
	{
		constexpr TCHAR First = 0xAC00;
		constexpr TCHAR Last = 0xD7A3;
		for (const TCHAR Letter : Text)
		{
			if (Letter >= First && Letter <= Last)
			{
				return true;
			}
		}
		return false;
	}

	// build_locres.py의 make_data_key와 같은 계산
	FString MakeDataKey(const FString& Source)
	{
		return FString::Printf(TEXT("%08X_%d"), FCrc::StrCrc32(*Source), Source.Len());
	}

	// 코드의 LOCTEXT는 이미 이름공간과 키가 있으므로 건드리지 않음
	bool IsWrittenInAsset(const FText& Text)
	{
		if (Text.IsCultureInvariant())
		{
			return true;
		}
		const TOptional<FString> Namespace = FTextInspector::GetNamespace(Text);
		return Namespace.IsSet() && (Namespace->IsEmpty() || Namespace->Contains(TEXT("[")) || *Namespace == RootDataNamespace);
	}

#if WITH_EDITOR
	bool bRootEditorEnglish = false;
#endif
}

bool FRootLanguage::IsEnglish()
{
#if WITH_EDITOR
	if (GIsEditor)
	{
		return bRootEditorEnglish && FTextLocalizationManager::Get().IsGameLocalizationPreviewEnabled();
	}
#endif
	return FInternationalization::Get().GetCurrentLanguage()->GetTwoLetterISOLanguageName() == RootEnglish;
}

void FRootLanguage::SetEnglish(bool bEnglish)
{
	const FString Language = bEnglish ? RootEnglish : RootKorean;
#if WITH_EDITOR
	if (GIsEditor)
	{
		// 에디터의 언어까지 바뀌지 않도록 게임의 글만 미리 보기로 바꿈
		bRootEditorEnglish = bEnglish;
		if (bEnglish)
		{
			FTextLocalizationManager::Get().EnableGameLocalizationPreview(Language);
		}
		else
		{
			FTextLocalizationManager::Get().DisableGameLocalizationPreview();
		}
		return;
	}
#endif
	constexpr bool bSaveToConfig = true;
	UKismetInternationalizationLibrary::SetCurrentLanguageAndLocale(Language, bSaveToConfig);
}

void FRootLanguage::MakeTranslatable(UObject& Object)
{
	for (TPropertyValueIterator<const FTextProperty> It(Object.GetClass(), &Object); It; ++It)
	{
		FText& Text = *const_cast<FText*>(static_cast<const FText*>(It.Value()));
		if (Text.IsEmpty() || !IsWrittenInAsset(Text))
		{
			continue;
		}

		const FString* Source = FTextInspector::GetSourceString(Text);
		if (Source && HasHangul(*Source))
		{
			// Text를 바꾸면 Source가 가리키는 글도 사라지므로 따로 만든 뒤 옮김
			const FText Translatable = FText::AsLocalizable_Advanced(RootDataNamespace, MakeDataKey(*Source), **Source);
			Text = Translatable;
		}
	}
}
