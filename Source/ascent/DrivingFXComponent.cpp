#include "DrivingFXComponent.h"
#include "ascentPawn.h"
#include "GornBatch.h"
#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "PhysicalMaterials/PhysicalMaterial.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
constexpr int32 MaxStamps = 384;
TAutoConsoleVariable<float> DriveFXScale(TEXT("Ascent.DrivingFX"), 1.f, TEXT("Driving FX intensity, 0 disables."));
}

UDrivingFXComponent::UDrivingFXComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;
	ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane"));
	Tile = Plane.Object;
	ConstructorHelpers::FObjectFinder<UMaterialInterface> Tread(TEXT("/Game/Vehicles/DrivingFX/M_Tread"));
	ConstructorHelpers::FObjectFinder<UMaterialInterface> ShadeMaterial(TEXT("/Game/Vehicles/DrivingFX/M_Shadow"));
	Shadow = ShadeMaterial.Object;
	Style.Tread = Tread.Object;
	auto Brush = [](const TCHAR* Name)
	{
		ConstructorHelpers::FObjectFinder<UNiagaraSystem> System(*(FString(TEXT("/Game/Vehicles/DrivingFX/NS_")) + Name));
		return System.Object;
	};
	Style.Smoke = Brush(TEXT("Chalk"));
	Style.Drift = Brush(TEXT("Hatch"));
	Style.Acceleration = Brush(TEXT("Rush"));
	Style.Water = Brush(TEXT("Spray"));
	Style.Dust = Brush(TEXT("Silt"));
	Style.Exhaust = Brush(TEXT("Breath"));
}

void UDrivingFXComponent::BeginPlay()
{
	Super::BeginPlay();
	Tracks = NewObject<UInstancedStaticMeshComponent>(GetOwner());
	Tracks->SetStaticMesh(Tile);
	Tracks->SetMaterial(0,Style.Tread);
	Tracks->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Tracks->SetCanEverAffectNavigation(false);
	Tracks->SetCastShadow(false);
	Tracks->SetAbsolute(true,true,true);
	Tracks->SetNumCustomDataFloats(2);
	Tracks->RegisterComponent();
	Tracks->SetTranslucentSortPriority(-1);
	if (ContactSize.X > 0 && ContactSize.Y > 0)
	{
		Shade = NewObject<UStaticMeshComponent>(GetOwner());
		Shade->SetStaticMesh(Tile);
		Shade->SetMaterial(0,Shadow);
		Shade->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Shade->SetCanEverAffectNavigation(false);
		Shade->SetCastShadow(false);
		Shade->SetAbsolute(true,true,true);
		Shade->SetTranslucentSortPriority(-2);
		Shade->RegisterComponent();
	}

	// Decorative pools and soil in District01 have no separate collision.
	for (TActorIterator<AGornBatch> It(GetWorld()); It; ++It)
	{
		const auto* Batch = It->Instances.Get();
		const FName Surface = GetFNameSafe(Batch->GetMaterial(0));
		const bool bPool = Surface == TEXT("M_Puddle");
		if (!bPool && Surface != TEXT("M_Soil") && Surface != TEXT("M_Grass")) continue;
		for (int32 I=0; I<Batch->GetInstanceCount(); ++I)
		{
			FTransform T;
			if (!Batch->GetInstanceTransform(I,T,true)) continue;
			if (T.GetScale3D().Z <= 1.1) Patches.Add({T,bPool});
		}
	}
}

void UDrivingFXComponent::Emit(UNiagaraSystem* System, FVector Position, float& Budget, float Amount)
{
	if (!System || Amount <= 0) return;
	Budget += Amount;
	if (Budget < 1.f) return;
	Budget = FMath::Frac(Budget);
	if (UNiagaraFunctionLibrary::SpawnSystemAtLocation(this,System,Position,FRotator::ZeroRotator,
		FVector::OneVector,true,true,ENCPoolMethod::AutoRelease))
	{
#if WITH_DEV_AUTOMATION_TESTS
		++Bursts.FindOrAdd(System->GetFName());
#endif
	}
}

void UDrivingFXComponent::Stamp(FContact& Contact, FVector Point, float Width, float Force)
{
	const FVector Delta = Point - Contact.Last;
	const double Length = Delta.Size();
	if (Contact.bLinked && Length < 20) return;
	if (Contact.bLinked && Length < 260)
	{
		// Align the complete segment between two actual wheel contacts, including road grade.
		FTransform T(Delta.Rotation(), Point - Delta*.5 + FVector(0,0,2.4),
			FVector((Length+3)*.01,Width*.01,1));
		if (Cursor >= Tracks->GetInstanceCount()) Tracks->AddInstance(T,true);
		else Tracks->UpdateInstanceTransform(Cursor,T,true,false,true);
		Expiry = GetWorld()->GetTimeSeconds()+TrackLife;
		Tracks->SetCustomDataValue(Cursor,0,Expiry,false);
		Tracks->SetCustomDataValue(Cursor,1,Force,true);
		Cursor = (Cursor+1)%MaxStamps;
	}
	Contact.Last = Point;
	Contact.bLinked = true;
}

#if WITH_DEV_AUTOMATION_TESTS
int32 UDrivingFXComponent::TrackCount() const { return Tracks ? Tracks->GetInstanceCount() : 0; }
#endif

void UDrivingFXComponent::TickComponent(float Dt, ELevelTick Type, FActorComponentTickFunction* Tick)
{
	Super::TickComponent(Dt,Type,Tick);
	auto* Car = Cast<AascentPawn>(GetOwner());
	if (!Car || Dt <= 0 || !Tracks) return;
	auto* Drive = Car->GetChaosVehicleMovement().Get();
	const float Gain = FMath::Clamp(Intensity*DriveFXScale.GetValueOnGameThread(),0.f,2.f);
	if (Tracks->GetInstanceCount() && (Gain == 0 || GetWorld()->GetTimeSeconds() > Expiry))
	{
		Tracks->ClearInstances();
		Cursor = 0;
	}
	const float Speed = Drive->GetForwardSpeed();
	const float Accel = (Speed-LastSpeed)/Dt;
	LastSpeed = Speed;
	if (Shade && Drive->Wheels.Num() == 4)
	{
		FVector P[4];
		bool bGrounded = true;
		for (int32 I=0; I<4; ++I)
		{
			const auto& Wheel = Drive->GetWheelState(I);
			bGrounded &= Wheel.bInContact;
			P[I] = Wheel.ContactPoint;
		}
		Shade->SetVisibility(bGrounded);
		if (bGrounded)
		{
			const FVector F = P[0]+P[1]-P[2]-P[3];
			const FVector R = P[1]+P[3]-P[0]-P[2];
			Shade->SetWorldTransform(FTransform(FRotationMatrix::MakeFromXY(F,R).Rotator(),
				(P[0]+P[1]+P[2]+P[3])*.25 + FVector(0,0,2.1),FVector(ContactSize.X*.01,ContactSize.Y*.01,1)));
		}
	}
	if (Gain == 0)
	{
		Contacts.Reset();
		return;
	}
	const bool bCabin = Car->IsPlayerControlled() && Car->GetFollowCamera()->IsActive();
	const float Ink = Dt*Gain*(bCabin ? .18f : 1.f);
	const bool bRunning = Car->GetEngineState() == EAscentEngineState::Running;
	if (bRunning && !bCabin)
	{
		const float Load = Drive->GetThrottleInput();
		Emit(Style.Exhaust,Car->GetActorTransform().TransformPosition(Exhaust),Breath,SmokeScale*Ink*(4+5*Load));
		if (Load > .72f && Accel > 230 && Speed > 350)
		{
			Emit(Style.Acceleration,Car->GetActorLocation() - Car->GetActorForwardVector()*164
				+ Car->GetActorRightVector()*(FMath::Sin(GetWorld()->GetTimeSeconds()*24)>0 ? 119 : -119) + FVector(0,0,55),Rush,Strokes*Ink*9*Load);
		}
	}

	Contacts.SetNum(Drive->Wheels.Num());
	for (int32 I=0; I<Contacts.Num(); ++I)
	{
		FContact& C = Contacts[I];
		const auto& W = Drive->GetWheelState(I);
		if (!W.bInContact || !Drive->Wheels[I])
		{
			C.bLinked = false;
			continue;
		}
		const FVector Point = W.ContactPoint;
		const bool* Water = LooseSurfaces.Find(UPhysicalMaterial::DetermineSurfaceType(W.PhysMaterial.Get()));
		if (!Water && (FMath::Abs(Speed)>135 || FMath::Abs(W.SlipMagnitude)>148 || FMath::Abs(W.SkidMagnitude)>92))
		{
			for (const FPatch& Patch : Patches)
			{
				if (FMath::Abs(Point.Z-Patch.Transform.GetLocation().Z)>18) continue;
				const FVector Local = Patch.Transform.InverseTransformPosition(Point);
				if (Patch.bWater ? Local.SizeSquared2D()<2500 : FMath::Abs(Local.X)<50 && FMath::Abs(Local.Y)<50)
				{
					Water = &Patch.bWater;
					break;
				}
			}
		}
		const float Long = FMath::Abs(W.SlipMagnitude);
		const float Side = FMath::Abs(W.SkidMagnitude);
		const bool bBrake = W.BrakeTorque > 20.f;
		const float Spin = FMath::Clamp((Long-(bBrake ? 96.f : 148.f))/490.f,0.f,1.f);
		const float Slide = FMath::Clamp((Side-92.f)/280.f,0.f,1.f);
		const float Force = FMath::Max(Spin,Slide);
		if (Force > .035f && (FMath::Abs(Speed)>135 || Side>150 || (Long>280 && bRunning && FMath::Abs(W.DriveTorque)>100 && !bBrake)))
		{
			Stamp(C,Point,Drive->Wheels[I]->WheelWidth,FMath::Min(1.f,(.45f+.55f*Force)*Gain*(Water ? (*Water ? .28f : .52f) : 1.f)));
			if (!Water)
			{
				const FVector Lift(0,0,38+14*FMath::Sin(7*GetWorld()->GetTimeSeconds()+I));
				Emit(Style.Smoke,Point+Lift,C.Cloud,SmokeScale*Ink*8*Force);
			}
			Emit(Style.Drift,Point+FVector(0,0,53),C.Lines,Strokes*Ink*15*Slide);
		}
		else C.bLinked = false;

		if (Water && FMath::Abs(Speed)>480.f)
		{
			const float Rate = FMath::Clamp(FMath::Abs(Speed)*.009f,5.f,19.f);
			Emit(*Water ? Style.Water : Style.Dust,Point+FVector(0,0,18),C.Spray,SprayScale*Ink*Rate*(1+Force));
		}
	}
}
