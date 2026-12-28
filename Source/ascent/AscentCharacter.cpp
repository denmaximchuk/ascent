#include "AscentCharacter.h"
#include "AscentSettings.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "UObject/ConstructorHelpers.h"

AAscentCharacter::AAscentCharacter()
{
	GetCapsuleComponent()->InitCapsuleSize(34.f, 92.f);
	BaseEyeHeight = 72.f;
	EyeCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("EyeCamera"));
	EyeCamera->SetupAttachment(GetCapsuleComponent());
	EyeCamera->SetRelativeLocation(FVector(0, 0, BaseEyeHeight));
	EyeCamera->bUsePawnControlRotation = true;
	bUseControllerRotationYaw = true;
	GetCharacterMovement()->MaxWalkSpeed = 150.f;

	static ConstructorHelpers::FObjectFinder<UInputMappingContext> Movement(TEXT("/Game/Input/IMC_Default.IMC_Default"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> Mouse(TEXT("/Game/Input/IMC_MouseLook.IMC_MouseLook"));
	static ConstructorHelpers::FObjectFinder<UInputAction> MoveInput(TEXT("/Game/Input/Actions/IA_Move.IA_Move"));
	static ConstructorHelpers::FObjectFinder<UInputAction> MouseInput(TEXT("/Game/Input/Actions/IA_MouseLook.IA_MouseLook"));
	MovementContext = Movement.Object;
	MouseContext = Mouse.Object;
	MoveAction = MoveInput.Object;
	MouseLookAction = MouseInput.Object;
}

static UEnhancedInputLocalPlayerSubsystem* GetWalkInput(AController* Controller)
{
	const APlayerController* Player = Cast<APlayerController>(Controller);
	return Player ? ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(Player->GetLocalPlayer()) : nullptr;
}

void AAscentCharacter::PawnClientRestart()
{
	Super::PawnClientRestart();
	if (UEnhancedInputLocalPlayerSubsystem* Input = GetWalkInput(GetController()))
	{
		Input->AddMappingContext(MovementContext, 0);
		Input->AddMappingContext(MouseContext, 0);
	}
}

void AAscentCharacter::UnPossessed()
{
	if (UEnhancedInputLocalPlayerSubsystem* Input = GetWalkInput(GetController()))
	{
		Input->RemoveMappingContext(MovementContext);
		Input->RemoveMappingContext(MouseContext);
	}
	Super::UnPossessed();
}

void AAscentCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
	UEnhancedInputComponent* Input = CastChecked<UEnhancedInputComponent>(PlayerInputComponent);
	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AAscentCharacter::Move);
	Input->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AAscentCharacter::Look);
}

void AAscentCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>();
	AddMovementInput(GetActorForwardVector(), Axis.Y);
	AddMovementInput(GetActorRightVector(), Axis.X);
}

void AAscentCharacter::Look(const FInputActionValue& Value)
{
	const FVector2D Axis = Value.Get<FVector2D>() * UAscentSettings::MouseScale();
	AddControllerYawInput(Axis.X);
	AddControllerPitchInput(Axis.Y);
}
