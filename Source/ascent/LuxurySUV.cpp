#include "LuxurySUV.h"
#include "Animation/Skeleton.h"
#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
const FName Hubs[] = { TEXT("Phys_Wheel_FL"), TEXT("Phys_Wheel_FR"), TEXT("Phys_Wheel_BL"), TEXT("Phys_Wheel_BR") };
}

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
	static ConstructorHelpers::FObjectFinder<USkeletalMesh> Skeleton(TEXT("/Game/Vehicles/LuxurySUV/Meshes/SKM_LuxurySUV"));
	GetMesh()->SetSkeletalMesh(Skeleton.Object);
	GetMesh()->SetVisibility(false, false);
	GetMesh()->SetCastShadow(false);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	auto Part = [this](FName Name, const TCHAR* Model, FName Socket = NAME_None)
	{
		auto* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetupAttachment(GetMesh(), Socket);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		ConstructorHelpers::FObjectFinder<UStaticMesh> Asset(*(FString(TEXT("/Game/Vehicles/LuxurySUV/Meshes/SM_LuxurySUV_")) + Model));
		Component->SetStaticMesh(Asset.Object);
		return Component;
	};
	Part(TEXT("Body"), TEXT("Body"));
	Part(TEXT("Glass"), TEXT("Glass"))->SetCastShadow(false);
	SteeringWheel = Part(TEXT("SteeringWheel"), TEXT("Steering"));
	SteeringWheel->SetRelativeLocationAndRotation(FVector(34,-41,93), FRotator(-22,0,0));

	auto* Drive = GetChaosVehicleMovement().Get();
	Drive->Mass = 2300.f;
	Drive->ChassisHeight = 185.f;
	Drive->ChassisWidth = 199.f;
	Drive->bEnableCenterOfMassOverride = true;
	Drive->CenterOfMassOverride = FVector(0,0,65);
	Drive->WheelSetups.SetNum(4);
	for (int32 I = 0; I < 4; ++I)
	{
		Drive->WheelSetups[I].WheelClass = I < 2 ? USUVFrontWheel::StaticClass() : USUVRearWheel::StaticClass();
		Drive->WheelSetups[I].BoneName = Hubs[I];
		Drive->WheelSetups[I].AdditionalOffset = FVector::ZeroVector;
		Rims.Add(Part(*FString::Printf(TEXT("Wheel%d"), I), TEXT("Wheel"), Hubs[I]));
	}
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

	auto Action = [](const TCHAR* Name)
	{
		ConstructorHelpers::FObjectFinder<UInputAction> Finder(*(FString(TEXT("/Game/VehicleTemplate/Input/Actions/IA_")) + Name));
		return Finder.Object;
	};
	SteeringAction = Action(TEXT("Steering"));
	ThrottleAction = Action(TEXT("Throttle"));
	BrakeAction = Action(TEXT("Brake"));
	HandbrakeAction = Action(TEXT("Handbrake"));
	LookAroundAction = Action(TEXT("LookAround"));
	ResetVehicleAction = Action(TEXT("Reset"));
	ToggleCameraAction = Action(TEXT("ToggleCamera"));

	GetFrontSpringArm()->SetRelativeLocation(FVector(-26,-41,143));
	GetFollowCamera()->SetRelativeRotation(FRotator(-10,0,0));
	GetFollowCamera()->SetFieldOfView(94.f);
	GetBackSpringArm()->SocketOffset.Z = 235.f;
	GetBackCamera()->SetRelativeRotation(FRotator(-14,0,0));
	GetHoodCamera()->SetRelativeLocation(FVector(113,0,141));
}

void ALuxurySUV::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const auto& Wheels = GetChaosVehicleMovement()->Wheels;
	if (Wheels.Num() != 4 || Rims.Num() != 4) return;

	for (int32 I = 0; I < 4; ++I)
	{
		const auto* Wheel = Wheels[I].Get();
		const FQuat Turn = FRotator(Wheel->GetRotationAngle(), Wheel->GetSteerAngle(), 0).Quaternion();
		const FQuat Side = (I % 2) ? FQuat(FVector::UpVector, PI) : FQuat::Identity;
		Rims[I]->SetRelativeLocationAndRotation(FVector(0,0,Wheel->GetSuspensionOffset()), Turn * Side);
	}
	SteeringWheel->SetRelativeRotation(FRotator(-22,0,Wheels[0]->GetSteerAngle()*6.f));
}

#if WITH_EDITOR
UPhysicsAsset* ALuxurySUV::CreateChassis(USkeletalMesh* RigAsset)
{
	if (!RigAsset) return nullptr;
	const auto& Ref = RigAsset->GetRefSkeleton();
	for (FName Hub : Hubs)
	{
		const int32 Index = Ref.FindBoneIndex(Hub);
		if (Index == INDEX_NONE) return nullptr;
		UE_LOG(LogTemp, Display, TEXT("SUV hub %s %s"), *Hub.ToString(), *Ref.GetRefBonePose()[Index].ToString());
	}
	if (!RigAsset->GetSkeleton())
	{
		auto* SkeletonPackage = CreatePackage(TEXT("/Game/Vehicles/LuxurySUV/Meshes/SK_LuxurySUV"));
		auto* SkeletonAsset = NewObject<USkeleton>(SkeletonPackage, TEXT("SK_LuxurySUV"), RF_Public | RF_Standalone | RF_Transactional);
		if (!SkeletonAsset->MergeAllBonesToBoneTree(RigAsset, false)) return nullptr;
		RigAsset->SetSkeleton(SkeletonAsset);
		SkeletonAsset->SetPreviewMesh(RigAsset);
		SkeletonAsset->MarkPackageDirty();
		RigAsset->MarkPackageDirty();
	}
	if (RigAsset->GetPhysicsAsset()) return RigAsset->GetPhysicsAsset();
	auto* Package = CreatePackage(TEXT("/Game/Vehicles/LuxurySUV/Meshes/PA_LuxurySUV"));
	auto* Asset = NewObject<UPhysicsAsset>(Package, TEXT("PA_LuxurySUV"), RF_Public | RF_Standalone | RF_Transactional);
	auto* Body = NewObject<USkeletalBodySetup>(Asset, NAME_None, RF_Transactional);
	Body->BoneName = Ref.GetBoneName(0);
	Body->PhysicsType = PhysType_Default;
	Body->CollisionTraceFlag = CTF_UseSimpleAsComplex;
	auto Box = [Body](FVector Center, FVector Size)
	{
		FKBoxElem Shape(Size.X, Size.Y, Size.Z);
		Shape.Center = Center;
		Body->AggGeom.BoxElems.Add(Shape);
	};
	Box({-4,0,70},{482,194,88});
	Box({-69,0,145},{297,166,63});
	Asset->SkeletalBodySetups.Add(Body);
	Asset->UpdateBodySetupIndexMap();
	Asset->UpdateBoundsBodiesArray();
	Asset->SetPreviewMesh(RigAsset);
	RigAsset->SetPhysicsAsset(Asset);
	RigAsset->MarkPackageDirty();
	Asset->MarkPackageDirty();
	return Asset;
}
#endif
