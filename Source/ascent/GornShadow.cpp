#include "GornShadow.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/PlayerController.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

UGornShadow::UGornShadow()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 1.f / 30.f;
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
	SetCastShadow(false);
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Shape(TEXT("/Engine/BasicShapes/Sphere"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Material(TEXT("/Game/Gorn/Materials/M_GornShadow"));
	SetStaticMesh(Shape.Object);
	SetMaterial(0, Material.Object);
}

void UGornShadow::Populate(AActor& Owner)
{
	// Metres along the paved walks in District.py. Zero range means a stationary figure.
	struct FRoute { float X, Y, Yaw, HalfLength; };
	const FRoute Routes[] = {
		{-119,-110,72,0}, {-118,-110.6f,158,0}, {-112,-114,0,5},
		{-95,-126,0,11}, {-87,-125,110,0}, {-154,-126,0,9},
		{-93,-67,0,10}, {-103,-66,130,0}, {-42,-126,0,8},
		{-95,-103.2f,0,6}, {-82,-96.8f,155,0}, {-48,-103.2f,0,10},
		{-29,-96.8f,105,0}, {24,-104,0,9}, {65,-96,0,7},
		{85,-104,145,0}, {126,-104,0,7}, {162,-96,0,6},
		{-4.5f,-74,90,9}, {4.5f,-25,90,10}, {-45,4.5f,0,13},
		{-112,-4.5f,10,0}, {72,-4.5f,0,13}, {4.5f,76,90,9},
		{-74,104,0,10}, {-112,104,30,0}, {22,96,0,9},
		{82,104,165,0}, {126,96,0,7}, {185.5f,74,90,10},
		{-185.5f,-74,90,9}, {45,185.5f,0,14}, {-48,-185.5f,0,13}
	};
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Routes); ++Index)
	{
		const auto& Route = Routes[Index];
		auto* Figure = NewObject<UGornShadow>(&Owner);
		Figure->Origin = FVector(Route.X * 100, Route.Y * 100, 12 + .6 * (Route.Y + 100));
		Figure->Range = Route.HalfLength * 100;
		Figure->Phase = Index * 2.4f;
		Figure->Facing = Route.Yaw;
		Figure->SetWorldLocationAndRotation(Figure->Origin, FRotator(0, Route.Yaw, 0));
		Figure->SetWorldScale3D(FVector(.94f + .035f * (Index % 5)));
		Figure->Ink = Figure->CreateDynamicMaterialInstance(0);
		Figure->SetVisibility(false);
		Figure->RegisterComponent();
	}
}

void UGornShadow::Pose(float Stride, float Lift)
{
	TArray<FTransform, TInlineAllocator<16>> Parts;
	auto Limb = [&](FVector From, FVector To, double Width, double Depth)
	{
		const FVector Axis = To - From;
		Parts.Emplace(FRotationMatrix::MakeFromZY(Axis, FVector::RightVector).ToQuat(),
			(From + To) / 2., FVector(Depth, Width, Axis.Size() + 6.) / 100.);
	};
	const FVector Bob(0, 0, 2 * FMath::Abs(Lift));
	Limb(FVector(4,0,154)+Bob, FVector(6,0,177)+Bob, 19, 23);
	Limb(FVector(0,0,136)+Bob, FVector(4,0,161)+Bob, 17, 18);
	Limb(FVector(0,0,85)+Bob, FVector(0,0,152)+Bob, 43, 26);
	Limb(FVector(-2,0,65)+Bob, FVector(0,0,127)+Bob, 42, 30);
	for (int Side : {-1, 1})
	{
		const float Step = Side * Stride;
		const FVector Foot(Step, Side * 10, 6 + 9 * FMath::Max(0.f, Side * Lift));
		const FVector Knee(Step * .5 + Foot.Z * .6, Side * 10, 49);
		Limb(FVector(0,Side*10,93)+Bob, Knee, 19, 20);
		Limb(Knee, Foot, 14, 15);
		Limb(Foot-FVector(7,0,0), Foot+FVector(15,0,0), 12, 11);
		Limb(FVector(0,Side*20,144)+Bob, FVector(-Step*.55,Side*24,82)+Bob, 13, 16);
	}
	if (!GetInstanceCount())
	{
		for (const FTransform& Part : Parts) AddInstance(Part);
	}
	else
	{
		BatchUpdateInstancesTransforms(0, TArrayView<const FTransform>(Parts), false, true, true);
	}
}

void UGornShadow::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	const auto* PC = GetWorld()->GetFirstPlayerController();
	const APawn* Player = PC ? PC->GetPawn() : nullptr;
	if (!Player || !Ink) return;

	if (FVector::Dist2D(Player->GetActorLocation(), Origin) > 8000.f + Range)
	{
		if (Alpha != 0.f)
		{
			Alpha = 0.f;
			SetVisibility(false);
		}
		return;
	}

	float Stride = 0.f;
	float Lift = 0.f;
	if (Range > 0.f)
	{
		const float Cycle = GetWorld()->GetTimeSeconds() * 110.f / Range + Phase;
		const float Offset = Range * FMath::Sin(Cycle);
		const float Speed = FMath::Cos(Cycle);
		const FVector Travel = FRotator(0,Facing,0).Vector() * Offset;
		const float Turn = 180.f * FMath::SmoothStep(-.14f,.14f,Speed);
		SetWorldLocationAndRotation(Origin + Travel + FVector(0,0,Travel.Y*.006), FRotator(0,Facing+180-Turn,0));
		Stride = 29.f * FMath::Sin(Offset * .055f) * Speed;
		Lift = FMath::Cos(Offset * .055f) * FMath::Abs(Speed);
	}
	const float Distance = FVector::Dist2D(Player->GetActorLocation(), GetComponentLocation());
	const float Fade = FMath::SmoothStep(270.f, 890.f, Distance) * (1.f - FMath::SmoothStep(5600.f, 8000.f, Distance));
	if (Fade != Alpha)
	{
		Alpha = Fade;
		Ink->SetScalarParameterValue(TEXT("Opacity"), .96f * Alpha);
		SetVisibility(Alpha > 0.f);
	}
	if (Alpha > 0.f && (Range > 0.f || !GetInstanceCount())) Pose(Stride, Lift);
}
