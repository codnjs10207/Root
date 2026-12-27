#include "Building/RootTreasureChest.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Building/RootBuildableData.h"
#include "Building/RootBuildZone.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Combat/RootWeaponData.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootPlayerState.h"
#include "Effect/RootEmitterComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootChestData.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "Player/RootPlayerController.h"
#include "UI/RootChestWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootTreasureChest"

namespace
{
	// 뚜껑이 흔들리다가 열리고 창이 뜬 뒤, 빛이 서서히 사라짐
	constexpr float RootChestShakeTime = 0.55f;
	constexpr float RootChestOpenTime = 0.45f;
	constexpr float RootChestWindowTime = 1.7f;
	constexpr float RootChestFadeTime = 6.0f;

	constexpr float RootLidOpenAngle = 108.0f;
	constexpr float RootChestGlowIntensity = 9000.0f;

	// 상자 안의 빛은 그대로 두고 밖으로 새는 빛만 옅게 함
	constexpr float RootChestBeamOpacity = 0.18f;

	constexpr double RootChestPlaceDistance = 150.0;
	const FVector RootChestHalfSize(40.0, 50.0, 30.0);

	// SM_chest_old에서 뚜껑의 경첩이 있는 자리
	const FVector RootLidHinge(-28.0, 0.0, 39.0);
}

ARootTreasureChest::ARootTreasureChest()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	SetBuildingArt(TEXT("SM_Chest"), TEXT("M_Home4"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> LidMesh(TEXT("/Game/Root/Art/Props/SM_ChestLid.SM_ChestLid"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> ChestMaterial(TEXT("/Game/Root/Art/Props/M_Home4.M_Home4"));
	Lid = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Lid"));
	Lid->SetupAttachment(Mesh);
	Lid->SetRelativeLocation(RootLidHinge);
	Lid->SetStaticMesh(LidMesh.Object);
	Lid->SetMaterial(0, ChestMaterial.Object);
	Lid->SetCollisionProfileName(TEXT("NoCollision"));

	LootPile = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("LootPile"));
	LootPile->SetupAttachment(Mesh);
	LootPile->SetCollisionProfileName(TEXT("NoCollision"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BeamMesh(TEXT("/Engine/BasicShapes/Cone.Cone"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> BeamMaterial(
		TEXT("/Game/Root/Art/Weather/M_WeatherParticle.M_WeatherParticle"));
	Beam = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Beam"));
	Beam->SetupAttachment(Mesh);
	Beam->SetStaticMesh(BeamMesh.Object);
	Beam->SetMaterial(0, BeamMaterial.Object);
	Beam->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, 150.0f), FRotator(180.0f, 0.0f, 0.0f));
	Beam->SetRelativeScale3D(FVector(1.3f, 1.7f, 2.4f));
	Beam->SetCollisionProfileName(TEXT("NoCollision"));
	Beam->SetCastShadow(false);
	Beam->SetVisibility(false);

	Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(Mesh);
	Glow->SetRelativeLocation(FVector(6.0f, 0.0f, 62.0f));
	Glow->SetAttenuationRadius(700.0f);
	Glow->SetCastShadows(false);
	Glow->SetVisibility(false);

	Glitter = CreateDefaultSubobject<URootEmitterComponent>(TEXT("Glitter"));
	Glitter->SetupAttachment(Mesh);
	Glitter->SetRelativeLocation(FVector(0.0f, 0.0f, 40.0f));
	Glitter->SetRelativeRotation(FRotator(90.0f, 0.0f, 0.0f));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> GlitterMesh(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Glitter->SetStaticMesh(GlitterMesh.Object);
	Glitter->Settings.Count = 40;
	Glitter->Settings.MinSpeed = 60.0f;
	Glitter->Settings.MaxSpeed = 170.0f;
	Glitter->Settings.PitchSpread = 24.0f;
	Glitter->Settings.YawSpread = 24.0f;
	Glitter->Settings.Gravity = 40.0f;
	Glitter->Settings.Life = 1.6f;
	Glitter->Settings.StartScale = FVector(0.045f);
	Glitter->Settings.EndScale = FVector(0.008f);
	Glitter->Settings.Glow = 6.0f;
	Glitter->Settings.Opacity = 0.9f;

	Storage = CreateDefaultSubobject<URootInventoryComponent>(TEXT("Storage"));
}

void ARootTreasureChest::OpenFromBag(APawn& Opener, URootItemData& ChestItem)
{
	URootChestData* Data = ChestItem.ChestData;
	const ARootPlayerState* RootPlayerState = Opener.GetPlayerState<ARootPlayerState>();
	URootInventoryComponent* Bag = RootPlayerState ? RootPlayerState->GetInventory() : nullptr;
	if (!Bag || !Data || !Data->Key || !Data->Buildable)
	{
		return;
	}

	if (Bag->GetItemCount(Data->Key) <= 0)
	{
		ARootPlayerController::ShowMessageTo(&Opener, FText::Format(
			LOCTEXT("NeedsKey", "{0}|hpp(이,가) 있어야 열 수 있습니다. 던전의 몬스터가 떨어뜨립니다"), Data->Key->DisplayName));
		return;
	}

	// 던전에서 열면 나중에 재배치할 수 없으므로 건물을 놓을 수 있는 곳에서만 엶
	if (!ARootBuildZone::AllowsBuildingAt(Opener.GetWorld(), Opener.GetActorLocation()))
	{
		ARootPlayerController::ShowMessageTo(&Opener, LOCTEXT("NotHere", "보물 상자는 농장이나 집 안에서 열 수 있습니다"));
		return;
	}

	// 플레이어를 바라보며 바닥에 놓음
	UWorld* World = Opener.GetWorld();
	const FVector Front = Opener.GetActorLocation() + Opener.GetActorForwardVector() * RootChestPlaceDistance;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootChestPlace), false, &Opener);
	FHitResult Floor;
	const bool bHasFloor = World->LineTraceSingleByChannel(Floor, Front + FVector(0.0, 0.0, 60.0), Front - FVector(0.0, 0.0, 260.0),
		ECC_Pawn, QueryParams);
	const FQuat Facing = (-Opener.GetActorForwardVector()).ToOrientationQuat();
	const FVector BoxCenter = Floor.ImpactPoint + FVector(0.0, 0.0, RootChestHalfSize.Z + 8.0);
	if (!bHasFloor || World->OverlapBlockingTestByChannel(BoxCenter, Facing, ECC_Pawn, FCollisionShape::MakeBox(RootChestHalfSize), QueryParams))
	{
		ARootPlayerController::ShowMessageTo(&Opener, LOCTEXT("NoRoom", "상자를 놓을 자리가 없습니다. 앞이 트인 곳에서 여세요"));
		return;
	}

	ARootTreasureChest* Chest = Cast<ARootTreasureChest>(
		ARootBuilding::Spawn(World, Data->Buildable, FTransform(Facing, Floor.ImpactPoint)));
	if (Chest && Bag->RemoveItem(&ChestItem, 1) && Bag->RemoveItem(Data->Key, 1))
	{
		Chest->Unlock(Opener, *Data);
	}
}

void ARootTreasureChest::Unlock(APawn& Opener, URootChestData& NewChestData)
{
	ChestData = &NewChestData;
	GradeIndex = ChestData->PickGrade();
	URootAchievements::Report(*this, RootDeed::OpenChest);
	if (ARootPlayerState* RootPlayerState = Opener.GetPlayerState<ARootPlayerState>())
	{
		FillLoot(*RootPlayerState);
	}

	Viewer = &Opener;
	ApplyGrade();
	URootAudioSubsystem::PlayAt(this, ERootSound::Door, GetActorLocation());
	SetActorTickEnabled(true);
}

void ARootTreasureChest::FillLoot(ARootPlayerState& Opener)
{
	const FRootChestGrade* Grade = GetGrade();
	if (!Grade)
	{
		return;
	}

	// 무기는 같은 것을 두 개 가질 일이 없으므로 이미 가진 것은 나오지 않음
	TArray<FRootChestLoot> Candidates = Grade->Loot;
	Candidates.RemoveAll([&Opener](const FRootChestLoot& Candidate)
	{
		return Candidate.Item && Candidate.Item->WeaponData && Opener.GetInventory()->GetItemCount(Candidate.Item) > 0;
	});
	for (int32 Kind = 0; Kind < Grade->KindCount && !Candidates.IsEmpty(); ++Kind)
	{
		float TotalWeight = 0.0f;
		for (const FRootChestLoot& Candidate : Candidates)
		{
			TotalWeight += Candidate.Weight;
		}

		float Roll = FMath::FRand() * TotalWeight;
		int32 Picked = 0;
		while (Picked < Candidates.Num() - 1 && Roll > Candidates[Picked].Weight)
		{
			Roll -= Candidates[Picked].Weight;
			++Picked;
		}

		Storage->AddItem(Candidates[Picked].Item, FMath::RandRange(Candidates[Picked].MinCount, FMath::Max(Candidates[Picked].MinCount, Candidates[Picked].MaxCount)));
		Candidates.RemoveAt(Picked);
	}

	const int32 Coins = FMath::RandRange(Grade->MinCoins, FMath::Max(Grade->MinCoins, Grade->MaxCoins));
	Opener.AddCoins(Coins);
	ARootPlayerController::ShowMessageTo(Opener.GetPawn(), FText::Format(LOCTEXT("Found", "{0} 보물 상자! {1} 코인을 얻었습니다"),
		Grade->DisplayName, FText::AsNumber(Coins)));
}

const FRootChestGrade* ARootTreasureChest::GetGrade() const
{
	return ChestData && ChestData->Grades.IsValidIndex(GradeIndex) ? &ChestData->Grades[GradeIndex] : nullptr;
}

void ARootTreasureChest::ApplyGrade()
{
	const FRootChestGrade* Grade = GetGrade();
	if (!Grade)
	{
		return;
	}

	LootPile->SetStaticMesh(Grade->LootMesh);
	LootPile->SetMaterial(0, Lid->GetMaterial(0));
	Glow->SetLightColor(Grade->LightColor);
	if (UMaterialInstanceDynamic* GlitterMaterial = Cast<UMaterialInstanceDynamic>(Glitter->GetMaterial(0)))
	{
		GlitterMaterial->SetVectorParameterValue(TEXT("Color"), Grade->LightColor);
	}
	if (UMaterialInstanceDynamic* BeamMaterial = Beam->CreateDynamicMaterialInstance(0))
	{
		BeamMaterial->SetVectorParameterValue(TEXT("Color"), Grade->LightColor);
		BeamMaterial->SetScalarParameterValue(TEXT("Glow"), 2.5f);
		BeamMaterial->SetScalarParameterValue(TEXT("Opacity"), 0.0f);
	}
}

void ARootTreasureChest::SetLidAngle(float Angle)
{
	Lid->SetRelativeRotation(FRotator(Angle, 0.0f, 0.0f));
}

void ARootTreasureChest::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const float PreviousTime = OpenTime;
	OpenTime += DeltaSeconds;
	if (OpenTime < RootChestShakeTime)
	{
		// 자물쇠가 돌아가는 동안 덜컹거림
		SetLidAngle(FMath::Max(FMath::Sin(OpenTime * 45.0f), 0.0f) * 5.0f * OpenTime / RootChestShakeTime);
		return;
	}

	if (PreviousTime < RootChestShakeTime)
	{
		Glow->SetVisibility(true);
		Beam->SetVisibility(true);
		Glitter->SetEmitting(true);
		URootAudioSubsystem::PlayAt(this, ERootSound::Craft, GetActorLocation());
	}

	// 활짝 젖혀졌다가 살짝 되돌아옴
	const float LidProgress = FMath::Clamp((OpenTime - RootChestShakeTime) / RootChestOpenTime, 0.0f, 1.0f);
	const float Overshoot = 1.0f + 0.12f * FMath::Sin(LidProgress * UE_PI);
	SetLidAngle(RootLidOpenAngle * FMath::InterpEaseOut(0.0f, 1.0f, LidProgress, 2.5f) * Overshoot);

	const float FadeProgress = FMath::Clamp((OpenTime - RootChestShakeTime - RootChestOpenTime) / RootChestFadeTime, 0.0f, 1.0f);
	const float Strength = LidProgress * (1.0f - FMath::SmoothStep(0.0f, 1.0f, FadeProgress));
	Glow->SetIntensity(RootChestGlowIntensity * Strength);
	if (UMaterialInstanceDynamic* BeamMaterial = Cast<UMaterialInstanceDynamic>(Beam->GetMaterial(0)))
	{
		BeamMaterial->SetScalarParameterValue(TEXT("Opacity"), RootChestBeamOpacity * LidProgress * (1.0f - FadeProgress));
	}

	if (PreviousTime < RootChestWindowTime && OpenTime >= RootChestWindowTime)
	{
		ShowContents();
	}
	if (FadeProgress >= 1.0f)
	{
		Glow->SetVisibility(false);
		Beam->SetVisibility(false);
		Glitter->SetEmitting(false);
		SetActorTickEnabled(false);
	}
}

void ARootTreasureChest::ShowContents()
{
	Interact(Viewer.Get());
	Viewer.Reset();
}

void ARootTreasureChest::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	const ARootPlayerState* RootPlayerState = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!PlayerController || !RootPlayerState || PlayerController->IsModalOpen())
	{
		return;
	}

	const FRootChestGrade* Grade = GetGrade();
	URootChestWidget* Window = CreateWidget<URootChestWidget>(PlayerController, URootChestWidget::StaticClass());
	Window->SetContents(Grade ? FText::Format(LOCTEXT("GradeTitle", "{0} 보물 상자"), Grade->DisplayName) : LOCTEXT("Title", "보물 상자"),
		*Storage, *RootPlayerState->GetInventory());
	PlayerController->OpenModal(Window, PlayerController->GetInteractAction());
}

FText ARootTreasureChest::GetInteractionText(const APawn* Interactor) const
{
	return LOCTEXT("Open", "보물 상자 열기");
}

TArray<FRootItemStack> ARootTreasureChest::GetStoredItems() const
{
	return Storage->GetSlots();
}

void ARootTreasureChest::RestoreStoredItems(const TArray<FRootItemStack>& Items)
{
	Storage->RestoreSlots(Items);
}

void ARootTreasureChest::RestoreSavedStage(int32 SavedStage)
{
	// 이미 연 상자이므로 빛 없이 열린 모습으로 놓임
	GradeIndex = SavedStage;
	ApplyGrade();
	SetLidAngle(RootLidOpenAngle);
}

#undef LOCTEXT_NAMESPACE
