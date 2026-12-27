#include "Pet/RootIncubator.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Effect/RootEffect.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Materials/MaterialInterface.h"
#include "Pet/RootPet.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMenuWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootIncubator"

namespace
{
	// 둥지의 바닥 높이
	constexpr double RootIncubatorNestHeight = 63.0;

	// 갓 태어난 펫이 부화기 앞에 놓이는 거리
	constexpr double RootHatchDistance = 110.0;

	constexpr float RootIncubatorWarmLight = 500.0f;
	constexpr float RootIncubatorReadyLight = 1800.0f;
}

ARootIncubator::ARootIncubator()
{
	SetBuildingArt(TEXT("SM_Incubator"), TEXT("M_Home2"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> GlassMesh(TEXT("/Game/Root/Art/Props/SM_IncubatorGlass"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> GlassMaterial(TEXT("/Game/Root/Art/Props/M_GreenhouseGlass"));
	Glass = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Glass"));
	Glass->SetupAttachment(Mesh);
	Glass->SetStaticMesh(GlassMesh.Object);
	Glass->SetMaterial(0, GlassMaterial.Object);
	Glass->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Glass->SetCastShadow(false);

	EggMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EggMesh"));
	EggMesh->SetupAttachment(Mesh);
	EggMesh->SetRelativeLocation(FVector(0.0, 0.0, RootIncubatorNestHeight));
	EggMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	WarmLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("WarmLight"));
	WarmLight->SetupAttachment(Mesh);
	WarmLight->SetRelativeLocation(FVector(0.0, 0.0, 122.0));
	WarmLight->SetLightColor(FLinearColor(1.0f, 0.6f, 0.28f));
	WarmLight->SetAttenuationRadius(260.0f);
	WarmLight->SetCastShadows(false);
	WarmLight->SetVisibility(false);
}

void ARootIncubator::BeginPlay()
{
	Super::BeginPlay();

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.AddDynamic(this, &ARootIncubator::HandleDayChanged);
	}
	UpdateEgg();
}

int32 ARootIncubator::GetDaysLeft() const
{
	return Egg ? FMath::Max(Egg->HatchDays - DaysPassed, 0) : 0;
}

FText ARootIncubator::GetInteractionText(const APawn* Interactor) const
{
	if (!Egg)
	{
		return LOCTEXT("Insert", "부화기에 알 넣기");
	}
	return GetDaysLeft() > 0
		? FText::Format(LOCTEXT("Waiting", "{0} 살펴보기, {1}일 남음"), Egg->DisplayName, FText::AsNumber(GetDaysLeft()))
		: LOCTEXT("Hatch", "알 깨우기");
}

void ARootIncubator::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	ARootPlayerState* User = Interactor ? Interactor->GetPlayerState<ARootPlayerState>() : nullptr;
	if (!PlayerController || !User)
	{
		return;
	}

	if (Egg && GetDaysLeft() == 0)
	{
		Hatch(*Interactor);
		return;
	}

	PlayerController->OpenMenu(LOCTEXT("Title", "부화기"),
		[WeakThis = TWeakObjectPtr<ARootIncubator>(this), WeakUser = TWeakObjectPtr<ARootPlayerState>(User)](URootMenuWidget& Menu)
		{
			if (WeakThis.IsValid() && WeakUser.IsValid())
			{
				WeakThis->BuildMenu(Menu, *WeakUser);
			}
		});
}

void ARootIncubator::BuildMenu(URootMenuWidget& Menu, const ARootPlayerState& User)
{
	const TWeakObjectPtr<ARootIncubator> WeakThis(this);
	const TWeakObjectPtr<const ARootPlayerState> WeakUser(&User);
	if (Egg)
	{
		Menu.AddHeader(Egg->DisplayName);
		Menu.AddText(FText::Format(LOCTEXT("DaysLeft", "{0}일 뒤에 깨어납니다"), FText::AsNumber(GetDaysLeft())));
		Menu.AddEntry(LOCTEXT("Take", "알 꺼내기"), LOCTEXT("TakeDetail", "품은 날은 처음부터 다시 셉니다"), true,
			[WeakThis, WeakUser]()
			{
				if (WeakThis.IsValid() && WeakUser.IsValid())
				{
					WeakThis->TakeEgg(*WeakUser);
				}
			},
			FText::GetEmpty(), Egg->Icon);
		return;
	}

	Menu.AddHeader(LOCTEXT("ChooseEgg", "품을 알 고르기"));
	TArray<URootItemData*> Eggs;
	for (const FRootItemStack& Stack : User.GetInventory()->GetSlots())
	{
		if (!Stack.IsEmpty() && Stack.Item->ItemType == ERootItemType::Egg)
		{
			Eggs.AddUnique(Stack.Item.Get());
		}
	}
	if (Eggs.IsEmpty())
	{
		Menu.AddText(LOCTEXT("NoEgg", "가방에 알이 없습니다. 던전의 적이 드물게 떨어뜨립니다"));
	}
	for (URootItemData* Candidate : Eggs)
	{
		Menu.AddEntry(Candidate->DisplayName, FText::Format(LOCTEXT("EggDays", "{0}일"), FText::AsNumber(Candidate->HatchDays)), true,
			[WeakThis, WeakUser, Candidate]()
			{
				if (WeakThis.IsValid() && WeakUser.IsValid())
				{
					WeakThis->InsertEgg(*WeakUser, *Candidate);
				}
			},
			Candidate->Description, Candidate->Icon);
	}
}

void ARootIncubator::InsertEgg(const ARootPlayerState& User, URootItemData& NewEgg)
{
	if (!Egg && User.GetInventory()->RemoveItem(&NewEgg, 1))
	{
		Egg = &NewEgg;
		DaysPassed = 0;
		UpdateEgg();
		URootAudioSubsystem::PlayAt(this, ERootSound::Pet, GetActorLocation(), 0.7f, 0.05f);
	}
}

void ARootIncubator::TakeEgg(const ARootPlayerState& User)
{
	if (!Egg)
	{
		return;
	}

	if (User.GetInventory()->AddItem(Egg, 1) == 0)
	{
		ARootPlayerController::ShowMessageTo(User.GetPawn(), LOCTEXT("InventoryFull", "가방이 가득 찼습니다"));
		return;
	}
	Egg = nullptr;
	DaysPassed = 0;
	UpdateEgg();
}

void ARootIncubator::Hatch(const APawn& User)
{
	const FVector ToOwner = (User.GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
	FVector Location = GetActorLocation() + ToOwner * RootHatchDistance;
	Location.Z = User.GetActorLocation().Z;

	ARootPet* Pet = ARootPet::SpawnHatched(GetWorld(), Egg->HatchElement, FTransform(ToOwner.Rotation(), Location));
	if (!Pet)
	{
		return;
	}
	URootAchievements::Report(*this, RootDeed::Hatch);

	ARootEffect::Spawn(this, ERootEffect::Evolve, Location);
	URootAudioSubsystem::PlayAt(this, ERootSound::Pet, Location);
	const bool bFollowing = Pet->TryFollow();
	ARootPlayerController::ShowMessageTo(&User, FText::Format(
		bFollowing
			? LOCTEXT("Hatched", "{0}이(가) 태어나 따라옵니다")
			: LOCTEXT("HatchedStay", "{0}이(가) 태어났습니다. 이미 세 마리가 따라다녀 여기서 기다립니다"),
		Pet->GetPetName()));
	Pet->AskNameSoon();

	Egg = nullptr;
	DaysPassed = 0;
	UpdateEgg();
}

void ARootIncubator::HandleDayChanged(int32 NewDay)
{
	if (Egg)
	{
		++DaysPassed;
		UpdateEgg();
	}
}

void ARootIncubator::UpdateEgg()
{
	EggMesh->SetStaticMesh(Egg ? Egg->WorldMesh : nullptr);
	WarmLight->SetVisibility(Egg != nullptr);
	WarmLight->SetIntensity(GetDaysLeft() > 0 ? RootIncubatorWarmLight : RootIncubatorReadyLight);
}

TArray<FRootItemStack> ARootIncubator::GetStoredItems() const
{
	TArray<FRootItemStack> Items;
	if (Egg)
	{
		FRootItemStack& Stack = Items.AddDefaulted_GetRef();
		Stack.Item = Egg;
		Stack.Count = 1;
	}
	return Items;
}

void ARootIncubator::RestoreStoredItems(const TArray<FRootItemStack>& Items)
{
	Egg = Items.IsEmpty() ? nullptr : Items[0].Item;
	UpdateEgg();
}

void ARootIncubator::RestoreSavedStage(int32 SavedStage)
{
	DaysPassed = FMath::Max(SavedStage, 0);
	UpdateEgg();
}

#undef LOCTEXT_NAMESPACE
