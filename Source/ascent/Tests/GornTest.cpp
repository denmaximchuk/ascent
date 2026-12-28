#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AscentCharacter.h"
#include "LuxurySUV.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
bool InspectRoads(UWorld* World, AActor* Car)
{
	FCollisionQueryParams Query;
	Query.AddIgnoredActor(Car);
	bool Valid = true;
	int32 Count = 0;
	auto Lane = [&](double X, double Y, double A, double B)
	{
		// Sweep a 2.5 m wide clearance corridor and sample support every four metres.
		const FVector Start(X*100,Y*100,110), End(A*100,B*100,110);
		FHitResult Hit;
		if (World->SweepSingleByChannel(Hit, Start, End, FQuat::Identity, ECC_Pawn,
			FCollisionShape::MakeBox(FVector(125,125,99)), Query))
		{
			UE_LOG(LogTemp, Error, TEXT("Gorn blocked at %s by %s"), *Hit.ImpactPoint.ToString(), *GetNameSafe(Hit.GetActor()));
			Valid = false;
		}
		const int32 N = FMath::CeilToInt(FVector::Distance(Start,End)/400.);
		for (int32 I=0; I<=N; ++I)
		{
			const FVector P = FMath::Lerp(Start,End,double(I)/N);
			Valid &= World->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,130),ECC_Pawn,Query)
				&& FMath::Abs(Hit.ImpactPoint.Z)<3;
			++Count;
		}
	};
	for (double Axis : {-190.,0.,190.})
	{
		for (double Side : {-1.65,1.65})
		{
			Lane(Axis+Side,-190,Axis+Side,190);
			Lane(-190,Axis+Side,190,Axis+Side);
		}
	}
	Lane(-190,-100,190,-100);
	Lane(-190,100,190,100);
	Lane(-100,0,-100,190);
	Lane(-100,37,-31,37);
	Lane(95.5,68,95.5,133);
	Lane(100,-100,100,-118);
	for (double SX : {-1.,1.})
	{
		for (double SY : {-1.,1.})
		{
			for (int32 I=0; I<6; ++I)
			{
				const double A = I*UE_DOUBLE_PI/12, B = (I+1)*UE_DOUBLE_PI/12;
				Lane(SX*(180+10*cos(A)),SY*(180+10*sin(A)),SX*(180+10*cos(B)),SY*(180+10*sin(B)));
			}
		}
	}
	for (FVector P : {FVector(-94,-142,2), FVector(66,-141,2), FVector(-160,22,2), FVector(100,148,2)})
	{
		P *= 100;
		Valid &= World->LineTraceTestByChannel(P+FVector(0,0,3000),P,ECC_Pawn,Query);
	}
	UE_LOG(LogTemp, Display, TEXT("Gorn road samples=%d valid=%d"), Count, Valid);
	return Valid;
}

void TestDistrict(UWorld* World)
{
	if (!World || !FApp::IsBenchmarking() || World->WorldType != EWorldType::Game ||
		!World->GetMapName().Contains(TEXT("L_Gorn_District01"))) return;
	if (FApp::CanEverRender()) IFileManager::Get().MakeDirectory(*(FPaths::ProjectSavedDir()/TEXT("Gorn")),true);
	FTimerHandle Timer;
	World->GetTimerManager().SetTimer(Timer, [World, Frame=0, MaxGear=0, Valid=true, Cam=TWeakObjectPtr<ACameraActor>()]() mutable
	{
		auto* PC = World->GetFirstPlayerController();
		if (!PC || !PC->GetPawn()) return;
		auto* SUV = Cast<ALuxurySUV>(PC->GetPawn());
		auto Shot = [](const TCHAR* Name)
		{
			if (FApp::CanEverRender()) FScreenshotRequest::RequestScreenshot(
				FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Gorn"),FString(Name)+TEXT(".png")),false,false);
		};
		auto View = [&](double X,double Y,double Z,double Yaw,double Pitch)
		{
			if (!Cam.IsValid()) Cam = World->SpawnActor<ACameraActor>();
			Cam->GetCameraComponent()->SetFieldOfView(79);
			Cam->SetActorLocationAndRotation(FVector(X,Y,Z)*100,FRotator(Pitch,Yaw,0));
			PC->SetViewTarget(Cam.Get());
		};
		switch (Frame)
		{
		case 0: Valid &= PC->GetPawn()->IsA<AAscentCharacter>(); Shot(TEXT("01_Court")); PC->ConsoleCommand(TEXT("Input.+key W 1")); break;
		case 5: PC->ConsoleCommand(TEXT("Input.-key W")); break;
		case 7: PC->ConsoleCommand(TEXT("Input.+key E 1")); break;
		case 8: PC->ConsoleCommand(TEXT("Input.-key E")); Valid &= SUV && InspectRoads(World,SUV); break;
		case 9: PC->ConsoleCommand(TEXT("Input.+key I 1")); break;
		case 10: PC->ConsoleCommand(TEXT("Input.-key I")); break;
		case 15: Shot(TEXT("02_Driver")); PC->ConsoleCommand(TEXT("Input.+key W 1")); break;
		case 49:
			PC->ConsoleCommand(TEXT("Input.-key W"));
			PC->ConsoleCommand(TEXT("Input.+key SpaceBar 1"));
			Valid &= SUV && SUV->GetActorLocation().X > 0 && MaxGear >= 2;
			break;
		case 69: View(12,-100,2.1,-21,9); break;
		case 76: Shot(TEXT("03_Works")); break;
		case 77: View(-31,36,1.83,-158,-2); break;
		case 84: Shot(TEXT("04_Garages")); break;
		case 85: View(80,98,2.1,-32,1); break;
		case 92: Shot(TEXT("05_Fuel")); break;
		case 93: View(-35,0,563,0,-86); break;
		case 101: Shot(TEXT("06_District")); break;
		case 104:
			UE_LOG(LogTemp,Display,TEXT("Gorn working set peak %.0f MiB"),FPlatformMemory::GetStats().PeakUsedPhysical/1048576.);
			UE_LOG(LogTemp,Display,TEXT("GornTest result: %s maxGear=%d"),Valid ? TEXT("PASS"):TEXT("FAIL"),MaxGear);
			UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
			break;
		}
		if (SUV && Frame>=15 && Frame<=49)
		{
			auto* Drive = SUV->GetChaosVehicleMovement().Get();
			MaxGear = FMath::Max(MaxGear,Drive->GetCurrentGear());
			auto* Pull = FindObjectFast<UAudioComponent>(SUV,TEXT("Pull"));
			UE_LOG(LogTemp,Display,TEXT("GornDrive X=%.1fm gear=%d rpm=%.0f pitch=%.2f gain=%.2f"),
				SUV->GetActorLocation().X/100,Drive->GetCurrentGear(),SUV->GetEngineRPM(),
				Pull ? Pull->PitchMultiplier : 0.f,Pull ? Pull->VolumeMultiplier : 0.f);
		}
		++Frame;
	},.25f,true,2.f);
}
FAutoConsoleCommandWithWorld GornTest(TEXT("Ascent.TestGorn"),TEXT("Check district in a separate benchmark process."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&TestDistrict));
}
#endif
