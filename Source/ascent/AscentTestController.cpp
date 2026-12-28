#include "AscentTestController.h"

#include "AscentCharacter.h"
#include "AscentSettings.h"
#include "AscentInterface.h"
#include "ascentPawn.h"
#include "ascentUI.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/CapsuleComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/GameModeBase.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float EntryRange = 250.f;
	constexpr float ExitOffset = 180.f;

	bool IsParked(const AascentPawn& Car)
	{
		// Sleeping unpossessed vehicles can report IsMovingOnGround() == false.
		const FVector Origin = Car.GetActorLocation();
		return Car.GetVelocity().SizeSquared() < FMath::Square(10.f)
			&& Car.GetActorUpVector().Z > 0.7f
			&& Car.GetWorld()->LineTraceTestByChannel(Origin, Origin - FVector::UpVector * 80.f,
				ECC_Pawn, FCollisionQueryParams(SCENE_QUERY_STAT(AscentParking), false, &Car));
	}
}

AAscentTestController::AAscentTestController()
{
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> Driving(TEXT("/Game/VehicleTemplate/Input/IMC_Vehicle_Default"));
	static ConstructorHelpers::FObjectFinder<UInputMappingContext> Mouse(TEXT("/Game/VehicleTemplate/Input/IMC_Vehicle_MouseLook"));
	static ConstructorHelpers::FClassFinder<UascentUI> Hud(TEXT("/Game/VehicleTemplate/Blueprints/UI/BP_VehicleAdvUI"));
	DrivingContexts = {Driving.Object, Mouse.Object};
	HudClass = Hud.Class;
	bAttachToPawn = true;
}

void AAscentTestController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (!IsLocalPlayerController())
	{
		return;
	}

	InputComponent->BindKey(EKeys::Escape, IE_Pressed, this, &AAscentTestController::PauseMenu);
    InputComponent->BindKey(EKeys::F3, IE_Pressed, this, &AAscentTestController::ToggleDebug);
    InteractionContext = NewObject<UInputMappingContext>(this);
	UInputAction* Action = NewObject<UInputAction>(InteractionContext);
	Action->ValueType = EInputActionValueType::Boolean;
	InteractionContext->MapKey(Action, AscentKeys::Interact);
	CastChecked<UEnhancedInputComponent>(InputComponent)->BindAction(
		Action, ETriggerEvent::Started, this, &AAscentTestController::Interact);
	GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>()->AddMappingContext(InteractionContext, 1);
}

void AAscentTestController::EndPlay(const EEndPlayReason::Type Reason)
{
	if (auto* Input = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		Input->RemoveMappingContext(InteractionContext);
		SetDriving(false);
	}
	DetachInterface(*this, Interface);
	Super::EndPlay(Reason);
}

bool AAscentTestController::HasMovementKeyDown() const
{
	return IsInputKeyDown(EKeys::W) || IsInputKeyDown(EKeys::S)
		|| IsInputKeyDown(EKeys::A) || IsInputKeyDown(EKeys::D);
}

void AAscentTestController::SetVehicleInput(bool bEnabled)
{
	auto* Input = GetLocalPlayer()->GetSubsystem<UEnhancedInputLocalPlayerSubsystem>();
	for (UInputMappingContext* Context : DrivingContexts)
	{
		if (bEnabled)
		{
			Input->AddMappingContext(Context, 0);
		}
		else
		{
			Input->RemoveMappingContext(Context);
		}
	}
}

void AAscentTestController::SetDriving(bool bDriving)
{
	// Enhanced Input's ignore-until-release option only covers boolean actions.
	if (bWaitingForRelease)
	{
		SetIgnoreMoveInput(false);
	}
	bWaitingForRelease = HasMovementKeyDown();
	if (bWaitingForRelease)
	{
		SetIgnoreMoveInput(true);
	}
	SetVehicleInput(bDriving && !bWaitingForRelease);
	if (bDriving && HudClass && !DrivingHud)
	{
		DrivingHud = CreateWidget<UascentUI>(this, HudClass);
	}
	if (DrivingHud)
	{
		if (bDriving)
		{
			DrivingHud->AddToPlayerScreen();
			DrivingHud->SetVisibility(DebugVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		else
		{
			DrivingHud->RemoveFromParent();
		}
	}
}

void AAscentTestController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const AascentPawn* Car = Cast<AascentPawn>(GetPawn());
	if (bWaitingForRelease && !HasMovementKeyDown())
	{
		bWaitingForRelease = false;
		SetIgnoreMoveInput(false);
		if (Car)
		{
			SetVehicleInput(true);
		}
	}
	if (DebugVisible && Car && DrivingHud)
	{
		DrivingHud->UpdateSpeed(Car->GetChaosVehicleMovement()->GetForwardSpeed());
		DrivingHud->UpdateGear(Car->GetChaosVehicleMovement()->GetCurrentGear());
	}
}

void AAscentTestController::Interact()
{
	if (AAscentCharacter* Walker = Cast<AAscentCharacter>(GetPawn()))
	{
		EnterCar(*Walker);
	}
	else if (AascentPawn* Car = Cast<AascentPawn>(GetPawn()))
	{
		LeaveCar(*Car);
	}
}

AascentPawn* AAscentTestController::EntryTarget(AAscentCharacter& Walker)
{
	if (!Walker.GetCharacterMovement()->IsMovingOnGround())
	{
		return nullptr;
	}

	AascentPawn* Target = nullptr;
	double BestDistance = FMath::Square(EntryRange);
	for (TActorIterator<AascentPawn> It(GetWorld()); It; ++It)
	{
		const double Distance = Walker.GetSquaredDistanceTo(*It);
		if (Distance < BestDistance && !It->GetController() && IsParked(**It) && LineOfSightTo(*It))
		{
			Target = *It;
			BestDistance = Distance;
		}
	}
    return Target;
}

bool AAscentTestController::CanInteract()
{
    if (auto* Walker = Cast<AAscentCharacter>(GetPawn())) return EntryTarget(*Walker) != nullptr;
    auto* Car = Cast<AascentPawn>(GetPawn());
    FVector Location;
    return Car && IsValid(Driver) && IsParked(*Car) && FindExit(*Car, Location);
}

void AAscentTestController::ToggleDebug()
{
    DebugVisible = !DebugVisible;
    if (GetWorld()->WorldType==EWorldType::Game) GAreScreenMessagesEnabled=DebugVisible;
    if (DrivingHud) DrivingHud->SetVisibility(DebugVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void AAscentTestController::EnterCar(AAscentCharacter& Walker)
{
    AascentPawn* Target = EntryTarget(Walker);
    if (!Target)
	{
		return;
	}

	Possess(Target);
	if (GetPawn() != Target)
	{
		Possess(&Walker);
		return;
	}
	Driver = &Walker;
	Walker.GetCharacterMovement()->StopMovementImmediately();
	Walker.GetCharacterMovement()->DisableMovement();
	Walker.SetActorEnableCollision(false);
	Walker.SetActorHiddenInGame(true);
	SetDriving(true);
}

bool AAscentTestController::FindExit(const AascentPawn& Car, FVector& Location) const
{
	const UCapsuleComponent* Capsule = Driver->GetCapsuleComponent();
	const float Height = Capsule->GetScaledCapsuleHalfHeight();
	const float Radius = Capsule->GetScaledCapsuleRadius();
	const FVector Origin = Car.GetActorLocation();
	FCollisionQueryParams Path(SCENE_QUERY_STAT(AscentExit), false, &Car);
	Path.AddIgnoredActor(Driver);
	for (const float Side : {-1.f, 1.f})
	{
		const FVector Point = Origin + Car.GetActorRightVector() * ExitOffset * Side;
		FHitResult Floor;
		if (!GetWorld()->LineTraceSingleByChannel(Floor, Point + FVector::UpVector * 100.f,
			Point - FVector::UpVector * 150.f, ECC_Pawn, Path)
			|| !Driver->GetCharacterMovement()->IsWalkable(Floor))
		{
			continue;
		}
		const FVector Center = Floor.ImpactPoint + FVector::UpVector * (Height + 5.f);
		if (GetWorld()->SweepTestByChannel(Origin + FVector::UpVector * Height, Center,
			FQuat::Identity, ECC_Pawn, FCollisionShape::MakeSphere(Radius), Path))
		{
			continue;
		}
		// The final capsule must clear the car as well as the surrounding geometry.
		if (!GetWorld()->OverlapBlockingTestByChannel(Center, FQuat::Identity, ECC_Pawn,
			FCollisionShape::MakeCapsule(Radius, Height), FCollisionQueryParams::DefaultQueryParam))
		{
			Location = Center;
			return true;
		}
	}
	return false;
}

void AAscentTestController::LeaveCar(AascentPawn& Car)
{
	FVector Location;
	if (!IsValid(Driver) || !IsParked(Car) || !FindExit(Car, Location))
	{
		return;
	}

	Driver->SetActorLocationAndRotation(Location, FRotator(0, Car.GetActorRotation().Yaw, 0));
	Possess(Driver);
	if (GetPawn() != Driver)
	{
		Possess(&Car);
		return;
	}
	Car.DoSteering(0.f);
	Car.DoThrottle(0.f);
	Car.DoBrakeStop();
	Car.DoHandbrakeStop();
	SetDriving(false);
	Driver->SetActorHiddenInGame(false);
	Driver->SetActorEnableCollision(true);
	Driver->GetCharacterMovement()->SetMovementMode(MOVE_Walking);
	Driver = nullptr;
}

void AAscentTestController::PawnPendingDestroy(APawn* InPawn)
{
	const bool bLostCar = InPawn == GetPawn() && IsValid(Driver);
	Super::PawnPendingDestroy(InPawn);
	if (bLostCar && !GetWorld()->bIsTearingDown)
	{
		SetDriving(false);
		Driver->Destroy();
		Driver = nullptr;
		// APawn finishes detaching after this callback and would unpossess the replacement.
		GetWorldTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this]()
		{
			if (AGameModeBase* Mode = GetWorld()->GetAuthGameMode(); Mode && !GetPawn())
			{
				Mode->RestartPlayer(this);
			}
		}));
	}
}
