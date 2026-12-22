#include "Player/RootCharacter.h"

#include "Building/RootBuildComponent.h"
#include "Camera/CameraComponent.h"
#include "Combat/RootCombatComponent.h"
#include "Combat/RootHealthComponent.h"
#include "Core/RootGameMode.h"
#include "Core/RootGameState.h"
#include "Core/RootPlayerState.h"
#include "DayCycle/RootBatteryComponent.h"
#include "DayCycle/RootSleepComponent.h"
#include "EnhancedInputComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Interaction/RootInteractionComponent.h"
#include "Inventory/RootInventoryComponent.h"
#include "Inventory/RootItemData.h"
#include "Pet/RootPet.h"
#include "Player/RootPlayerController.h"
#include "Skill/RootSkillComponent.h"

#define LOCTEXT_NAMESPACE "RootCharacter"

ARootCharacter::ARootCharacter()
{
	PrimaryActorTick.bCanEverTick = false;

	SpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("SpringArm"));
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 400.0f;
	SpringArm->bUsePawnControlRotation = true;

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(SpringArm, USpringArmComponent::SocketName);
	Camera->bUsePawnControlRotation = false;

	Interaction = CreateDefaultSubobject<URootInteractionComponent>(TEXT("Interaction"));
	Health = CreateDefaultSubobject<URootHealthComponent>(TEXT("Health"));
	Combat = CreateDefaultSubobject<URootCombatComponent>(TEXT("Combat"));
	Build = CreateDefaultSubobject<URootBuildComponent>(TEXT("Build"));

	// 카메라는 마우스를 따라가고, 캐릭터는 이동 방향을 바라봄
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
}

void ARootCharacter::BeginPlay()
{
	Super::BeginPlay();

	Health->OnDepleted.AddUObject(this, &ARootCharacter::HandleHealthDepleted);

	if (ARootGameState* RootGameState = GetWorld()->GetGameState<ARootGameState>())
	{
		RootGameState->OnDayChanged.AddDynamic(this, &ARootCharacter::HandleDayChanged);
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

	return Super::TakeDamage(Combat->ModifyIncomingDamage(DamageAmount), DamageEvent, EventInstigator, DamageCauser);
}

void ARootCharacter::PossessedBy(AController* NewController)
{
	Super::PossessedBy(NewController);

	if (const ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>())
	{
		RootPlayerState->GetSkills()->OnSkillsChanged.RemoveAll(this);
		RootPlayerState->GetSkills()->OnSkillsChanged.AddUObject(this, &ARootCharacter::ApplySkills);
		ApplySkills();
	}
}

void ARootCharacter::ApplySkills()
{
	// 여러 번 적용해도 쌓이지 않도록 BP에 정한 기본 속도에서 다시 계산
	const float BaseSpeed = GetClass()->GetDefaultObject<ARootCharacter>()->GetCharacterMovement()->MaxWalkSpeed;
	const ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>();
	const float SpeedBonus = RootPlayerState ? RootPlayerState->GetSkills()->GetBonus(ERootSkill::MoveSpeed) : 0.0f;
	GetCharacterMovement()->MaxWalkSpeed = BaseSpeed * (1.0f + SpeedBonus);
}

void ARootCharacter::DisableInput(APlayerController* PlayerController)
{
	Super::DisableInput(PlayerController);

	// 입력이 꺼지면 우클릭을 떼는 것을 알 수 없으므로 방패를 내림
	Combat->SetGuarding(false);
	Build->Cancel();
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
		EnhancedInput->BindAction(InventoryAction, ETriggerEvent::Started, this, &ARootCharacter::ToggleInventory);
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
}

void ARootCharacter::Move(const FInputActionValue& Value)
{
	if (!Controller)
	{
		return;
	}

	// X: 좌우(D/A), Y: 앞뒤(W/S) - Third Person 템플릿의 IMC_Default 기준
	const FVector2D Input = Value.Get<FVector2D>();
	const FRotationMatrix YawMatrix(FRotator(0.0f, Controller->GetControlRotation().Yaw, 0.0f));

	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::X), Input.Y);
	AddMovementInput(YawMatrix.GetUnitAxis(EAxis::Y), Input.X);
}

void ARootCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Input = Value.Get<FVector2D>();

	AddControllerYawInput(Input.X);
	AddControllerPitchInput(Input.Y);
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

void ARootCharacter::ToggleInventory()
{
	if (ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController()))
	{
		PlayerController->ToggleInventory();
	}
}

void ARootCharacter::Attack()
{
	if (Build->IsBuilding())
	{
		Build->Confirm();
		return;
	}

	Combat->TryAttack();
}

void ARootCharacter::StartGuard()
{
	if (Build->IsBuilding())
	{
		Build->Cancel();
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
	Combat->TryDash();
}

void ARootCharacter::UseConsumable()
{
	const ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>();
	if (!RootPlayerState)
	{
		return;
	}

	URootInventoryComponent* Inventory = RootPlayerState->GetInventory();
	URootBatteryComponent* Battery = RootPlayerState->GetBattery();
	const bool bHurt = Health->GetHealthRatio() < 1.0f;
	const bool bNeedsCharge = Battery->GetChargeRatio() < 1.0f;

	// 배터리는 항상 줄고 있으므로 다쳤을 때는 회복 아이템을 먼저 찾음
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
	for (ARootPet* Pet : TActorRange<ARootPet>(GetWorld()))
	{
		Pet->CallTo(this);
	}
}

void ARootCharacter::OpenBuildMenu()
{
	Build->OpenMenu();
}

void ARootCharacter::OpenSkillMenu()
{
	ARootPlayerController* PlayerController = Cast<ARootPlayerController>(GetController());
	const ARootPlayerState* RootPlayerState = GetPlayerState<ARootPlayerState>();
	if (!PlayerController || !RootPlayerState)
	{
		return;
	}

	PlayerController->OpenMenu(LOCTEXT("SkillTitle", "스킬"),
		[WeakSkills = TWeakObjectPtr<URootSkillComponent>(RootPlayerState->GetSkills())](URootMenuWidget& Menu)
		{
			if (WeakSkills.IsValid())
			{
				WeakSkills->BuildMenu(Menu);
			}
		});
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
