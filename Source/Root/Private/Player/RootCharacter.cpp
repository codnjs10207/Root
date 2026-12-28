#include "Player/RootCharacter.h"

#include "Achievement/RootAchievements.h"
#include "Audio/RootAudioSubsystem.h"
#include "Building/RootBuildComponent.h"
#include "Camera/CameraComponent.h"
#include "Combat/RootArmoryComponent.h"
#include "Combat/RootCombatComponent.h"
#include "Combat/RootEquipmentComponent.h"
#include "Combat/RootHealthComponent.h"
#include "Combat/RootWeaponData.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "Core/RootUserSettings.h"
#include "DayCycle/RootBatteryComponent.h"
#include "DayCycle/RootSleepComponent.h"
#include "Effect/RootCameraShake.h"
#include "Effect/RootEffect.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "Farming/RootFarmToolComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Interaction/RootInteractionComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Leisure/RootSitComponent.h"
#include "Pet/RootPet.h"
#include "Player/RootAppearanceComponent.h"
#include "Player/RootPlayerController.h"
#include "Player/RootTalkCameraComponent.h"
#include "Player/RootViewComponent.h"
#include "Player/RootWorkMotionComponent.h"
#include "Quest/RootQuestComponent.h"
#include "Skill/RootSkillComponent.h"
#include "UI/RootJournalWidget.h"
#include "UI/RootSkillWidget.h"
#include "Weather/RootWeatherData.h"
#include "Weather/RootWindComponent.h"

#define LOCTEXT_NAMESPACE "RootCharacter"

namespace
{
	// 이보다 천천히 걸으면 먼지가 나지 않음
	constexpr double RootStepDustSpeed = 260.0;
	constexpr double RootStepHalfWidth = 11.0;

	// 이보다 빠르게 떨어져야 착지로 봄
	constexpr double RootLandingSpeed = 250.0;
}

ARootCharacter::ARootCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 400.0f;
	SpringArm->bUsePawnControlRotation = true;

	// 카메라가 몸을 조금 늦게 따라감. 순간 이동해도 CameraLagMaxDistance보다 멀리 뒤처지지 않음
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 12.0f;
	SpringArm->CameraLagMaxDistance = 60.0f;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	TalkCamera = CreateDefaultSubobject<URootTalkCameraComponent>(TEXT("TalkCamera"));
	View = CreateDefaultSubobject<URootViewComponent>(TEXT("View"));

	Interaction = CreateDefaultSubobject<URootInteractionComponent>(TEXT("Interaction"));
	Health = CreateDefaultSubobject<URootHealthComponent>(TEXT("Health"));
	Combat = CreateDefaultSubobject<URootCombatComponent>(TEXT("Combat"));
	Equipment = CreateDefaultSubobject<URootEquipmentComponent>(TEXT("Equipment"));
	Appearance = CreateDefaultSubobject<URootAppearanceComponent>(TEXT("Appearance"));
	Build = CreateDefaultSubobject<URootBuildComponent>(TEXT("Build"));
	FarmTool = CreateDefaultSubobject<URootFarmToolComponent>(TEXT("FarmTool"));
	Sitting = CreateDefaultSubobject<URootSitComponent>(TEXT("Sitting"));
	Wind = CreateDefaultSubobject<URootWindComponent>(TEXT("Wind"));
	WorkMotion = CreateDefaultSubobject<URootWorkMotionComponent>(TEXT("WorkMotion"));

	// 카메라는 마우스를 따라가고, 캐릭터는 이동 방향을 바라봄
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);

	// 최고 속도까지 약 0.35초, 멈추기까지 약 0.2초
	GetCharacterMovement()->MaxAcceleration = 1700.0f;
	GetCharacterMovement()->BrakingDecelerationWalking = 1200.0f;
	GetCharacterMovement()->BrakingFrictionFactor = 1.0f;

	// 약 1m까지 뛰므로 농장 테두리(120cm)는 넘지 못함
	GetCharacterMovement()->JumpZVelocity = 450.0f;
	GetCharacterMovement()->AirControl = 0.35f;

	// 광장의 돌계단은 모서리가 45도로 깎여 있어, 기본값(약 44.8도)이면 프레임이 높을 때 첫 단에서 막힘
	GetCharacterMovement()->SetWalkableFloorAngle(46.0f);
}

void ARootCharacter::BeginPlay()
{
	Super::BeginPlay();

	Health->OnDepleted.AddUObject(this, &ARootCharacter::HandleHealthDepleted);
	OnCharacterMovementUpdated.AddDynamic(this, &ARootCharacter::HandleMovementUpdated);

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.AddDynamic(this, &ARootCharacter::HandleDayChanged);
		RootGameState->OnWeatherChanged.AddDynamic(this, &ARootCharacter::HandleWeatherChanged);
	}
}

float ARootCharacter::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator,
	AActor* DamageCauser)
{
	// 자는 동안에는 움직일 수 없으므로 피해를 받지 않음
	const ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController());
	if (PlayerController && PlayerController->GetSleepComponent()->IsSleeping())
	{
		return 0.0f;
	}

	const float Damage = Combat->ModifyIncomingDamage(DamageAmount);
	if (Damage > 0.0f)
	{
		URootAchievements::Report(*this, RootDeed::TakeHit);
		URootCameraShake::Shake(this, Combat->IsGuarding() ? 0.25f : 0.5f);

		// 방패로 막았으면 푸른빛, 그대로 맞았으면 붉은빛
		const FLinearColor FlashColor = Combat->IsGuarding() ? FLinearColor(0.1f, 0.6f, 1.0f) : FLinearColor(1.0f, 0.08f, 0.03f);
		ARootEffect::Flash(*this, FlashColor, 0.45f, 0.12f);
	}
	return Super::TakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);
}

void ARootCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>())
	{
		RootPlayerState->GetSkills()->OnSkillsChanged.RemoveAll(this);
		RootPlayerState->GetSkills()->OnSkillsChanged.AddUObject(this, &ARootCharacter::UpdateMovement);
		UpdateMovement();

		RootPlayerState->GetArmory()->OnArmoryChanged.RemoveAll(this);
		RootPlayerState->GetArmory()->OnArmoryChanged.AddUObject(this, &ARootCharacter::UpdateWeapon);
		UpdateWeapon();

		RootPlayerState->OnAppearanceChanged.RemoveAll(this);
		RootPlayerState->OnAppearanceChanged.AddUObject(this, &ARootCharacter::UpdateAppearance);
		UpdateAppearance();
	}
}

void ARootCharacter::UpdateAppearance()
{
	if (const ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>())
	{
		Appearance->Apply(RootPlayerState->GetAppearance());
	}
}

void ARootCharacter::UpdateWeapon()
{
	const ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>();
	const URootItemData* Weapon = RootPlayerState ? RootPlayerState->GetArmory()->GetActiveWeapon() : nullptr;
	Equipment->ShowWeapon(Weapon ? Weapon->WeaponData.Get() : nullptr);
}

void ARootCharacter::UpdateMovement()
{
	float SpeedScale = 1.0f;
	for (const TPair<TWeakObjectPtr<const AActor>, float>& Modifier : SpeedModifiers)
	{
		SpeedScale = FMath::Min(SpeedScale, Modifier.Value);
	}

	const ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>();
	const float SpeedBonus = RootPlayerState ? RootPlayerState->GetSkills()->GetBonus(ERootSkill::MoveSpeed) : 0.0f;
	const ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>();
	const URootWeatherData* Weather = RootGameState ? RootGameState->GetCurrentWeather() : nullptr;
	const float FrictionScale = Weather ? Weather->GroundFrictionScale : 1.0f;

	// 여러 번 적용해도 쌓이지 않도록 BP에 정한 기본값에서 다시 계산
	const UCharacterMovementComponent* DefaultMovement = GetClass()->GetDefaultObject<ARootCharacter>()->GetCharacterMovement();
	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->MaxWalkSpeed = DefaultMovement->MaxWalkSpeed * (1.0f + SpeedBonus) * SpeedScale;
	Movement->GroundFriction = DefaultMovement->GroundFriction * FrictionScale;
	Movement->BrakingDecelerationWalking = DefaultMovement->BrakingDecelerationWalking * FrictionScale;
	// 얼음에서는 부드러운 감속까지 겹쳐 너무 오래 미끄러지므로 마찰을 더 듣게 함
	Movement->BrakingFrictionFactor = FMath::Lerp(2.0f, DefaultMovement->BrakingFrictionFactor, FrictionScale);

	// 가속까지 마찰만큼 줄이면 거의 움직이지 못하므로 절반만 반영
	Movement->MaxAcceleration = DefaultMovement->MaxAcceleration * (1.0f + FrictionScale) * 0.5f;
}

void ARootCharacter::SetSpeedModifier(const AActor* Source, float Scale)
{
	SpeedModifiers.Add(Source, Scale);
	UpdateMovement();
}

void ARootCharacter::ClearSpeedModifier(const AActor* Source)
{
	if (SpeedModifiers.Remove(Source) > 0)
	{
		UpdateMovement();
	}
}

void ARootCharacter::HandleWeatherChanged(URootWeatherData* NewWeather)
{
	UpdateMovement();
}

void ARootCharacter::TeleportSucceeded(bool bIsATest)
{
	Super::TeleportSucceeded(bIsATest);

	if (!bIsATest)
	{
		Sitting->HandleTeleported();
	}
}

void ARootCharacter::OnJumped_Implementation()
{
	Super::OnJumped_Implementation();
	URootAchievements::Report(*this, RootDeed::Jump);
}

void ARootCharacter::Landed(const FHitResult& Hit)
{
	Super::Landed(Hit);

	const ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController());
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	if (!PlayerController || PlayerController->IsWatchingScene() || -Movement->Velocity.Z < RootLandingSpeed)
	{
		return;
	}

	URootAudioSubsystem::Play(this, ERootSound::Land, 0.5f, 0.08f);
	URootCameraShake::Shake(this, 0.2f);
	if (!PlayerController->IsIndoors())
	{
		ARootEffect::Spawn(this, ERootEffect::Land, Movement->GetActorFeetLocation());
	}
}

void ARootCharacter::DisableInput(APlayerController* PlayerController)
{
	Super::DisableInput(PlayerController);

	// 입력이 꺼지면 우클릭을 떼는 것을 알 수 없으므로 방패를 내림
	Combat->SetGuarding(false);
	Build->Cancel();
}

bool ARootCharacter::IsFirstPerson() const
{
	return View->IsFirstPerson();
}

void ARootCharacter::FaceRotation(FRotator NewControlRotation, float DeltaTime)
{
	// 앉아 있거나, 거울처럼 다른 카메라가 몸을 비추는 동안에는 돌리지 않음
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (IsFirstPerson() && !Sitting->IsSitting() && PlayerController && PlayerController->GetViewTarget() == this)
	{
		SetActorRotation(FRotator(0.0, NewControlRotation.Yaw, 0.0));
		return;
	}
	Super::FaceRotation(NewControlRotation, DeltaTime);
}

void ARootCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	const ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController());
	if (!EnhancedInput || !PlayerController)
	{
		return;
	}

	if (UInputAction* MoveAction = PlayerController->GetMoveAction())
	{
		EnhancedInput->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ARootCharacter::Move);
	}

	if (UInputAction* LookAction = PlayerController->GetLookAction())
	{
		EnhancedInput->BindAction(LookAction, ETriggerEvent::Triggered, this, &ARootCharacter::Look);
	}

	if (UInputAction* MouseLookAction = PlayerController->GetMouseLookAction())
	{
		EnhancedInput->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &ARootCharacter::Look);
	}

	if (UInputAction* JumpAction = PlayerController->GetJumpAction())
	{
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInput->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);
	}

	if (UInputAction* InteractAction = PlayerController->GetInteractAction())
	{
		EnhancedInput->BindAction(InteractAction, ETriggerEvent::Started, this, &ARootCharacter::Interact);
	}

	if (UInputAction* QuickSwitchAction = PlayerController->GetQuickSwitchAction())
	{
		EnhancedInput->BindAction(QuickSwitchAction, ETriggerEvent::Started, this, &ARootCharacter::QuickSwitch);
	}

	if (UInputAction* InventoryAction = PlayerController->GetInventoryAction())
	{
		EnhancedInput->BindAction(InventoryAction, ETriggerEvent::Started, this, &ARootCharacter::OpenBag);
	}

	if (UInputAction* AttackAction = PlayerController->GetAttackAction())
	{
		EnhancedInput->BindAction(AttackAction, ETriggerEvent::Started, this, &ARootCharacter::Attack);
	}

	if (UInputAction* GuardAction = PlayerController->GetGuardAction())
	{
		EnhancedInput->BindAction(GuardAction, ETriggerEvent::Started, this, &ARootCharacter::StartGuard);
		EnhancedInput->BindAction(GuardAction, ETriggerEvent::Completed, this, &ARootCharacter::StopGuard);
	}

	if (UInputAction* DashAction = PlayerController->GetDashAction())
	{
		EnhancedInput->BindAction(DashAction, ETriggerEvent::Started, this, &ARootCharacter::Dash);
	}

	if (UInputAction* UseItemAction = PlayerController->GetUseItemAction())
	{
		EnhancedInput->BindAction(UseItemAction, ETriggerEvent::Started, this, &ARootCharacter::UseConsumable);
	}

	if (UInputAction* CallPetAction = PlayerController->GetCallPetAction())
	{
		EnhancedInput->BindAction(CallPetAction, ETriggerEvent::Started, this, &ARootCharacter::CallPets);
	}

	if (UInputAction* BuildAction = PlayerController->GetBuildAction())
	{
		EnhancedInput->BindAction(BuildAction, ETriggerEvent::Started, this, &ARootCharacter::OpenBuildMenu);
	}

	if (UInputAction* SkillAction = PlayerController->GetSkillAction())
	{
		EnhancedInput->BindAction(SkillAction, ETriggerEvent::Started, this, &ARootCharacter::OpenSkillMenu);
	}

	if (UInputAction* JournalAction = PlayerController->GetJournalAction())
	{
		EnhancedInput->BindAction(JournalAction, ETriggerEvent::Started, this, &ARootCharacter::OpenJournal);
	}

	if (UInputAction* MapAction = PlayerController->GetMapAction())
	{
		EnhancedInput->BindAction(MapAction, ETriggerEvent::Started, this, &ARootCharacter::OpenMap);
	}
}

void ARootCharacter::Move(const FInputActionValue& Value)
{
	if (!Controller)
	{
		return;
	}

	// 앉아 있으면 걷는 대신 먼저 일어남
	Sitting->StandUp();

	// X: 좌우(D/A), Y: 앞뒤(W/S) - Third Person 템플릿의 IMC_Default 기준
	const FVector2D Input = Value.Get<FVector2D>();
	const FRotationMatrix YawMatrix(FRotator(0.0f, Controller->GetControlRotation().Yaw, 0.0f));

	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Input.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Input.X);
}

void ARootCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();

	const URootUserSettings& Settings = URootUserSettings::Get();

	AddControllerYawInput(Input.X * Settings.MouseSensitivity);
	AddControllerPitchInput(Input.Y * Settings.MouseSensitivity * (Settings.bInvertLook ? -1.0f : 1.0f));
}

void ARootCharacter::Interact()
{
	Interaction->TryInteract();
}

void ARootCharacter::QuickSwitch()
{
	if (Build->IsBuilding())
	{
		Build->Rotate();
		return;
	}

	if (const ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>())
	{
		RootPlayerState->GetInventory()->SelectNextSeed();
	}
}

void ARootCharacter::OpenBag()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController()))
	{
		PlayerController->OpenBag();
	}
}

void ARootCharacter::Attack()
{
	if (Sitting->IsSitting())
	{
		return;
	}

	if (Build->IsBuilding())
	{
		Build->Confirm();
		return;
	}

	Combat->TryAttack();
}

void ARootCharacter::StartGuard()
{
	if (Sitting->IsSitting())
	{
		return;
	}

	if (Build->IsBuilding())
	{
		Build->GoBack();
		return;
	}

	Combat->SetGuarding(true);
}

void ARootCharacter::StopGuard()
{
	Combat->SetGuarding(false);
}

void ARootCharacter::Dash()
{
	if (Sitting->IsSitting())
	{
		return;
	}

	Combat->TryDash();
}

void ARootCharacter::UseConsumable()
{
	// 손에 든 차나 빵이 있으면 그것부터
	if (Sitting->HasTreat())
	{
		Sitting->Consume();
		return;
	}

	const ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>();
	if (!RootPlayerState)
	{
		return;
	}

	URootInventoryComponent* Inventory = RootPlayerState->GetInventory();
	URootBatteryComponent* Battery = RootPlayerState->GetBattery();
	const bool bHurt = Health->GetHealthRatio() < 1.0f;
	const bool bNeedsCharge = Battery->GetChargeRatio() < 1.0f;

	// 배터리는 저절로 충전되므로 다쳤을 때는 회복 아이템을 먼저 찾음
	const URootItemData* ItemToUse = nullptr;
	for (const FRootItemStack& Stack : Inventory->GetSlots())
	{
		if (Stack.IsEmpty())
		{
			continue;
		}

		if (bHurt && Stack.Item->HealAmount > 0.0f)
		{
			ItemToUse = Stack.Item;
			break;
		}

		if (!ItemToUse && bNeedsCharge && Stack.Item->BatteryCharge > 0.0f)
		{
			ItemToUse = Stack.Item;
		}
	}

	if (!ItemToUse || !Inventory->RemoveItem(ItemToUse, 1))
	{
		ARootPlayerController::ShowMessageTo(this, LOCTEXT("NothingToUse", "지금 쓸 소모품이 없습니다"));
		return;
	}

	Health->Heal(ItemToUse->HealAmount);
	Battery->Charge(ItemToUse->BatteryCharge);
	ARootPlayerController::ShowMessageTo(this, FText::Format(LOCTEXT("Used", "{0} 사용"), ItemToUse->DisplayName));
}

void ARootCharacter::CallPets()
{
	TArray<ARootPet*> Pets;
	for (ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		Pets.Add(Pet);
	}

	// 이미 따라오던 펫을 먼저 부르고, 남은 자리는 가까운 펫부터 채움
	Pets.Sort([this](const ARootPet& Left, const ARootPet& Right)
	{
		return Left.IsFollowing() != Right.IsFollowing()
			? Left.IsFollowing()
			: GetSquaredDistanceTo(&Left) < GetSquaredDistanceTo(&Right);
	});
	for (int32 Index = 0; Index < FMath::Min(Pets.Num(), ARootPet::MaxFollowing); ++Index)
	{
		Pets[Index]->CallTo(this);
	}
	if (!Pets.IsEmpty())
	{
		URootAchievements::Report(*this, RootDeed::CallPets);
	}
}

void ARootCharacter::OpenBuildMenu()
{
	if (Sitting->IsSitting())
	{
		return;
	}

	Build->OpenMenu();
}

void ARootCharacter::OpenSkillMenu()
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController());
	if (PlayerController && GetPlayerState<ARootPlayerState>())
	{
		PlayerController->OpenModal(CreateWidget<URootSkillWidget>(PlayerController, URootSkillWidget::StaticClass()),
			PlayerController->GetSkillAction());
	}
}

void ARootCharacter::OpenJournal()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController()))
	{
		PlayerController->OpenModal(
			CreateWidget<URootJournalWidget>(PlayerController, URootJournalWidget::StaticClass()), PlayerController->GetJournalAction());
	}
}

void ARootCharacter::OpenMap()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController()))
	{
		PlayerController->OpenMap();
	}
}

void ARootCharacter::HandleMovementUpdated(float DeltaSeconds, FVector OldLocation, FVector OldVelocity)
{
	// 대시는 바닥을 미끄러지는 동작이라 발소리를 내지 않음
	const UCharacterMovementComponent* Movement = GetCharacterMovement();
	const float Moved = FVector::Dist2D(OldLocation, GetActorLocation());
	if (!Movement->IsMovingOnGround() || Movement->CurrentRootMotion.HasActiveRootMotionSources() || Moved > FootstepDistance)
	{
		return;
	}

	WalkedDistance += Moved;
	if (WalkedDistance >= FootstepDistance)
	{
		WalkedDistance = 0.0f;
		const ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController());
		const bool bWoodFloor = PlayerController && PlayerController->IsIndoors();
		URootAudioSubsystem::Play(this, bWoodFloor ? ERootSound::FootstepWood : ERootSound::Footstep, 0.35f, 0.12f);
		ShowStepDust();
	}
}

void ARootCharacter::ShowStepDust()
{
	bLeftStep = !bLeftStep;
	const ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController());
	const FVector Velocity = GetVelocity();
	if (!PlayerController || PlayerController->IsIndoors() || Velocity.Size2D() < RootStepDustSpeed)
	{
		return;
	}

	const FRotator Heading(0.0f, Velocity.Rotation().Yaw, 0.0f);
	const FVector Side = Heading.RotateVector(FVector(0.0, bLeftStep ? -RootStepHalfWidth : RootStepHalfWidth, 0.0));
	ARootEffect::Spawn(this, ERootEffect::Step, GetCharacterMovement()->GetActorFeetLocation() + Side, Heading);
}

void ARootCharacter::HandleHealthDepleted(AController* Killer)
{
	if (ARootGameMode* RootGameMode = GetWorld()->GetAuthGameMode<ARootGameMode>())
	{
		RootGameMode->HandlePlayerDefeated(GetController());
	}
}

void ARootCharacter::HandleDayChanged(int32 NewDay)
{
	Health->RestoreFull();
}

#undef LOCTEXT_NAMESPACE
