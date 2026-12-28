#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "AscentCharacter.generated.h"

class UCameraComponent;
class UInputAction;
class UInputMappingContext;
struct FInputActionValue;

UCLASS()
class AAscentCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AAscentCharacter();
	virtual void PawnClientRestart() override;
	virtual void UnPossessed() override;

protected:
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
	UPROPERTY(VisibleAnywhere, Category="Camera")
	TObjectPtr<UCameraComponent> EyeCamera;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> MovementContext;

	UPROPERTY()
	TObjectPtr<UInputMappingContext> MouseContext;

	UPROPERTY()
	TObjectPtr<UInputAction> MoveAction;

	UPROPERTY()
	TObjectPtr<UInputAction> MouseLookAction;

	void Move(const FInputActionValue& Value);
	void Look(const FInputActionValue& Value);
};
