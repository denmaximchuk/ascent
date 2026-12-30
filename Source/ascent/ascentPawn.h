// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "WheeledVehiclePawn.h"
#include "ascentPawn.generated.h"

class UCameraComponent;
class UAudioComponent;
class USpringArmComponent;
class USpotLightComponent;
class UInputAction;
class UInputMappingContext;
class UChaosWheeledVehicleMovementComponent;
struct FInputActionValue;

UENUM(BlueprintType)
enum class EAscentEngineState : uint8 { Off, Starting, Running };

/**
 *  Vehicle Pawn class
 *  Handles common functionality for all vehicle types,
 *  including input handling and camera management.
 *  
 *  Specific vehicle configurations are handled in subclasses.
 */
UCLASS(abstract)
class AascentPawn : public AWheeledVehiclePawn
{
	GENERATED_BODY()

	/** Spring Arm for the front camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* FrontSpringArm;

	/** Front Camera component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FrontCamera;

	/** Spring Arm for the back camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* BackSpringArm;

	/** Back Camera component */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category ="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* BackCamera;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta=(AllowPrivateAccess="true"))
	TObjectPtr<UCameraComponent> HoodCamera;

	UPROPERTY(EditDefaultsOnly, Category="Vehicle Cameras|Driver", meta=(ClampMin="0", ClampMax="175", Units="deg"))
	float MaxHeadYaw = 110.f;

	UPROPERTY(EditDefaultsOnly, Category="Vehicle Cameras|Driver", meta=(ClampMin="0", ClampMax="85", Units="deg"))
	float MaxLookUp = 45.f;

	UPROPERTY(EditDefaultsOnly, Category="Vehicle Cameras|Driver", meta=(ClampMin="0", ClampMax="85", Units="deg"))
	float MaxLookDown = 60.f;

	UPROPERTY(EditDefaultsOnly, Category="Vehicle Cameras", meta=(ClampMin="0"))
	float LookSensitivity = 0.18f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UCameraComponent>> CameraCycle;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> CameraContext;

	int32 CameraIndex = 0;
	FRotator DriverForward = FRotator::ZeroRotator;
	FRotator ChaseForward = FRotator::ZeroRotator;
	FRotator HeadOffset = FRotator::ZeroRotator;
	float ChaseYaw = 0.f;

	void CenterView();
	void LookVertical(const FInputActionValue& Value);

	UPROPERTY(EditDefaultsOnly, Category="Ignition", meta=(ClampMin="0.1", Units="s"))
	float StartDuration = 1.f;

	UPROPERTY(VisibleAnywhere, Category="Vehicle Audio")
	TObjectPtr<UAudioComponent> Starter;
	UPROPERTY(VisibleAnywhere, Category="Vehicle Audio")
	TObjectPtr<UAudioComponent> Ignition;
	UPROPERTY(VisibleAnywhere, Category="Vehicle Audio")
	TObjectPtr<UAudioComponent> Idle;
	UPROPERTY(VisibleAnywhere, Category="Vehicle Audio")
	TObjectPtr<UAudioComponent> Pull;
	UPROPERTY(VisibleAnywhere, Category="Vehicle Audio")
	TObjectPtr<UAudioComponent> Shutdown;
	UPROPERTY(VisibleAnywhere, Category="Vehicle Audio")
	TObjectPtr<UAudioComponent> Tyres;

	FTimerHandle StartTimer;
	EAscentEngineState EngineState = EAscentEngineState::Off;
	bool bReverseOnBrake = false;
	int32 AudioView = INDEX_NONE;
	void ToggleIgnition();
	void FinishStart();
	void SetEngineRunning(bool bRunning);
	void CreateVehicleAudio();
	int32 LastDriveGear = 0;
	float ShiftTimeLeft = 0.f;
	float ShiftPitch = 1.f;
	void UpdateVehicleAudio(float DeltaSeconds = 0.f);

	/** Cast pointer to the Chaos Vehicle movement component */
	TObjectPtr<UChaosWheeledVehicleMovementComponent> ChaosVehicleMovement;

	UPROPERTY(VisibleAnywhere, Category="Vehicle Lights")
	TArray<TObjectPtr<USpotLightComponent>> Headlights;
	void ToggleHeadlights();

protected:
	virtual void SetLensGlow(bool bOn) {}
	void SetEngineLoops(const TCHAR* IdleAsset, const TCHAR* PullAsset);
	UCameraComponent* GetHoodCamera() const { return HoodCamera; }
	virtual void ActivateView(int32 Index);

	/** Steering Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* SteeringAction;

	/** Throttle Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ThrottleAction;

	/** Brake Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* BrakeAction;

	/** Handbrake Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* HandbrakeAction;

	/** Look Around Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAroundAction;

	/** Toggle Camera Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ToggleCameraAction;

	/** Reset Vehicle Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* ResetVehicleAction;

	/** Keeps track of whether the car is flipped. If this is true for two flip checks, resets the vehicle automatically */
	bool bPreviousFlipCheck = false;

	/** Time between automatic flip checks */
	UPROPERTY(EditAnywhere, Category="Flip Check", meta = (Units = "s"))
	float FlipCheckTime = 3.0f;

	/** Minimum dot product value for the vehicle's up direction that we still consider upright */
	UPROPERTY(EditAnywhere, Category="Flip Check")
	float FlipCheckMinDot = -0.2f;

	/** Flip check timer */
	FTimerHandle FlipCheckTimer;

public:
	AascentPawn();

	UFUNCTION(BlueprintPure, Category="Ignition")
	EAscentEngineState GetEngineState() const { return EngineState; }

	UFUNCTION(BlueprintPure, Category="Ignition")
	float GetEngineRPM() const;

	// Begin Pawn interface

	virtual void SetupPlayerInputComponent(UInputComponent* InputComponent) override;
	virtual void UnPossessed() override;

	// End Pawn interface

	// Begin Actor interface

	/** Initialization */
	virtual void BeginPlay() override;

	/** Cleanup */
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

	/** Update */
	virtual void Tick(float Delta) override;

	// End Actor interface

protected:

	/** Handles steering input */
	void Steering(const FInputActionValue& Value);

	/** Handles throttle input */
	void Throttle(const FInputActionValue& Value);

	/** Handles brake input */
	void Brake(const FInputActionValue& Value);

	/** Handles brake start/stop inputs */
	void StartBrake(const FInputActionValue& Value);
	void StopBrake(const FInputActionValue& Value);

	/** Handles handbrake start/stop inputs */
	void StartHandbrake(const FInputActionValue& Value);
	void StopHandbrake(const FInputActionValue& Value);

	/** Handles look around input */
	void LookAround(const FInputActionValue& Value);

	/** Handles toggle camera input */
	void ToggleCamera(const FInputActionValue& Value);

	/** Handles reset vehicle input */
	void ResetVehicle(const FInputActionValue& Value);

public:

	/** Handle steering input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoSteering(float SteeringValue);

	/** Handle throttle input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoThrottle(float ThrottleValue);

	/** Handle brake input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoBrake(float BrakeValue);

	/** Handle brake start input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoBrakeStart();

	/** Handle brake stop input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoBrakeStop();

	/** Handle handbrake start input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoHandbrakeStart();

	/** Handle handbrake stop input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoHandbrakeStop();

	/** Handle look input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoLookAround(float YawDelta);

	/** Handle toggle camera input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoToggleCamera();

	/** Handle reset vehicle input by input actions or mobile interface */
	UFUNCTION(BlueprintCallable, Category="Input")
	void DoResetVehicle();

protected:

	/** Called when the brake lights are turned on or off */
	UFUNCTION(BlueprintImplementableEvent, Category="Vehicle")
	void BrakeLights(bool bBraking);

	/** Checks if the car is flipped upside down and automatically resets it */
	UFUNCTION()
	void FlippedCheck();

public:
	/** Returns the front spring arm subobject */
	FORCEINLINE USpringArmComponent* GetFrontSpringArm() const { return FrontSpringArm; }
	/** Returns the front camera subobject */
	FORCEINLINE UCameraComponent* GetFollowCamera() const { return FrontCamera; }
	/** Returns the back spring arm subobject */
	FORCEINLINE USpringArmComponent* GetBackSpringArm() const { return BackSpringArm; }
	/** Returns the back camera subobject */
	FORCEINLINE UCameraComponent* GetBackCamera() const { return BackCamera; }
	bool HasHeadlightsOn() const;
	/** Returns the cast Chaos Vehicle Movement subobject */
	FORCEINLINE const TObjectPtr<UChaosWheeledVehicleMovementComponent>& GetChaosVehicleMovement() const { return ChaosVehicleMovement; }
};
