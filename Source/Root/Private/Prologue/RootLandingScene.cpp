#include "Prologue/RootLandingScene.h"

#include "Audio/RootAudioSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/CapsuleComponent.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effect/RootCameraShake.h"
#include "Effect/RootEffect.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/RootPlayerController.h"
#include "Shop/RootAirship.h"
#include "UI/RootCaptionWidget.h"
#include "UObject/ConstructorHelpers.h"
#include "Weather/RootWeatherParticleComponent.h"

#define LOCTEXT_NAMESPACE "RootLandingScene"

namespace
{
	constexpr int32 RootCaptionZOrder = 25;
	constexpr float RootShotFadeTime = 0.45f;

	// 컷마다 보여 주는 시간(초). 떨어지는 컷은 바닥에 닿으면 끝나고, 아래 값은 닿지 못했을 때의 한도
	constexpr float RootVoyageTime = 4.5f;
	constexpr float RootEdgeTime = 3.6f;
	constexpr float RootFallTime = 4.0f;
	constexpr float RootLandedTime = 3.4f;

	// 첫 컷의 비행선. 농장에서 멀리 떨어져 구름만 보이는 곳
	const FVector RootVoyageLocation(-26000.0, 9000.0, 1500.0);
	constexpr float RootVoyageYaw = -35.0f;
	constexpr float RootVoyageSpeed = 210.0f;

	// 널빤지 끝의 자리. 농장의 가운데 쪽을 바라봄
	const FVector RootEdgeLocation(5700.0, 4600.0, 4000.0);
	const FVector RootEdgeTarget(3600.0, 2900.0, 2900.0);
	constexpr float RootEdgeYaw = 219.0f;

	constexpr double RootFallHeight = 2400.0;
}

ARootLandingScene::ARootLandingScene()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostPhysics;

	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("SceneRoot")));
	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(RootComponent);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> BoardMesh(TEXT("/Game/Root/Art/Environment/SM_JumpBoard.SM_JumpBoard"));
	Board = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Board"));
	Board->SetupAttachment(RootComponent);
	Board->SetStaticMesh(BoardMesh.Object);
	Board->SetCollisionProfileName(TEXT("NoCollision"));
	Board->SetCanEverAffectNavigation(false);
	Board->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> WindMesh(TEXT("/Game/Root/Art/Weather/SM_Weather_Wind.SM_Weather_Wind"));
	Wind = CreateDefaultSubobject<URootWeatherParticleComponent>(TEXT("Wind"));
	Wind->SetupAttachment(RootComponent);
	Wind->SetStaticMesh(WindMesh.Object);
	Wind->Settings.Count = 46;
	Wind->Settings.Velocity = FVector(0.0f, 0.0f, 1200.0f);
	Wind->Settings.Scale = FVector(1.4f, 0.12f, 0.12f);
	Wind->Settings.Extent = FVector(420.0f, 420.0f, 500.0f);
	Wind->Settings.AlignAxis = FVector::ForwardVector;
	Wind->Settings.Color = FLinearColor(0.9f, 0.95f, 1.0f);
	Wind->Settings.Opacity = 0.3f;
	Wind->SetVisibility(false);
}

void ARootLandingScene::Start(ARootPlayerController& Viewer)
{
	PlayerController = &Viewer;
	Character = Viewer.GetPawn<ACharacter>();
	LandingTransform = Character->GetActorTransform();
	LandedYaw = FindClearYaw(LandingTransform.GetLocation());

	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = this;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Airship = GetWorld()->SpawnActor<ARootAirship>(RootVoyageLocation, FRotator(0.0f, RootVoyageYaw, 0.0f), SpawnParameters);
	Airship->SetPresent(true);
	Wind->SpawnParticles();

	EnableInput(PlayerController);
	const FKey SkipKeys[] = { EKeys::SpaceBar, EKeys::E, EKeys::Enter, EKeys::LeftMouseButton };
	for (const FKey& SkipKey : SkipKeys)
	{
		InputComponent->BindKey(SkipKey, IE_Pressed, this, &ARootLandingScene::Skip);
	}

	CaptionWidget = CreateWidget<URootCaptionWidget>(PlayerController, URootCaptionWidget::StaticClass());
	CaptionWidget->SetCaption(LOCTEXT("Skip", "스페이스바: 건너뛰기"));
	CaptionWidget->AddToViewport(RootCaptionZOrder);

	BeginShot(EShot::Voyage);
}

void ARootLandingScene::BeginShot(EShot NewShot)
{
	Shot = NewShot;
	ShotTime = 0.0f;
	Board->SetVisibility(Shot == EShot::Edge);
	Wind->SetVisibility(Shot == EShot::Fall);

	const FVector LandingLocation = LandingTransform.GetLocation();
	switch (Shot)
	{
	case EShot::Voyage:
		// 장면이 끝날 때까지 캐릭터는 정해진 자리에 멈춰 있음
		Character->GetCharacterMovement()->DisableMovement();
		break;

	case EShot::Edge:
	{
		const FVector Feet(0.0, 0.0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		Board->SetWorldLocationAndRotation(RootEdgeLocation, FRotator(0.0f, RootEdgeYaw, 0.0f));
		Character->TeleportTo(RootEdgeLocation + Feet, FRotator(0.0f, RootEdgeYaw - 40.0f, 0.0f), false, true);

		// 바닥이 없는 곳으로 옮기면 엔진이 떨어지는 상태로 바꾸므로 다시 멈춤
		Character->GetCharacterMovement()->DisableMovement();
		Airship->SetActorLocation(RootEdgeLocation + FVector(0.0, 0.0, 6000.0));
		break;
	}

	case EShot::Fall:
		Character->TeleportTo(LandingLocation + FVector(0.0, 0.0, RootFallHeight), LandingTransform.Rotator(), false, true);
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
		URootAudioSubsystem::Play(this, ERootSound::Dash, 0.8f);
		break;

	case EShot::Landed:
	{
		Character->TeleportTo(LandingLocation, LandingTransform.Rotator(), false, true);
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);

		const FVector Ground = LandingLocation - FVector(0.0, 0.0, Character->GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		ARootEffect::Spawn(this, ERootEffect::Landing, Ground);
		URootCameraShake::Shake(this, 0.75f);
		URootAudioSubsystem::Play(this, ERootSound::Hit, 0.8f);

		const FRotator Facing(0.0f, LandedYaw, 0.0f);
		Airship->SetActorLocationAndRotation(LandingLocation + Facing.RotateVector(FVector(1400.0, -1300.0, 850.0)),
			Facing + FRotator(4.0f, -20.0f, 0.0f));
		break;
	}
	}

	// 착륙하는 순간은 끊기지 않게 바로 이어 붙임
	if (Shot != EShot::Landed)
	{
		PlayerController->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, RootShotFadeTime, FLinearColor::Black);
	}
	Tick(0.0f);
}

void ARootLandingScene::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (!Character)
	{
		return;
	}

	ShotTime += DeltaSeconds;
	const FVector CharacterLocation = Character->GetActorLocation();
	switch (Shot)
	{
	case EShot::Voyage:
	{
		const FVector Forward = FRotator(0.0f, RootVoyageYaw, 0.0f).Vector();
		Airship->SetActorLocation(RootVoyageLocation + Forward * RootVoyageSpeed * (ShotTime - RootVoyageTime * 0.5f));
		PlaceCamera(RootVoyageLocation + FVector(900.0, 1550.0, 100.0),
			RootVoyageLocation + Forward * RootVoyageSpeed * 0.5f * (ShotTime - RootVoyageTime * 0.5f) + FVector(0.0, 0.0, 210.0), 56.0f);
		break;
	}

	case EShot::Edge:
	{
		// 어깨 너머에서 천천히 다가감
		const FVector Back = (RootEdgeLocation - RootEdgeTarget).GetSafeNormal2D();
		PlaceCamera(RootEdgeLocation + Back * (400.0 - ShotTime * 22.0) + FVector(0.0, 0.0, 215.0), RootEdgeTarget, 62.0f);
		break;
	}

	case EShot::Fall:
		PlaceCamera(CharacterLocation + FVector(320.0, 400.0, 440.0), CharacterLocation + FVector(-110.0, -130.0, -130.0), 74.0f);
		Wind->SetWorldLocation(CharacterLocation);
		Wind->Advance(DeltaSeconds);
		break;

	case EShot::Landed:
	{
		const FRotator Facing(0.0f, LandedYaw, 0.0f);
		const FVector LandingLocation = LandingTransform.GetLocation();
		PlaceCamera(LandingLocation + Facing.RotateVector(FVector(-250.0, 380.0, 25.0)),
			LandingLocation + Facing.RotateVector(FVector(130.0, -170.0, 75.0)), 69.0f);
		Airship->AddActorWorldOffset((Airship->GetActorForwardVector() * 260.0 + FVector(0.0, 0.0, 90.0)) * DeltaSeconds);
		break;
	}
	}

	const bool bTouchedGround = Shot == EShot::Fall && ShotTime > 0.2f && Character->GetCharacterMovement()->IsMovingOnGround();
	const float ShotDurations[] = { RootVoyageTime, RootEdgeTime, RootFallTime, RootLandedTime };
	if (bTouchedGround || ShotTime >= ShotDurations[static_cast<int32>(Shot)])
	{
		NextShot();
	}
}

void ARootLandingScene::NextShot()
{
	if (Shot == EShot::Landed)
	{
		Finish();
	}
	else
	{
		BeginShot(static_cast<EShot>(static_cast<uint8>(Shot) + 1));
	}
}

void ARootLandingScene::PlaceCamera(const FVector& Location, const FVector& Target, float FieldOfView)
{
	Camera->SetWorldLocationAndRotation(Location, (Target - Location).Rotation());
	Camera->SetFieldOfView(FieldOfView);
}

float ARootLandingScene::FindClearYaw(const FVector& Focus) const
{
	constexpr int32 DirectionCount = 8;
	const FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootLandingCamera), false, Character);
	for (int32 Index = 0; Index < DirectionCount; ++Index)
	{
		const float Yaw = LandingTransform.Rotator().Yaw + Index * 360.0f / DirectionCount;
		const FVector CameraLocation = Focus + FRotator(0.0f, Yaw, 0.0f).RotateVector(FVector(-250.0, 380.0, 25.0));
		if (!GetWorld()->SweepTestByChannel(Focus, CameraLocation, FQuat::Identity, ECC_Camera, FCollisionShape::MakeSphere(35.0f), QueryParams))
		{
			return Yaw;
		}
	}
	return LandingTransform.Rotator().Yaw;
}

void ARootLandingScene::Skip()
{
	if (Shot != EShot::Landed)
	{
		Character->TeleportTo(LandingTransform.GetLocation(), LandingTransform.Rotator(), false, true);
		Character->GetCharacterMovement()->StopMovementImmediately();
		Character->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	}
	Finish();
}

void ARootLandingScene::Finish()
{
	SetActorTickEnabled(false);
	CaptionWidget->RemoveFromParent();
	Airship->Destroy();
	PlayerController->SetControlRotation(LandingTransform.Rotator());
	PlayerController->FinishLanding();
	Destroy();
}

#undef LOCTEXT_NAMESPACE
