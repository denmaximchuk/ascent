#pragma once
#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "DriveFXAuthoring.generated.h"

class UNiagaraSystem;
class UMaterialInterface;

UCLASS()
class UDriveFXAuthoring : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()
public:
#if WITH_EDITOR
	UFUNCTION(BlueprintCallable, Category="Driving FX|Import")
	static bool MakeBrush(UNiagaraSystem* System, UMaterialInterface* Ink, FVector2D Size, float Lifetime, float Scatter);
#endif
};
