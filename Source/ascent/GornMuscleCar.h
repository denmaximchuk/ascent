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
	virtual void Tick(float DeltaSeconds) override;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Presentation")
	TObjectPtr<class UDrivingFXComponent> DrivingFX;

private:
	virtual void SetLensGlow(bool bOn) override;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> LitLens;
	void UpdateDrift(float DeltaSeconds, float Speed, float Steer, float Gas, float Brake);
	void SetDriftGrip(float Blend);

	float DriftBlend = 0.f;
	float DriftSteer = 0.f;
	float DriftSide = 0.f;
	float HandbrakeWindow = 0.f;
	bool bHandbrakeSlide = false;
	float HardTurnTime = 0.f;
};
