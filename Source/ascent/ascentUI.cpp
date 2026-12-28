// Copyright Epic Games, Inc. All Rights Reserved.
// Use of this file is governed by the Unreal Engine End User License Agreement in LICENSE.txt (https://www.unrealengine.com/eula), unless a custom license from Epic governs your use.


#include "ascentUI.h"
#include "ascentPawn.h"
#include "Rendering/DrawElements.h"
#include "Styling/CoreStyle.h"

int32 UascentUI::NativePaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
	FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle& Style, bool bEnabled) const
{
	Layer = Super::NativePaint(Args, Geometry, Cull, Elements, Layer, Style, bEnabled);
	const auto* Car = Cast<AascentPawn>(GetOwningPlayerPawn());
	if (!Car) return Layer;

	const auto State = Car->GetEngineState();
	const TCHAR* Status = State == EAscentEngineState::Running ? TEXT("Работает   [I] Заглушить")
		: State == EAscentEngineState::Starting ? TEXT("Запуск…") : TEXT("Выключен   [I] Запустить");
	const FString Line = FString::Printf(TEXT("Двигатель   %s    %d об/мин"), Status, FMath::RoundToInt(Car->GetEngineRPM()));
	const auto Font = FCoreStyle::GetDefaultFontStyle("Bold", 16);
	FSlateDrawElement::MakeText(Elements, ++Layer, Geometry.ToOffsetPaintGeometry(FVector2D(26, 26)),
		Line, Font, ESlateDrawEffect::None, FLinearColor::Black);
	FSlateDrawElement::MakeText(Elements, ++Layer, Geometry.ToOffsetPaintGeometry(FVector2D(24, 24)),
		Line, Font, ESlateDrawEffect::None, FLinearColor::White);
	return Layer;
}

void UascentUI::UpdateSpeed(float NewSpeed)
{
	// format the speed to KPH or MPH
	float FormattedSpeed = FMath::Abs(NewSpeed) * (bIsMPH ? 0.022f : 0.036f);

	// call the Blueprint handler
	OnSpeedUpdate(FormattedSpeed);
}

void UascentUI::UpdateGear(int32 NewGear)
{
	// call the Blueprint handler
	OnGearUpdate(NewGear);
}
