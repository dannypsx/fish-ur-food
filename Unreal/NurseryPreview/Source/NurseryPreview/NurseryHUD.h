#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "NurseryHUD.generated.h"

class ANurserySwimmer;
class ANurseryPreviewMode;
class UFont;
class UTexture2D;

UCLASS()
class NURSERYPREVIEW_API ANurseryHUD : public AHUD
{
    GENERATED_BODY()

public:
    virtual void DrawHUD() override;

private:
    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> LogoTexture = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> LungeIconTexture = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> DartIconTexture = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UTexture2D> CoilStrikeIconTexture = nullptr;

    UPROPERTY(Transient)
    TObjectPtr<UFont> VectorFont = nullptr;

    bool bTriedLoadingTextures = false;

    void EnsureUITextures();
    FVector2D MeasureVecText(const FString& Text, int32 PixelSize, UFont* FallbackFont) const;
    void DrawVecText(const FString& Text, float X, float Y, const FLinearColor& Color,
        int32 PixelSize, UFont* FallbackFont, bool bOutline = true);
    void DrawPill(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border);
    void DrawArcSegment(const FVector2D& Centre, float InnerR, float OuterR,
        float StartAngleDeg, float EndAngleDeg, const FLinearColor& Fill, const FLinearColor& Border);
    void DrawSegmentedBar(float X, float Y, float Width, float Height, int32 Segments,
        float Fraction, const FLinearColor& ActiveColor, const FLinearColor& EmptyColor, bool bRightToLeft);
    void DrawIconBox(float X, float Y, float Size, UTexture2D* Icon, const FString& KeyTag,
        const FLinearColor& BorderColor, float CooldownFrac, bool bActive, UFont* FallbackFont);
    void DrawBiteTeeth(const FVector2D& Centre, float Spread, const FLinearColor& Color, float Impact);
    void DrawRing(const FVector2D& Centre, float Radius, float Thickness, const FLinearColor& Color);
    void DrawBottomCenterCluster(const ANurserySwimmer* Player, UFont* FallbackFont);

    void DrawTitleHub(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawPauseModal(bool bThai, UFont* FallbackFont);
};
