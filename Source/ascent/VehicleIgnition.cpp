#include "ascentPawn.h"
#include "AscentSettings.h"
#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

void AascentPawn::CreateVehicleAudio()
{
	// Each inherited component exposes its Sound and attenuation on the vehicle Blueprint.
	auto Voice = [this](const TCHAR* Name)
	{
		auto* Audio = CreateDefaultSubobject<UAudioComponent>(Name);
		Audio->SetupAttachment(GetMesh());
		Audio->SetRelativeLocation(FVector(110, 0, 65));
		Audio->bAutoActivate = false;
		Audio->bOverrideAttenuation = true;
		Audio->AttenuationOverrides.bSpatialize = true;
		Audio->AttenuationOverrides.AttenuationShapeExtents.X = 450.f;
		Audio->AttenuationOverrides.FalloffDistance = 4000.f;
		ConstructorHelpers::FObjectFinder<USoundWave> Wave(*(FString(TEXT("/Game/Vehicles/Audio/SW_")) + Name));
		Audio->SetSound(Wave.Object);
		return Audio;
	};
	Starter = Voice(TEXT("Starter"));
	Ignition = Voice(TEXT("Catch"));
	Idle = Voice(TEXT("Idle"));
	Pull = Voice(TEXT("Pull"));
	Shutdown = Voice(TEXT("Stop"));
	Tyres = Voice(TEXT("Tyres"));
	Tyres->SetRelativeLocation(FVector(0, 0, 25));
}

float AascentPawn::GetEngineRPM() const
{
	return EngineState == EAscentEngineState::Running ? ChaosVehicleMovement->GetEngineRotationSpeed() : 0.f;
}

void AascentPawn::SetEngineRunning(bool bRunning)
{
	EngineState = bRunning ? EAscentEngineState::Running : EAscentEngineState::Off;
	// Without this switch Chaos converts S into reverse throttle near zero speed.
	ChaosVehicleMovement->bReverseAsBrake = bRunning && bReverseOnBrake;
	ChaosVehicleMovement->SetMaxEngineTorque(bRunning ? ChaosVehicleMovement->EngineSetup.MaxTorque : 0.f);
	if (!bRunning)
	{
		LastDriveGear = 0;
		ShiftTimeLeft = 0.f;
		ChaosVehicleMovement->SetThrottleInput(0.f);
		ChaosVehicleMovement->SetTargetGear(0, true);
	}
}

void AascentPawn::ToggleIgnition()
{
	if (!IsPlayerControlled() || EngineState == EAscentEngineState::Starting) return;
	if (EngineState == EAscentEngineState::Running)
	{
		SetEngineRunning(false);
		Ignition->Stop();
		Idle->FadeOut(.12f, 0.f);
		Pull->FadeOut(.12f, 0.f);
		Shutdown->Play();
		return;
	}

	Shutdown->Stop();
	EngineState = EAscentEngineState::Starting;
	const float Delay = FMath::Max(StartDuration, .1f);
	Starter->SetPitchMultiplier(FMath::Clamp(1.f / Delay, .5f, 2.f));
	Starter->Play();
	GetWorldTimerManager().SetTimer(StartTimer, this, &AascentPawn::FinishStart, Delay);
}

void AascentPawn::FinishStart()
{
	Starter->Stop();
	SetEngineRunning(true);
	Ignition->Play();
	UpdateVehicleAudio();
	Idle->Play();
	Pull->Play();
}

void AascentPawn::UpdateVehicleAudio(float DeltaSeconds)
{
	const int32 View = IsPlayerControlled() ? CameraIndex : INDEX_NONE;
	const bool bCabin = View == 0;
	const float Gain = UAscentSettings::SoundScale(true) * (bCabin ? .46f : View == 2 ? .86f : .68f);
	if (View != AudioView || Starter->VolumeMultiplier != Gain)
	{
		AudioView = View;
		for (auto* Audio : {Starter.Get(), Ignition.Get(), Shutdown.Get(), Idle.Get(), Pull.Get(), Tyres.Get()})
		{
			Audio->SetLowPassFilterEnabled(bCabin);
			Audio->SetLowPassFilterFrequency(bCabin ? 1350.f : 20000.f);
		}
		Starter->SetVolumeMultiplier(Gain);
		Ignition->SetVolumeMultiplier(Gain);
		Shutdown->SetVolumeMultiplier(Gain);
	}
	if (EngineState == EAscentEngineState::Running)
	{
		const float RPM = GetEngineRPM();
		const int32 Gear = ChaosVehicleMovement->GetCurrentGear();
		// Chaos passes through neutral while shifting. Compare engaged forward gears.
		if (Gear > 0 && LastDriveGear > 0 && Gear != LastDriveGear)
		{
			ShiftPitch = Gear > LastDriveGear ? .83f : 1.12f;
			ShiftTimeLeft = .34f;
			UE_LOG(LogTemp, Verbose, TEXT("Engine audio shift %d -> %d at %.0f RPM"), LastDriveGear, Gear, RPM);
		}
		if (Gear != 0) LastDriveGear = Gear;
		ShiftTimeLeft = FMath::Max(0.f, ShiftTimeLeft - DeltaSeconds);
		const float Shift = ShiftTimeLeft / .34f;
		const float Cut = Gear == 0 && LastDriveGear > 0 ? .4f : 1.f - .58f * Shift;
		const float Blend = FMath::Clamp((RPM - 900.f) / 1100.f, 0.f, 1.f);
		const float Load = FMath::Max(ChaosVehicleMovement->GetThrottleInput(),
			ChaosVehicleMovement->GetCurrentGear() < 0 ? ChaosVehicleMovement->GetBrakeInput() : 0.f);
		Idle->SetPitchMultiplier(FMath::Clamp(RPM / 810.f, .75f, 2.f));
		// Leave headroom below the default mixer pitch ceiling even at redline.
		const float Rev = FMath::Clamp(RPM / FMath::Max(1.f, ChaosVehicleMovement->EngineSetup.MaxRPM), 0.f, 1.f);
		Pull->SetPitchMultiplier(FMath::Min(1.98f, (.47f + 1.51f * Rev) * FMath::Lerp(1.f, ShiftPitch, Shift)));
		Idle->SetVolumeMultiplier(Gain * (.52f - .5f * Blend));
		Pull->SetVolumeMultiplier(Gain * Cut * (.035f + .43f * Blend + .35f * Load));
	}
	const float Speed = FMath::Abs(ChaosVehicleMovement->GetForwardSpeed());
	bool bRolling = false;
	for (int32 Index = 0; Speed > 35.f && Index < ChaosVehicleMovement->Wheels.Num(); ++Index)
	{
		if (ChaosVehicleMovement->GetWheelState(Index).bInContact)
		{
			bRolling = true;
			break;
		}
	}
	if (bRolling)
	{
		const float Roll = FMath::Clamp(Speed / 2600.f, 0.f, 1.f);
		Tyres->SetPitchMultiplier(.65f + Roll);
		Tyres->SetVolumeMultiplier(Gain * .6f * Roll);
		if (!Tyres->IsPlaying()) Tyres->Play();
	}
	else if (Tyres->IsPlaying())
	{
		Tyres->Stop();
	}
}

void AascentPawn::SetEngineLoops(const TCHAR* IdleAsset, const TCHAR* PullAsset)
{
	ConstructorHelpers::FObjectFinder<USoundWave> IdleLoop(IdleAsset);
	ConstructorHelpers::FObjectFinder<USoundWave> PullLoop(PullAsset);
	if (IdleLoop.Succeeded()) Idle->SetSound(IdleLoop.Object);
	if (PullLoop.Succeeded()) Pull->SetSound(PullLoop.Object);
}
