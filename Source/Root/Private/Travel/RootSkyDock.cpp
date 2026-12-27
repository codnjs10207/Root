#include "Travel/RootSkyDock.h"

#include "Audio/RootAudioSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootKeys.h"
#include "Core/RootPlayerState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "Inventory/RootItemData.h"
#include "Map/RootMapMarkerComponent.h"
#include "Materials/MaterialInterface.h"
#include "Museum/RootMuseumReward.h"
#include "Pet/RootPet.h"
#include "Player/RootPlayerController.h"
#include "Quest/RootGuideComponent.h"
#include "UI/RootMenuWidget.h"
#include "UI/RootVoyageWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootSkyDock"

namespace
{
	const FVector RootArrivalOffset(260.0, 0.0, 100.0);
	constexpr float RootShipBobHeight = 12.0f;
	constexpr float RootShipBobPeriod = 6.0f;
	constexpr float RootShipSwayAngle = 1.4f;
}

ARootSkyDock::ARootSkyDock()
{
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PierMesh(TEXT("/Game/Root/Art/Props/SM_SkyPier.SM_SkyPier"));
	Pier = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pier"));
	SetRootComponent(Pier);
	Pier->SetStaticMesh(PierMesh.Object);
	Pier->SetCollisionProfileName(TEXT("BlockAll"));

	Ship = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Ship"));
	Ship->SetupAttachment(Pier);
	Ship->SetRelativeLocation(FVector(-1000.0f, 0.0f, -20.0f));
	Ship->SetRelativeRotation(FRotator(0.0f, 90.0f, 0.0f));
	Ship->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(Pier);
	Trigger->SetRelativeLocation(FVector(-280.0f, 0.0f, 150.0f));
	Trigger->SetBoxExtent(FVector(420.0f, 150.0f, 150.0f));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "하늘선 선착장"), FLinearColor(0.5f, 0.85f, 1.0f));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> SmallShip(TEXT("/Game/Root/Art/Props/SM_Skyship1.SM_Skyship1"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> MiddleShip(TEXT("/Game/Root/Art/Props/SM_Skyship2.SM_Skyship2"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> LargeShip(TEXT("/Game/Root/Art/Props/SM_Skyship3.SM_Skyship3"));
	Stages.SetNum(3);
	Stages[0].DisplayName = LOCTEXT("SmallShip", "작은 범선");
	Stages[0].Mesh = SmallShip.Object;
	Stages[0].Coins = 500;
	Stages[1].DisplayName = LOCTEXT("MiddleShip", "증기 하늘선");
	Stages[1].Mesh = MiddleShip.Object;
	Stages[1].Coins = 1500;
	Stages[1].CargoCount = 1;
	Stages[2].DisplayName = LOCTEXT("LargeShip", "황동 유람선");
	Stages[2].Mesh = LargeShip.Object;
	Stages[2].Coins = 4000;
	Stages[2].CargoCount = 2;
}

void ARootSkyDock::BeginPlay()
{
	Super::BeginPlay();

	ShipLocation = Ship->GetRelativeLocation();
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnSkyshipChanged.AddUObject(this, &ARootSkyDock::UpdateShip);
		RootGameState->GetGuide()->OnGuideChanged.AddUObject(this, &ARootSkyDock::UpdateShip);
	}
	UpdateShip();
}

void ARootSkyDock::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 광장 맵이 내려간 뒤 지워지기 전까지 신호를 받지 않게 함
	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnSkyshipChanged.RemoveAll(this);
		RootGameState->GetGuide()->OnGuideChanged.RemoveAll(this);
	}

	Super::EndPlay(EndPlayReason);
}

void ARootSkyDock::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	SwayTime += DeltaSeconds;
	const float Phase = SwayTime / RootShipBobPeriod * UE_TWO_PI;
	const FRotator Facing(0.0f, Ship->GetRelativeRotation().Yaw, RootShipSwayAngle * FMath::Sin(Phase * 0.7f));
	Ship->SetRelativeLocationAndRotation(ShipLocation + FVector(0.0, 0.0, RootShipBobHeight * FMath::Sin(Phase)), Facing);
}

ARootSkyDock* ARootSkyDock::Find(const UWorld* World, ERootSkyPlace Place)
{
	for (ARootSkyDock* Dock : TActorRange<ARootSkyDock>(World))
	{
		if (Dock->Place == Place)
		{
			return Dock;
		}
	}
	return nullptr;
}

void ARootSkyDock::Receive(APawn& Visitor) const
{
	const FRotator Facing(0.0f, GetActorRotation().Yaw, 0.0f);
	Visitor.TeleportTo(GetActorTransform().TransformPosition(RootArrivalOffset), Facing, false, true);
	if (Visitor.GetController())
	{
		Visitor.GetController()->SetControlRotation(Facing);
	}
	// 뒤에 세우면 도착하자마자 펫이 카메라를 가리므로 양옆의 조금 앞에 세움
	const TArray<ARootPet*> Pets = ARootPet::GetFollowing(GetWorld());
	for (int32 Index = 0; Index < Pets.Num(); ++Index)
	{
		Pets[Index]->CallTo(&Visitor);
		const FVector Offset(140.0 + 60.0 * Index, Index % 2 == 0 ? 120.0 : -120.0, 0.0);
		Pets[Index]->TeleportTo(Visitor.GetActorLocation() + Facing.RotateVector(Offset), Facing);
	}
}

const FRootSkyshipStage* ARootSkyDock::GetNextStage() const
{
	// 하늘선의 단계는 1부터 시작하므로 지금 단계가 곧 다음에 만들 것의 순서
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const int32 NextIndex = RootGameState ? RootGameState->GetSkyshipStage() : 0;
	return Stages.IsValidIndex(NextIndex) ? &Stages[NextIndex] : nullptr;
}

FText ARootSkyDock::GetShipName() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const int32 StageIndex = RootGameState ? RootGameState->GetSkyshipStage() - 1 : INDEX_NONE;
	return Stages.IsValidIndex(StageIndex)
		? FText::Format(LOCTEXT("ShipName", "{0}단계 {1}"), StageIndex + 1, Stages[StageIndex].DisplayName)
		: FText::GetEmpty();
}

bool ARootSkyDock::HasFerry() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState && RootGameState->GetSkyshipStage() == 0
		&& (Place == ERootSkyPlace::Plaza || RootGameState->GetGuide()->IsFerryWaiting());
}

FText ARootSkyDock::GetFerryName()
{
	return LOCTEXT("FerryName", "관제소의 마중선");
}

void ARootSkyDock::UpdateShip()
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();

	// 마중선은 가장 작은 하늘선과 같은 모양
	const int32 StageIndex = HasFerry() ? 0 : (RootGameState ? RootGameState->GetSkyshipStage() - 1 : INDEX_NONE);
	Ship->SetStaticMesh(Stages.IsValidIndex(StageIndex) ? Stages[StageIndex].Mesh : nullptr);
	Ship->EmptyOverrideMaterials();
	if (!Ship->GetStaticMesh() || !RootGameState->IsSkyshipGolden())
	{
		return;
	}

	const TArray<FStaticMaterial>& Slots = Ship->GetStaticMesh()->GetStaticMaterials();
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		if (const TObjectPtr<UMaterialInterface>* GoldMaterial = GoldMaterials.Find(Slots[Index].MaterialSlotName))
		{
			Ship->SetMaterial(Index, *GoldMaterial);
		}
	}
}

bool ARootSkyDock::CanPaintGold() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	return RootGameState && RootGameState->GetSkyshipStage() > 0
		&& RootGameState->GetExhibits().Num() >= RootMuseumReward::GoldenSkyshipCount;
}

FText ARootSkyDock::GetInteractionText(const APawn* Interactor) const
{
	if (HasFerry())
	{
		return LOCTEXT("BoardFerry", "마중선에 타기");
	}
	return GetShipName().IsEmpty() ? LOCTEXT("Build", "하늘선 만들기") : LOCTEXT("Board", "하늘선에 타기");
}

void ARootSkyDock::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (!PlayerController)
	{
		return;
	}

	if (GetShipName().IsEmpty() && !HasFerry())
	{
		OpenBuildMenu(Interactor);
		return;
	}

	URootVoyageWidget* Voyage = CreateWidget<URootVoyageWidget>(PlayerController, URootVoyageWidget::StaticClass());
	Voyage->SetDock(this);
	PlayerController->OpenModal(Voyage, PlayerController->GetInteractAction());
}

void ARootSkyDock::OpenBuildMenu(APawn* Interactor)
{
	ARootPlayerController* PlayerController = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (PlayerController)
	{
		PlayerController->OpenMenu(LOCTEXT("MenuTitle", "하늘선 작업장"),
			[WeakThis = TWeakObjectPtr<ARootSkyDock>(this), WeakPawn = TWeakObjectPtr<APawn>(Interactor)](URootMenuWidget& Menu)
			{
				if (WeakThis.IsValid() && WeakPawn.IsValid())
				{
					WeakThis->BuildMenu(Menu, *WeakPawn);
				}
			});
	}
}

void ARootSkyDock::BuildMenu(URootMenuWidget& Menu, APawn& Interactor)
{
	const ARootPlayerState* Builder = Interactor.GetPlayerState<ARootPlayerState>();
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!Builder || !RootGameState)
	{
		return;
	}

	if (!GetShipName().IsEmpty())
	{
		Menu.AddHeader(FText::Format(LOCTEXT("Current", "지금은 {0}"), GetShipName()));
	}

	if (CanPaintGold())
	{
		const bool bGolden = RootGameState->IsSkyshipGolden();
		Menu.AddEntry(
			bGolden ? LOCTEXT("PaintOriginal", "원래 색으로 되돌리기") : LOCTEXT("PaintGold", "황금색으로 칠하기"),
			LOCTEXT("PaintDetail", "박물관장의 선물"), true,
			[WeakThis = TWeakObjectPtr<ARootSkyDock>(this), bGolden]()
			{
				if (WeakThis.IsValid())
				{
					WeakThis->GetWorld()->GetGameState<ARootGameState>()->SetSkyshipGolden(!bGolden);
				}
			});
	}

	const FRootSkyshipStage* NextStage = GetNextStage();
	if (!NextStage)
	{
		Menu.AddText(LOCTEXT("Finished", "더 크게 만들 수 없는 가장 멋진 하늘선입니다."));
		return;
	}
	if (RootGameState->GetRestoredPowerIds().IsEmpty())
	{
		Menu.AddText(LOCTEXT("Locked", "거신 안의 동력을 하나 복구하면 선착장의 기계가 움직여 하늘선을 만들 수 있습니다."));
		return;
	}

	if (NextStage->CargoCount > 0)
	{
		Menu.AddText(FText::Format(LOCTEXT("CargoInfo", "날마다 첫 항해에서 구름에 떠다니는 화물을 {0}묶음 건져 올립니다."), NextStage->CargoCount));
	}
	else
	{
		Menu.AddText(LOCTEXT("FirstInfo", "구름 바다 건너 중앙 관제소 광장까지 갈 수 있습니다."));
	}

	const FText Price = FText::Format(LOCTEXT("Price", "{0}, {1} 코인"),
		URootInventoryComponent::DescribeItems(NextStage->Cost), FText::AsNumber(NextStage->Coins));
	Menu.AddEntry(FText::Format(LOCTEXT("BuildEntry", "{0} 만들기"), NextStage->DisplayName), Price, CanBuild(*Builder),
		[WeakThis = TWeakObjectPtr<ARootSkyDock>(this), WeakPawn = TWeakObjectPtr<APawn>(&Interactor)]()
		{
			if (WeakThis.IsValid() && WeakPawn.IsValid())
			{
				WeakThis->Build(*WeakPawn);
			}
		});
}

bool ARootSkyDock::CanBuild(const ARootPlayerState& Builder) const
{
	const FRootSkyshipStage* NextStage = GetNextStage();
	return NextStage && Builder.GetCoins() >= NextStage->Coins && Builder.GetInventory()->HasItems(NextStage->Cost);
}

void ARootSkyDock::Build(APawn& Interactor)
{
	ARootPlayerState* Builder = Interactor.GetPlayerState<ARootPlayerState>();
	const FRootSkyshipStage* NextStage = GetNextStage();
	if (!Builder || !CanBuild(*Builder) || !Builder->GetInventory()->RemoveItems(NextStage->Cost))
	{
		return;
	}

	Builder->SpendCoins(NextStage->Coins);
	ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	RootGameState->SetSkyshipStage(RootGameState->GetSkyshipStage() + 1);
	URootAudioSubsystem::Play(this, ERootSound::Craft);
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Interactor.GetController()))
	{
		PlayerController->ShowNotice(GetShipName(),
			FRootKeys::Describe(LOCTEXT("Built", "하늘선이 완성되었습니다! 선착장에서 {Interact} 키를 누르면 항해 지도가 열립니다.")));
	}
}

FText ARootSkyDock::CollectCargo(ARootPlayerState& Traveler) const
{
	ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const int32 StageIndex = RootGameState->GetSkyshipStage() - 1;
	if (!Stages.IsValidIndex(StageIndex) || RootGameState->GetLastCargoDay() == RootGameState->GetCurrentDay())
	{
		return FText::GetEmpty();
	}

	TArray<FRootItemStack> Candidates = Cargo;
	TArray<FRootItemStack> Collected;
	while (Collected.Num() < Stages[StageIndex].CargoCount && !Candidates.IsEmpty())
	{
		const int32 Index = FMath::RandRange(0, Candidates.Num() - 1);
		const FRootItemStack Stack = Candidates[Index];
		Candidates.RemoveAt(Index);
		if (!Stack.IsEmpty() && Traveler.GetInventory()->HasSpaceFor(Stack.Item, Stack.Count))
		{
			Traveler.GetInventory()->AddItem(Stack.Item, Stack.Count);
			Collected.Add(Stack);
		}
	}
	if (Collected.IsEmpty())
	{
		return FText::GetEmpty();
	}

	RootGameState->SetLastCargoDay(RootGameState->GetCurrentDay());
	return FText::Format(LOCTEXT("Collected", "구름에서 화물을 건졌습니다: {0}"), URootInventoryComponent::DescribeItems(Collected));
}

#undef LOCTEXT_NAMESPACE
