#pragma once

#include "RigVehicle.h"
#include "ChaosVehicleWheel.h"
#include "GornMuscleCar.generated.h"

UCLASS()
class UMuscleFrontWheel : public UChaosVehicleWheel
{
	GENERATED_BODY()
public:
	UMuscleFrontWheel();
};

UCLASS()
class UMuscleRearWheel : public UMuscleFrontWheel
{
	GENERATED_BODY()
public:
	UMuscleRearWheel();
};

UCLASS()
class AGornMuscleCar : public ARigVehicle
{
	GENERATED_BODY()
public:
	AGornMuscleCar();

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Presentation")
	TObjectPtr<class UDrivingFXComponent> DrivingFX;
};
