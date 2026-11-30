#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NurseryHUD.generated.h"

class ANurserySwimmer;
class ANurseryPreviewMode;

UCLASS()
class NURSERYPREVIEW_API ANurseryHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    void DrawGlassPanel(float X, float Y, float W, float H, const FLinearColor& Fill,
        const FLinearColor& Border, bool bCornerAccents = true);
    void DrawShadowText(const FString& Text, float X, float Y, const FLinearColor& Color,
        UFont* Font, float Scale = 1.f);
    void DrawDiamond(const FVector2D& Centre, float Radius, const FLinearColor& Fill, const FLinearColor& Border);
    void DrawHexBadge(const FVector2D& Centre, float Radius, const FLinearColor& Fill, const FLinearColor& Border);
    void DrawKeycap(float X, float Y, const FString& KeyLabel, UFont* Font);
    void DrawAAABar(float X, float Y, float Width, float Height, float Fraction,
        const FLinearColor& FillColor, const FString& Tag, const FString& ValueText, UFont* Font);
    void DrawBiteTeeth(const FVector2D& Centre, float Spread, const FLinearColor& Color, float Impact);
    void DrawRing(const FVector2D& Centre, float Radius, float Thickness, const FLinearColor& Color);
    void DrawAbilitySlot(float X, float Y, const FString& AbilityName, const FLinearColor& Accent,
        float CooldownFrac, bool bActive, UFont* SmallFont);

    void DrawTitleHub(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode,
        UFont* SmallFont, UFont* MediumFont, UFont* LargeFont);
    void DrawPauseModal(UFont* SmallFont, UFont* MediumFont, UFont* LargeFont);
};
