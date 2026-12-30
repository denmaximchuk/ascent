#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "GameFramework/Actor.h"
#include "TierCrossing.generated.h"

class USoundBase;
class ADistrictSound;

UCLASS()
class UTierVisualProfile : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) float Saturation = 1.02f;
    UPROPERTY(EditAnywhere) float Contrast = 1.035f;
    UPROPERTY(EditAnywhere) float Gamma = 1.16f;
    UPROPERTY(EditAnywhere) float Bloom = .64f;
    UPROPERTY(EditAnywhere) float Grain = .16f;
    UPROPERTY(EditAnywhere) float Vignette = .32f;
    UPROPERTY(EditAnywhere) float Ink = 1;
    UPROPERTY(EditAnywhere) float Outline = .61f;
    UPROPERTY(EditAnywhere) float TextureWeight = 1;
    UPROPERTY(EditAnywhere) float Fog = .052f;
    UPROPERTY(EditAnywhere) FLinearColor Mist = FLinearColor(.157,.157,.18);
    UPROPERTY(EditAnywhere) float CloudLight = 0;
    UPROPERTY(EditAnywhere) float Sky = 2.8f;
    UPROPERTY(EditAnywhere) float Daylight = 1;
    UPROPERTY(EditAnywhere) float SlateTheme = 0;
    UPROPERTY(EditAnywhere) float Strokes = 1;
    UPROPERTY(EditAnywhere) float Smoke = 1;
    UPROPERTY(EditAnywhere) float Spray = 1;
    UPROPERTY(EditAnywhere) TObjectPtr<USoundBase> Ambience;
    UPROPERTY(EditAnywhere) float AmbienceVolume = .26f;
};

UCLASS()
class UTierRegion : public UDataAsset
{
    GENERATED_BODY()
public:
    UPROPERTY(EditAnywhere) FString City;
    UPROPERTY(EditAnywhere) int32 Tier = 1;
    UPROPERTY(EditAnywhere) TObjectPtr<UTierVisualProfile> Profile;
};

// One oriented plane per crossing. Signed distance is measured at the controlled pawn.
UCLASS()
class ATierCrossing : public AActor
{
    GENERATED_BODY()
public:
    ATierCrossing();
    UPROPERTY(EditAnywhere) TObjectPtr<UTierRegion> Origin;
    UPROPERTY(EditAnywhere) TObjectPtr<UTierRegion> Destination;
    UPROPERTY(EditAnywhere) TObjectPtr<USoundBase> Accent;
    UPROPERTY(EditAnywhere) float Seconds = .8f;
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    float Slate = 0;
    float Elapsed = 10;
    int32 Crossings = 0;
    bool bAcross = false;
    float Blend = 0;
    const UTierRegion* Current() const { return bAcross ? Destination.Get() : Origin.Get(); }
private:
    void Apply(float Alpha);
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Print;
    UPROPERTY(Transient) TObjectPtr<UMaterialInstanceDynamic> Clouds;
    UPROPERTY(Transient) TObjectPtr<class APostProcessVolume> Volume;
    UPROPERTY(Transient) TObjectPtr<class UExponentialHeightFogComponent> Haze;
    UPROPERTY(Transient) TObjectPtr<class USkyLightComponent> Sky;
    TMap<class UDirectionalLightComponent*,float> Sun;
    TArray<TWeakObjectPtr<ADistrictSound>> Beds;
    TWeakObjectPtr<class UDrivingFXComponent> FX;
    TWeakObjectPtr<APawn> LastPawn;
    float From = 0;
    bool bLocated = false;
};

UCLASS()
class ABorderGate : public AActor
{
    GENERATED_BODY()
public:
    ABorderGate();
    UPROPERTY(EditAnywhere) TObjectPtr<USoundBase> Motor;
    UPROPERTY(EditAnywhere) float TravelSeconds = 1.45f;
    UPROPERTY(EditAnywhere) float Lift = 1060;
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    bool IsClear() const { return Position>=1.f; }
private:
    TArray<TWeakObjectPtr<AActor>> Panels, Red, Green;
    float Position = 0;
    float Hold = 0;
    bool bOpening = false;
    void Signal(bool bGo);
};
