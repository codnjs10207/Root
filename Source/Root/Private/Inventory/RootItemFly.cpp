#include "Inventory/RootItemFly.h"

#include "Audio/RootAudioSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Inventory/RootItemData.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 RootFlyMaxPieces = 3;
	constexpr float RootFlyPieceInterval = 0.07f;
	constexpr float RootFlyTime = 0.6f;

	// 넓은 밭을 한꺼번에 거둘 때 한 줄로 이어지게 늦추는 시간과, 한 번에 날리는 최대 수
	constexpr float RootFlyQueueInterval = 0.04f;
	constexpr int32 RootFlyMaxActors = 14;

	// 날아가는 동안의 가장 큰 반지름과 아이콘의 한 변(cm)
	constexpr double RootFlyMaxRadius = 16.0;
	constexpr double RootFlyIconSize = 30.0;
	constexpr double RootBasicPlaneSize = 100.0;
	constexpr float RootFlySpinSpeed = 7.0f;

	// 가슴 높이. 캐릭터의 원점은 몸 가운데
	const FVector RootFlyTarget(0.0, 0.0, 8.0);
}

ARootItemFly::ARootItemFly()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneFinder(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> IconFinder(TEXT("/Game/Root/Art/Effect/M_Fx_ItemIcon.M_Fx_ItemIcon"));
	IconMesh = PlaneFinder.Object;
	IconMaterial = IconFinder.Object;
}

void ARootItemFly::Launch(APawn& Taker, const URootItemData* Item, int32 Count, const FVector& From)
{
	if (!Item || Count <= 0)
	{
		return;
	}

	UWorld* World = Taker.GetWorld();
	int32 Flying = 0;
	for (TActorIterator<ARootItemFly> It(World); It; ++It)
	{
		++Flying;
	}
	if (Flying >= RootFlyMaxActors)
	{
		return;
	}

	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	if (ARootItemFly* Fly = World->SpawnActor<ARootItemFly>(StaticClass(), FTransform(From), Parameters))
	{
		Fly->Setup(Taker, *Item, FMath::Min(Count, RootFlyMaxPieces), Flying * RootFlyQueueInterval);
	}
}

void ARootItemFly::Setup(APawn& NewTaker, const URootItemData& Item, int32 PieceCount, float StartDelay)
{
	Taker = &NewTaker;
	bIcon = !Item.WorldMesh;
	if (bIcon && (!Item.Icon || !IconMaterial))
	{
		Destroy();
		return;
	}

	UStaticMesh* PieceMesh = bIcon ? IconMesh.Get() : Item.WorldMesh.Get();
	BaseScale = bIcon
		? RootFlyIconSize / RootBasicPlaneSize
		: FMath::Min(RootFlyMaxRadius / FMath::Max(PieceMesh->GetBounds().SphereRadius, 1.0), 1.0);

	for (int32 Index = 0; Index < PieceCount; ++Index)
	{
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
		Mesh->SetupAttachment(RootComponent);
		Mesh->SetStaticMesh(PieceMesh);
		Mesh->SetCollisionProfileName(TEXT("NoCollision"));
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
		Mesh->SetVisibility(false);
		Mesh->RegisterComponent();
		if (bIcon)
		{
			if (UMaterialInstanceDynamic* Material = Mesh->CreateDynamicMaterialInstance(0, IconMaterial))
			{
				Material->SetTextureParameterValue(TEXT("Icon"), Item.Icon);
			}
		}
		Meshes.Add(Mesh);

		FPiece& Piece = Pieces.AddDefaulted_GetRef();
		Piece.Bend = FVector(FMath::RandPointInCircle(40.0f), FMath::FRandRange(90.0f, 120.0f));
		Piece.SpinAxis = FMath::VRand();
		Piece.Delay = StartDelay + Index * RootFlyPieceInterval;
	}
}

void ARootItemFly::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Taker.IsValid())
	{
		Destroy();
		return;
	}

	ElapsedTime += DeltaSeconds;
	const FVector Start = GetActorLocation();
	const FVector End = Taker->GetActorLocation() + RootFlyTarget;
	bool bAllArrived = true;
	for (int32 Index = 0; Index < Pieces.Num(); ++Index)
	{
		FPiece& Piece = Pieces[Index];
		const float Age = ElapsedTime - Piece.Delay;
		const float Progress = Age / RootFlyTime;
		if (Progress >= 1.0f && !Piece.bArrived)
		{
			Piece.bArrived = true;
			Meshes[Index]->SetVisibility(false);
			URootAudioSubsystem::PlayAt(this, ERootSound::Pickup, End, 0.55f, 0.06f);
		}
		bAllArrived &= Piece.bArrived;
		if (Piece.bArrived || Progress <= 0.0f)
		{
			continue;
		}

		// 천천히 떠올랐다가 점점 빨라지며 빨려 들어감
		const double Along = Progress * Progress * (1.6 - 0.6 * Progress);
		const FVector Location = Start * FMath::Square(1.0 - Along) + (Start + Piece.Bend) * (2.0 * Along * (1.0 - Along)) + End * FMath::Square(Along);
		const double Scale = BaseScale * FMath::Min(Progress / 0.15, 1.0) * (1.0 - 0.75 * FMath::Max((Progress - 0.6) / 0.4, 0.0));
		Meshes[Index]->SetWorldTransform(FTransform(GetPieceRotation(Piece, Age), Location, FVector(Scale)));
		Meshes[Index]->SetVisibility(true);
	}

	if (bAllArrived)
	{
		Destroy();
	}
}

FQuat ARootItemFly::GetPieceRotation(const FPiece& Piece, float Age) const
{
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	if (!bIcon || !Viewer || !Viewer->PlayerCameraManager)
	{
		return FQuat(Piece.SpinAxis, Age * RootFlySpinSpeed);
	}

	// 판의 +X를 화면 오른쪽, +Y를 화면 아래쪽에 맞추면 앞면(+Z)이 카메라를 봄
	const FRotationMatrix View(Viewer->PlayerCameraManager->GetCameraRotation());
	return FRotationMatrix::MakeFromXY(View.GetUnitAxis(EAxis::Y), -View.GetUnitAxis(EAxis::Z)).ToQuat();
}
