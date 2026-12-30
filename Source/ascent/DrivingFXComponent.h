#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "DrivingFXComponent.generated.h"

class UNiagaraSystem;
class UInstancedStaticMeshComponent;

USTRUCT(BlueprintType)
struct FDrivingInk
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category="Ink")
	TObjectPtr<UNiagaraSystem> Smoke;
	UPROPERTY(EditAnywhere, Category="Ink")
	TObjectPtr<UNiagaraSystem> Drift;
	UPROPERTY(EditAnywhere, Category="Ink")
	TObjectPtr<UNiagaraSystem> Acceleration;
	UPROPERTY(EditAnywhere, Category="Ink")
	TObjectPtr<UNiagaraSystem> Water;
	UPROPERTY(EditAnywhere, Category="Ink")
	TObjectPtr<UNiagaraSystem> Dust;
	UPROPERTY(EditAnywhere, Category="Ink")
	TObjectPtr<UNiagaraSystem> Exhaust;
	UPROPERTY(EditAnywhere, Category="Ink")
	TObjectPtr<UMaterialInterface> Tread;
};

UCLASS(ClassGroup=(Vehicles), meta=(BlueprintSpawnableComponent))
class UDrivingFXComponent : public UActorComponent
{
	GENERATED_BODY()
public:
	UDrivingFXComponent();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category="Driving FX", meta=(ClampMin=0,ClampMax=2))
	float Intensity = 1.f;
	float Strokes = 1.f, SmokeScale = 1.f, SprayScale = 1.f;
	UPROPERTY(EditDefaultsOnly, Category="Driving FX")
	FDrivingInk Style;
	UPROPERTY(EditDefaultsOnly, Category="Driving FX")
	FVector2D ContactSize = FVector2D::ZeroVector;
	UPROPERTY(EditDefaultsOnly, Category="Driving FX")
	FVector Exhaust = FVector(-220,0,35);
	UPROPERTY(EditDefaultsOnly, Category="Driving FX", meta=(ClampMin=2, ClampMax=60))
	float TrackLife = 12.f;
	UPROPERTY(EditDefaultsOnly, Category="Driving FX")
	TMap<TEnumAsByte<EPhysicalSurface>, bool> LooseSurfaces; // true for water, false for dirt

	virtual void BeginPlay() override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* Tick) override;

#if WITH_DEV_AUTOMATION_TESTS
	int32 TrackCount() const;
	TMap<FName,int32> Bursts;
#endif
private:
	struct FContact
	{
		FVector Last = FVector::ZeroVector;
		bool bLinked = false;
		float Cloud = 0, Lines = 0, Spray = 0;
	};
	struct FPatch
	{
		FTransform Transform;
		bool bWater;
	};
	TArray<FPatch> Patches;
	TArray<FContact> Contacts;
	float Breath = 0, Rush = 0, LastSpeed = 0, Expiry = 0;
	int32 Cursor = 0;
	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> Tracks;
	UPROPERTY()
	TObjectPtr<UStaticMesh> Tile;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Shadow;
	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> Shade;

	void Stamp(FContact& Contact, FVector Point, float Width, float Force);
	void Emit(UNiagaraSystem* System, FVector Position, float& Budget, float Amount);
};
