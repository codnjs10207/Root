#include "Building/RootDoor.h"

#include "Audio/RootAudioSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

namespace
{
	constexpr float RootDoorNearDistance = 90.0f;
	constexpr float RootDoorFadeTime = 0.6f;
}

ARootDoor::ARootDoor()
{
	PrimaryActorTick.bCanEverTick = false;

	// 상호작용 검사에만 잡히고 아무것도 막지 않음
	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	SetRootComponent(Trigger);
	Trigger->SetBoxExtent(FVector(30.0f, 60.0f, 110.0f));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);
}

ARootDoor* ARootDoor::Spawn(AActor& Owner, const FTransform& RelativeTransform, const FText& Prompt)
{
	FActorSpawnParameters SpawnParameters;
	SpawnParameters.Owner = &Owner;
	SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ARootDoor* Door = Owner.GetWorld()->SpawnActor<ARootDoor>(
		ARootDoor::StaticClass(), RelativeTransform * Owner.GetActorTransform(), SpawnParameters);
	if (Door)
	{
		Door->PromptText = Prompt;
	}
	return Door;
}

void ARootDoor::PlaceInFront(APawn& Visitor) const
{
	const FRotator Facing(0.0f, GetActorRotation().Yaw, 0.0f);
	// 놓아 둔 가구에 막혀 설 수 없으면 문 바로 앞에 세움
	if (StandDistance <= RootDoorNearDistance
		|| !Visitor.TeleportTo(GetActorLocation() + Facing.Vector() * StandDistance, Facing))
	{
		Visitor.TeleportTo(GetActorLocation() + Facing.Vector() * RootDoorNearDistance, Facing, false, true);
	}
	if (Visitor.GetController())
	{
		Visitor.GetController()->SetControlRotation(Facing);
	}
}

bool ARootDoor::CanInteract(const APawn* Interactor) const
{
	return OtherSide != nullptr;
}

void ARootDoor::Interact(APawn* Interactor)
{
	if (!Interactor || !OtherSide)
	{
		return;
	}

	URootAudioSubsystem::Play(this, ERootSound::Door);
	const APlayerController* PlayerController = Cast<APlayerController>(Interactor->GetController());
	if (PlayerController && PlayerController->PlayerCameraManager)
	{
		PlayerController->PlayerCameraManager->StartCameraFade(1.0f, 0.0f, RootDoorFadeTime, FLinearColor::Black);
	}
	OtherSide->PlaceInFront(*Interactor);
}
