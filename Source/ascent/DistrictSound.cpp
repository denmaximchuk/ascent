#include "DistrictSound.h"
#include "AscentSettings.h"
#include "ascentPawn.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"

ADistrictSound::ADistrictSound()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickInterval = .05f;
    GetAudioComponent()->bAutoActivate = false;
}

void ADistrictSound::BeginPlay()
{
    Super::BeginPlay();
    UAudioComponent* Audio = GetAudioComponent();
    OpenVolume = Audio->VolumeMultiplier;
    if (RangeMetres > 0.f)
    {
        FSoundAttenuationSettings Falloff;
        Falloff.AttenuationShapeExtents.X = RangeMetres * 12.f;
        Falloff.FalloffDistance = RangeMetres * 88.f;
        Audio->AdjustAttenuation(Falloff);
    }
    Audio->SetVolumeMultiplier(OpenVolume * RegionGain * UAscentSettings::SoundScale(false));
    if (RegionGain > 0) Audio->Play();
}

void ADistrictSound::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const auto* PC = GetWorld()->GetFirstPlayerController();
    const auto* Car = PC ? Cast<AascentPawn>(PC->GetPawn()) : nullptr;
    const bool Inside = Car && Car->GetFollowCamera()->IsActive();
    const float Target = Inside ? 1.f : 0.f;
    const float Scale = UAscentSettings::SoundScale(false) * RegionGain;
    if (Cabin == Target && LastScale == Scale) return;
    LastScale = Scale;
    Cabin = FMath::FInterpConstantTo(Cabin, Target, DeltaSeconds, 3.f);
    auto* Audio = GetAudioComponent();
    Audio->SetVolumeMultiplier(OpenVolume * Scale * (1.f - .63f * Cabin));
    if (Scale>0 && !Audio->IsPlaying()) Audio->Play();
    if (Scale==0 && Audio->IsPlaying()) Audio->Stop();
    Audio->SetLowPassFilterEnabled(Cabin > 0.f);
    Audio->SetLowPassFilterFrequency(FMath::Lerp(18000.f, 1450.f, Cabin));
}
