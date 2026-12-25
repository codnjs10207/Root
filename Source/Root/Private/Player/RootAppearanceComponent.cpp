#include "Player/RootAppearanceComponent.h"

#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "GameFramework/Character.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Museum/RootMuseumReward.h"
#include "Player/RootPlayerBody.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootAppearance"

namespace
{
	const FName RootHeadBone(TEXT("head"));
	const FName RootBackBone(TEXT("spine_03"));

	FRootDecorOption FindDecor(const FText& Name, const TCHAR* AssetName)
	{
		const ConstructorHelpers::FObjectFinder<UStaticMesh> MeshFinder(
			*FString::Printf(TEXT("/Game/Root/Art/Props/SM_%s.SM_%s"), AssetName, AssetName));
		const ConstructorHelpers::FObjectFinder<UTexture2D> IconFinder(
			*FString::Printf(TEXT("/Game/Root/Art/Icons/T_Icon_%s.T_Icon_%s"), AssetName, AssetName));

		FRootDecorOption Option;
		Option.Name = Name;
		Option.Mesh = MeshFinder.Object;
		Option.Icon = IconFinder.Object;
		return Option;
	}

	template <typename OptionType>
	const OptionType* FindOption(const TArray<OptionType>& Options, int32 Index)
	{
		return Options.IsValidIndex(Index) ? &Options[Index] : nullptr;
	}
}

URootAppearanceComponent::URootAppearanceComponent()
{
	PrimaryComponentTick.bCanEverTick = false;

	BodyColors =
	{
		{ LOCTEXT("Cream", "크림"), FLinearColor(1.0f, 1.0f, 1.0f) },
		{ LOCTEXT("Mint", "민트"), FLinearColor(0.42f, 0.95f, 0.72f) },
		{ LOCTEXT("Sky", "하늘"), FLinearColor(0.40f, 0.74f, 1.0f) },
		{ LOCTEXT("Pink", "분홍"), FLinearColor(1.0f, 0.50f, 0.62f) },
		{ LOCTEXT("Yellow", "노랑"), FLinearColor(1.0f, 0.74f, 0.18f) },
		{ LOCTEXT("Purple", "보라"), FLinearColor(0.62f, 0.46f, 1.0f) },
		{ LOCTEXT("Red", "빨강"), FLinearColor(0.85f, 0.13f, 0.10f) },
		{ LOCTEXT("Black", "검정"), FLinearColor(0.09f, 0.10f, 0.12f) },
		{ LOCTEXT("Gold", "금빛"), FLinearColor(1.0f, 0.62f, 0.20f), 1.0f, RootMuseumReward::CuratorOutfitCount }
	};
	EyeColors =
	{
		{ LOCTEXT("EyeCyan", "하늘빛"), FLinearColor(0.05f, 0.75f, 1.0f) },
		{ LOCTEXT("EyeGreen", "초록빛"), FLinearColor(0.10f, 1.0f, 0.25f) },
		{ LOCTEXT("EyeAmber", "호박빛"), FLinearColor(1.0f, 0.55f, 0.04f) },
		{ LOCTEXT("EyeRed", "붉은빛"), FLinearColor(1.0f, 0.06f, 0.03f) },
		{ LOCTEXT("EyePurple", "보랏빛"), FLinearColor(0.50f, 0.12f, 1.0f) },
		{ LOCTEXT("EyePink", "분홍빛"), FLinearColor(1.0f, 0.16f, 0.45f) },
		{ LOCTEXT("EyeWhite", "하얀빛"), FLinearColor(1.0f, 0.95f, 0.85f) }
	};

	FRootDecorOption None;
	None.Name = LOCTEXT("None", "없음");
	HeadDecors =
	{
		None,
		FindDecor(LOCTEXT("Goggles", "고글"), TEXT("HeadGoggles")),
		FindDecor(LOCTEXT("TopHat", "신사 모자"), TEXT("HeadTopHat")),
		FindDecor(LOCTEXT("PropCap", "프로펠러 모자"), TEXT("HeadPropCap")),
		FindDecor(LOCTEXT("Flowers", "꽃 화관"), TEXT("HeadFlowers")),
		FindDecor(LOCTEXT("Straw", "밀짚모자"), TEXT("HeadStraw")),
		FindDecor(LOCTEXT("Crown", "톱니 왕관"), TEXT("HeadCrown")),
		FindDecor(LOCTEXT("Ribbon", "리본"), TEXT("HeadRibbon")),
		FindDecor(LOCTEXT("Santa", "산타 모자"), TEXT("HeadSanta")),
		FindDecor(LOCTEXT("Curator", "박물관장 모자"), TEXT("HeadCurator"))
	};
	HeadDecors.Last().RequiredExhibits = RootMuseumReward::CuratorOutfitCount;
	BackDecors =
	{
		None,
		FindDecor(LOCTEXT("Wings", "태엽 날개"), TEXT("BackWings")),
		FindDecor(LOCTEXT("Balloons", "풍선"), TEXT("BackBalloons")),
		FindDecor(LOCTEXT("Flag", "깃발"), TEXT("BackFlag")),
		FindDecor(LOCTEXT("Sprout", "새싹 화분"), TEXT("BackSprout")),
		FindDecor(LOCTEXT("Rockets", "로켓"), TEXT("BackRockets")),
		FindDecor(LOCTEXT("Lantern", "랜턴"), TEXT("BackLantern"))
	};
}

void URootAppearanceComponent::Apply(const FRootAppearance& Appearance)
{
	ShowDecor(HeadDecor, RootHeadBone, HeadDecors, Appearance.HeadDecor);
	ShowDecor(BackDecor, RootBackBone, BackDecors, Appearance.BackDecor);

	UMaterialInstanceDynamic* Material =
		RootPlayerBody::FindVisible(*CastChecked<ACharacter>(GetOwner()))->CreateDynamicMaterialInstance(0);
	if (!Material)
	{
		return;
	}

	if (Appearance.CustomBodyColor.A > 0)
	{
		Material->SetVectorParameterValue(TEXT("BodyColor"),
			FLinearColor::FromSRGBColor(Appearance.CustomBodyColor) / GetBodyPlateColor());
		Material->SetScalarParameterValue(TEXT("BodyMetallic"), 0.0f);
	}
	else if (const FRootColorOption* BodyColor = FindOption(BodyColors, Appearance.BodyColor))
	{
		Material->SetVectorParameterValue(TEXT("BodyColor"), BodyColor->Color);
		Material->SetScalarParameterValue(TEXT("BodyMetallic"), BodyColor->Metallic);
	}

	if (Appearance.CustomEyeColor.A > 0)
	{
		Material->SetVectorParameterValue(TEXT("EyeColor"), FLinearColor::FromSRGBColor(Appearance.CustomEyeColor));
		Material->SetScalarParameterValue(TEXT("EyeTint"), 1.0f);
	}
	// 처음 눈빛은 텍스처의 색을 그대로 씀
	else if (const FRootColorOption* EyeColor = FindOption(EyeColors, Appearance.EyeColor))
	{
		Material->SetVectorParameterValue(TEXT("EyeColor"), EyeColor->Color);
		Material->SetScalarParameterValue(TEXT("EyeTint"), Appearance.EyeColor == 0 ? 0.0f : 1.0f);
	}
}

void URootAppearanceComponent::ShowDecor(TObjectPtr<UStaticMeshComponent>& Component, FName Bone,
	const TArray<FRootDecorOption>& Options, int32 Index)
{
	if (!Component)
	{
		USkeletalMeshComponent* Body = RootPlayerBody::FindVisible(*CastChecked<ACharacter>(GetOwner()));
		const USkeletalMesh* BodyMesh = Body->GetSkeletalMeshAsset();
		if (!BodyMesh)
		{
			return;
		}

		const FReferenceSkeleton& Skeleton = BodyMesh->GetRefSkeleton();
		const int32 BoneIndex = Skeleton.FindBoneIndex(Bone);
		const int32 LeftArm = Skeleton.FindBoneIndex(TEXT("upperarm_l"));
		const int32 RightArm = Skeleton.FindBoneIndex(TEXT("upperarm_r"));
		if (BoneIndex == INDEX_NONE || LeftArm == INDEX_NONE || RightArm == INDEX_NONE)
		{
			return;
		}

		// 뼈마다 축의 방향이 다르므로, 기본 자세의 두 어깨로 몸의 앞쪽을 정함. 장식은 +X가 앞
		const FVector Right = RootPlayerBody::GetReferenceTransform(Skeleton, RightArm).GetLocation()
			- RootPlayerBody::GetReferenceTransform(Skeleton, LeftArm).GetLocation();
		const FTransform BoneTransform = RootPlayerBody::GetReferenceTransform(Skeleton, BoneIndex);
		const FTransform Desired(FRotationMatrix::MakeFromZY(FVector::UpVector, Right).ToQuat(), BoneTransform.GetLocation());

		Component = NewObject<UStaticMeshComponent>(GetOwner());
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		Component->SetupAttachment(Body, Bone);
		Component->RegisterComponent();
		Component->SetRelativeTransform(Desired.GetRelativeTransform(BoneTransform));
	}

	const FRootDecorOption* Option = FindOption(Options, Index);
	Component->SetStaticMesh(Option ? Option->Mesh.Get() : nullptr);
}

#undef LOCTEXT_NAMESPACE
