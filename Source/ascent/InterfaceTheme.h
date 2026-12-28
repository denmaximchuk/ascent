#pragma once
#include "CoreMinimal.h"

struct FInterfaceTheme
{
    FLinearColor Background, Surface, Panel, Text, Secondary, Accent, Border, Selection, Warning, Icon, Road, Block;
    float Opacity, Transition;
    static FInterfaceTheme ForTier(bool Gold)
    {
        auto C = [](const char* RGB) { return FLinearColor::FromSRGBColor(FColor::FromHex(ANSI_TO_TCHAR(RGB))); };
        if (Gold)
            return {C("16120E"),C("30261B"),C("211A12"),C("F3E9D1"),C("CCB995"),C("D9AF60"),C("806944"),
                C("534224"),C("DA8856"),C("F3D28B"),C("9C855F"),C("58452F"),.95f,.22f};
        return {C("15191C"),C("292F34"),C("191E22"),C("D4D8DA"),C("ABB6BC"),C("B99B69"),C("505A60"),
            C("374147"),C("D88A65"),C("E6E9E8"),C("788A91"),C("394349"),.94f,.18f};
    }
};
