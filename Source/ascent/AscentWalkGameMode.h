#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AscentWalkGameMode.generated.h"

class AascentPawn;
class ATierCrossing;

UENUM()
enum class EAscentMode : uint8 { FreeRide };

UCLASS()
class AAscentWalkGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAscentWalkGameMode();
    bool IsFreeRide() const { return Mode == EAscentMode::FreeRide; }
    TWeakObjectPtr<ATierCrossing> Crossing;
    TWeakObjectPtr<class ABorderGate> Gate;

protected:
	virtual void BeginPlay() override;
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;

private:
    EAscentMode Mode = EAscentMode::FreeRide;
	UPROPERTY()
	TSubclassOf<AascentPawn> TestCarClass;

	TWeakObjectPtr<AascentPawn> TestCar;
};
