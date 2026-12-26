#include "Resident/RootResident.h"

#include "AIController.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Map/RootMapMarkerComponent.h"
#include "NavigationSystem.h"
#include "Navigation/PathFollowingComponent.h"
#include "Player/RootPlayerController.h"
#include "Resident/RootResidentAnimInstance.h"
#include "Resident/RootResidentData.h"
#include "TimerManager.h"
#include "UI/RootDialogueWidget.h"

#define LOCTEXT_NAMESPACE "RootResident"

namespace
{
	constexpr float RootResidentHalfHeight = 80.0f;
	constexpr float RootResidentThinkInterval = 0.5f;
	constexpr float RootResidentTurnSpeed = 6.0f;
	constexpr float RootResidentWalkThreshold = 10.0f;
	constexpr float RootResidentAcceptanceRadius = 40.0f;

	// 이보다 가까운 곳에 플레이어가 있으면 갑자기 나타나거나 사라지지 않음
	constexpr float RootResidentAppearDistance = 1500.0f;

	// 이만큼 걸어도 머무는 곳에 닿지 못하면 길이 막힌 것으로 봄
	constexpr int32 RootResidentMaxWalks = 3;
	constexpr float RootResidentArriveDistance = 150.0f;
}

ARootResident::ARootResident()
{
	PrimaryActorTick.bCanEverTick = true;
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AAIController::StaticClass();
	bUseControllerRotationYaw = false;

	// 카메라를 막지 않으면서 상호작용 검사에는 잡힘
	GetCapsuleComponent()->InitCapsuleSize(32.0f, RootResidentHalfHeight);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Overlap);
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	// 몸이 먼저 돌고 천천히 속도를 내서 뒤로 미끄러지지 않음
	Movement->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
	Movement->MaxAcceleration = 250.0f;
	Movement->bUseRVOAvoidance = true;
	Movement->AvoidanceConsiderationRadius = 150.0f;

	// 메시는 +Y를 보므로 돌려서 앞을 맞춤
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0f, 0.0f, -RootResidentHalfHeight), FRotator(0.0f, -90.0f, 0.0f));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetMesh()->SetAnimInstanceClass(URootResidentAnimInstance::StaticClass());

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
}

void ARootResident::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	ApplyBody();
}

void ARootResident::ApplyBody()
{
	if (Data)
	{
		GetMesh()->SetSkeletalMeshAsset(Data->BodyMesh);
		GetCharacterMovement()->MaxWalkSpeed = Data->WalkSpeed;
		if (MapMarker)
		{
			MapMarker->SetMarker(Data->DisplayName, FLinearColor(1.0f, 0.45f, 0.6f));
		}
	}
}

void ARootResident::BeginPlay()
{
	Super::BeginPlay();

	ApplyBody();
	// 광장 맵은 떠났다가 돌아와도 같은 액터가 남아 BeginPlay를 다시 부르므로 처음 자리만 기억함
	if (!bHomeKnown)
	{
		HomeTransform = GetActorTransform();
		bHomeKnown = true;
	}

	// 축제 날에 광장에 도착하면 이미 축제 자리에 모여 있음
	if (const FRootResidentStop* FestivalStop = GetFestivalStop())
	{
		const FVector2D Offset = FMath::RandPointInCircle(FestivalStop->Radius * 0.6f);
		TeleportTo(HomeTransform.TransformPosition(FestivalStop->Location) + FVector(Offset, RootResidentHalfHeight), GetActorRotation());
	}

	// 한꺼번에 움직이지 않도록 첫 걸음의 때를 흩음
	RestUntil = GetWorld()->GetTimeSeconds() + FMath::FRandRange(0.0, 6.0);
	GetWorldTimerManager().SetTimer(ThinkTimerHandle, this, &ARootResident::Think, RootResidentThinkInterval, true);
}

const FRootResidentStop* ARootResident::GetFestivalStop() const
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const FRootResidentStop* Stop = FestivalStops.Find(RootFestival::GetCurrent(GetWorld()));
	return Stop && RootGameState->GetMinuteOfDay() / 60.0f >= Stop->StartHour ? Stop : nullptr;
}

const FRootResidentStop& ARootResident::GetCurrentStop() const
{
	if (const FRootResidentStop* FestivalStop = GetFestivalStop())
	{
		return *FestivalStop;
	}

	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (Stops.IsEmpty() || !RootGameState)
	{
		return HomeStop;
	}

	// 첫 자리의 시각보다 이르면 전날의 마지막 자리에 있음
	const float Hour = RootGameState->GetMinuteOfDay() / 60.0f;
	const int32 Index = Stops.FindLastByPredicate([Hour](const FRootResidentStop& Stop) { return Stop.StartHour <= Hour; });
	return Index == INDEX_NONE ? Stops.Last() : Stops[Index];
}

void ARootResident::Think()
{
	AAIController* AIController = GetController<AAIController>();
	const double Now = GetWorld()->GetTimeSeconds();
	if (!AIController || bDancing || TalkingTo.IsValid() || Now < RestUntil || Now < GestureUntil
		|| AIController->GetMoveStatus() != EPathFollowingStatus::Idle)
	{
		return;
	}

	const FRootResidentStop& Stop = GetCurrentStop();
	if (MoveToFarStop(Stop))
	{
		return;
	}

	// 축제 소품에 막혀 걸어갈 수 없으면 플레이어가 보지 않을 때 옮김
	const double Distance = FVector::Dist2D(HomeTransform.TransformPosition(Stop.Location), GetActorLocation());
	FailedWalks = Distance > Stop.Radius + RootResidentArriveDistance ? FailedWalks + 1 : 0;
	if (FailedWalks > RootResidentMaxWalks && AppearAt(Stop))
	{
		FailedWalks = 0;
	}

	const UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	FNavLocation Destination;
	if (Navigation && Navigation->GetRandomReachablePointInRadius(HomeTransform.TransformPosition(Stop.Location), Stop.Radius, Destination))
	{
		AIController->MoveToLocation(Destination.Location, RootResidentAcceptanceRadius);
	}

	// 도착한 뒤가 아니라 지금부터 재므로 멀리 걸었으면 짧게, 가까우면 길게 쉼
	RestUntil = Now + FMath::FRandRange(6.0, 16.0);
}

bool ARootResident::MoveToFarStop(const FRootResidentStop& Stop)
{
	// 건물에서 다른 건물로 옮길 때도 걸어갈 수 없으므로 거리로도 확인
	const bool bFar = FVector::Dist2D(HomeTransform.TransformPosition(Stop.Location), GetActorLocation())
		> Stop.Radius + RootResidentAppearDistance;
	if (Stop.bIndoors == bIsIndoors && !(bIsIndoors && bFar))
	{
		return false;
	}

	// 옮기지 못했으면 지금 있는 곳에 머물다가 다음에 다시 확인
	AppearAt(Stop);
	return true;
}

bool ARootResident::AppearAt(const FRootResidentStop& Stop)
{
	const APawn* Player = GetWorld()->GetFirstPlayerController() ? GetWorld()->GetFirstPlayerController()->GetPawn() : nullptr;
	const auto IsNearPlayer = [Player](const FVector& Location)
	{
		return Player && FVector::Dist(Player->GetActorLocation(), Location) < RootResidentAppearDistance;
	};
	const FVector Destination = HomeTransform.TransformPosition(Stop.Location) + FVector(0.0, 0.0, RootResidentHalfHeight);
	if (IsNearPlayer(GetActorLocation()) || IsNearPlayer(Destination) || !TeleportTo(Destination, GetActorRotation()))
	{
		return false;
	}
	bIsIndoors = Stop.bIndoors;
	return true;
}

void ARootResident::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (const APawn* Visitor = TalkingTo.Get())
	{
		const FRotator Facing(0.0, (Visitor->GetActorLocation() - GetActorLocation()).Rotation().Yaw, 0.0);
		SetActorRotation(FMath::RInterpTo(GetActorRotation(), Facing, DeltaSeconds, RootResidentTurnSpeed));
	}
	UpdateAnimation();
}

void ARootResident::UpdateAnimation()
{
	URootResidentAnimInstance* Animation = Cast<URootResidentAnimInstance>(GetMesh()->GetAnimInstance());
	if (!Animation || !Data || GetWorld()->GetTimeSeconds() < GestureUntil)
	{
		return;
	}

	if (bDancing && Data->DanceAnimation)
	{
		Animation->Play(Data->DanceAnimation, true);
		return;
	}

	const float Speed = GetVelocity().Size2D();
	if (Speed > RootResidentWalkThreshold && Data->WalkAnimation)
	{
		Animation->Play(Data->WalkAnimation, true, Speed / Data->WalkAnimationSpeed);
	}
	else
	{
		Animation->Play(Data->IdleAnimation, true);
	}
}

void ARootResident::PlayGesture(UAnimSequenceBase* GestureAnimation)
{
	URootResidentAnimInstance* Animation = Cast<URootResidentAnimInstance>(GetMesh()->GetAnimInstance());
	if (Animation && GestureAnimation)
	{
		Animation->Play(GestureAnimation, false);
		GestureUntil = GetWorld()->GetTimeSeconds() + GestureAnimation->GetPlayLength();
	}
}

bool ARootResident::CanDance() const
{
	return Data && !IsHidden() && !TalkingTo.IsValid();
}

void ARootResident::SetDancing(bool bNewDancing)
{
	if (bDancing == bNewDancing)
	{
		return;
	}

	bDancing = bNewDancing;
	// 대사를 하며 시작한 몸짓이 남아 있으면 춤이 늦게 시작되므로 끊음
	GestureUntil = 0.0;
	if (AAIController* AIController = GetController<AAIController>(); AIController && bDancing)
	{
		AIController->StopMovement();
	}
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->SetComponentTickEnabled(!bDancing);
	RestUntil = GetWorld()->GetTimeSeconds() + FMath::FRandRange(2.0, 5.0);
}

void ARootResident::StartTalk(const APawn& Visitor)
{
	TalkingTo = &Visitor;
	if (AAIController* AIController = GetController<AAIController>())
	{
		AIController->StopMovement();
	}
	if (Data)
	{
		PlayGesture(Data->GreetAnimation);
	}
}

void ARootResident::EndTalk()
{
	TalkingTo = nullptr;
	RestUntil = GetWorld()->GetTimeSeconds() + FMath::FRandRange(2.0, 5.0);
}

bool ARootResident::CanInteract(const APawn* Interactor) const
{
	return Data && !IsHidden();
}

void ARootResident::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (!PlayerController || !Interactor->GetPlayerState<ARootPlayerState>() || PlayerController->IsModalOpen())
	{
		return;
	}

	URootDialogueWidget* Dialogue = CreateWidget<URootDialogueWidget>(PlayerController, URootDialogueWidget::StaticClass());
	Dialogue->SetResident(this);
	PlayerController->OpenModal(Dialogue, PlayerController->GetInteractAction());
}

FText ARootResident::GetInteractionText(const APawn* Interactor) const
{
	return Data ? FText::Format(LOCTEXT("Meet", "{0} 만나기"), Data->DisplayName) : FText::GetEmpty();
}

#undef LOCTEXT_NAMESPACE
