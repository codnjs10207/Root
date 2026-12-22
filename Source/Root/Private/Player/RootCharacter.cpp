#include "Player/RootCharacter.h"

#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputActionValue.h"
#include "Interaction/RootInteractionComponent.h"
#include "Player/RootPlayerController.h"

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

	// 카메라는 마우스를 따라가고, 캐릭터는 이동 방향을 바라봄
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 540.0f, 0.0f);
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
