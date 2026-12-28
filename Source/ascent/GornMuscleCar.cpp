#include "GornMuscleCar.h"
#include "DrivingFXComponent.h"
#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

UMuscleFrontWheel::UMuscleFrontWheel()
{
	AxleType = EAxleType::Front;
	WheelRadius = 36.9f;
	WheelWidth = 26.3f;
	WheelMass = 24.f;
	bAffectedByEngine = false;
	bAffectedBySteering = true;
	bAffectedByHandbrake = false;
	MaxSteerAngle = 36.f;
	MaxBrakeTorque = 3150.f;
	FrictionForceMultiplier = 1.65f;
	SuspensionMaxRaise = 12.f;
	SuspensionMaxDrop = 9.f;
	SpringRate = 365.f;
	SpringPreload = 44.f;
	SuspensionDampingRatio = .58f;
}

UMuscleRearWheel::UMuscleRearWheel()
{
	AxleType = EAxleType::Rear;
	WheelRadius = 38.9f;
	WheelWidth = 33.6f;
	WheelMass = 28.f;
	bAffectedByEngine = true;
	bAffectedBySteering = false;
	bAffectedByHandbrake = true;
	MaxSteerAngle = 0.f;
	MaxHandBrakeTorque = 6300.f;
	MaxBrakeTorque = 2350.f;
	FrictionForceMultiplier = 1.66f;
	SideSlipModifier = .84f;
}

AGornMuscleCar::AGornMuscleCar()
{
	ConfigureRig(TEXT("GornMuscleCar"), UMuscleFrontWheel::StaticClass(), UMuscleRearWheel::StaticClass(),
		{13.4,-44,91.65}, -20, TEXT("Front"), TEXT("Rear"));
	SetEngineLoops(TEXT("/Game/Vehicles/Audio/SW_V8Idle"), TEXT("/Game/Vehicles/Audio/SW_V8Pull"));
	DrivingFX = CreateDefaultSubobject<UDrivingFXComponent>(TEXT("DrivingFX"));
	DrivingFX->ContactSize = FVector2D(560,260);
	DrivingFX->Exhaust = FVector(-254,57,30);
	auto* Drive = GetChaosVehicleMovement().Get();
	Drive->Mass = 1750.f;
	Drive->ChassisHeight = 144.f;
	Drive->ChassisWidth = 200.f;
	Drive->bEnableCenterOfMassOverride = true;
	Drive->CenterOfMassOverride = FVector(10,0,54);
	Drive->DifferentialSetup.DifferentialType = EVehicleDifferential::RearWheelDrive;
	auto& V8 = Drive->EngineSetup;
	V8.MaxTorque = 400.f;
	V8.MaxRPM = 5600.f;
	V8.EngineIdleRPM = 740.f;
	auto* Torque = V8.TorqueCurve.GetRichCurve();
	Torque->Reset();
	Torque->AddKey(0,.61f);
	Torque->AddKey(1400,.89f);
	Torque->AddKey(2950,1.f);
	Torque->AddKey(4800,.92f);
	Torque->AddKey(5600,.74f);

	auto& Gearbox = Drive->TransmissionSetup;
	Gearbox.bUseAutomaticGears = true;
	Gearbox.bUseAutoReverse = true;
	Gearbox.FinalRatio = 3.73f;
	Gearbox.ForwardGearRatios = {3.08f, 2.06f, 1.36f, 1.f};
	Gearbox.ReverseGearRatios = {3.1f};
	Gearbox.ChangeUpRPM = 4950.f;
	Gearbox.ChangeDownRPM = 1650.f;
	Gearbox.GearChangeTime = .32f;
	auto* Steering = Drive->SteeringSetup.SteeringCurve.GetRichCurve();
	Steering->Reset();
	Steering->AddKey(0,1.f);
	Steering->AddKey(35,.53f);
	Steering->AddKey(90,.22f);

	GetFrontSpringArm()->SetRelativeLocation(FVector(-36,-44,121));
	GetFollowCamera()->SetRelativeRotation(FRotator(-9,0,0));
	GetFollowCamera()->SetFieldOfView(96.f);
	GetBackSpringArm()->SocketOffset.Z = 183.f;
	GetBackCamera()->SetRelativeRotation(FRotator(-12,0,0));
	GetHoodCamera()->SetRelativeLocation(FVector(101,0,116));
}
