#include "Building/RootMirror.h"

#include "Achievement/RootAchievements.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Camera/CameraComponent.h"
#include "Combat/RootEquipmentComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInterface.h"
#include "Pet/RootPet.h"
#include "Player/RootPlayerController.h"
#include "Player/RootViewComponent.h"
#include "TimerManager.h"
#include "UI/RootMirrorWidget.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float RootMirrorStandDistance = 110.0f;
	constexpr float RootMirrorCameraDistance = 430.0f;
	constexpr float RootMirrorBlendTime = 0.4f;
	constexpr float RootMirrorClearRadius = 50.0f;

	// 창이 화면의 오른쪽을 가리므로 카메라를 옆으로 옮겨 캐릭터를 왼쪽에 둠
	constexpr float RootMirrorCameraSide = 75.0f;

	constexpr float RootMirrorPoseBlendIn = 0.12f;
	constexpr float RootMirrorPoseBlendOut = 0.25f;

	// 팔을 벌리는 포즈가 잘 보이도록, 꾸미는 동안에는 무기와 방패를 숨김
	void SetEquipmentVisible(const APawn* Pawn, bool bVisible)
	{
		if (URootEquipmentComponent* Equipment = Pawn ? Pawn->FindComponentByClass<URootEquipmentComponent>() : nullptr)
		{
			Equipment->SetEquipmentVisible(bVisible);
		}
	}
}

ARootMirror::ARootMirror()
{
	PrimaryActorTick.bCanEverTick = false;

	static ConstructorHelpers::FObjectFinder<UStaticMesh> MeshFinder(TEXT("/Game/Root/Art/Props/SM_Mirror.SM_Mirror"));
	Mesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Mesh"));
	SetRootComponent(Mesh);
	Mesh->SetStaticMesh(MeshFinder.Object);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	LookCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("LookCamera"));
	LookCamera->SetupAttachment(Mesh);
	LookCamera->SetFieldOfView(45.0f);

	LookLight = CreateDefaultSubobject<UPointLightComponent>(TEXT("LookLight"));
	LookLight->SetupAttachment(Mesh);
	LookLight->SetRelativeLocation(FVector(280.0f, -90.0f, 190.0f));
	LookLight->SetLightColor(FLinearColor(1.0f, 0.9f, 0.78f));
	LookLight->SetIntensity(3000.0f);
	LookLight->SetAttenuationRadius(500.0f);
	LookLight->SetCastShadows(false);
	LookLight->SetVisibility(false);

	static ConstructorHelpers::FObjectFinder<UAnimSequenceBase> PoseFinder(
		TEXT("/Game/Root/Art/Characters/RootPlayer/A_RootPlayer_Pose.A_RootPlayer_Pose"));
	PoseAnimation = PoseFinder.Object;
}

void ARootMirror::Interact(APawn* Interactor)
{
	if (ARootPlayerController* PlayerController =
		Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr)
	{
		URootMirrorWidget* Widget = CreateWidget<URootMirrorWidget>(PlayerController, URootMirrorWidget::StaticClass());
		Widget->SetMirror(this);
		PlayerController->OpenModal(Widget, PlayerController->GetInteractAction());
		URootAchievements::Report(*this, RootDeed::LookInMirror);
	}
}

FText ARootMirror::GetInteractionText(const APawn* Interactor) const
{
	return NSLOCTEXT("RootMirror", "Look", "거울 보기");
}

void ARootMirror::StartLook(APlayerController& Viewer)
{
	ACharacter* Character = Viewer.GetPawn<ACharacter>();
	if (!Character)
	{
		return;
	}

	GetWorldTimerManager().ClearTimer(HiddenTimer);
	SetEquipmentVisible(Character, false);
	Character->GetCharacterMovement()->StopMovementImmediately();
	FVector StandLocation = GetActorTransform().TransformPosition(FVector(RootMirrorStandDistance, 0.0, 0.0));
	StandLocation.Z = Character->GetActorLocation().Z;
	Character->TeleportTo(StandLocation, GetActorRotation());

	// 캐릭터와 카메라 사이의 침대나 가구는 숨기고, 벽이면 그 앞까지 당김
	const FVector Forward = GetActorForwardVector();
	const FVector Start = Character->GetActorLocation();
	const FVector End = Start + Forward * RootMirrorCameraDistance - GetActorRightVector() * RootMirrorCameraSide;
	FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(RootMirror), false, Character);
	for (ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		Viewer.HiddenActors.AddUnique(Pet);
		QueryParams.AddIgnoredActor(Pet);
	}
	FHitResult Hit;
	FVector CameraLocation = End;
	while (GetWorld()->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Camera,
		FCollisionShape::MakeSphere(RootMirrorClearRadius), QueryParams))
	{
		AActor* Blocker = Hit.GetActor();
		if (!Blocker || Blocker == GetOwner())
		{
			CameraLocation = Hit.Location;
			break;
		}
		Viewer.HiddenActors.AddUnique(Blocker);
		QueryParams.AddIgnoredActor(Blocker);
	}
	LookCamera->SetWorldLocationAndRotation(CameraLocation, (-Forward).Rotation());

	LookLight->SetVisibility(true);
	URootViewComponent::ChangeView(Viewer, *this, RootMirrorBlendTime);
}

void ARootMirror::EndLook(APlayerController& Viewer)
{
	LookLight->SetVisibility(false);
	SetEquipmentVisible(Viewer.GetPawn(), true);

	// 카메라가 물러나는 동안 숨겨 둔 침대나 가구가 앞을 가리지 않게 함
	GetWorldTimerManager().SetTimer(HiddenTimer, FTimerDelegate::CreateWeakLambda(&Viewer, [&Viewer]()
	{
		Viewer.HiddenActors.Reset();
	}), RootMirrorBlendTime, false);
	if (Viewer.GetPawn())
	{
		URootViewComponent::ChangeView(Viewer, *Viewer.GetPawn(), RootMirrorBlendTime);
	}
}

void ARootMirror::TurnViewer(APawn& Viewer, float Yaw) const
{
	Viewer.SetActorRotation(GetActorRotation() + FRotator(0.0f, Yaw, 0.0f));
}

void ARootMirror::PlayPose(const APlayerController& Viewer) const
{
	const ACharacter* Character = Viewer.GetPawn<ACharacter>();
	UAnimInstance* AnimInstance = Character ? Character->GetMesh()->GetAnimInstance() : nullptr;
	if (AnimInstance && PoseAnimation)
	{
		AnimInstance->PlaySlotAnimationAsDynamicMontage(PoseAnimation, TEXT("DefaultSlot"), RootMirrorPoseBlendIn, RootMirrorPoseBlendOut);
	}
}
