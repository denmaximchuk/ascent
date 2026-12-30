#include "GornMuscleCar.h"
#include "DrivingFXComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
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
	MaxSteerAngle = 49.f;
	MaxBrakeTorque = 4800.f;
	bABSEnabled = true;
	FrictionForceMultiplier = 1.95f;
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
	MaxBrakeTorque = 3400.f;
	FrictionForceMultiplier = 1.94f;
	SideSlipModifier = .84f;
}

AGornMuscleCar::AGornMuscleCar()
{
	ConfigureRig(TEXT("GornMuscleCar"), UMuscleFrontWheel::StaticClass(), UMuscleRearWheel::StaticClass(),
		{13.4,-44,91.65}, -20, TEXT("Front"), TEXT("Rear"));
	SetEngineLoops(TEXT("/Game/Vehicles/Audio/SW_V8Idle"), TEXT("/Game/Vehicles/Audio/SW_V8Pull"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Lens(TEXT("/Game/Gorn/Materials/M_Lamp"));
	LitLens=Lens.Object;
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
	Steering->AddKey(15, 1.f);
	Steering->AddKey(35, .76f);
	Steering->AddKey(90, .32f);
	Drive->SteeringInputRate.RiseRate = 10.f;
	Drive->SteeringInputRate.FallRate = 14.f;
	Drive->BrakeInputRate.RiseRate = 12.f;
	Drive->BrakeInputRate.FallRate = 15.f;

	GetFrontSpringArm()->SetRelativeLocation(FVector(-36,-44,121));
	GetFollowCamera()->SetRelativeRotation(FRotator(-9,0,0));
	GetFollowCamera()->SetFieldOfView(96.f);
	GetBackSpringArm()->SocketOffset.Z = 183.f;
	GetBackCamera()->SetRelativeRotation(FRotator(-12,0,0));
	GetHoodCamera()->SetRelativeLocation(FVector(101,0,116));
}

void AGornMuscleCar::SetLensGlow(bool bOn)
{
	TInlineComponentArray<UStaticMeshComponent*> Parts(this);
	for (auto* Part : Parts)
	{
		const int32 Slot=Part->GetMaterialIndex(TEXT("Lamp"));
		if (Slot!=INDEX_NONE && Part->GetStaticMesh())
			Part->SetMaterial(Slot,bOn ? LitLens.Get() : Part->GetStaticMesh()->GetMaterial(Slot));
	}
}

void AGornMuscleCar::SetDriftGrip(float Blend)
{
	if (DriftBlend == Blend) return;
	DriftBlend = Blend;
	auto* Drive = GetChaosVehicleMovement().Get();
	for (int32 Index : {2, 3})
	{
		const float Grip = Drive->Wheels[Index]->FrictionForceMultiplier;
		Drive->SetWheelFrictionMultiplier(Index, Grip * (1.f - .58f * Blend));
	}
}

void AGornMuscleCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	auto* Drive = GetChaosVehicleMovement().Get();
	if (!Drive || Drive->Wheels.Num() != 4 || !GetMesh()->IsSimulatingPhysics()) return;

	const FVector Local = GetActorTransform().InverseTransformVectorNoScale(GetVelocity());
	const bool Grounded = Drive->GetWheelState(0).bInContact && Drive->GetWheelState(1).bInContact
		&& Drive->GetWheelState(2).bInContact && Drive->GetWheelState(3).bInContact;
	if (!Grounded || !IsPlayerControlled() || Local.X < 100.)
	{
		SetDriftGrip(0.f);
		DriftSteer = 0.f;
		DriftSide = 0.f;
		HandbrakeWindow = 0.f;
		bHandbrakeSlide = false;
		HardTurnTime = 0.f;
		return;
	}

	// Additional service braking tapers near rest so automatic reverse remains available.
	const float Brake = FMath::Clamp(Drive->GetBrakeInput(), 0.f, 1.f);
	if (Brake > 0.f && !Drive->GetHandbrakeInput())
	{
		GetMesh()->AddForce(-GetActorForwardVector() * FMath::Min(710.f * Brake, float(Local.X) * 3.f), NAME_None, true);
	}

	const float Steer = Drive->GetSteeringInput();
	const float Gas = Drive->GetThrottleInput();
	const float Speed = Local.Size2D(); // cm/s along the road, including sideways motion
	const float Slip = FMath::Atan2(-Local.Y, Local.X);
	const FVector Up = GetActorUpVector();
	const float YawRate = FVector::DotProduct(GetMesh()->GetPhysicsAngularVelocityInRadians(), Up);

	UpdateDrift(DeltaSeconds, Speed, Steer, Gas, Brake);
	const float Turn = FMath::SmoothStep(250.f, 850.f, Speed);
	const float PathSteer = FMath::Lerp(Steer,DriftSteer,DriftBlend*Gas);
	const float TurnRate = PathSteer * FMath::Clamp(1550.f / Speed, .52f, 1.65f);
	const float GripAssist = 5.f * (TurnRate - YawRate) - 6.f * Slip;
	const float TargetSlip = DriftSteer * (.38f + .27f * Gas) * (bHandbrakeSlide ? .84f : 1.f);
	const float DriftAssist = 24.f * (TargetSlip - Slip) + 6.f * (TurnRate - YawRate);
	const float Assist = FMath::Lerp(GripAssist, DriftAssist, DriftBlend);
	GetMesh()->AddTorqueInRadians(Up * FMath::Clamp(Assist, -15.f, 15.f) * Turn, NAME_None, true);

	// Bend the trajectory as well as turning the body. Apply thrust only under power.
	const FVector Travel = GetActorTransform().TransformVectorNoScale(FVector(Local.X, Local.Y, 0) / Speed);
	const FVector Across = FVector::CrossProduct(Up, Travel);
	const float Cornering = PathSteer * Turn * FMath::Lerp(820.f, 1000.f, DriftBlend);
	const float Thrust = Drive->GetHandbrakeInput() ? 0.f :
		490.f * Gas * DriftBlend * (1.f - FMath::SmoothStep(2100.f, 3300.f, Speed));
	GetMesh()->AddForce(Across * Cornering + Travel * Thrust, NAME_None, true);
}

void AGornMuscleCar::UpdateDrift(float DeltaSeconds, float Speed, float Steer, float Gas, float Brake)
{
	// The handbrake can precede steering. Power oversteer requires a deliberate, sustained turn.
	const float Lock = FMath::Abs(Steer);
	const bool CanSlide = Speed > 600.f && Brake < .1f && GetEngineState() == EAscentEngineState::Running;
	HandbrakeWindow = FMath::Max(0.f, HandbrakeWindow - DeltaSeconds);
	if (CanSlide && GetChaosVehicleMovement()->GetHandbrakeInput())
	{
		HandbrakeWindow = .34f;
		bHandbrakeSlide = true;
	}
	else if (HandbrakeWindow == 0.f && DriftBlend == 0.f) bHandbrakeSlide = false;
	if (Steer*HardTurnTime<0.f) HardTurnTime=0.f;
	HardTurnTime = CanSlide && Speed > 2640.f && Lock > .95f && Gas > .5f && DriftBlend==0.f
		? HardTurnTime + FMath::Sign(Steer)*DeltaSeconds : 0.f;
	const bool Enter = (HandbrakeWindow > 0.f && Lock > .12f) || FMath::Abs(HardTurnTime)>=.46f;
	if (Enter && DriftSide==0.f) DriftSide=FMath::Sign(Steer);
	const bool Sustain = DriftBlend > 0.f && Gas > .18f && DriftSide!=0.f;
	const float TargetBlend = CanSlide && (Enter || Sustain) ? FMath::SmoothStep(600.f, 990.f, Speed) : 0.f;
	const float GripRate = TargetBlend > DriftBlend ? 8.f : 2.8f;
	SetDriftGrip(FMath::FInterpConstantTo(DriftBlend, TargetBlend, DeltaSeconds, GripRate));

	// Keep the signed arc until grip returns. Countersteer opens the radius without reversing the slide.
	if (DriftBlend==0.f) DriftSide=0.f;
	const float Target = DriftSide * (.76f + .24f*Steer*DriftSide);
	DriftSteer = DriftBlend > 0.f ? FMath::FInterpConstantTo(DriftSteer,Target,DeltaSeconds,4.8f) : 0.f;
}
