#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Engine/DataAsset.h"
#include "GornStreetPlan.generated.h"

// Metres in District's local coordinate system, before the common north-south grade.
USTRUCT()
struct FGornSpan
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	FVector Start = FVector::ZeroVector;

	UPROPERTY(EditAnywhere)
	FVector End = FVector::ZeroVector;

	UPROPERTY(EditAnywhere)
	float Width = 0.f;

	// Negative below grade, positive on a bridge. Zero for surface streets.
	UPROPERTY(EditAnywhere)
	int32 Level = 0;
};

UCLASS()
class UGornAtlas : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere)
	TArray<FGornSpan> Streets;

	UPROPERTY(EditAnywhere)
	TArray<FVector4> Blocks;
};

UCLASS()
class AGornStreetPlan : public AActor
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere)
	TObjectPtr<UGornAtlas> Atlas;
};
