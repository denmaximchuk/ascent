#include "RigVehicle.h"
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

void ARigVehicle::ConfigureRig(FString Model, UClass* Front, UClass* Rear, FVector Column, float Pitch,
	const TCHAR* FrontMesh, const TCHAR* RearMesh)
{
	const FString Folder = TEXT("/Game/Vehicles/") + Model + TEXT("/Meshes/");
	ConstructorHelpers::FObjectFinder<USkeletalMesh> Skeleton(*(Folder + TEXT("SKM_") + Model));
	const FString Prefix = Folder + TEXT("SM_") + Model + TEXT("_");
	GetMesh()->SetSkeletalMesh(Skeleton.Object);
	GetMesh()->SetVisibility(false, false);
	GetMesh()->SetCastShadow(false);
	GetMesh()->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;

	auto Part = [this, &Prefix](FName Name, const TCHAR* PartName, FName Socket = NAME_None)
	{
		auto* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetupAttachment(GetMesh(), Socket);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetCanEverAffectNavigation(false);
		ConstructorHelpers::FObjectFinder<UStaticMesh> Asset(*(Prefix + PartName));
		Component->SetStaticMesh(Asset.Object);
		return Component;
	};
	Part(TEXT("Body"), TEXT("Body"));
	Part(TEXT("Glass"), TEXT("Glass"))->SetCastShadow(false);
	SteeringWheel = Part(TEXT("SteeringWheel"), TEXT("Steering"));
	ColumnPitch = Pitch;
	SteeringWheel->SetRelativeLocationAndRotation(Column, FRotator(Pitch,0,0));
	auto* Drive = GetChaosVehicleMovement().Get();
	Drive->WheelSetups.SetNum(4);
	for (int32 I = 0; I < 4; ++I)
	{
		Drive->WheelSetups[I].WheelClass = I < 2 ? Front : Rear;
		Drive->WheelSetups[I].BoneName = Hubs[I];
		Drive->WheelSetups[I].AdditionalOffset = FVector::ZeroVector;
		Rims.Add(Part(*FString::Printf(TEXT("Wheel%d"), I), I < 2 ? FrontMesh : RearMesh, Hubs[I]));
	}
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

}

void ARigVehicle::Tick(float DeltaSeconds)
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
	SteeringWheel->SetRelativeRotation(FRotator(ColumnPitch,0,Wheels[0]->GetSteerAngle()*6.f));
}

#if WITH_EDITOR
UPhysicsAsset* ARigVehicle::CreateChassis(USkeletalMesh* RigAsset)
{
	if (!RigAsset) return nullptr;
	const FString Model = RigAsset->GetName().RightChop(4);
	const FString Folder = FPackageName::GetLongPackagePath(RigAsset->GetOutermost()->GetName()) + TEXT("/");
	const auto& Ref = RigAsset->GetRefSkeleton();
	for (FName Hub : Hubs)
	{
		const int32 Index = Ref.FindBoneIndex(Hub);
		if (Index == INDEX_NONE) return nullptr;
		UE_LOG(LogTemp, Display, TEXT("Rig hub %s %s"), *Hub.ToString(), *Ref.GetRefBonePose()[Index].ToString());
	}
	if (!RigAsset->GetSkeleton())
	{
		auto* SkeletonPackage = CreatePackage(*(Folder + TEXT("SK_") + Model));
		auto* SkeletonAsset = NewObject<USkeleton>(SkeletonPackage, FName(*(TEXT("SK_") + Model)), RF_Public | RF_Standalone | RF_Transactional);
		if (!SkeletonAsset->MergeAllBonesToBoneTree(RigAsset, false)) return nullptr;
		RigAsset->SetSkeleton(SkeletonAsset);
		SkeletonAsset->SetPreviewMesh(RigAsset);
		SkeletonAsset->MarkPackageDirty();
		RigAsset->MarkPackageDirty();
	}
	if (RigAsset->GetPhysicsAsset()) return RigAsset->GetPhysicsAsset();
	auto* Package = CreatePackage(*(Folder + TEXT("PA_") + Model));
	auto* Asset = NewObject<UPhysicsAsset>(Package, FName(*(TEXT("PA_") + Model)), RF_Public | RF_Standalone | RF_Transactional);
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
	if (Model == TEXT("GornMuscleCar"))
	{
		Box({0,0,61},{490,194,75});
		Box({-23,0,117},{177,157,45});
	}
	else
	{
		Box({-4,0,70},{482,194,88});
		Box({-69,0,145},{297,166,63});
	}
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
