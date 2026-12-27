#include "Building/RootBuildableData.h"

#include "Core/RootLanguage.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"

UStaticMesh* URootBuildableData::GetMesh() const
{
	return EnglishMesh && FRootLanguage::IsEnglish() ? EnglishMesh : Mesh;
}

UTexture2D* URootBuildableData::GetIcon() const
{
	return EnglishIcon && FRootLanguage::IsEnglish() ? EnglishIcon : Icon;
}
