#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "GornBatch.generated.h"

// Editor-authored instance group. No construction script or runtime generation.
UCLASS()
class AGornBatch : public AActor
{
	GENERATED_BODY()
public:
	AGornBatch()
	{
		Instances = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Instances"));
		SetRootComponent(Instances);
		Instances->SetMobility(EComponentMobility::Static);
		Instances->SetCanEverAffectNavigation(false);
	}

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<UInstancedStaticMeshComponent> Instances;
};
