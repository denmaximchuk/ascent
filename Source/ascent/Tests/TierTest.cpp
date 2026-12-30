#include "CoreMinimal.h"
#if WITH_DEV_AUTOMATION_TESTS
#include "TierCrossing.h"
#include "AscentCharacter.h"
#include "GornMuscleCar.h"
#include "DrivingFXComponent.h"
#include "Camera/CameraComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/KismetSystemLibrary.h"
#include "TimerManager.h"
#include "UnrealClient.h"

namespace
{
void TestTier(UWorld* World)
{
    if (!World || !FApp::IsBenchmarking() || World->WorldType!=EWorldType::Game) return;
    const bool Foot=FParse::Param(FCommandLine::Get(),TEXT("TierFoot"));
    const bool Movie=FParse::Param(FCommandLine::Get(),TEXT("TierMovie"));
    const bool Views=FParse::Param(FCommandLine::Get(),TEXT("TierViews"));
    const bool Turn=FParse::Param(FCommandLine::Get(),TEXT("TierTurn"));
    const bool Return=FParse::Param(FCommandLine::Get(),TEXT("TierReturn"));
    const FString Folder=FPaths::ProjectSavedDir()/TEXT("Blackwood");
    IFileManager::Get().MakeDirectory(*Folder,true);
    FTimerHandle Timer;
    World->GetTimerManager().SetTimer(Timer,[=,Frame=0,Step=0,Delay=0,Images=0,Good=true,LastX=0.,
        Recorded=0,Vehicle=TWeakObjectPtr<AGornMuscleCar>()]() mutable
    {
        auto* PC=World->GetFirstPlayerController();
        if (!PC || !PC->GetPawn()) return;
        APawn* P=PC->GetPawn();
        auto* Car=Cast<AGornMuscleCar>(P);
        ATierCrossing* Tier=nullptr;
        ABorderGate* Gate=nullptr;
        for (TActorIterator<ATierCrossing> It(World);It;++It) Tier=*It;
        for (TActorIterator<ABorderGate> It(World);It;++It) Gate=*It;
        auto Shot=[&](FString Label)
        {
            if (FApp::CanEverRender()) FScreenshotRequest::RequestScreenshot(Folder/(Label+TEXT(".png")),true,false);
        };
        auto Finish=[&](bool OK)
        {
            UE_LOG(LogTemp,Display,TEXT("TierTest %s steps=%d frames=%d screenshots=%d usedMiB=%llu peakMiB=%llu"),
                OK && Good ? TEXT("PASS"):TEXT("FAIL"),Step,Frame,Images,
                uint64(FPlatformMemory::GetStats().UsedPhysical>>20),uint64(FPlatformMemory::GetStats().PeakUsedPhysical>>20));
            UKismetSystemLibrary::QuitGame(World,PC,EQuitPreference::Quit,false);
        };
        if (!Tier || !Gate || ++Frame>4000) { Finish(false); return; }
        if (Frame==1) PC->SetIgnoreLookInput(true);
        if (Views)
        {
            struct FSpot { double X,Y,Yaw,Pitch; const TCHAR* Name; };
            static const FSpot Spots[]={
                {160,-100,0,4,TEXT("Gorn")},{472,-102,3,7,TEXT("Checkpoint")},
                {610,-100,0,2,TEXT("Arrival")},{776,-234,-24,8,TEXT("Homes")},
                {844,-83,90,8,TEXT("Square")},{969,-98,-29,6,TEXT("Arcade")},
                {1003,122,57,4,TEXT("Park")},{692,12,100,2,TEXT("Parking")},
                {608,-100,180,4,TEXT("Return")}};
            // Let the Metal texture and film-grain streaming proxies resolve before capturing.
            if (Frame<=500) return;
            int I=(Frame-501)/100;
            if (I>=UE_ARRAY_COUNT(Spots)) { Finish(Tier->Blend==1 && Tier->Crossings==1); return; }
            const auto& S=Spots[I];
            if (Frame%100==1)
            {
                P->SetActorLocation(FVector(S.X,S.Y,.99+.006*(S.Y+100))*100,false,nullptr,ETeleportType::TeleportPhysics);
                PC->SetControlRotation(FRotator(S.Pitch,S.Yaw,0));
            }
            if (Frame%100==98) Shot(S.Name);
            return;
        }
        if (Frame==1 && Foot)
        {
            // Place the walker once at the customs entrance. All motion from here is player input.
            P->SetActorLocation(FVector(53700,-10000,100),false,nullptr,ETeleportType::TeleportPhysics);
            PC->SetControlRotation(FRotator::ZeroRotator);
        }
        const double X=P->GetActorLocation().X*.01;
        if (Foot)
        {
            if (Frame==40) PC->ConsoleCommand(TEXT("Input.+key W 1"));
            if (Step==0 && X>581)
            {
                PC->ConsoleCommand(TEXT("Input.-key W"));
                Good &= Gate->IsClear() && Tier->Crossings==0;
                Delay=Frame+100;
                ++Step;
            }
            if (Step==1 && Frame==Delay)
            {
                Good &= Gate->IsClear() && Tier->Crossings==0;
                PC->ConsoleCommand(TEXT("Input.+key W 1"));
                ++Step;
            }
            if (Step==2 && X>607)
            {
                Good &= Tier->Blend==1 && Tier->Crossings==1;
                PC->ConsoleCommand(TEXT("Input.-key W"));
                PC->SetControlRotation(FRotator(0,180,0));
                PC->ConsoleCommand(TEXT("Input.+key W 1"));
                ++Step;
            }
            if (Step==3 && X<570) Finish(Tier->Blend==0 && Tier->Crossings==2 && Gate->IsClear());
            return;
        }
        switch (Frame)
        {
        case 1: PC->SetControlRotation(FRotator(0,-90,0)); PC->ConsoleCommand(TEXT("Input.+key W 1")); break;
        case 39: PC->ConsoleCommand(TEXT("Input.-key W")); break;
        case 47: PC->ConsoleCommand(TEXT("Input.+key E 1")); break;
        case 51: PC->ConsoleCommand(TEXT("Input.-key E")); break;
        case 59: PC->ConsoleCommand(TEXT("Input.+key I 1")); break;
        case 62: PC->ConsoleCommand(TEXT("Input.-key I")); break;
        case 104:
            if (!Car) { Finish(false); return; }
            Vehicle=Car;
            if (Return)
                Car->SetActorLocationAndRotation(FVector(86500,-10000,17),FRotator(0,180,0),false,nullptr,ETeleportType::TeleportPhysics);
            else Car->DoToggleCamera();
            break;
        }
        if (Frame<110) return;
        if (!Car || Car!=Vehicle.Get()) { Finish(false); return; }
        const float Speed=Car->GetVelocity().Size2D()*.036;
        if (Frame%60==0) UE_LOG(LogTemp,Display,TEXT("TierTest x=%.1f y=%.1f speed=%.1f stage=%d gate=%d blend=%.3f"),X,P->GetActorLocation().Y*.01,Speed,Step,Gate->IsClear(),Tier->Blend);
        if (Frame>111 && FMath::Abs(X-LastX)>5) Good=false;
        LastX=X;
        if (FMath::Abs(X-578)<6) Good &= Gate->IsClear();
        if (Movie && X>148 && Step==0)
            Shot(FString::Printf(TEXT("Ride%04d"),Images++));
        else if (!Return && Step==0)
        {
            if (X>580 && !Recorded) { Shot(TEXT("Before")); ++Recorded; }
            if (Tier->Blend>.42f && Recorded==1) { Shot(TEXT("During")); ++Recorded; }
            if (Tier->Elapsed>1.3f && Recorded==2) { Shot(TEXT("After")); ++Recorded; }
        }
        if (Turn && X>690 && Step==0) Step=5;
        if (Turn && Step>=5)
        {
            const double Y=P->GetActorLocation().Y*.01;
            const double Heading=Car->GetActorRotation().Yaw;
            if (Step==5)
            {
                if (Speed>22) Car->DoBrake(.72f);
                else Car->DoThrottle(Speed<19 ? .56f:0.f);
                if (X>751) ++Step;
            }
            else if (Step==6)
            {
                if (Frame%5==0) UE_LOG(LogTemp,Display,TEXT("TierTurn x=%.2f y=%.2f heading=%.2f speed=%.1f"),X,Y,Heading,Speed);
                Car->DoThrottle(Speed<19 ? .5f:0.f);
                Car->DoSteering(1);
                if (Heading>171 || Heading<-90) ++Step;
            }
            else
            {
                const double Target=180+FMath::Clamp((Y+100)*4.,-25.,25.);
                Car->DoSteering(FMath::Clamp(FMath::FindDeltaAngleDegrees(Heading,Target)*.026,-1.,1.));
                Car->DoThrottle(Speed<56 ? .82f:0.f);
                if (X<490) Finish(Tier->Crossings==2 && Tier->Blend==0);
            }
            return;
        }
        if (Step==0)
        {
            const float Limit=Return?87.f:X<440?114.f:72.f;
            if (Speed>Limit+3) Car->DoBrake(.32f);
            else Car->DoThrottle(Speed<Limit ? 1.f:0.f);
            if (Return && X<160) { Finish(Tier->Crossings==2 && Tier->Blend==0 && !Gate->IsClear()); return; }
            if (!Return && X>696)
            {
                Good &= Tier->Blend==1 && Tier->Slate==1 && Tier->Crossings==1 && Car->DrivingFX->Strokes==0
                    && Car->GetBackCamera()->IsActive() && Car->GetEngineState()==EAscentEngineState::Running;
                Car->DoToggleCamera();
                ++Step;
            }
        }
        else if (Step==1)
        {
            if (X>721) { Car->DoToggleCamera(); ++Step; }
        }
        else if (Step==2)
        {
            if (X>779)
            {
                Shot(TEXT("Cabin"));
                Good &= Car->GetFollowCamera()->IsActive();
                Car->DoThrottle(0);
                Car->DoBrake(1);
                ++Step;
            }
            else Car->DoThrottle(.49f);
        }
        else if (Step==3 && X<560)
        {
            Good &= Tier->Crossings==2 && Tier->Blend==0 && Tier->Slate==0 && Car->DrivingFX->Strokes==1;
            Car->DoThrottle(1);
            ++Step;
        }
        else if (Step==4 && X>665) Finish(Tier->Crossings==3 && Tier->Blend==1);
    },1.f/30,true,1.f);
}
FAutoConsoleCommandWithWorld TierTest(TEXT("Ascent.TestTier"),TEXT("Exercise the customs route in benchmark mode."),
    FConsoleCommandWithWorldDelegate::CreateStatic(&TestTier));
}
#endif
