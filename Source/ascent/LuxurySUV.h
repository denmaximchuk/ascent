#pragma once

#include "ascentPawn.h"
#include "ChaosVehicleWheel.h"
#include "LuxurySUV.generated.h"

UCLASS()
class USUVFrontWheel : public UChaosVehicleWheel
{
	GENERATED_BODY()
public:
	USUVFrontWheel();
};

UCLASS()
class USUVRearWheel : public USUVFrontWheel
{
	GENERATED_BODY()
public:
	USUVRearWheel();
};

UCLASS()
class ALuxurySUV : public AascentPawn
{
	GENERATED_BODY()
public:
	ALuxurySUV();
	virtual void Tick(float DeltaSeconds) override;

#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, Category="SUV Import")
	static UPhysicsAsset* CreateChassis(USkeletalMesh* RigAsset);
#endif

private:
	UPROPERTY(VisibleAnywhere)
	TArray<TObjectPtr<UStaticMeshComponent>> Rims;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> SteeringWheel;
};
