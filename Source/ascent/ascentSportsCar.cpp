// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "ascentSportsCar.h"
#include "ascentSportsWheelFront.h"
#include "ascentSportsWheelRear.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Camera/CameraComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

AascentSportsCar::AascentSportsCar()
{
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	InteriorBlock = Cube.Object;
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Trim(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
	InteriorMaterial = Trim.Object;
	// Note: for faster iteration times, the vehicle setup can be tweaked in the Blueprint instead

	// Set up the chassis
	GetChaosVehicleMovement()->ChassisHeight = 144.0f;
	GetChaosVehicleMovement()->DragCoefficient = 0.31f;

	// Set up the wheels
	GetChaosVehicleMovement()->bLegacyWheelFrictionPosition = true;
	GetChaosVehicleMovement()->WheelSetups.SetNum(4);

	GetChaosVehicleMovement()->WheelSetups[0].WheelClass = UascentSportsWheelFront::StaticClass();
	GetChaosVehicleMovement()->WheelSetups[0].BoneName = FName("Phys_Wheel_FL");
	GetChaosVehicleMovement()->WheelSetups[0].AdditionalOffset = FVector(0.0f, 0.0f, 0.0f);

	GetChaosVehicleMovement()->WheelSetups[1].WheelClass = UascentSportsWheelFront::StaticClass();
	GetChaosVehicleMovement()->WheelSetups[1].BoneName = FName("Phys_Wheel_FR");
	GetChaosVehicleMovement()->WheelSetups[1].AdditionalOffset = FVector(0.0f, 0.0f, 0.0f);

	GetChaosVehicleMovement()->WheelSetups[2].WheelClass = UascentSportsWheelRear::StaticClass();
	GetChaosVehicleMovement()->WheelSetups[2].BoneName = FName("Phys_Wheel_BL");
	GetChaosVehicleMovement()->WheelSetups[2].AdditionalOffset = FVector(0.0f, 0.0f, 0.0f);

	GetChaosVehicleMovement()->WheelSetups[3].WheelClass = UascentSportsWheelRear::StaticClass();
	GetChaosVehicleMovement()->WheelSetups[3].BoneName = FName("Phys_Wheel_BR");
	GetChaosVehicleMovement()->WheelSetups[3].AdditionalOffset = FVector(0.0f, 0.0f, 0.0f);

	// Set up the engine
	// NOTE: Check the Blueprint asset for the Torque Curve
	GetChaosVehicleMovement()->EngineSetup.MaxTorque = 750.0f;
	GetChaosVehicleMovement()->EngineSetup.MaxRPM = 7000.0f;
	GetChaosVehicleMovement()->EngineSetup.EngineIdleRPM = 900.0f;
	GetChaosVehicleMovement()->EngineSetup.EngineBrakeEffect = 0.2f;
	GetChaosVehicleMovement()->EngineSetup.EngineRevUpMOI = 5.0f;
	GetChaosVehicleMovement()->EngineSetup.EngineRevDownRate = 600.0f;

	// Set up the transmission
	GetChaosVehicleMovement()->TransmissionSetup.bUseAutomaticGears = true;
	GetChaosVehicleMovement()->TransmissionSetup.bUseAutoReverse = true;
	GetChaosVehicleMovement()->TransmissionSetup.FinalRatio = 2.81f;
	GetChaosVehicleMovement()->TransmissionSetup.ChangeUpRPM = 6000.0f;
	GetChaosVehicleMovement()->TransmissionSetup.ChangeDownRPM = 2000.0f;
	GetChaosVehicleMovement()->TransmissionSetup.GearChangeTime = 0.2f;
	GetChaosVehicleMovement()->TransmissionSetup.TransmissionEfficiency = 0.9f;

	GetChaosVehicleMovement()->TransmissionSetup.ForwardGearRatios.SetNum(5);
	GetChaosVehicleMovement()->TransmissionSetup.ForwardGearRatios[0] = 4.25f;
	GetChaosVehicleMovement()->TransmissionSetup.ForwardGearRatios[1] = 2.52f;
	GetChaosVehicleMovement()->TransmissionSetup.ForwardGearRatios[2] = 1.66f;
	GetChaosVehicleMovement()->TransmissionSetup.ForwardGearRatios[3] = 1.22f;
	GetChaosVehicleMovement()->TransmissionSetup.ForwardGearRatios[4] = 1.0f;

	GetChaosVehicleMovement()->TransmissionSetup.ReverseGearRatios.SetNum(1);
	GetChaosVehicleMovement()->TransmissionSetup.ReverseGearRatios[0] = 4.04f;

	// Set up the steering
	// NOTE: Check the Blueprint asset for the Steering Curve
	GetChaosVehicleMovement()->SteeringSetup.SteeringType = ESteeringType::Ackermann;
	GetChaosVehicleMovement()->SteeringSetup.AngleRatio = 0.7f;
}

void AascentSportsCar::BeginPlay()
{
	if (bUsePrototypeInterior && InteriorBlock && InteriorMaterial)
	{
		InteriorRoot = NewObject<USceneComponent>(this);
		InteriorRoot->SetupAttachment(GetRootComponent());
		InteriorRoot->RegisterComponent();
		auto Panel = [this](FVector Center, FVector Size, FRotator Rotation, float Shade)
		{
			auto* Part = NewObject<UStaticMeshComponent>(this);
			Part->SetupAttachment(InteriorRoot);
			Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Part->SetCanEverAffectNavigation(false);
			Part->SetCastShadow(false);
			Part->SetOnlyOwnerSee(true);
			Part->SetVisibleInRayTracing(false);
			Part->SetStaticMesh(InteriorBlock);
			Part->SetRelativeTransform(FTransform(Rotation, Center, Size / 100.f));
			if (auto* Material = Part->CreateDynamicMaterialInstance(0, InteriorMaterial))
			{
				Material->SetVectorParameterValue(TEXT("Color"), FLinearColor(Shade, Shade, Shade * 1.1f));
			}
			Part->RegisterComponent();
		};
		Panel({40, 0, 47}, {64, 170, 64}, FRotator::ZeroRotator, 0.012f);
		Panel({38, 0, 81}, {68, 166, 6}, FRotator::ZeroRotator, 0.018f);
		Panel({-30, 0, 118}, {112, 146, 6}, FRotator::ZeroRotator, 0.008f);
		Panel({26, 0, 113}, {12, 142, 7}, FRotator(-15, 0, 0), 0.009f);
		Panel({-20, 0, 17}, {140, 180, 8}, FRotator::ZeroRotator, 0.006f);
		for (float Side : {-1.f, 1.f})
		{
			Panel({-12, Side * 82, 45}, {150, 8, 70}, FRotator::ZeroRotator, 0.012f);
			Panel({46, Side * 69, 98}, {65, 7, 7}, FRotator(-36, Side * 13, 0), 0.008f);
		}
	}
	Super::BeginPlay();
}

void AascentSportsCar::ActivateView(int32 Index)
{
	Super::ActivateView(Index);
	if (InteriorRoot)
	{
		InteriorRoot->SetVisibility(GetFollowCamera()->IsActive(), true);
	}
}
