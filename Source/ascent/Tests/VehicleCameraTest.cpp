#include "CoreMinimal.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "AscentCharacter.h"
#include "AscentTestController.h"
#include "ascentPawn.h"
#include "LuxurySUV.h"
#include "GornMuscleCar.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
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
	{EView::Driver, TEXT("+key W 1")},
	{EView::Driver, TEXT("-key W")},
	{EView::Driver, TEXT("+key S 1")},
	{EView::Driver, TEXT("-key S")},
	{EView::Driver, TEXT("+key W 1")},
	{EView::Driver, TEXT("+key I 1")},
	{EView::Driver, TEXT("-key I")},
	{EView::Driver, TEXT("+key I 1")},
	{EView::Driver, TEXT("-key W")},
	{EView::Driver, TEXT("-key I")},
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
	{EView::Driver, TEXT("-key S")},
	{EView::Driver, TEXT("+key I 1")},
	{EView::Driver, TEXT("-key I")},
	{EView::Driver, TEXT("+key S 1")},
	{EView::Driver, TEXT("")},
	{EView::Driver, TEXT("")},
	{EView::Driver, TEXT("")},
	{EView::Driver, TEXT("")},
	{EView::Driver, TEXT("-key S")}
};

void StartCameraTest(UWorld* World)
{
	// Benchmark mode disables the audio device. Audio checks run in a real-time -game process.
	const bool bCheckAudio = FParse::Param(FCommandLine::Get(), TEXT("CheckVehicleAudio"));
	if (!World || World->WorldType != EWorldType::Game || (!FApp::IsBenchmarking() && !bCheckAudio))
	{
		return;
	}
	FTimerHandle Timer;
	World->GetTimerManager().SetTimer(Timer, [World, bCheckAudio, Step = 0, ApproachTicks = 0, StopTicks = 0, Forward = FRotator::ZeroRotator,
		InitialYaw = 0., WheelStart = FQuat::Identity, CoastSpeed = 0., BrakeSpeed = 0.,
		Vehicle = TWeakObjectPtr<AascentPawn>()]() mutable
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
		// Respect the parking interlock on surfaces with a longer stopping distance.
		if (Step == 52 && bOK && Speed >= 10. && StopTicks++ < 6) return;
		if (Step == 3) Forward = Rotation;
		const FRotator Offset = (Rotation - Forward).GetNormalized();
		if (Step == 15) bOK &= FMath::IsNearlyEqual(Offset.Yaw, 110., 0.1);
		if (Step == 17) bOK &= FMath::IsNearlyEqual(Offset.Pitch, -60., 0.1);
		if (Step == 19) bOK &= Rotation.Equals(Forward, 0.1);
		if (Step >= 38 && Step <= 43) bOK &= Speed > 100.;
		if (Step == 3) Vehicle = Car;
		if (Step >= 3)
		{
			using State = EAscentEngineState;
			const State Expected = Step < 10 || Step >= 65 ? State::Off : Step < 13 ? State::Starting : State::Running;
			bOK &= Vehicle.IsValid() && (!Car || Vehicle.Get() == Car) && Vehicle->GetEngineState() == Expected;
			if (Step <= 12) bOK &= Speed < 10.;
			if (Step == 64) CoastSpeed = Speed;
			if (Step == 65) bOK &= Speed > CoastSpeed * .6 && Speed > 100.;
			if (Step == 66) BrakeSpeed = Speed;
			if (Step == 68) bOK &= Speed < BrakeSpeed * .8;
			if (Step == 71) bOK &= Speed < 10.;
			if (Vehicle.IsValid())
			{
				const float RPM = Vehicle->GetEngineRPM();
				if (Expected != State::Running) bOK &= RPM == 0.f;
				if (Step == 43) bOK &= RPM > 0.f;
				if (bCheckAudio)
				{
					auto Playing = [&Vehicle](FName Name)
					{
						auto* Voice = FindObjectFast<UAudioComponent>(Vehicle.Get(), Name);
						const bool bPlaying = Voice && Voice->Sound && Voice->IsPlaying();
						UE_LOG(LogTemp, Display, TEXT("VehicleAudio %s playing=%d"), *Name.ToString(), bPlaying);
						return bPlaying;
					};
					if (Step == 10) bOK &= Playing(TEXT("Starter"));
					if (Step == 13) bOK &= Playing(TEXT("Catch"));
					if (Step == 23 || Step == 43) bOK &= Playing(TEXT("Idle")) && Playing(TEXT("Pull"));
					if (Step == 65) bOK &= Playing(TEXT("Stop")) && Playing(TEXT("Tyres"));
				}
			}
		}
		if (Car && !FParse::Param(FCommandLine::Get(), TEXT("SportsCar")))
		{
			bOK &= FParse::Param(FCommandLine::Get(),TEXT("LuxurySUV")) ? Car->IsA<ALuxurySUV>() : Car->IsA<AGornMuscleCar>();
			auto* Wheel = FindObjectFast<UStaticMeshComponent>(Car, TEXT("Wheel0"));
			bOK &= Wheel && Wheel->GetStaticMesh();
			if (Step == 3)
			{
				const FVector Center = Car->GetActorLocation() + 80. * Car->GetActorUpVector();
				FHitResult Hit;
				bOK &= World->LineTraceSingleByChannel(Hit, Center + Car->GetActorRightVector() * 200.,
					Center, ECC_Pawn) && Hit.GetActor() == Car;
			}
			if (Step == 57 && Wheel)
			{
				InitialYaw = Car->GetActorRotation().Yaw;
				WheelStart = Wheel->GetRelativeRotation().Quaternion();
			}
			if (Step == 62 && Wheel)
			{
				const auto& Drive = Car->GetChaosVehicleMovement();
				const double Turn = FMath::Abs(FMath::FindDeltaAngleDegrees(InitialYaw, Car->GetActorRotation().Yaw));
				UE_LOG(LogTemp, Display, TEXT("Rig reverse=%.1f yawChange=%.2f wheel=%s"),
					Drive->GetForwardSpeed(), Turn, *Wheel->GetRelativeRotation().ToString());
				bOK &= Drive->GetForwardSpeed() < -100.f && Turn > 1.
					&& !WheelStart.Equals(Wheel->GetRelativeRotation().Quaternion(), 0.01);
			}
		}
		UE_LOG(LogTemp, Display, TEXT("CameraTest %d %s %s speed=%.1f rotation=%s local=%s"), Step,
			bOK ? TEXT("OK") : TEXT("FAIL"), *GetNameSafe(Active), Speed, *Rotation.ToString(),
			Active ? *Pawn->GetActorTransform().InverseTransformPosition(Active->GetComponentLocation()).ToString() : TEXT("-"));
		// Screenshot readback can stall input for several timer intervals in real time.
		if (!bCheckAudio && FApp::CanEverRender() && (Step == 14 || Step == 22 || Step == 30))
		{
			FScreenshotRequest::RequestScreenshot(FString::Printf(TEXT("AscentCamera%d"), Step), true, true);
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
