#include "Museum/RootPlayerStatue.h"

#include "Components/PoseableMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootAppearanceComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerBody.h"
#include "Player/RootPlayerController.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootPlayerStatue"

namespace
{
	// 받침대의 윗면
	constexpr float RootPlinthTop = 130.0f;
}

ARootPlayerStatue::ARootPlayerStatue()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlinthMesh(TEXT("/Game/Root/Art/Props/SM_StatuePlinth.SM_StatuePlinth"));
	Plinth = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Plinth"));
	SetRootComponent(Plinth);
	Plinth->SetStaticMesh(PlinthMesh.Object);
	Plinth->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Body = CreateDefaultSubobject<UPoseableMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Plinth);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	HeadDecor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadDecor"));
	HeadDecor->SetupAttachment(Body);
	HeadDecor->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	BackDecor = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BackDecor"));
	BackDecor->SetupAttachment(Body);
	BackDecor->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	static ConstructorHelpers::FObjectFinder<UMaterialInterface> MaterialFinder(TEXT("/Game/Root/Art/Props/M_StatueGold.M_StatueGold"));
	StatueMaterial = MaterialFinder.Object;
}

void ARootPlayerStatue::BeginPlay()
{
	Super::BeginPlay();

	Model = GetWorld()->GetFirstPlayerController();
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnExhibitsChanged.AddUObject(this, &ARootPlayerStatue::UpdateStatue);
	}
	if (ARootPlayerState* RootPlayerState = Model.IsValid() ? Model->GetPlayerState<ARootPlayerState>() : nullptr)
	{
		RootPlayerState->OnAppearanceChanged.AddUObject(this, &ARootPlayerStatue::UpdateStatue);
	}
	UpdateStatue();
}

void ARootPlayerStatue::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnExhibitsChanged.RemoveAll(this);
	}
	if (ARootPlayerState* RootPlayerState = Model.IsValid() ? Model->GetPlayerState<ARootPlayerState>() : nullptr)
	{
		RootPlayerState->OnAppearanceChanged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

bool ARootPlayerStatue::IsMuseumComplete() const
{
	const ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>();
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameMode && RootGameState && !RootGameMode->GetRelics().IsEmpty()
		&& RootGameState->GetExhibits().Num() >= RootGameMode->GetRelics().Num();
}

void ARootPlayerStatue::UpdateStatue()
{
	const bool bBuilt = IsMuseumComplete();
	SetActorHiddenInGame(!bBuilt);
	SetActorEnableCollision(bBuilt);

	const ARootCharacter* Character = Model.IsValid() ? Cast<ARootCharacter>(Model->GetPawn()) : nullptr;
	USkeletalMeshComponent* Source = Character ? RootPlayerBody::FindVisible(*Character) : nullptr;
	USkeletalMesh* SourceMesh = Source ? Source->GetSkeletalMeshAsset() : nullptr;
	if (!bBuilt || !SourceMesh)
	{
		return;
	}

	Body->SetSkinnedAssetAndUpdate(SourceMesh);
	for (int32 Index = 0; Index < Body->GetNumMaterials(); ++Index)
	{
		Body->SetMaterial(Index, StatueMaterial);
	}

	// 다른 몸의 자세를 그대로 빌려 쓰는 몸은 뼈의 값이 비어 있으므로 기본 자세로 둠
	if (Source->GetBoneSpaceTransforms().Num() == SourceMesh->GetRefSkeleton().GetNum())
	{
		Body->CopyPoseFromSkeletalComponent(Source);
	}

	// 캐릭터 메시는 +Y를 보므로 발바닥을 받침대에 맞추고 동상의 앞(+X)으로 돌림
	const FTransform SourceTransform = Source->GetComponentTransform().GetRelativeTransform(Character->GetActorTransform());
	Body->SetRelativeTransform(FTransform(SourceTransform.GetRotation(), FVector(0.0, 0.0, RootPlinthTop),
		SourceTransform.GetScale3D() * BodyScale));

	const URootAppearanceComponent& Appearance = *Character->GetAppearance();
	CopyDecor(*HeadDecor, Appearance.GetHeadDecor());
	CopyDecor(*BackDecor, Appearance.GetBackDecor());
}

void ARootPlayerStatue::CopyDecor(UStaticMeshComponent& Decor, const UStaticMeshComponent* Source)
{
	Decor.SetStaticMesh(Source ? Source->GetStaticMesh() : nullptr);
	if (!Decor.GetStaticMesh())
	{
		return;
	}

	Decor.AttachToComponent(Body, FAttachmentTransformRules::KeepRelativeTransform, Source->GetAttachSocketName());
	Decor.SetRelativeTransform(Source->GetRelativeTransform());
	for (int32 Index = 0; Index < Decor.GetNumMaterials(); ++Index)
	{
		Decor.SetMaterial(Index, StatueMaterial);
	}
}

FText ARootPlayerStatue::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Read", "동상의 글 읽기");
}

void ARootPlayerStatue::Interact(APawn* Interactor)
{
	if (ARootPlayerController* Reader = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr)
	{
		Reader->ShowNotice(LOCTEXT("Title", "거신의 관리자"),
			LOCTEXT("Text", "잊힌 유물 열두 점을 모두 찾아 돌려준 관리자에게.\n\n\"멈추지 말 것, 서두르지도 말 것.\"\n\n중앙 관제소와 박물관이 함께 세움"));
	}
}

#undef LOCTEXT_NAMESPACE
