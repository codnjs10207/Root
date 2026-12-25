#include "Mail/RootMailbox.h"

#include "Audio/RootAudioSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/StaticMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Mail/RootMailComponent.h"
#include "Map/RootMapMarkerComponent.h"
#include "Player/RootPlayerController.h"
#include "UI/RootMailWidget.h"
#include "UObject/ConstructorHelpers.h"

#define LOCTEXT_NAMESPACE "RootMailbox"

namespace
{
	const FVector RootPerchLocation(0.0, 0.0, 133.0);
	const FVector RootBubbleLocation(0.0, 0.0, 168.0);

	// 느낌표가 원래 크기로 보이는 거리와, 멀어질 때 커지는 한계
	constexpr double RootBubbleFullSizeDistance = 700.0;
	constexpr double RootBubbleMaxScale = 2.2;
	const FVector RootWingOffset(-0.6, 6.9, 12.8);
	constexpr float RootFlightDuration = 3.2f;
	constexpr float RootBirdPitchSpread = 0.08f;

	UStaticMeshComponent* CreateMailPart(AActor& Owner, FName Name, USceneComponent* Parent, const TCHAR* MeshName)
	{
		const FString Path = FString::Printf(TEXT("/Game/Root/Art/Props/%s.%s"), MeshName, MeshName);
		UStaticMeshComponent* Part = Owner.CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Part->SetStaticMesh(ConstructorHelpers::FObjectFinder<UStaticMesh>(*Path).Object);
		Part->SetCollisionProfileName(TEXT("NoCollision"));
		if (Parent)
		{
			Part->SetupAttachment(Parent);
		}
		return Part;
	}
}

ARootMailbox::ARootMailbox()
{
	PrimaryActorTick.bCanEverTick = true;

	Mesh = CreateMailPart(*this, TEXT("Mesh"), nullptr, TEXT("SM_Mailbox"));
	SetRootComponent(Mesh);
	Mesh->SetCollisionProfileName(TEXT("BlockAllDynamic"));

	Bird = CreateMailPart(*this, TEXT("Bird"), Mesh, TEXT("SM_MailBird"));
	Bird->SetRelativeLocation(RootPerchLocation);

	LeftWing = CreateMailPart(*this, TEXT("LeftWing"), Bird, TEXT("SM_MailBirdWing"));
	RightWing = CreateMailPart(*this, TEXT("RightWing"), Bird, TEXT("SM_MailBirdWing"));

	Bubble = CreateMailPart(*this, TEXT("Bubble"), Mesh, TEXT("SM_MailBubble"));
	Bubble->SetRelativeLocation(RootBubbleLocation);
	Bubble->SetCastShadow(false);

	MapMarker = CreateDefaultSubobject<URootMapMarkerComponent>(TEXT("MapMarker"));
	MapMarker->SetMarker(LOCTEXT("MapLabel", "우체통"), FLinearColor(0.95f, 0.35f, 0.25f));
}

void ARootMailbox::BeginPlay()
{
	Super::BeginPlay();

	PoseWings(0.0f, 0.0f);
	if (const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		Mail = RootGameState->GetMail();
		Mail->OnMailChanged.AddUObject(this, &ARootMailbox::Refresh);
	}
	Refresh();
}

FText ARootMailbox::GetInteractionText(const APawn* Interactor) const
{
	return Mail.IsValid() && Mail->HasUnread() ? LOCTEXT("OpenNew", "새 편지 보기") : LOCTEXT("Open", "우체통 열기");
}

void ARootMailbox::Interact(APawn* Interactor)
{
	ARootPlayerController* PlayerController = Interactor ? Cast<ARootPlayerController>(Interactor->GetController()) : nullptr;
	if (!PlayerController || !Mail.IsValid())
	{
		return;
	}

	if (Mail->IsBirdWaiting())
	{
		bFlying = true;
		FlightTime = 0.0f;
		URootAudioSubsystem::PlayAt(this, ERootSound::BirdFly, Bird->GetComponentLocation());
		Mail->DismissBird();
	}
	PlayerController->OpenModal(CreateWidget<URootMailWidget>(PlayerController, URootMailWidget::StaticClass()),
		PlayerController->GetInteractAction());
}

void ARootMailbox::Refresh()
{
	if (!Mail.IsValid())
	{
		return;
	}

	// 날아가는 중에 다시 불러와도 새 편지가 왔으면 바로 앉음
	if (Mail->IsBirdWaiting())
	{
		bFlying = false;
		Bird->SetRelativeLocationAndRotation(RootPerchLocation, FRotator::ZeroRotator);
		PoseWings(0.0f, 0.0f);
	}
	Bird->SetVisibility(Mail->IsBirdWaiting() || bFlying, true);
	Bubble->SetVisibility(Mail->HasUnread());
	SetActorTickEnabled(Bird->IsVisible() || Bubble->IsVisible());
}

void ARootMailbox::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	IdleTime += DeltaSeconds;
	if (bFlying)
	{
		AnimateFlight(DeltaSeconds);
	}
	else if (Bird->IsVisible())
	{
		AnimateIdle(DeltaSeconds);
	}
	if (Bubble->IsVisible())
	{
		FaceBubbleToCamera(IdleTime);
	}
}

void ARootMailbox::AnimateIdle(float DeltaSeconds)
{
	NextSongDelay -= DeltaSeconds;
	if (NextSongDelay <= 0.0f)
	{
		NextSongDelay = FMath::FRandRange(5.0f, 11.0f);
		URootAudioSubsystem::PlayAt(this, ERootSound::BirdSong, Bird->GetComponentLocation(), 1.0f, RootBirdPitchSpread);
	}

	if (MoveDuration <= 0.0f)
	{
		NextMoveDelay -= DeltaSeconds;
		if (NextMoveDelay <= 0.0f)
		{
			Move = static_cast<EBirdMove>(FMath::RandRange(0, static_cast<int32>(EBirdMove::Count) - 1));
			MoveTime = 0.0f;
			MoveDuration = FMath::FRandRange(0.7f, 1.3f);
			LookYaw = FMath::FRandRange(-55.0f, 55.0f);
		}
	}
	else
	{
		MoveTime += DeltaSeconds;
	}

	// 0에서 1로 올라갔다가 끝에 다시 0이 되어 기본 자세로 이어짐
	const float Ratio = MoveDuration > 0.0f ? FMath::Min(MoveTime / MoveDuration, 1.0f) : 0.0f;
	const float Weight = FMath::Sin(Ratio * UE_PI);
	const float Breath = FMath::Sin(IdleTime * 2.6f);
	FVector Location = RootPerchLocation + FVector(0.0, 0.0, 0.25 * Breath);
	FRotator Rotation(1.2f * Breath, 0.0f, 0.0f);
	float Spread = 0.0f;
	float Flap = 0.0f;
	switch (Move)
	{
	case EBirdMove::TiltHead:
		Rotation.Roll = 20.0f * Weight;
		break;
	case EBirdMove::Shake:
		Rotation.Roll = 5.0f * Weight * FMath::Sin(MoveTime * 45.0f);
		Spread = 0.45f * Weight;
		Flap = 18.0f * FMath::Sin(MoveTime * 40.0f) * Weight;
		break;
	case EBirdMove::Hop:
		Location.Z += 4.0f * FMath::Abs(FMath::Sin(Ratio * UE_TWO_PI));
		Spread = 0.2f * Weight;
		break;
	default:
		Rotation.Yaw = LookYaw * FMath::SmoothStep(0.0f, 1.0f, FMath::Min(Weight * 1.6f, 1.0f));
		break;
	}
	Bird->SetRelativeLocationAndRotation(Location, Rotation);
	PoseWings(Spread, Flap);

	if (Ratio >= 1.0f)
	{
		MoveDuration = 0.0f;
		NextMoveDelay = FMath::FRandRange(0.6f, 2.8f);
	}
}

void ARootMailbox::AnimateFlight(float DeltaSeconds)
{
	FlightTime += DeltaSeconds;
	if (FlightTime >= RootFlightDuration)
	{
		bFlying = false;
		Refresh();
		return;
	}

	// 살짝 웅크렸다가 옆으로 돌며 하늘로 올라감
	const float Rise = FMath::Max(FlightTime - 0.18f, 0.0f);
	const FVector Offset(60.0f * Rise + 130.0f * Rise * Rise, 90.0f * FMath::Sin(Rise * 1.4f), -2.0f * FMath::Min(FlightTime / 0.18f, 1.0f) + 110.0f * Rise + 60.0f * Rise * Rise);
	Bird->SetRelativeLocationAndRotation(RootPerchLocation + Offset,
		FRotator(28.0f * FMath::Min(Rise * 4.0f, 1.0f), 30.0f * FMath::Sin(Rise * 1.4f), 12.0f * FMath::Sin(Rise * 3.0f)));
	PoseWings(FMath::Min(FlightTime * 7.0f, 1.0f), 48.0f * FMath::Sin(FlightTime * 34.0f));
}

void ARootMailbox::PoseWings(float Spread, float Flap)
{
	// 날개는 어깨에서 +Y로 뻗은 모양. 접으면 몸 옆에 붙어 뒤로 눕고, 오른쪽은 좌우로 뒤집어 씀
	const FQuat Folded = FQuat(FVector::ZAxisVector, -FMath::DegreesToRadians(79.0f)) * FQuat(FVector::YAxisVector, -FMath::DegreesToRadians(79.0f));
	const FQuat Open(FVector::XAxisVector, FMath::DegreesToRadians(Flap));
	const FQuat Pose = FQuat::Slerp(Folded, Open, Spread);
	LeftWing->SetRelativeTransform(FTransform(Pose, FVector(RootWingOffset.X, -RootWingOffset.Y, RootWingOffset.Z)));

	// Y로 뒤집은 회전은 X와 Z 성분의 부호가 바뀜
	const FQuat Mirrored(-Pose.X, Pose.Y, -Pose.Z, Pose.W);
	RightWing->SetRelativeTransform(FTransform(Mirrored, RootWingOffset, FVector(1.0, -1.0, 1.0)));
}

void ARootMailbox::FaceBubbleToCamera(float Time)
{
	const APlayerController* PlayerController = GetWorld()->GetFirstPlayerController();
	if (PlayerController && PlayerController->PlayerCameraManager)
	{
		const FVector ToCamera = PlayerController->PlayerCameraManager->GetCameraLocation() - Bubble->GetComponentLocation();
		Bubble->SetWorldRotation(FRotator(0.0f, ToCamera.Rotation().Yaw, 0.0f));

		// 멀리서도 알아볼 수 있게 거리에 맞춰 키움
		Bubble->SetRelativeScale3D(FVector(FMath::Clamp(ToCamera.Size() / RootBubbleFullSizeDistance, 1.0, RootBubbleMaxScale)));
	}
	Bubble->SetRelativeLocation(RootBubbleLocation + FVector(0.0, 0.0, 3.0 * FMath::Sin(Time * 2.4f)));
}

#undef LOCTEXT_NAMESPACE
