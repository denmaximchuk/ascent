#include "DriveFXAuthoring.h"
#if WITH_EDITOR
#include "NiagaraSystem.h"
#include "Materials/MaterialInterface.h"
#include "Stateless/NiagaraStatelessDistribution.h"
#include "UObject/UObjectHash.h"
#include "UObject/UnrealType.h"

// UE 5.9 keeps lightweight emitter modules internal. Use reflected editor fields
// on a project copy, never mutate the template or depend on private headers.
bool UDriveFXAuthoring::MakeBrush(UNiagaraSystem* System, UMaterialInterface* Ink,
	FVector2D Size, float Lifetime, float Scatter)
{
	if (!System || !Ink || !System->GetPathName().StartsWith(TEXT("/Game/Vehicles/DrivingFX/"))) return false;
	bool bInitialized = false, bRendered = false, bSingle = false;
	TArray<UObject*> Objects;
	GetObjectsWithOuter(System, Objects);
	for (UObject* Object : Objects)
	{
		auto* Type = Object->GetClass();
		const FString Name = Type->GetName();
		if (Name == TEXT("NiagaraSpriteRendererProperties"))
		{
			auto* Material = FindFProperty<FObjectProperty>(Type, TEXT("Material"));
			if (!Material) return false;
			Material->SetObjectPropertyValue_InContainer(Object, Ink);
			bRendered = true;
		}
		if (Name == TEXT("NiagaraStatelessEmitter"))
		{
			auto* Spawns = FindFProperty<FArrayProperty>(Type,TEXT("SpawnInfos"));
			if (!Spawns) return false;
			FScriptArrayHelper Rows(Spawns, Spawns->ContainerPtrToValuePtr<void>(Object));
			auto* Row = CastFieldChecked<FStructProperty>(Spawns->Inner)->Struct.Get();
			auto* Amount = FindFProperty<FStructProperty>(Row, TEXT("Amount"));
			if (!Amount || Rows.Num() != 1) return false;
			Amount->ContainerPtrToValuePtr<FNiagaraDistributionRangeInt>(Rows.GetRawPtr(0))->InitConstant(1);
			bSingle = true;
		}
		if (Name.StartsWith(TEXT("NiagaraStatelessModule_")))
		{
			const bool bInit = Name.EndsWith(TEXT("InitializeParticle"));
			if (auto* Enabled = FindFProperty<FBoolProperty>(Type,TEXT("bModuleEnabled")))
				Enabled->SetPropertyValue_InContainer(Object, bInit);
			if (!bInit) continue;
			auto* Life = FindFProperty<FStructProperty>(Type,TEXT("LifetimeDistribution"));
			auto* Dimensions = FindFProperty<FStructProperty>(Type,TEXT("SpriteSizeDistribution"));
			auto* Rotation = FindFProperty<FStructProperty>(Type,TEXT("SpriteRotationDistribution"));
			if (!Life || !Dimensions || !Rotation) return false;
			Life->ContainerPtrToValuePtr<FNiagaraDistributionRangeFloat>(Object)->InitConstant(Lifetime);
			Dimensions->ContainerPtrToValuePtr<FNiagaraDistributionRangeVector2>(Object)->InitConstant(FVector2f(Size));
			Rotation->ContainerPtrToValuePtr<FNiagaraDistributionRangeFloat>(Object)->InitRange(-Scatter, Scatter);
			bInitialized = true;
		}
	}
	UE_LOG(LogTemp,Display,TEXT("Brush %s init=%d sprite=%d burst=%d"),*System->GetName(),bInitialized,bRendered,bSingle);
	System->PostEditChange();
	System->MarkPackageDirty();
	return bInitialized && bRendered && bSingle;
}
#endif
