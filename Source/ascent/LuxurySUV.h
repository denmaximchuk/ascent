#pragma once

#include "RigVehicle.h"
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
class ALuxurySUV : public ARigVehicle
{
	GENERATED_BODY()
public:
	ALuxurySUV();
};
