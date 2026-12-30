#pragma once

#include "Components/InstancedStaticMeshComponent.h"
#include "GornShadow.generated.h"

UCLASS()
class UGornShadow : public UInstancedStaticMeshComponent
{
	GENERATED_BODY()

public:
	UGornShadow();
	static void Populate(AActor& Owner);

private:
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;
	void Pose(float Stride, float Lift);

	UPROPERTY()
	TObjectPtr<class UMaterialInstanceDynamic> Ink;

	FVector Origin;
	float Range = 0.f;
	float Phase = 0.f;
	float Facing = 0.f;
	float Alpha = -1.f;
};
