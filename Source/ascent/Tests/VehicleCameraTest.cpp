#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AscentCharacter.h"
#include "AscentTestController.h"
#include "ascentPawn.h"
#include "LuxurySUV.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "Kismet/KismetSystemLibrary.h"
#include "UnrealClient.h"
#include "TimerManager.h"

namespace
{
// Run in a separate -game process with -ExecCmds=Ascent.TestCameras -benchmark -seconds=45.
enum class EView { Walk, Driver, Chase, Hood };
struct FStep
{
	EView Expected;
	const TCHAR* Command;
};

constexpr FStep Steps[] = {
	{EView::Walk, TEXT("+key W 1")},
	{EView::Walk, TEXT("-key W")},
	{EView::Walk, TEXT("+key E 1")},
	{EView::Driver, TEXT("-key E")},
	{EView::Driver, TEXT("+key MouseX 2000")},
	{EView::Driver, TEXT("-key MouseX")},
	{EView::Driver, TEXT("+key MouseY 2000")},
	{EView::Driver, TEXT("-key MouseY")},
	{EView::Driver, TEXT("+key R 1")},
	{EView::Driver, TEXT("-key R")},
	{EView::Driver, TEXT("+key C 1")},
	{EView::Chase, TEXT("-key C")},
	{EView::Chase, TEXT("+key E 1")},
	{EView::Walk, TEXT("-key E")},
	{EView::Walk, TEXT("+key C 1")},
	{EView::Walk, TEXT("-key C")},
	{EView::Walk, TEXT("+key E 1")},
	{EView::Chase, TEXT("-key E")},
	{EView::Chase, TEXT("+key C 1")},
	{EView::Hood, TEXT("-key C")},
	{EView::Hood, TEXT("+key E 1")},
	{EView::Walk, TEXT("-key E")},
	{EView::Walk, TEXT("+key E 1")},
	{EView::Hood, TEXT("-key E")},
	{EView::Hood, TEXT("+key C 1")},
	{EView::Driver, TEXT("-key C")},
	{EView::Driver, TEXT("+key W 1")},
	{EView::Driver, TEXT("+key C 1")},
	{EView::Chase, TEXT("-key C")},
	{EView::Chase, TEXT("+key R 1")},
	{EView::Chase, TEXT("-key R")},
	{EView::Chase, TEXT("+key E 1")},
	{EView::Chase, TEXT("-key E")},
	{EView::Chase, TEXT("-key W")},
	{EView::Chase, TEXT("+key SpaceBar 1")},
	{EView::Chase, TEXT("")},
	{EView::Chase, TEXT("")},
	{EView::Chase, TEXT("")},
	{EView::Chase, TEXT("+key C 1")},
	{EView::Hood, TEXT("-key C")},
	{EView::Hood, TEXT("+key C 1")},
	{EView::Driver, TEXT("-key C")},
	{EView::Driver, TEXT("+key E 1")},
	{EView::Walk, TEXT("-key E")},
	{EView::Walk, TEXT("-key SpaceBar")},
	{EView::Walk, TEXT("+key E 1")},
	{EView::Driver, TEXT("-key E")},
	{EView::Driver, TEXT("+key S 1")},
	{EView::Driver, TEXT("+key D 1")},
	{EView::Driver, TEXT("")},
	{EView::Driver, TEXT("")},
	{EView::Driver, TEXT("")},
	{EView::Driver, TEXT("-key D")},
	{EView::Driver, TEXT("-key S")}
};

void StartCameraTest(UWorld* World)
{
	if (!World || World->WorldType != EWorldType::Game || !FApp::IsBenchmarking())
	{
		return;
	}
	FTimerHandle Timer;
	World->GetTimerManager().SetTimer(Timer, [World, Step = 0, ApproachTicks = 0, Forward = FRotator::ZeroRotator,
		InitialYaw = 0., WheelStart = FQuat::Identity]() mutable
	{
		if (Step == 1 && ApproachTicks++ < 3)
		{
			return;
		}
		if (Step >= UE_ARRAY_COUNT(Steps))
		{
			return;
		}
		auto* PC = Cast<AAscentTestController>(World->GetFirstPlayerController());
		APawn* Pawn = PC ? PC->GetPawn() : nullptr;
		auto* Car = Cast<AascentPawn>(Pawn);
		const FStep& Check = Steps[Step];
		UCameraComponent* Active = nullptr;
		int32 Count = 0;
		if (Pawn)
		{
			for (auto* Camera : TInlineComponentArray<UCameraComponent*>(Pawn))
			{
				if (Camera->IsActive())
				{
					Active = Camera;
					++Count;
				}
			}
		}
		bool bOK = Count == 1 && PC->GetViewTarget() == Pawn;
		switch (Check.Expected)
		{
		case EView::Walk: bOK &= IsValid(Cast<AAscentCharacter>(Pawn)); break;
		case EView::Driver: bOK &= Car && Active == Car->GetFollowCamera(); break;
		case EView::Chase: bOK &= Car && Active == Car->GetBackCamera(); break;
		case EView::Hood: bOK &= Car && Active && Active->GetFName() == TEXT("Hood Camera"); break;
		}
		const FRotator Rotation = Active ? Active->GetRelativeRotation() : FRotator::ZeroRotator;
		const double Speed = Pawn ? Pawn->GetVelocity().Size() : 0.;
		if (Step == 3) Forward = Rotation;
		const FRotator Offset = (Rotation - Forward).GetNormalized();
		if (Step == 5) bOK &= FMath::IsNearlyEqual(Offset.Yaw, 110., 0.1);
		if (Step == 7) bOK &= FMath::IsNearlyEqual(Offset.Pitch, -60., 0.1);
		if (Step == 9) bOK &= Rotation.Equals(Forward, 0.1);
		if (Step >= 28 && Step <= 33) bOK &= Speed > 100.;
		if (Car && !FParse::Param(FCommandLine::Get(), TEXT("SportsCar")))
		{
			bOK &= Car->IsA<ALuxurySUV>();
			auto* Wheel = FindObjectFast<UStaticMeshComponent>(Car, TEXT("Wheel0"));
			bOK &= Wheel && Wheel->GetStaticMesh();
			if (Step == 3)
			{
				const FVector Center = Car->GetActorLocation() + 80. * Car->GetActorUpVector();
				FHitResult Hit;
				bOK &= World->LineTraceSingleByChannel(Hit, Center + Car->GetActorRightVector() * 200.,
					Center, ECC_Pawn) && Hit.GetActor() == Car;
			}
			if (Step == 47 && Wheel)
			{
				InitialYaw = Car->GetActorRotation().Yaw;
				WheelStart = Wheel->GetRelativeRotation().Quaternion();
			}
			if (Step == 52 && Wheel)
			{
				const auto& Drive = Car->GetChaosVehicleMovement();
				const double Turn = FMath::Abs(FMath::FindDeltaAngleDegrees(InitialYaw, Car->GetActorRotation().Yaw));
				UE_LOG(LogTemp, Display, TEXT("SUV reverse=%.1f yawChange=%.2f wheel=%s"),
					Drive->GetForwardSpeed(), Turn, *Wheel->GetRelativeRotation().ToString());
				bOK &= Drive->GetForwardSpeed() < -100.f && Turn > 1.
					&& !WheelStart.Equals(Wheel->GetRelativeRotation().Quaternion(), 0.01);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("CameraTest %d %s %s speed=%.1f rotation=%s local=%s"), Step,
			bOK ? TEXT("OK") : TEXT("FAIL"), *GetNameSafe(Active), Speed, *Rotation.ToString(),
			Active ? *Pawn->GetActorTransform().InverseTransformPosition(Active->GetComponentLocation()).ToString() : TEXT("-"));
		if (FApp::CanEverRender() && (Step == 4 || Step == 12 || Step == 20))
		{
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("AscentCamera%d"), Step), false, true);
		}
		if (!bOK || ++Step == UE_ARRAY_COUNT(Steps))
		{
			UE_LOG(LogTemp, Display, TEXT("CameraTest result: %s"), bOK ? TEXT("PASS") : TEXT("FAIL"));
			Step = UE_ARRAY_COUNT(Steps);
			UKismetSystemLibrary::QuitGame(World, PC, EQuitPreference::Quit, false);
			return;
		}
		if (*Check.Command)
		{
			PC->ConsoleCommand(FString(TEXT("Input.")) + Check.Command);
		}
	}, 0.3f, true, 2.f);
}

FAutoConsoleCommandWithWorld CameraTest(TEXT("Ascent.TestCameras"), TEXT("Run VehicleBasic camera checks and exit."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&StartCameraTest));
}
#endif
