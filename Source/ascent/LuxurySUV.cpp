#include "LuxurySUV.h"
#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"

USUVFrontWheel::USUVFrontWheel()
{
	AxleType = EAxleType::Front;
	WheelRadius = 39.f;
	WheelWidth = 30.f;
	WheelMass = 32.f;
	bAffectedByEngine = true;
	bAffectedBySteering = true;
	bAffectedByHandbrake = false;
	MaxSteerAngle = 35.f;
	MaxBrakeTorque = 4200.f;
	FrictionForceMultiplier = 2.f;
	SuspensionMaxRaise = 12.f;
	SuspensionMaxDrop = 12.f;
	SpringRate = 480.f;
	SpringPreload = 55.f;
	SuspensionDampingRatio = 0.65f;
}

USUVRearWheel::USUVRearWheel()
{
	AxleType = EAxleType::Rear;
	bAffectedBySteering = false;
	MaxSteerAngle = 0.f;
	bAffectedByHandbrake = true;
	MaxHandBrakeTorque = 6500.f;
}

ALuxurySUV::ALuxurySUV()
{
	ConfigureRig(TEXT("LuxurySUV"), USUVFrontWheel::StaticClass(), USUVRearWheel::StaticClass(), {34,-41,93}, -22);
	auto* Drive = GetChaosVehicleMovement().Get();
	Drive->Mass = 2300.f;
	Drive->ChassisHeight = 185.f;
	Drive->ChassisWidth = 199.f;
	Drive->bEnableCenterOfMassOverride = true;
	Drive->CenterOfMassOverride = FVector(0,0,65);
	Drive->DifferentialSetup.DifferentialType = EVehicleDifferential::AllWheelDrive;
	Drive->DifferentialSetup.FrontRearSplit = 0.5f;
	auto& Engine = Drive->EngineSetup;
	Engine.MaxTorque = 500.f;
	Engine.MaxRPM = 6500.f;
	Engine.EngineIdleRPM = 850.f;
	auto* Torque = Engine.TorqueCurve.GetRichCurve();
	Torque->Reset();
	Torque->AddKey(0, 0.6f);
	Torque->AddKey(1800, 1.f);
	Torque->AddKey(4400, 1.f);
	Torque->AddKey(6500, 0.72f);

	auto& Gearbox = Drive->TransmissionSetup;
	Gearbox.bUseAutomaticGears = true;
	Gearbox.bUseAutoReverse = true;
	Gearbox.FinalRatio = 3.55f;
	Gearbox.ForwardGearRatios = {4.2f, 2.6f, 1.8f, 1.3f, 1.f, 0.8f};
	Gearbox.ReverseGearRatios = {3.8f};
	Gearbox.ChangeUpRPM = 5700.f;
	Gearbox.ChangeDownRPM = 1800.f;
	Gearbox.GearChangeTime = 0.22f;
	auto* SteeringCurve = Drive->SteeringSetup.SteeringCurve.GetRichCurve();
	SteeringCurve->Reset();
	SteeringCurve->AddKey(0, 1.f);
	SteeringCurve->AddKey(35, 0.55f);
	SteeringCurve->AddKey(90, 0.23f);

	GetFrontSpringArm()->SetRelativeLocation(FVector(-26,-41,143));
	GetFollowCamera()->SetRelativeRotation(FRotator(-10,0,0));
	GetFollowCamera()->SetFieldOfView(94.f);
	GetBackSpringArm()->SocketOffset.Z = 235.f;
	GetBackCamera()->SetRelativeRotation(FRotator(-14,0,0));
	GetHoodCamera()->SetRelativeLocation(FVector(113,0,141));
}
