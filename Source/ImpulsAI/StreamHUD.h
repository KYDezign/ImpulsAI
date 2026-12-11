#pragma once
#include "CoreMinimal.h"

// Stream DS / spatial HUD. Values are sRGB, converted once for Slate.
namespace StreamHUD {
inline const FLinearColor Accent = FLinearColor::FromSRGBColor(FColor(120,196,255));
inline const FLinearColor Muted = FLinearColor::FromSRGBColor(FColor(169,182,203));
inline const FLinearColor Track = FLinearColor::FromSRGBColor(FColor(65,72,93));
inline const FLinearColor Critical = FLinearColor::FromSRGBColor(FColor(249,135,135));
inline const FLinearColor Missing = FLinearColor::FromSRGBColor(FColor(226,181,108));
inline const FLinearColor Surface = FLinearColor::FromSRGBColor(FColor(26,35,46,226));
inline const FLinearColor Ink = FLinearColor::FromSRGBColor(FColor(215,226,242));
inline const FLinearColor Control = FLinearColor::FromSRGBColor(FColor(39,42,56,220));
inline const FLinearColor Hover = FLinearColor::FromSRGBColor(FColor(47,66,88));
inline const FLinearColor Pressed = FLinearColor::FromSRGBColor(FColor(23,105,182));
inline constexpr float Radius = 7.f;
inline constexpr float ControlRadius = 4.5f;
inline constexpr float Blur = 4.f;
}
