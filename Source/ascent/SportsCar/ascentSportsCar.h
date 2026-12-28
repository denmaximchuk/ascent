// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.

#pragma once

#include "CoreMinimal.h"
#include "ascentPawn.h"
#include "ascentSportsCar.generated.h"

/**
 *  Sports car wheeled vehicle implementation
 */
UCLASS(abstract)
class AascentSportsCar : public AascentPawn
{
	GENERATED_BODY()
	
public:

	AascentSportsCar();

protected:
	virtual void BeginPlay() override;
	virtual void ActivateView(int32 Index) override;

private:
	// Only the template car needs a temporary liner in place of its missing interior.
	UPROPERTY(EditDefaultsOnly, Category="Vehicle Cameras|Driver")
	bool bUsePrototypeInterior = true;

	UPROPERTY()
	TObjectPtr<UStaticMesh> InteriorBlock;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> InteriorMaterial;

	UPROPERTY(Transient)
	TObjectPtr<USceneComponent> InteriorRoot;
};
