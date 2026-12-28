#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AscentCharacter.h"
#include "GornMuscleCar.h"
#include "DrivingFXComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Engine/DirectionalLight.h"
#include "Components/LightComponent.h"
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
		const FVector Start(X*100,Y*100,110+.6*(Y+100)), End(A*100,B*100,110+.6*(B+100));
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
				&& FMath::Abs(Hit.ImpactPoint.Z-(P.Z-110))<3;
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
	Lane(-47,37,-47,30);
	Lane(-124,-108,-124,-167);
	Lane(-65,-108,-65,-165);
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
	for (FVector P : {FVector(-94,-142,2), FVector(66,-141,2), FVector(-160,22,2), FVector(100,148,2),
		FVector(-149,-21,2),FVector(57,-116,1),FVector(-94,-175,1)})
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
	FTimerHandle SampleTimer;
	World->GetTimerManager().SetTimer(SampleTimer, [Last=0., Times=TArray<double>(), Index=0]() mutable
	{
		const double Now = FPlatformTime::Seconds();
		// 30 Hz fixed simulation. Measure actual wall time between ticks after the driver capture.
		if (++Index >= 186 && Index < 426) Times.Add((Now-Last)*1000.);
		Last = Now;
		if (Index==426)
		{
			Times.Sort();
			double Sum=0, Slow=0;
			for (int32 I=0; I<Times.Num(); ++I)
			{
				Sum+=Times[I];
				if (I>=Times.Num()-3) Slow+=Times[I];
			}
			UE_LOG(LogTemp,Display,TEXT("GornPerf ms=%.2f fps=%.2f slow=%.2f"),Sum/240,240000/Sum,3000/Slow);
		}
	},1.f/30.f,true);
	FTimerHandle Timer;
	World->GetTimerManager().SetTimer(Timer, [World, Frame=0, MaxGear=0, Valid=true, Cam=TWeakObjectPtr<ACameraActor>()]() mutable
	{
		auto* PC = World->GetFirstPlayerController();
		if (!PC || !PC->GetPawn()) return;
		auto* Car = Cast<AascentPawn>(PC->GetPawn());
		auto Shot = [](const TCHAR* Name)
		{
			if (FApp::CanEverRender()) FScreenshotRequest::RequestScreenshot(
				FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Gorn"),FString(Name)+TEXT(".png")),false,false);
		};
		auto View = [&](double X,double Y,double Z,double Yaw,double Pitch)
		{
			if (!Cam.IsValid()) Cam = World->SpawnActor<ACameraActor>();
			Cam->GetCameraComponent()->SetFieldOfView(79);
			Cam->SetActorLocationAndRotation(FVector(X,Y,Z+.006*(Y+100))*100,FRotator(Pitch,Yaw,0));
			PC->SetViewTarget(Cam.Get());
		};
		// Dedicated live-physics capture. The driving sequence uses normal pawn controls.
		if (Frame >= 8 && FParse::Param(FCommandLine::Get(),TEXT("AshDrive")))
		{
			auto* Ash = Cast<AGornMuscleCar>(Car);
			if (!Ash)
			{
				UE_LOG(LogTemp,Error,TEXT("AshDrive missing driver"));
				UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
				return;
			}
			auto* FX = Ash->DrivingFX.Get();
			auto* Drive = Ash->GetChaosVehicleMovement().Get();
			const auto& Rear = Drive->GetWheelState(2);
			const auto& Front = Drive->GetWheelState(0);
			const FVector P = Car->GetActorLocation();
			const auto* Steering = FindObjectFast<UStaticMeshComponent>(Car,TEXT("SteeringWheel"));
			auto Count = [FX](const TCHAR* Key){ return FX->Bursts.FindRef(FName(Key)); };
			auto Lens = [&](FVector Offset, double Fov)
			{
				if (!Cam.IsValid()) Cam = World->SpawnActor<ACameraActor>();
				Cam->GetCameraComponent()->SetFieldOfView(Fov);
				const FVector Eye = P + Offset;
				Cam->SetActorLocationAndRotation(Eye,(P+FVector(0,0,66)-Eye).Rotation());
				PC->SetViewTarget(Cam.Get());
			};
			if (Frame <= 58 || Frame%10==0 || Frame >= 117)
				UE_LOG(LogTemp,Display,TEXT("AshDrive %d pos=%s yaw=%.1f speed=%.1f torque=%.1f/%.1f slip=%.1f side=%.1f brake=%.1f steer=%.1f tracks=%d chalk=%d drift=%d rush=%d exhaust=%d water=%d dust=%d"),
					Frame,*P.ToString(),Car->GetActorRotation().Yaw,Drive->GetForwardSpeed(),Front.DriveTorque,Rear.DriveTorque,
					Rear.SlipMagnitude,Rear.SkidMagnitude,Rear.BrakeTorque,Steering ? Steering->GetRelativeRotation().Roll : 0.,
					FX->TrackCount(),Count(TEXT("NS_Chalk")),Count(TEXT("NS_Hatch")),Count(TEXT("NS_Rush")),
					Count(TEXT("NS_Breath")),Count(TEXT("NS_Spray")),Count(TEXT("NS_Silt")));
			switch(Frame)
			{
			case 8:
				PC->ConsoleCommand(TEXT("Input.-key E"));
				Valid &= FX->Bursts.IsEmpty() && !FX->TrackCount() && Drive->DifferentialSetup.DifferentialType == EVehicleDifferential::RearWheelDrive;
				break;
			case 9: PC->ConsoleCommand(TEXT("Input.+key I 1")); break;
			case 10: PC->ConsoleCommand(TEXT("Input.-key I")); break;
			case 15: Shot(TEXT("AshDriver")); break;
			case 16: Car->DoToggleCamera(); break;
			case 17: Lens({486,-470,141},57); break;
			case 20: Shot(TEXT("AshCourt")); break;
			case 21: Lens({309,-203,111},50); break;
			case 24: Shot(TEXT("AshPaint")); break;
			case 25:
				for (TActorIterator<ADirectionalLight> It(World); It; ++It)
					It->GetLightComponent()->SetVisibility(false);
				Lens({-431,311,106},62); break;
			case 28: Shot(TEXT("AshNight")); break;
			case 29:
				Valid &= Count(TEXT("NS_Breath"))>0 && !FX->TrackCount() && !Count(TEXT("NS_Chalk"));
				for (TActorIterator<ADirectionalLight> It(World); It; ++It)
					It->GetLightComponent()->SetVisibility(true);
				PC->SetViewTarget(Car);
				Car->DoThrottle(.17f);
				break;
			case 32:
				Valid &= !FX->TrackCount() && !Count(TEXT("NS_Rush"));
				Car->DoThrottle(1.f);
				break;
			case 37:
				Valid &= FMath::Abs(Rear.DriveTorque)>1 && FMath::Abs(Front.DriveTorque)<.01f;
				break;
			case 49: Car->DoSteering(-1.f); break;
			case 50:
				Car->DoThrottle(0);
				Car->DoHandbrakeStart();
				break;
			case 51:
				Valid &= Drive->GetHandbrakeInput() && Steering && FMath::Abs(Steering->GetRelativeRotation().Roll)>5;
				break;
			case 53: Car->DoSteering(0); break;
			case 55: Car->DoBrake(.72f); break;
			case 58: Car->DoBrake(0); break;
			case 62: Shot(TEXT("AshStop")); break;
			case 65:
				Valid &= FX->TrackCount()>0 && FX->TrackCount()<=384 && Count(TEXT("NS_Chalk"))>0 && Count(TEXT("NS_Hatch"))>0 && Count(TEXT("NS_Rush"))>0;
				PC->ConsoleCommand(TEXT("Input.+key I 1"));
				break;
			case 66: PC->ConsoleCommand(TEXT("Input.-key I")); break;
			case 73:
				FX->Bursts.Reset();
				break;
			case 115:
				Valid &= FX->Bursts.IsEmpty();
				Valid &= FX->TrackCount()==0 && Ash->GetEngineState()==EAscentEngineState::Off;
				Shot(TEXT("AshCleared"));
				break;
			// Independent surface probes after the driving capture. Coast across two
			// real District01 overlays with one axle on the mapped water/soil patches.
			case 117:
				Car->DoHandbrakeStop();
				Car->SetActorLocationAndRotation(FVector(-15400,3783,90),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
				break;
			case 121:
			case 131:
				Car->GetMesh()->SetPhysicsLinearVelocity(FVector(980,0,0));
				break;
			case 125:
				Valid &= Count(TEXT("NS_Spray"))>0;
				Car->SetActorLocationAndRotation(FVector(1000,22100,213),FRotator::ZeroRotator,false,nullptr,ETeleportType::TeleportPhysics);
				Car->GetMesh()->SetPhysicsLinearVelocity(FVector::ZeroVector);
				break;
			case 135:
				Valid &= Count(TEXT("NS_Silt"))>0;
				FX->Intensity=0;
				FX->Bursts.Reset();
				break;
			case 138:
				Valid &= FX->Bursts.IsEmpty() && FX->TrackCount()==0;
				UE_LOG(LogTemp,Display,TEXT("AshDrive result: %s"),Valid ? TEXT("PASS"):TEXT("FAIL"));
				UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
				break;
			}
			if (Frame>=53 && Frame<=57) Lens({-108,675,222},61);
			if (Frame==59) PC->SetViewTarget(Car);
			if (Frame==66) Lens({-800,510,338},54);
			if (Frame==69) Shot(TEXT("AshTracks"));
			if (Frame>=51 && Frame<=57)
				Shot(*FString::Printf(TEXT("AshSlide%d"),Frame));
			++Frame;
			return;
		}

		// Optional closed-loop driving check. Follow the road centre using normal Chaos inputs.
		if (Frame >= 15 && Car && FParse::Param(FCommandLine::Get(),TEXT("GornRing")))
		{
			// Start at the east junction, follow the perimeter clockwise and revisit that junction.
			static const FVector2D Corners[] = {{190,-100},{190,190},{-190,190},{-190,-190},{190,-190},{190,-100}};
			const FVector2D Here = FVector2D(Car->GetActorLocation()) / 100.;
			const FVector2D To = Corners[MaxGear]-Here;
			const double Distance = To.Size();
			if (Distance < 9.)
			{
				UE_LOG(LogTemp,Display,TEXT("Ring junction %d %s"),MaxGear,*Here.ToString());
				if (++MaxGear == UE_ARRAY_COUNT(Corners))
				{
					UE_LOG(LogTemp,Display,TEXT("GornRing result: %s"),Valid ? TEXT("PASS"):TEXT("FAIL"));
					UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
					return;
				}
			}
			const FVector2D Along = (Corners[MaxGear]-(MaxGear ? Corners[MaxGear-1] : FVector2D(-116,-100))).GetSafeNormal();
			const FVector2D Remaining = Corners[MaxGear]-Here;
			const FVector2D Aim = Remaining-Along*FMath::Max(0.,FVector2D::DotProduct(Remaining,Along)-13.);
			const double Error = FMath::FindDeltaAngleDegrees(Car->GetActorRotation().Yaw,
				FMath::RadiansToDegrees(FMath::Atan2(Aim.Y,Aim.X)));
			const double Speed = Car->GetVelocity().Size()/100.;
			const double Target = FMath::Abs(Error)>12 ? 4.5 : FMath::Clamp((Distance-12.)*.32,4.5,11.);
			Car->DoSteering(FMath::Clamp(Error/38.,-1.,1.));
			if (Speed>Target+1) Car->DoBrake(.21f);
			else Car->DoThrottle(FMath::Clamp((Target-Speed)*.28+.17,0.,.85));
			if (++Frame%40==0) UE_LOG(LogTemp,Display,TEXT("Ring progress %s speed=%.1f"),*Here.ToString(),Speed);
			if (Frame>1100 || FMath::Max(FMath::Abs(Here.X),FMath::Abs(Here.Y))>195)
			{
				UE_LOG(LogTemp,Error,TEXT("GornRing failed %s"),*Here.ToString());
				UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
			}
			return;
		}
		switch (Frame)
		{
		case 0: Valid &= PC->GetPawn()->IsA<AAscentCharacter>(); Shot(TEXT("01_Court")); PC->ConsoleCommand(TEXT("Input.+key W 1")); break;
		case 5: PC->ConsoleCommand(TEXT("Input.-key W")); break;
		case 7: PC->ConsoleCommand(TEXT("Input.+key E 1")); break;
		case 8: PC->ConsoleCommand(TEXT("Input.-key E")); Valid &= Car && InspectRoads(World,Car); break;
		case 9: PC->ConsoleCommand(TEXT("Input.+key I 1")); break;
		case 10: PC->ConsoleCommand(TEXT("Input.-key I")); break;
		case 15: Shot(TEXT("02_Driver")); PC->ConsoleCommand(TEXT("Input.+key W 1")); break;
		case 49:
			PC->ConsoleCommand(TEXT("Input.-key W"));
			PC->ConsoleCommand(TEXT("Input.+key SpaceBar 1"));
			Valid &= Car && Car->GetActorLocation().X > 0 && MaxGear >= 2;
			break;
		case 51: PC->ConsoleCommand(TEXT("Input.+key C 1")); break;
		case 52: PC->ConsoleCommand(TEXT("Input.-key C")); break;
		case 62: Shot(TEXT("11_Chase")); break;
		case 69: View(12,-100,2.1,-21,9); break;
		case 76: Shot(TEXT("03_Works")); break;
		case 77: View(-31,36,1.83,-158,-2); break;
		case 84: Shot(TEXT("04_Garages")); break;
		case 85: View(80,98,2.1,-32,1); break;
		case 92: Shot(TEXT("05_Fuel")); break;
		case 93: View(-35,0,563,0,-86); break;
		case 101: Shot(TEXT("06_District")); break;
		case 102: View(-124,-108,1.7,-90,3); break;
		case 109: Shot(TEXT("07_Lane")); break;
		case 110: View(-176,-4,1.8,-25,3); break;
		case 117: Shot(TEXT("08_Block")); break;
		case 118: View(-112,-90,1.7,30,12); break;
		case 125: Shot(TEXT("09_Trees")); break;
		case 126: View(-47,32,1.72,-90,7); break;
		case 133: Shot(TEXT("10_Number")); break;
		case 136:
			UE_LOG(LogTemp,Display,TEXT("Gorn working set peak %.0f MiB"),FPlatformMemory::GetStats().PeakUsedPhysical/1048576.);
			UE_LOG(LogTemp,Display,TEXT("GornTest result: %s maxGear=%d"),Valid ? TEXT("PASS"):TEXT("FAIL"),MaxGear);
			UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
			break;
		}
		if (Car && Frame>=15 && Frame<=49)
		{
			auto* Drive = Car->GetChaosVehicleMovement().Get();
			MaxGear = FMath::Max(MaxGear,Drive->GetCurrentGear());
			auto* Pull = FindObjectFast<UAudioComponent>(Car,TEXT("Pull"));
			UE_LOG(LogTemp,Display,TEXT("GornDrive X=%.1fm gear=%d rpm=%.0f pitch=%.2f gain=%.2f"),
				Car->GetActorLocation().X/100,Drive->GetCurrentGear(),Car->GetEngineRPM(),
				Pull ? Pull->PitchMultiplier : 0.f,Pull ? Pull->VolumeMultiplier : 0.f);
		}
		++Frame;
	},.25f,true,2.f);
}
FAutoConsoleCommandWithWorld GornTest(TEXT("Ascent.TestGorn"),TEXT("Check district in a separate benchmark process."),
	FConsoleCommandWithWorldDelegate::CreateStatic(&TestDistrict));
}
#endif
