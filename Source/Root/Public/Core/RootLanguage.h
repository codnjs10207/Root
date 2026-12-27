#pragma once

#include "CoreMinimal.h"

// 게임의 언어. 원문은 한국어이고 번역은 Content/Localization/Game에 있음
// 번역을 고치거나 새 글을 넣은 뒤에는 SourceArt/Localization/build_locres.py를 실행해야 함
class ROOT_API FRootLanguage
{
public:
	static bool IsEnglish();

	// 바로 바뀌고 다음에 켤 때도 남음. 에디터 안의 Play에서는 멈출 때까지만 바뀜
	static void SetEnglish(bool bEnglish);

	// 데이터 에셋과 맵에 적은 한국어를 번역할 수 있는 글로 바꿈. 구조체와 배열 안의 글도 포함
	// 원문으로 번역을 찾으므로 에셋에는 한국어만 적으면 됨
	static void MakeTranslatable(UObject& Object);
};
