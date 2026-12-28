#pragma once

#include "ascentPawn.h"
#include "RigVehicle.generated.h"

class UChaosVehicleWheel;

// Hidden Chaos rig with independently modelled trim, rims and steering column.
UCLASS(Abstract)
class ARigVehicle : public AascentPawn
{
	GENERATED_BODY()
public:
	virtual void Tick(float DeltaSeconds) override;

protected:
	void ConfigureRig(FString Model, UClass* Front, UClass* Rear, FVector Column, float Pitch,
		const TCHAR* FrontMesh = TEXT("Wheel"), const TCHAR* RearMesh = TEXT("Wheel"));

public:
#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, Category="Vehicle Import")
	static UPhysicsAsset* CreateChassis(USkeletalMesh* RigAsset);
#endif

private:
	float ColumnPitch = 0.f;

	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Rims;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> SteeringWheel;
};
