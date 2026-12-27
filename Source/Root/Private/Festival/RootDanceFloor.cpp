#include "Festival/RootDanceFloor.h"

#include "Achievement/RootAchievements.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequenceBase.h"
#include "Combat/RootCombatComponent.h"
#include "Combat/RootEquipmentComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Core/RootGameState.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Player/RootCharacter.h"
#include "Player/RootPlayerController.h"
#include "Player/RootViewComponent.h"
#include "Resident/RootAffinityComponent.h"
#include "Resident/RootResident.h"
#include "Resident/RootResidentData.h"
#include "UI/RootDialogueWidget.h"
#include "UI/RootMenuWidget.h"
#include "UI/RootScreenTransition.h"

#define LOCTEXT_NAMESPACE "RootDanceFloor"

namespace
{
	const FName RootDanceSlot(TEXT("DefaultSlot"));
	constexpr float RootDanceBlendTime = 0.3f;
	constexpr int32 RootDanceLoopCount = 100000;
	constexpr float RootDanceBrightenTime = 0.8f;

	// 1초에 도는 각도
	constexpr double RootDanceTurnSpeed = 24.0;

	// 춤추는 동안 카메라가 둘레를 도는 빠르기와 내려다보는 각도
	constexpr double RootDanceCameraSpeed = 9.0;
	constexpr double RootDanceCameraPitch = -14.0;

	// 말을 나눌 때는 춤출 때보다 떨어져 섬
	constexpr double RootDanceTalkDistance = 120.0;

	// 짝이 있는 주민이 이 안에 모이면 춤을 시작함
	constexpr double RootDanceGatherDistance = 450.0;

	// 춤추던 자리에서 이보다 멀어졌으면 다른 곳으로 옮겨진 것
	constexpr double RootDanceLostDistance = 600.0;

	void PlaceDancer(ACharacter& Dancer, const FVector& Feet, double Yaw, float DeltaSeconds, float Speed)
	{
		const FVector Target = Feet + FVector(0.0, 0.0, Dancer.GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
		const FVector Location = Speed > 0.0f
			? FMath::VInterpConstantTo(Dancer.GetActorLocation(), Target, DeltaSeconds, Speed) : Target;
		Dancer.SetActorLocationAndRotation(Location, FRotator(0.0, Yaw, 0.0));
	}
}

ARootDanceFloor::ARootDanceFloor()
{
	PrimaryActorTick.bCanEverTick = true;
	bNightOnly = true;
}

void ARootDanceFloor::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	// 광장 맵이 내려가도 플레이어가 멈춘 채로 남지 않게 함
	if (Player.IsValid())
	{
		HoldPlayer(*Player, false);
		Player = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

bool ARootDanceFloor::CanInteract(const APawn* Interactor) const
{
	return !Player.IsValid() && Super::CanInteract(Interactor);
}

FVector ARootDanceFloor::GetCenter(const FVector2D& Offset) const
{
	return GetActorLocation() + FloorOffset + FVector(Offset, 0.0);
}

void ARootDanceFloor::BuildMenu(URootMenuWidget& Menu, ARootCharacter& Visitor)
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!RootGameState)
	{
		return;
	}

	bool bFound = false;
	for (ARootResident* Resident : TActorRange<ARootResident>(GetWorld()))
	{
		const URootResidentData* Data = Resident->GetData();
		if (!Data || Resident->IsHidden() || !RootGameState->GetAffinity()->FindBond(Data))
		{
			continue;
		}

		bFound = true;
		const int32 Hearts = RootGameState->GetAffinity()->GetHearts(Data);
		AddChoice(Menu, Visitor, Data->DisplayName, Hearts >= RequiredHearts
				? LOCTEXT("Ask", "춤 신청하기")
				: FText::Format(LOCTEXT("NotClose", "하트 {0}칸 필요"), FText::AsNumber(RequiredHearts)),
			Hearts >= RequiredHearts && IsAvailable(Visitor),
			[this, WeakResident = TWeakObjectPtr<ARootResident>(Resident)](ARootCharacter& Chooser)
			{
				CloseMenuThen(Chooser, [this, WeakResident](ARootCharacter& Dancer)
				{
					if (WeakResident.IsValid())
					{
						Invite(Dancer, *WeakResident);
					}
				});
			}, Data->Role);
	}
	if (!bFound)
	{
		Menu.AddText(LOCTEXT("Nobody", "아직 아는 주민이 없습니다. 먼저 말을 걸어 보세요."));
	}
}

void ARootDanceFloor::Invite(ARootCharacter& Visitor, ARootResident& Resident)
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController());
	if (!PlayerController || Visitor.GetCharacterMovement()->IsFalling() || !Resident.CanDance())
	{
		return;
	}

	URootScreenTransition::Play(*this, [WeakThis = TWeakObjectPtr<ARootDanceFloor>(this),
		WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor), WeakResident = TWeakObjectPtr<ARootResident>(&Resident)]()
	{
		if (WeakThis.IsValid() && WeakVisitor.IsValid() && WeakResident.IsValid())
		{
			WeakThis->MeetPartner(*WeakVisitor, *WeakResident);
		}
	}, RootDanceBrightenTime);
}

void ARootDanceFloor::MeetPartner(ARootCharacter& Visitor, ARootResident& Resident)
{
	// 어두워지는 사이에 자정이 지나 주민이 돌아갔을 수 있음
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor.GetController());
	if (!PlayerController || !Resident.CanDance())
	{
		return;
	}

	const FVector Center = GetCenter(PlayerOffset);
	const FVector Side(RootDanceTalkDistance * 0.5, 0.0, 0.0);
	Resident.SetDancing(false);
	Visitor.GetCharacterMovement()->StopMovementImmediately();
	Visitor.TeleportTo(Center - Side + FVector(0.0, 0.0, Visitor.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.0),
		FRotator::ZeroRotator);
	Resident.TeleportTo(Center + Side + FVector(0.0, 0.0, Resident.GetCapsuleComponent()->GetScaledCapsuleHalfHeight() + 2.0),
		FRotator(0.0, 180.0, 0.0));
	PlayerController->SetControlRotation(FRotator(RootDanceCameraPitch, 30.0, 0.0));

	const TFunction<void(ARootCharacter&)> Start = [this, WeakResident = TWeakObjectPtr<ARootResident>(&Resident)](ARootCharacter& Dancer)
	{
		if (WeakResident.IsValid())
		{
			BeginDance(Dancer, *WeakResident);
		}
	};
	if (Resident.GetData()->DanceLines.IsEmpty())
	{
		Start(Visitor);
		return;
	}

	URootDialogueWidget* Dialogue = CreateWidget<URootDialogueWidget>(PlayerController, URootDialogueWidget::StaticClass());
	Dialogue->SetResident(&Resident);
	Dialogue->SetScene(Resident.GetData()->DanceLines, [WeakThis = TWeakObjectPtr<ARootDanceFloor>(this),
		WeakVisitor = TWeakObjectPtr<ARootCharacter>(&Visitor), Start]()
		{
			if (WeakThis.IsValid() && WeakVisitor.IsValid())
			{
				WeakThis->CloseMenuThen(*WeakVisitor, Start);
			}
		});
	PlayerController->OpenModal(Dialogue, PlayerController->GetInteractAction());
}

void ARootDanceFloor::HoldPlayer(ARootCharacter& Visitor, bool bHold) const
{
	UCharacterMovementComponent* Movement = Visitor.GetCharacterMovement();
	APlayerController* PlayerController = Cast<APlayerController>(Visitor.GetController());
	if (bHold)
	{
		Visitor.GetCombat()->SetGuarding(false);
		Movement->StopMovementImmediately();
		// 앉을 때처럼 발을 바닥에 맞추는 동작을 멈춤 (RootSitComponent의 Sit)
		Movement->SetMovementMode(MOVE_Falling);
		Visitor.DisableInput(PlayerController);
	}
	else
	{
		Movement->SetMovementMode(MOVE_Walking);
		Visitor.EnableInput(PlayerController);
	}
	// 춤추는 두 사람이 다 보이도록 1인칭이어도 물러나서 봄
	Visitor.GetView()->ShowWholeBody(bHold);
	Movement->SetComponentTickEnabled(!bHold);
	Visitor.SetActorEnableCollision(!bHold);
	if (URootEquipmentComponent* Equipment = Visitor.FindComponentByClass<URootEquipmentComponent>())
	{
		Equipment->SetEquipmentVisible(!bHold);
	}

	UAnimInstance* AnimInstance = Visitor.GetMesh()->GetAnimInstance();
	if (AnimInstance && bHold && PlayerAnimation)
	{
		AnimInstance->PlaySlotAnimationAsDynamicMontage(PlayerAnimation, RootDanceSlot, RootDanceBlendTime, RootDanceBlendTime, 1.0f,
			RootDanceLoopCount);
	}
	else if (AnimInstance && !bHold)
	{
		AnimInstance->StopSlotAnimation(RootDanceBlendTime, RootDanceSlot);
	}
}

void ARootDanceFloor::BeginDance(ARootCharacter& Visitor, ARootResident& Resident)
{
	if (Player.IsValid())
	{
		return;
	}

	Player = &Visitor;
	Partner = &Resident;
	StandTransform = Visitor.GetActorTransform();
	TimeLeft = DanceTime;
	HoldPlayer(Visitor, true);
	Resident.EndTalk();
	Resident.SetDancing(true);
}

void ARootDanceFloor::EndDance()
{
	ARootCharacter* Visitor = Player.Get();
	ARootResident* Resident = Partner.Get();
	Player = nullptr;
	Partner = nullptr;
	if (Resident)
	{
		Resident->SetDancing(false);
	}
	if (!Visitor)
	{
		return;
	}

	const bool bLost = FVector::Dist(Visitor->GetActorLocation(), StandTransform.GetLocation()) > RootDanceLostDistance;
	HoldPlayer(*Visitor, false);
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(Visitor->GetController());
	if (bLost || !Resident || !PlayerController)
	{
		return;
	}

	Visitor->TeleportTo(StandTransform.GetLocation(), Visitor->GetActorRotation());
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	if (!IsDoneToday(*Visitor))
	{
		RootGameState->GetAffinity()->Befriend(*Resident->GetData(), BondPoints);
	}
	URootAchievements::Report(*this, RootDeed::Dance);
	Finish(*Visitor, FText::Format(LOCTEXT("Danced", "{0}|hpp(과,와) 춤을 추고 한결 가까워졌습니다"), Resident->GetData()->DisplayName));

	if (!Resident->GetData()->AfterDanceLines.IsEmpty() && !PlayerController->IsModalOpen())
	{
		URootDialogueWidget* Dialogue = CreateWidget<URootDialogueWidget>(PlayerController, URootDialogueWidget::StaticClass());
		Dialogue->SetResident(Resident);
		Dialogue->SetScene(Resident->GetData()->AfterDanceLines, [WeakThis = TWeakObjectPtr<ARootDanceFloor>(this),
			WeakVisitor = TWeakObjectPtr<ARootCharacter>(Visitor)]()
			{
				if (WeakThis.IsValid() && WeakVisitor.IsValid())
				{
					WeakThis->CloseMenuThen(*WeakVisitor, [](ARootCharacter&) {});
				}
			});
		PlayerController->OpenModal(Dialogue, PlayerController->GetInteractAction());
	}
}

void ARootDanceFloor::PlaceCouple(ACharacter& First, ACharacter& Second, const FVector& Center, float DeltaSeconds, float Speed) const
{
	const FVector Side = FRotator(0.0, Turn, 0.0).Vector() * CoupleDistance * 0.5;
	PlaceDancer(First, Center + Side, Turn + 180.0, DeltaSeconds, Speed);
	PlaceDancer(Second, Center - Side, Turn, DeltaSeconds, Speed);
}

void ARootDanceFloor::UpdateCouples(float DeltaSeconds)
{
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const bool bOpen = RootGameState && RootGameState->IsNight() && !IsHidden();
	for (const FRootDanceCouple& Couple : Couples)
	{
		if (!Couple.First || !Couple.Second)
		{
			continue;
		}

		const FVector Center = GetCenter(Couple.Offset);
		const auto IsReady = [this, &Center](const ARootResident& Resident)
		{
			return Resident.CanDance() && Partner.Get() != &Resident
				&& FVector::Dist2D(Resident.GetActorLocation(), Center) < RootDanceGatherDistance;
		};
		const bool bDance = bOpen && IsReady(*Couple.First) && IsReady(*Couple.Second);
		for (ARootResident* Resident : {Couple.First.Get(), Couple.Second.Get()})
		{
			if (Partner.Get() != Resident)
			{
				Resident->SetDancing(bDance);
			}
		}
		if (bDance)
		{
			PlaceCouple(*Couple.First, *Couple.Second, Center, DeltaSeconds, Couple.First->GetData()->WalkSpeed);
		}
	}
}

void ARootDanceFloor::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	Turn = FRotator::NormalizeAxis(Turn + RootDanceTurnSpeed * DeltaSeconds);
	UpdateCouples(DeltaSeconds);
	if (!Player.IsValid())
	{
		return;
	}

	TimeLeft -= DeltaSeconds;
	const bool bLost = FVector::Dist(Player->GetActorLocation(), StandTransform.GetLocation()) > RootDanceLostDistance;
	if (TimeLeft <= 0.0f || bLost || !Partner.IsValid())
	{
		EndDance();
		return;
	}

	PlaceCouple(*Player, *Partner, GetCenter(PlayerOffset), DeltaSeconds, Partner->GetData()->WalkSpeed);
	if (AController* PlayerController = Player->GetController())
	{
		FRotator View = PlayerController->GetControlRotation();
		View.Yaw += RootDanceCameraSpeed * DeltaSeconds;
		View.Pitch = FMath::FInterpTo(FRotator::NormalizeAxis(View.Pitch), RootDanceCameraPitch, DeltaSeconds, 2.0);
		PlayerController->SetControlRotation(View);
	}
}

#undef LOCTEXT_NAMESPACE
