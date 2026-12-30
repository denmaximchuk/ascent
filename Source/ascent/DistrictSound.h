#pragma once

#include "CoreMinimal.h"
#include "Sound/AmbientSound.h"
#include "DistrictSound.generated.h"

// Only the environment bus follows the listener into the cabin.
UCLASS()
class ADistrictSound : public AAmbientSound
{
    GENERATED_BODY()
public:
    ADistrictSound();
    virtual void Tick(float DeltaSeconds) override;
    virtual void BeginPlay() override;

    UPROPERTY(EditAnywhere, Category="District", meta=(ClampMin="0"))
    float RangeMetres = 0.f;

    UPROPERTY(EditAnywhere) int32 RegionTier = 1;
    float RegionGain = 1.f;
private:
    float OpenVolume = 0.f;
    float LastScale = -1.f;
    float Cabin = 0.f;
};
