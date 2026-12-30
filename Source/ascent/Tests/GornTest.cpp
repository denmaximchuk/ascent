#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "AscentCharacter.h"
#include "GornMuscleCar.h"
#include "GornStreetPlan.h"
#include "GornBatch.h"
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
	Lane(190,-100,575,-100);
	for (double Offset : {-4.,4.})
	{
		Lane(203,-100+Offset,575,-100+Offset);
	}
	// The panel is shut at the yard. The open corridor is checked in Ascent.TestTier.
	for (double Y : {-106.,-103.,-100.,-97.,-94.})
	{
		FHitResult Gate;
		Valid &= World->LineTraceSingleByChannel(Gate,FVector(57500,Y*100,90),FVector(58100,Y*100,90),ECC_Pawn,Query)
			&& FMath::Abs(Gate.ImpactPoint.X-57800)<100;
	}
	// Inspect the road underneath the movable leaf separately from its closed collision.
	for (TActorIterator<AGornBatch> It(World); It; ++It)
		if (It->ActorHasTag(TEXT("GateLift"))) Query.AddIgnoredActor(*It);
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
	int32 Spans = 0;
	for (TActorIterator<AGornStreetPlan> It(World); It; ++It)
	{
		if (!It->Atlas) continue;
		for (const auto& Road : It->Atlas->Streets)
		{
			// Old district lanes and the border gate are covered above.
			if (Road.Width < 8 || Road.Width > 15) continue;
			auto Graded = [](FVector P) { P.Z += .006*(P.Y+100); return P*100; };
			const FVector A = Graded(Road.Start), B = Graded(Road.End);
			const FVector Side = FVector::CrossProduct(FVector::UpVector,(B-A).GetSafeNormal()).GetSafeNormal();
			const int32 N = FMath::CeilToInt((B-A).Size()/300.);
			++Spans;
			for (double Offset : {-1.65, 1.65})
			{
				const FVector Lift = Side * (Offset*100.) + FVector(0,0,133);
				FHitResult Hit;
				if (World->SweepSingleByChannel(Hit,A+Lift,B+Lift,(B-A).Rotation().Quaternion(),ECC_Pawn,
					FCollisionShape::MakeBox(FVector(100,120,105)),Query))
				{
					UE_LOG(LogTemp,Error,TEXT("Street obstruction %s on %s"),*Hit.ImpactPoint.ToString(),*Road.Start.ToString());
					Valid = false;
				}
				for (int32 I=0;I<=N;I++)
				{
					const FVector P = FMath::Lerp(A,B,double(I)/N)+Lift;
					if (!World->LineTraceSingleByChannel(Hit,P,P-FVector(0,0,170),ECC_Pawn,Query)
						|| FMath::Abs(Hit.ImpactPoint.Z-(P.Z-133))>6)
					{
						UE_LOG(LogTemp,Error,TEXT("Street surface mismatch %s hit %s"),*P.ToString(),*Hit.ImpactPoint.ToString());
						Valid = false;
						break;
					}
					++Count;
				}
			}
		}
	}
	Valid &= Spans>0;
	UE_LOG(LogTemp, Display, TEXT("Gorn road samples=%d spans=%d valid=%d"), Count, Spans, Valid);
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
	const bool OuterRing=FParse::Param(FCommandLine::Get(),TEXT("OuterRing"));
	TArray<FVector2D> Corners={{190,-100},{190,190},{-190,190},{-190,-190},{190,-190},{190,-100}};
	if (OuterRing)
	{
		// The perimeter is the continuous 14 m arterial. Close its loop via the eastern tunnel.
		Corners.Reset();
		for (TActorIterator<AGornStreetPlan> It(World); It; ++It)
			if (It->Atlas) for (const auto& Road:It->Atlas->Streets)
				if (Road.Width==14) Corners.Emplace(Road.End);
		Corners.Emplace(453,80);
	}
	World->GetTimerManager().SetTimer(Timer, [World, OuterRing, Corners, Frame=0, MaxGear=0, Crossing=0, Valid=true, Cam=TWeakObjectPtr<ACameraActor>()]() mutable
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
		if (Frame>=15 && FParse::Param(FCommandLine::Get(),TEXT("CityDrive")))
		{
			// Start at rest at the foot of each grade. Drive with Chaos, without prescribing velocity.
			const FVector Approaches[] = {{-525,-320,0},{-185,320,0},{-590,-185,90},
				{-185,-510,0},{-525,510,0},{-340,-185,90},{453,-285,90}};
			if (!Car)
			{
				UE_LOG(LogTemp,Error,TEXT("CityDrive missing driver"));
				UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
				return;
			}
			const FVector Start = Approaches[Crossing];
			const FRotator Heading(0,Start.Z,0);
			const FVector P(Start.X,Start.Y,.18+.006*(Start.Y+100));
			if (Frame==15)
			{
				Car->SetActorLocationAndRotation(P*100,Heading,false,nullptr,ETeleportType::TeleportPhysics);
				Car->GetMesh()->SetPhysicsLinearVelocity(FVector::ZeroVector);
				Car->GetMesh()->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
			}
			const FVector Delta=Car->GetActorLocation()*.01-P;
			const double Distance=FVector::DotProduct(Delta,Heading.Vector());
			const double Speed=Car->GetVelocity().Size2D()*.01;
			if (++Frame>19)
			{
				Car->DoThrottle(FMath::Clamp((24.-Speed)*.2+.22,0.,1.));
			}
			if (Distance>365 || Frame>148)
			{
				const bool Passed=Distance>365 && FMath::Abs(Delta.Z)<3;
				Valid &= Passed;
				UE_LOG(LogTemp,Display,TEXT("CityDrive %d %s delta=%s"),Crossing+1,Passed ? TEXT("PASS"):TEXT("FAIL"),*Delta.ToString());
				Car->DoThrottle(0);
				Frame=15;
				if (++Crossing==UE_ARRAY_COUNT(Approaches))
				{
					UE_LOG(LogTemp,Display,TEXT("CityDrive result: %s"),Valid ? TEXT("PASS"):TEXT("FAIL"));
					UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
				}
			}
			return;
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("CityViews")))
		{
			auto Location = [&](double X,double Y,double Z,double Yaw,double Pitch)
			{
				PC->GetPawn()->SetActorLocation(FVector(X,Y,Z+.006*(Y+100))*100,false,nullptr,ETeleportType::TeleportPhysics);
				PC->SetControlRotation(FRotator(0,Yaw,0));
				View(X,Y,Z,Yaw,Pitch);
			};
			auto Capture = [](const TCHAR* Name)
			{
				FScreenshotRequest::RequestScreenshot(FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Gorn"),FString(Name)+TEXT(".png")),true,false);
			};
			switch (Frame++)
			{
			case 0: Location(-427,-320,10.05,0,3); break;
			case 6: Capture(TEXT("CityBridge")); break;
			case 7: Location(-49,-510,-6.45,0,2); break;
			case 12: Capture(TEXT("CityTunnel")); break;
			case 13: Location(-122,-510,-.5,0,-3); break;
			case 18: Capture(TEXT("CityRamp")); break;
			case 19: Location(30,510,2,0,7); break;
			case 24: Capture(TEXT("CityHousing")); break;
			case 25: Location(-810,406,2.1,-74,4); break;
			case 30: Capture(TEXT("CityRim")); break;
			case 31: View(-387,-398,167,42,-52); break;
			case 36: Capture(TEXT("CityOverhead")); break;
			case 37: Location(-100,-510,-1,0,1); break;
			case 42: Capture(TEXT("CitySign")); break;
			case 43: Location(1,320,1.8,0,4); break;
			case 48: Capture(TEXT("CityPark")); break;
			case 49: Location(-430,-502,3,-90,10); break;
			case 54: Capture(TEXT("CityHospital")); break;
			case 55: Location(255,504,3,90,8); break;
			case 60: Capture(TEXT("CityPrison")); break;
			case 61: Location(181,-100,2,0,7); break;
			case 66: Capture(TEXT("CityHighway")); break;
			case 67: Location(-427,-320,10.05,0,3); break;
			case 72: Capture(TEXT("CityFurnace")); break;
			case 73: Location(104,-510,-1,180,1); break;
			case 78: Capture(TEXT("CityEastPortal")); break;
			case 80: UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false); break;
			}
			return;
		}
		if (FParse::Param(FCommandLine::Get(), TEXT("BorderViews")))
		{
			switch (Frame++)
			{
			case 0: View(181,-100,1.55,0,6); break;
			case 5: Shot(TEXT("BorderExit")); break;
			case 6: View(304,-98,2,0,8); break;
			case 11: Shot(TEXT("BorderRoad")); break;
			case 12: View(466,-103,2,2,12); break;
			case 17: Shot(TEXT("BorderPost")); break;
			case 18: View(546,-98,1.55,-4,4); break;
			case 23: Shot(TEXT("BorderGate")); break;
			case 25: UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false); break;
			}
			return;
		}
		if (Frame >= 16 && FParse::Param(FCommandLine::Get(), TEXT("BorderDrive")))
		{
			if (Car && Car->GetActorLocation().X < 66000 && Frame < 180)
			{
				++Frame;
				return;
			}
			PC->ConsoleCommand(TEXT("Input.-key W"));
			Valid &= Car && Car->GetActorLocation().X >= 66000;
			UE_LOG(LogTemp,Display,TEXT("BorderDrive result: %s pos=%s"),Valid ? TEXT("PASS"):TEXT("FAIL"),
				Car ? *Car->GetActorLocation().ToString() : TEXT("missing driver"));
			UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
			return;
		}
		// Compare a Space tap at city speed with a hard turn at highway speed.
		const bool FastTurn = FParse::Param(FCommandLine::Get(), TEXT("FastTurn"));
		const bool DriftDrive = FastTurn || FParse::Param(FCommandLine::Get(), TEXT("DriftDrive"));
		const bool ArcadeDrive = FParse::Param(FCommandLine::Get(), TEXT("ArcadeDrive"));
		const int32 Start = FastTurn ? 49 : 31;
		if (Car && ((DriftDrive && Frame == Start) || (ArcadeDrive && Frame == 30)))
		{
			// Preserve approach speed and leave room for both arcs and braking beyond the northern tree line.
			Car->SetActorLocation(FVector(-12000, -24100, -80), false, nullptr, ETeleportType::TeleportPhysics);
		}
		if (Frame >= Start && DriftDrive)
		{
			if (!Car)
			{
				UE_LOG(LogTemp, Error, TEXT("DriftDrive missing driver"));
				UKismetSystemLibrary::QuitGame(World, PC, EQuitPreference::Quit, false);
				return;
			}
			const FVector V = Car->GetActorTransform().InverseTransformVectorNoScale(Car->GetVelocity());
			const float Angle = FMath::RadiansToDegrees(FMath::Atan2(-V.Y, V.X));
			const int32 Step = Frame - Start;
			UE_LOG(LogTemp, Display, TEXT("DriftDrive %d speed=%.1f angle=%.1f yaw=%.1f"),
				Step, V.Size2D()*.036, Angle, Car->GetActorRotation().Yaw);
			switch (Step)
			{
			case 1:
				PC->ConsoleCommand(TEXT("Input.+key D 1"));
				if (!FastTurn) PC->ConsoleCommand(TEXT("Input.+key SpaceBar 1"));
				break;
			case 2:
				if (FastTurn) Valid &= FMath::Abs(Angle)<7 && V.Size2D()>2640;
				if (!FastTurn) PC->ConsoleCommand(TEXT("Input.-key SpaceBar"));
				break;
			case 5:
				Valid &= Angle > 12 && Angle < 55 && !Car->GetChaosVehicleMovement()->GetHandbrakeInput();
				PC->ConsoleCommand(TEXT("Input.-key D"));
				break;
			case 6:
				Valid &= Angle > 6 && V.X > 700;
				PC->ConsoleCommand(TEXT("Input.+key A 1"));
				break;
			case 10:
				Valid &= Angle > 4 && Angle < 26 && V.X > 700;
				PC->ConsoleCommand(TEXT("Input.-key A"));
				PC->ConsoleCommand(TEXT("Input.-key W"));
				break;
			case 15:
				Valid &= FMath::Abs(Angle) < 6 && V.X > 300;
				UE_LOG(LogTemp, Display, TEXT("DriftDrive result: %s"), Valid ? TEXT("PASS") : TEXT("FAIL"));
				UKismetSystemLibrary::QuitGame(World, PC, EQuitPreference::Quit, false);
				break;
			}
			++Frame;
			return;
		}
		// -ArcadeDrive exercises a short Space tap, countersteer and service braking.
		if (Frame >= 31 && ArcadeDrive)
		{
			if (!Car)
			{
				UE_LOG(LogTemp, Error, TEXT("ArcadeDrive missing driver"));
				UKismetSystemLibrary::QuitGame(World, PC, EQuitPreference::Quit, false);
				return;
			}
			const FVector Velocity = Car->GetActorTransform().InverseTransformVectorNoScale(Car->GetVelocity());
			const float Slip = FMath::RadiansToDegrees(FMath::Atan2(Velocity.Y, Velocity.X));
			UE_LOG(LogTemp, Display, TEXT("ArcadeDrive %d forward=%.0f slip=%.1f yaw=%.1f"),
				Frame, Velocity.X, Slip, Car->GetActorRotation().Yaw);
			switch (Frame)
			{
			case 31:
				Valid &= Velocity.X > 900;
				PC->ConsoleCommand(TEXT("Input.-key W"));
				PC->ConsoleCommand(TEXT("Input.+key D 1"));
				PC->ConsoleCommand(TEXT("Input.+key SpaceBar 1"));
				break;
			case 33:
				Valid &= Slip < -5 && Slip > -55;
				PC->ConsoleCommand(TEXT("Input.-key SpaceBar"));
				PC->ConsoleCommand(TEXT("Input.-key D"));
				PC->ConsoleCommand(TEXT("Input.+key A 1"));
				break;
			case 34: PC->ConsoleCommand(TEXT("Input.-key A")); break;
			case 37:
				Valid &= FMath::Abs(Slip) < 10 && Velocity.X > 300;
				PC->ConsoleCommand(TEXT("Input.+key S 1"));
				break;
			case 40:
				PC->ConsoleCommand(TEXT("Input.-key S"));
				Valid &= FMath::Abs(Velocity.X) < 200;
				UE_LOG(LogTemp, Display, TEXT("ArcadeDrive result: %s"), Valid ? TEXT("PASS") : TEXT("FAIL"));
				UKismetSystemLibrary::QuitGame(World, PC, EQuitPreference::Quit, false);
				break;
			}
			++Frame;
			return;
		}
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
		if (Frame >= 15 && Car && (OuterRing || FParse::Param(FCommandLine::Get(),TEXT("GornRing"))))
		{
			if (OuterRing && Frame==15)
				Car->SetActorLocationAndRotation(FVector(45300,8000,126),FRotator(0,90,0),false,nullptr,ETeleportType::TeleportPhysics);
			const FVector2D Here = FVector2D(Car->GetActorLocation()) / 100.;
			const FVector2D To = Corners[MaxGear]-Here;
			const double Distance = To.Size();
			if (Distance < 9.)
			{
				UE_LOG(LogTemp,Display,TEXT("Ring junction %d %s"),MaxGear,*Here.ToString());
				if (++MaxGear == Corners.Num())
				{
					UE_LOG(LogTemp,Display,TEXT("%s result: %s"),OuterRing ? TEXT("OuterRing"):TEXT("GornRing"), Valid ? TEXT("PASS"):TEXT("FAIL"));
					UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
					return;
				}
			}
			const FVector2D Along = (Corners[MaxGear]-(MaxGear ? Corners[MaxGear-1] : OuterRing ? Corners.Last() : FVector2D(-116,-100))).GetSafeNormal();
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
			if (Frame>(OuterRing ? 3400 : 1100) || FMath::Max(FMath::Abs(Here.X),FMath::Abs(Here.Y))>(OuterRing ? 845 : 195))
			{
				UE_LOG(LogTemp,Error,TEXT("GornRing failed %s"),*Here.ToString());
				UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
			}
			return;
		}
		switch (Frame)
		{
		case 0:
			// A mouse delta on window capture can turn the automated walk away from the car.
			PC->SetIgnoreLookInput(true);
			PC->SetControlRotation(FRotator(0,-90,0));
			Valid &= PC->GetPawn()->IsA<AAscentCharacter>();
			PC->ConsoleCommand(TEXT("Input.+key W 1"));
			break;
		case 1: Shot(TEXT("01_Court")); break;
		case 5: PC->ConsoleCommand(TEXT("Input.-key W")); break;
		case 7:
			PC->SetIgnoreLookInput(false);
			PC->ConsoleCommand(TEXT("Input.+key E 1"));
			break;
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
