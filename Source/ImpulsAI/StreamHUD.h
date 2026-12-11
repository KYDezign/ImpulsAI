#pragma once
#include "CoreMinimal.h"

// Stream DS / spatial HUD. Values are sRGB, converted once for Slate.
namespace StreamHUD {
inline const FLinearColor Accent = FLinearColor::FromSRGBColor(FColor(75,226,209));
inline const FLinearColor Muted = FLinearColor::FromSRGBColor(FColor(171,184,195));
inline const FLinearColor Track = FLinearColor::FromSRGBColor(FColor(63,72,81));
inline const FLinearColor Missing = FLinearColor::FromSRGBColor(FColor(226,181,108));
inline const FLinearColor Surface = FLinearColor::FromSRGBColor(FColor(24,27,32,224));
inline const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(236,242,245));
inline const FLinearColor Control = FLinearColor::FromSRGBColor(FColor(41,46,53,220));
inline const FLinearColor Hover = FLinearColor::FromSRGBColor(FColor(31,63,66));
inline const FLinearColor Pressed = FLinearColor::FromSRGBColor(FColor(20,77,77));
inline constexpr float Radius = 4.f;
inline constexpr float ControlRadius = 2.5f;
inline constexpr float Blur = 4.f;
}
