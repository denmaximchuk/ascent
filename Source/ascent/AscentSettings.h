#pragma once
#include "CoreMinimal.h"
#include "GameFramework/GameUserSettings.h"
#include "AscentSettings.generated.h"

UCLASS(Config=GameUserSettings)
class UAscentSettings : public UGameUserSettings
{
    GENERATED_BODY()
public:
    UPROPERTY(Config) int32 Master = 100;
    UPROPERTY(Config) int32 Vehicle = 100;
    UPROPERTY(Config) int32 Environment = 100;
    UPROPERTY(Config) int32 Interface = 70;
    UPROPERTY(Config) int32 Sensitivity = 100;
    UPROPERTY(Config) int32 Brightness = 100;
    UPROPERTY(Config) bool ReducedMotion = false;
    UPROPERTY(Config) bool GentleCrossing = false;

    static UAscentSettings* Get()
    {
        return Cast<UAscentSettings>(GetGameUserSettings());
    }
    static float MouseScale()
    {
        const auto* S = Get();
        return S ? S->Sensitivity * .01f : 1.f;
    }
    static float SoundScale(bool Car)
    {
        const auto* S = Get();
        return S ? S->Master * (Car ? S->Vehicle : S->Environment) * .0001f : 1.f;
    }
};

namespace AscentKeys
{
    inline const FKey Ignition = EKeys::I;
    inline const FKey Headlights = EKeys::L;
    inline const FKey Interact = EKeys::E;
    inline const FKey Camera = EKeys::C;
    inline const FKey Center = EKeys::R;
}
