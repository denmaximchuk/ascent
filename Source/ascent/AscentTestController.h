#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "AscentTestController.generated.h"

class AAscentCharacter;
class AascentPawn;
class UascentUI;
class UInputMappingContext;

UCLASS()
class AAscentTestController : public APlayerController
{
	GENERATED_BODY()

public:
	AAscentTestController();
	virtual void BeginPlay() override;
    bool CanInteract();
    void ToggleDebug();
    bool IsDebugVisible() const { return DebugVisible; }
    void PauseMenu();
    UInputMappingContext* DrivingMap() const { return DrivingContexts[0]; }
    virtual void Tick(float DeltaSeconds) override;
	virtual void PawnPendingDestroy(APawn* InPawn) override;

protected:
	virtual void SetupInputComponent() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;

private:
	UPROPERTY()
	TArray<TObjectPtr<UInputMappingContext>> DrivingContexts;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> InteractionContext;

	UPROPERTY()
	TSubclassOf<UascentUI> HudClass;

	UPROPERTY()
	TObjectPtr<UascentUI> DrivingHud;

	UPROPERTY()
	TObjectPtr<AAscentCharacter> Driver;

	TSharedPtr<class SAscentInterface> Interface;
    bool DebugVisible = false;
    AascentPawn* EntryTarget(AAscentCharacter& Walker);
    void Interact();
	bool HasMovementKeyDown() const;
	bool bWaitingForRelease = false;
	void SetVehicleInput(bool bEnabled);
	void SetDriving(bool bDriving);
	void EnterCar(AAscentCharacter& Walker);
	void LeaveCar(AascentPawn& Car);
	bool FindExit(const AascentPawn& Car, FVector& Location) const;
};
