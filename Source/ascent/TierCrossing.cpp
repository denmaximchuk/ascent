#include "TierCrossing.h"
#include "AscentWalkGameMode.h"
#include "AscentSettings.h"
#include "DistrictSound.h"
#include "DrivingFXComponent.h"
#include "GornBatch.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkyLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/PostProcessVolume.h"
#include "Engine/SkyLight.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundBase.h"

ATierCrossing::ATierCrossing()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Threshold")));
}

void ATierCrossing::BeginPlay()
{
    Super::BeginPlay();
    auto* World=GetWorld();
    if (!ensure(Origin && Destination && Origin->Profile && Destination->Profile))
    {
        SetActorTickEnabled(false);
        return;
    }
    if (auto* Mode=World->GetAuthGameMode<AAscentWalkGameMode>()) Mode->Crossing=this;
    for (TActorIterator<APostProcessVolume> It(World);It;++It)
    {
        if (!It->ActorHasTag(TEXT("TierGrade"))) continue;
        Volume=*It;
        for (auto& Entry : Volume->Settings.WeightedBlendables.Array)
        {
            if (auto* Base=Cast<UMaterialInterface>(Entry.Object))
            {
                Print=UMaterialInstanceDynamic::Create(Base,this);
                Entry.Object=Print;
                break;
            }
        }
    }
    for (TActorIterator<AGornBatch> It(World);It;++It)
        if (It->ActorHasTag(TEXT("TierSky")))
            Clouds=It->Instances->CreateDynamicMaterialInstance(0);
    for (TActorIterator<ADirectionalLight> It(World);It;++It)
        if (auto* Light=It->FindComponentByClass<UDirectionalLightComponent>())
            Sun.Add(Light,Light->Intensity);
    for (TActorIterator<AExponentialHeightFog> It(World);It;++It) Haze=It->GetComponent();
    for (TActorIterator<ASkyLight> It(World);It;++It) Sky=It->GetLightComponent();
    for (TActorIterator<ADistrictSound> It(World);It;++It) Beds.Add(*It);
    ensure(Volume && Print && Clouds && Sky && Haze && !Sun.IsEmpty());
    Apply(0);
}

void ATierCrossing::Apply(float Alpha)
{
    const auto& A=*Origin->Profile;
    const auto& B=*Destination->Profile;
    auto Mix=[&](float UTierVisualProfile::* Field) { return FMath::Lerp(A.*Field,B.*Field,Alpha); };
    Slate=Mix(&UTierVisualProfile::SlateTheme);
    if (Volume)
    {
        auto& P=Volume->Settings;
        P.ColorSaturation.W=Mix(&UTierVisualProfile::Saturation);
        P.ColorContrast.W=Mix(&UTierVisualProfile::Contrast);
        P.ColorGamma.W=Mix(&UTierVisualProfile::Gamma);
        P.BloomIntensity=Mix(&UTierVisualProfile::Bloom);
        P.VignetteIntensity=Mix(&UTierVisualProfile::Vignette);
        P.FilmGrainIntensity=Mix(&UTierVisualProfile::Grain);
    }
    if (Print)
    {
        Print->SetScalarParameterValue(TEXT("InkWeight"),Mix(&UTierVisualProfile::Ink));
        Print->SetScalarParameterValue(TEXT("EdgeWeight"),Mix(&UTierVisualProfile::Outline));
        Print->SetScalarParameterValue(TEXT("PaperWeight"),Mix(&UTierVisualProfile::TextureWeight));
    }
    if (Clouds) Clouds->SetScalarParameterValue(TEXT("CloudLight"),Mix(&UTierVisualProfile::CloudLight));
    if (Sky) Sky->SetIntensity(Mix(&UTierVisualProfile::Sky));
    if (Haze)
    {
        Haze->SetFogDensity(Mix(&UTierVisualProfile::Fog));
        Haze->SetFogInscatteringColor(FMath::Lerp(A.Mist,B.Mist,Alpha));
    }
    for (const auto& Pair : Sun) Pair.Key->SetIntensity(Pair.Value*Mix(&UTierVisualProfile::Daylight));
    for (auto& Bed : Beds)
        if (Bed.IsValid()) Bed->RegionGain=Bed->RegionTier==Origin->Tier ? 1-Alpha : Alpha;
    if (FX.IsValid())
    {
        FX->Strokes=Mix(&UTierVisualProfile::Strokes);
        FX->SmokeScale=Mix(&UTierVisualProfile::Smoke);
        FX->SprayScale=Mix(&UTierVisualProfile::Spray);
    }
}

void ATierCrossing::Tick(float Dt)
{
    Super::Tick(Dt);
    auto* PC=GetWorld()->GetFirstPlayerController();
    APawn* Pawn=PC ? PC->GetPawn() : nullptr;
    if (!Pawn) return;
    // The entire adjacent district is resident. Camera lag, switching views and speed do not move the boundary.
    const FVector P=GetActorTransform().InverseTransformPosition(Pawn->GetActorLocation());
    bool bRefresh=false;
    if (LastPawn.Get()!=Pawn)
    {
        LastPawn=Pawn;
        FX=Pawn->FindComponentByClass<UDrivingFXComponent>();
        bRefresh=FX.IsValid();
    }
    if (!bLocated)
    {
        bLocated=true;
        bAcross=P.X>0;
        Blend=bAcross ? 1.f : 0.f;
        bRefresh=true;
    }
    if (bAcross ? P.X < -150 : P.X > 150)
    {
        From=Blend;
        bAcross=!bAcross;
        Elapsed=0;
        ++Crossings;
        const auto* Options=UAscentSettings::Get();
        const bool Quiet=Options && (Options->ReducedMotion || Options->GentleCrossing);
        if (Accent) UGameplayStatics::PlaySound2D(this,Accent,(Quiet?.18f:.52f)*UAscentSettings::SoundScale(false),bAcross?1.f:.8f);
        UE_LOG(LogTemp,Display,TEXT("TierCrossing %s #%d speed=%.1f"),*Current()->City,Crossings,Pawn->GetVelocity().Size2D()*.036);
    }
    if (Elapsed<Seconds)
    {
        Elapsed+=Dt;
        Blend=FMath::Lerp(From,bAcross?1.f:0.f,FMath::SmoothStep(0.f,Seconds,Elapsed));
        bRefresh=true;
    }
    else Elapsed=FMath::Min(10.f,Elapsed+Dt);
    if (bRefresh) Apply(Blend);
}

ABorderGate::ABorderGate()
{
    PrimaryActorTick.bCanEverTick=true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Gate")));
}

void ABorderGate::BeginPlay()
{
    Super::BeginPlay();
    if (auto* Mode=GetWorld()->GetAuthGameMode<AAscentWalkGameMode>()) Mode->Gate=this;
    for (TActorIterator<AGornBatch> It(GetWorld());It;++It)
    {
        if (It->ActorHasTag(TEXT("GateLift"))) Panels.Add(*It);
        if (It->ActorHasTag(TEXT("GateRed"))) Red.Add(*It);
        if (It->ActorHasTag(TEXT("GateGreen"))) Green.Add(*It);
    }
    Signal(false);
}

void ABorderGate::Signal(bool bGo)
{
    for (auto& Part : Red) if (Part.IsValid()) Part->SetActorHiddenInGame(bGo);
    for (auto& Part : Green) if (Part.IsValid()) Part->SetActorHiddenInGame(!bGo);
    UE_LOG(LogTemp,Display,TEXT("Gate signal %s"),bGo?TEXT("green"):TEXT("red"));
}

void ABorderGate::Tick(float Dt)
{
    Super::Tick(Dt);
    const auto* Mode=GetWorld()->GetAuthGameMode<AAscentWalkGameMode>();
    if (!Mode) return;
    bool Occupied=false, Approach=false;
    for (TActorIterator<APawn> It(GetWorld());It;++It)
    {
        const auto* Pawn=*It;
        if (!Pawn) continue;
        const FVector P=GetActorTransform().InverseTransformPosition(Pawn->GetActorLocation());
        if (FMath::Abs(P.Y)>1550 || FMath::Abs(P.Z)>1000) continue;
        const double Distance=FMath::Abs(P.X);
        // Include parked cars and a dismounted driver, even while possession changes.
        Occupied |= Distance<1700;
        if (!Pawn->IsPlayerControlled()) continue;
        const double Inward=-FMath::Sign(P.X)*FVector::DotProduct(GetActorForwardVector(),Pawn->GetVelocity());
        Approach |= Distance<5900 || (Inward>0 && Distance< FMath::Max(10500.,Inward*(TravelSeconds+.8)));
    }
    Hold=(Occupied || (Mode->IsFreeRide() && Approach)) ? 3.f : FMath::Max(0.f,Hold-Dt);
    if (bOpening!=(Hold>0))
    {
        bOpening=Hold>0;
        if (Motor) UGameplayStatics::PlaySoundAtLocation(this,Motor,GetActorLocation(),.64f*UAscentSettings::SoundScale(false),bOpening?1.f:.85f);
    }
    const float Previous=Position;
    Position=FMath::Clamp(Position+(bOpening?1.f:-1.f)*Dt/TravelSeconds,0.f,1.f);
    if (Previous==Position) return;
    const float DZ=Lift*(FMath::SmoothStep(0.f,1.f,Position)-FMath::SmoothStep(0.f,1.f,Previous));
    for (auto& Part : Panels)
        if (Part.IsValid()) Part->AddActorWorldOffset(FVector(0,0,DZ));
    if ((Previous==1.f)!=IsClear()) Signal(IsClear());
}
