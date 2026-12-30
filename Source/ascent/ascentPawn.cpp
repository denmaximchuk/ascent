// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#include "ascentPawn.h"
#include "AscentSettings.h"
#include "ascentWheelFront.h"
#include "ascentWheelRear.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/SpotLightComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "Camera/CameraComponent.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputActionValue.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "ascent.h"
#include "TimerManager.h"

#define LOCTEXT_NAMESPACE "VehiclePawn"

AascentPawn::AascentPawn()
{
	// construct the front camera boom
	FrontSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Front Spring Arm"));
	FrontSpringArm->SetupAttachment(GetMesh());
	FrontSpringArm->TargetArmLength = 0.0f;
	FrontSpringArm->bDoCollisionTest = false;
	FrontSpringArm->bEnableCameraRotationLag = false;
	FrontSpringArm->SetRelativeLocation(FVector(5.f, -35.f, 97.f));

	FrontCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Front Camera"));
	FrontCamera->SetupAttachment(FrontSpringArm);
	FrontCamera->bAutoActivate = true;

	// construct the back camera boom
	BackSpringArm = CreateDefaultSubobject<USpringArmComponent>(TEXT("Back Spring Arm"));
	BackSpringArm->SetupAttachment(GetMesh());
	BackSpringArm->TargetArmLength = 650.0f;
	BackSpringArm->SocketOffset.Z = 150.0f;
	BackSpringArm->bDoCollisionTest = false;
	BackSpringArm->bInheritPitch = false;
	BackSpringArm->bInheritRoll = false;
	BackSpringArm->bEnableCameraRotationLag = true;
	BackSpringArm->CameraRotationLagSpeed = 2.0f;
	BackSpringArm->CameraLagMaxDistance = 50.0f;

	BackCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Back Camera"));
	BackCamera->SetupAttachment(BackSpringArm);
	BackCamera->bAutoActivate = false;
	BackCamera->SetRelativeLocation(FVector(-180.f, 0.f, 75.f));
	BackCamera->SetRelativeRotation(FRotator(-10.f, 0.f, 0.f));

	HoodCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("Hood Camera"));
	HoodCamera->SetupAttachment(GetMesh());
	HoodCamera->SetRelativeLocation(FVector(95.f, 0.f, 98.f));
	HoodCamera->SetRelativeRotation(FRotator(-6.f, 0.f, 0.f));
	HoodCamera->bAutoActivate = false;

	// Configure the car mesh
	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->SetCollisionProfileName(FName("Vehicle"));

	// get the Chaos Wheeled movement component
	ChaosVehicleMovement = CastChecked<UChaosWheeledVehicleMovementComponent>(GetVehicleMovement());
	CreateVehicleAudio();
	for (int Side : {-1,1})
	{
		auto* Light=CreateDefaultSubobject<USpotLightComponent>(Side<0 ? TEXT("HeadlightLeft") : TEXT("HeadlightRight"));
		Light->SetupAttachment(GetMesh());
		Light->SetRelativeLocationAndRotation(FVector(253,Side*72,69),FRotator(-5,Side*3,0));
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetIntensity(6800.f);
		Light->SetLightColor(FLinearColor(1.f,.88f,.64f));
		Light->SetInnerConeAngle(10);
		Light->SetOuterConeAngle(25);
		Light->SetAttenuationRadius(5600);
		Light->SetCastShadows(true);
		Light->SetVisibility(false);
		Headlights.Add(Light);
	}
}

bool AascentPawn::HasHeadlightsOn() const
{
	return !Headlights.IsEmpty() && Headlights[0]->IsVisible();
}

void AascentPawn::ToggleHeadlights()
{
	const bool bOn=!HasHeadlightsOn();
	for (const auto& Light : Headlights) Light->SetVisibility(bOn);
	SetLensGlow(bOn);
}

void AascentPawn::SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent))
	{
		// steering 
		EnhancedInputComponent->BindAction(SteeringAction, ETriggerEvent::Triggered, this, &AascentPawn::Steering);
		EnhancedInputComponent->BindAction(SteeringAction, ETriggerEvent::Completed, this, &AascentPawn::Steering);

		// throttle 
		EnhancedInputComponent->BindAction(ThrottleAction, ETriggerEvent::Triggered, this, &AascentPawn::Throttle);
		EnhancedInputComponent->BindAction(ThrottleAction, ETriggerEvent::Completed, this, &AascentPawn::Throttle);

		// break 
		EnhancedInputComponent->BindAction(BrakeAction, ETriggerEvent::Triggered, this, &AascentPawn::Brake);
		EnhancedInputComponent->BindAction(BrakeAction, ETriggerEvent::Started, this, &AascentPawn::StartBrake);
		EnhancedInputComponent->BindAction(BrakeAction, ETriggerEvent::Completed, this, &AascentPawn::StopBrake);

		// handbrake 
		EnhancedInputComponent->BindAction(HandbrakeAction, ETriggerEvent::Started, this, &AascentPawn::StartHandbrake);
		EnhancedInputComponent->BindAction(HandbrakeAction, ETriggerEvent::Completed, this, &AascentPawn::StopHandbrake);

		// look around 
		EnhancedInputComponent->BindAction(LookAroundAction, ETriggerEvent::Triggered, this, &AascentPawn::LookAround);

		EnhancedInputComponent->BindAction(ToggleCameraAction, ETriggerEvent::Started, this, &AascentPawn::ToggleCamera);

		// Pawn-only actions take priority over the template mappings.
		CameraContext = NewObject<UInputMappingContext>(this);
		auto Map = [this](FKey Key, EInputActionValueType Type)
		{
			UInputAction* Action = NewObject<UInputAction>(CameraContext);
			Action->ValueType = Type;
			Action->bConsumeInput = true;
			CameraContext->MapKey(Action, Key);
			return Action;
		};
		EnhancedInputComponent->BindAction(Map(AscentKeys::Ignition, EInputActionValueType::Boolean),
			ETriggerEvent::Started, this, &AascentPawn::ToggleIgnition);
		EnhancedInputComponent->BindAction(Map(AscentKeys::Headlights, EInputActionValueType::Boolean),
			ETriggerEvent::Started, this, &AascentPawn::ToggleHeadlights);
		EnhancedInputComponent->BindAction(Map(AscentKeys::Camera, EInputActionValueType::Boolean),
			ETriggerEvent::Started, this, &AascentPawn::DoToggleCamera);
		EnhancedInputComponent->BindAction(Map(AscentKeys::Center, EInputActionValueType::Boolean),
			ETriggerEvent::Started, this, &AascentPawn::CenterView);
		EnhancedInputComponent->BindAction(Map(EKeys::MouseX, EInputActionValueType::Axis1D),
			ETriggerEvent::Triggered, this, &AascentPawn::LookAround);
		EnhancedInputComponent->BindAction(Map(EKeys::MouseY, EInputActionValueType::Axis1D),
			ETriggerEvent::Triggered, this, &AascentPawn::LookVertical);
		if (APlayerController* PC = Cast<APlayerController>(GetController()))
		{
			if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
			{
				Input->AddMappingContext(CameraContext, 10);
			}
		}

		// reset the vehicle 
		EnhancedInputComponent->BindAction(ResetVehicleAction, ETriggerEvent::Triggered, this, &AascentPawn::ResetVehicle);
	}
	else
	{
		UE_LOG(Logascent, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AascentPawn::UnPossessed()
{
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PC->GetLocalPlayer()))
		{
			Input->RemoveMappingContext(CameraContext);
		}
	}
	Super::UnPossessed();
}

void AascentPawn::BeginPlay()
{
	Super::BeginPlay();
	bReverseOnBrake = ChaosVehicleMovement->bReverseAsBrake;
	SetEngineRunning(false);

	DriverForward = FrontCamera->GetRelativeRotation();
	ChaseForward = BackSpringArm->GetRelativeRotation();
	CameraCycle = {FrontCamera, BackCamera, HoodCamera};
	// BP models can append fixed views without changing input or the switch logic.
	TInlineComponentArray<UCameraComponent*> Cameras(this);
	for (UCameraComponent* Camera : Cameras)
	{
		if (Camera->ComponentHasTag(TEXT("AscentView")))
		{
			CameraCycle.AddUnique(Camera);
		}
	}
	ActivateView(0);

	// set up the flipped check timer
	GetWorld()->GetTimerManager().SetTimer(FlipCheckTimer, this, &AascentPawn::FlippedCheck, FlipCheckTime, true);
}

void AascentPawn::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	// clear the flipped check timer
	GetWorld()->GetTimerManager().ClearTimer(FlipCheckTimer);
	GetWorld()->GetTimerManager().ClearTimer(StartTimer);

	Super::EndPlay(EndPlayReason);
}

void AascentPawn::Tick(float Delta)
{
	Super::Tick(Delta);
	UpdateVehicleAudio(Delta);

	// add some angular damping if the vehicle is in midair
	bool bMovingOnGround = ChaosVehicleMovement->IsMovingOnGround();
	GetMesh()->SetAngularDamping(bMovingOnGround ? 0.0f : 3.0f);

	if (ChaseYaw != 0.f)
	{
		ChaseYaw = FMath::FInterpTo(ChaseYaw, 0.f, Delta, 1.f);
		BackSpringArm->SetRelativeRotation(ChaseForward + FRotator(0, ChaseYaw, 0));
	}
}

void AascentPawn::Steering(const FInputActionValue& Value)
{
	// route the input
	DoSteering(Value.Get<float>());
}

void AascentPawn::Throttle(const FInputActionValue& Value)
{
	// route the input
	DoThrottle(Value.Get<float>());
}

void AascentPawn::Brake(const FInputActionValue& Value)
{
	// route the input
	DoBrake(Value.Get<float>());
}

void AascentPawn::StartBrake(const FInputActionValue& Value)
{
	// route the input
	DoBrakeStart();
}

void AascentPawn::StopBrake(const FInputActionValue& Value)
{
	// route the input
	DoBrakeStop();
}

void AascentPawn::StartHandbrake(const FInputActionValue& Value)
{
	// route the input
	DoHandbrakeStart();
}

void AascentPawn::StopHandbrake(const FInputActionValue& Value)
{
	// route the input
	DoHandbrakeStop();
}

void AascentPawn::LookAround(const FInputActionValue& Value)
{
	// route the input
	DoLookAround(Value.Get<float>());
}

void AascentPawn::ToggleCamera(const FInputActionValue& Value)
{
	// route the input
	DoToggleCamera();
}

void AascentPawn::ResetVehicle(const FInputActionValue& Value)
{
	// route the input
	DoResetVehicle();
}

void AascentPawn::DoSteering(float SteeringValue)
{
	// add the input
	ChaosVehicleMovement->SetSteeringInput(SteeringValue);
}

void AascentPawn::DoThrottle(float ThrottleValue)
{
	// add the input
	ChaosVehicleMovement->SetThrottleInput(EngineState == EAscentEngineState::Running ? ThrottleValue : 0.f);

	// reset the brake input
	ChaosVehicleMovement->SetBrakeInput(0.0f);
}

void AascentPawn::DoBrake(float BrakeValue)
{
	// add the input
	ChaosVehicleMovement->SetBrakeInput(BrakeValue);

	// reset the throttle input
	ChaosVehicleMovement->SetThrottleInput(0.0f);
}

void AascentPawn::DoBrakeStart()
{
	// call the Blueprint hook for the brake lights
	BrakeLights(true);
}

void AascentPawn::DoBrakeStop()
{
	// call the Blueprint hook for the brake lights
	BrakeLights(false);

	// reset brake input to zero
	ChaosVehicleMovement->SetBrakeInput(0.0f);
}

void AascentPawn::DoHandbrakeStart()
{
	// add the input
	ChaosVehicleMovement->SetHandbrakeInput(true);

	// call the Blueprint hook for the break lights
	BrakeLights(true);
}

void AascentPawn::DoHandbrakeStop()
{
	// add the input
	ChaosVehicleMovement->SetHandbrakeInput(false);

	// call the Blueprint hook for the break lights
	BrakeLights(false);
}

void AascentPawn::DoLookAround(float YawDelta)
{
	if (FrontCamera->IsActive())
	{
		HeadOffset.Yaw = FMath::Clamp(HeadOffset.Yaw + YawDelta * LookSensitivity * UAscentSettings::MouseScale(), -MaxHeadYaw, MaxHeadYaw);
		FrontCamera->SetRelativeRotation(DriverForward + HeadOffset);
	}
	else if (BackCamera->IsActive())
	{
		ChaseYaw = FMath::Clamp(ChaseYaw + YawDelta * LookSensitivity * UAscentSettings::MouseScale(), -170.f, 170.f);
	}
}

void AascentPawn::LookVertical(const FInputActionValue& Value)
{
	if (FrontCamera->IsActive())
	{
		HeadOffset.Pitch = FMath::Clamp(HeadOffset.Pitch - Value.Get<float>() * LookSensitivity * UAscentSettings::MouseScale(), -MaxLookDown, MaxLookUp);
		FrontCamera->SetRelativeRotation(DriverForward + HeadOffset);
	}
}

void AascentPawn::CenterView()
{
	HeadOffset = FRotator::ZeroRotator;
	FrontCamera->SetRelativeRotation(DriverForward);
	ChaseYaw = 0.f;
	BackSpringArm->SetRelativeRotation(ChaseForward);
}

void AascentPawn::ActivateView(int32 Index)
{
	CameraIndex = Index;
	CenterView();
	for (int32 I = 0; I < CameraCycle.Num(); ++I)
	{
		CameraCycle[I]->SetActive(I == CameraIndex);
	}
}

void AascentPawn::DoToggleCamera()
{
	if (IsPlayerControlled() && !CameraCycle.IsEmpty())
	{
		ActivateView((CameraIndex + 1) % CameraCycle.Num());
	}
}

void AascentPawn::DoResetVehicle()
{
	// reset to a location slightly above our current one
	FVector ResetLocation = GetActorLocation() + FVector(0.0f, 0.0f, 50.0f);

	// reset to our yaw. Ignore pitch and roll
	FRotator ResetRotation = GetActorRotation();
	ResetRotation.Pitch = 0.0f;
	ResetRotation.Roll = 0.0f;

	// teleport the actor to the reset spot and reset physics
	SetActorTransform(FTransform(ResetRotation, ResetLocation, FVector::OneVector), false, nullptr, ETeleportType::TeleportPhysics);

	GetMesh()->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
	GetMesh()->SetPhysicsLinearVelocity(FVector::ZeroVector);
}

void AascentPawn::FlippedCheck()
{
	// check the difference in angle between the mesh's up vector and world up
	const float UpDot = FVector::DotProduct(FVector::UpVector, GetMesh()->GetUpVector());

	if (UpDot < FlipCheckMinDot)
	{
		// is this the second time we've checked that the vehicle is still flipped?
		if (bPreviousFlipCheck)
		{
			// reset the vehicle to upright
			DoResetVehicle();
		}
		
		// set the flipped check flag so the next check resets the car
		bPreviousFlipCheck = true;

	} else {

		// we're upright. reset the flipped check flag
		bPreviousFlipCheck = false;
	}
}

#undef LOCTEXT_NAMESPACE
