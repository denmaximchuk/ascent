#include "AscentWalkGameMode.h"

#include "AscentCharacter.h"
#include "GornShadow.h"
#include "AscentTestController.h"
#include "ascent.h"
#include "ascentPawn.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "UObject/ConstructorHelpers.h"

AAscentWalkGameMode::AAscentWalkGameMode()
{
	DefaultPawnClass = AAscentCharacter::StaticClass();
	PlayerControllerClass = AAscentTestController::StaticClass();
	static ConstructorHelpers::FClassFinder<AascentPawn> SportsCar(
		TEXT("/Game/VehicleTemplate/Blueprints/SportsCar/BP_SportsCar_Pawn"));
	static ConstructorHelpers::FClassFinder<AascentPawn> SUV(
		TEXT("/Game/Vehicles/LuxurySUV/BP_LuxurySUV_Pawn"));
	static ConstructorHelpers::FClassFinder<AascentPawn> Muscle(
		TEXT("/Game/Vehicles/GornMuscleCar/BP_GornMuscleCar_Pawn"));
	TestCarClass = Muscle.Class;
	if (!TestCarClass || FParse::Param(FCommandLine::Get(), TEXT("LuxurySUV"))) TestCarClass = SUV.Class;
	if (!TestCarClass || FParse::Param(FCommandLine::Get(), TEXT("SportsCar"))) TestCarClass = SportsCar.Class;
}

void AAscentWalkGameMode::BeginPlay()
{
	Super::BeginPlay();
	if (GetWorld()->GetMapName().EndsWith(TEXT("L_Gorn_District01")))
	{
		if (AActor* Crowd = GetWorld()->SpawnActor<AActor>())
		{
			UGornShadow::Populate(*Crowd);
		}
	}
}

void AAscentWalkGameMode::FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation)
{
	Super::FinishRestartPlayer(NewPlayer, StartRotation);
	const APawn* Walker = NewPlayer->GetPawn();
	if (!Walker || !TestCarClass || TestCar.IsValid())
	{
		return;
	}

	// Place the selected car broadside in front of the player, without changing its Blueprint.
	const FRotator Heading(0, StartRotation.Yaw, 0);
	const FTransform Transform(FRotator(0, Heading.Yaw + 90.f, 0),
		Walker->GetActorLocation() + Heading.Vector() * 400.f);
	AascentPawn* Car = GetWorld()->SpawnActorDeferred<AascentPawn>(TestCarClass, Transform,
		nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButDontSpawnIfColliding);
	if (Car)
	{
		Car->AutoPossessPlayer = EAutoReceiveInput::Disabled;
		Car->AutoPossessAI = EAutoPossessAI::Disabled;
		Car->FinishSpawning(Transform);
		TestCar = Car;
	}
	if (!TestCar.IsValid())
	{
		UE_LOG(Logascent, Warning, TEXT("Could not place the test vehicle near the walk test start."));
	}
}
