#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AscentWalkGameMode.generated.h"

class AascentPawn;

UCLASS()
class AAscentWalkGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAscentWalkGameMode();

protected:
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;

private:
	UPROPERTY()
	TSubclassOf<AascentPawn> TestCarClass;

	TWeakObjectPtr<AascentPawn> TestCar;
};
