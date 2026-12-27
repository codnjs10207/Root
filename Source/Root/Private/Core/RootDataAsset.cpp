#include "Core/RootDataAsset.h"

#include "Core/RootLanguage.h"

void URootDataAsset::PostLoad()
{
	Super::PostLoad();
	FRootLanguage::MakeTranslatable(*this);
}
