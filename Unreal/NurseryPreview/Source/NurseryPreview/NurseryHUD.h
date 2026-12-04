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

    struct FUiButton
    {
        float X = 0.f;
        float Y = 0.f;
        float W = 0.f;
        float H = 0.f;
        FName Action;
        int32 Payload = 0;
    };

    TArray<FUiButton> Buttons;
    FVector2D MousePos = FVector2D(-9999.f, -9999.f);
    bool bTriedLoadingTextures = false;

    void EnsureUITextures();
    FVector2D MeasureVecText(const FString& Text, int32 PixelSize, UFont* FallbackFont) const;
    void DrawVecText(const FString& Text, float X, float Y, const FLinearColor& Color,
        int32 PixelSize, UFont* FallbackFont, bool bOutline = true);
    void DrawPill(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border);
    bool DrawClickButton(float X, float Y, float W, float H, const FString& Label, const FString& SubLabel,
        FName Action, int32 Payload, bool bSelected, const FLinearColor& AccentColor, UFont* FallbackFont, int32 FontSize = 16);
    void ProcessMenuMouseAndRebind(APlayerController* PC, ANurserySwimmer* Player, ANurseryPreviewMode* Mode);
    void DrawKeybindsModal(ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawArcSegment(const FVector2D& Centre, float InnerR, float OuterR,
        float StartAngleDeg, float EndAngleDeg, const FLinearColor& Fill, const FLinearColor& Border);
    void DrawSegmentedBar(float X, float Y, float Width, float Height, int32 Segments,
        float Fraction, const FLinearColor& ActiveColor, const FLinearColor& EmptyColor, bool bRightToLeft);
    void DrawIconBox(float X, float Y, float Size, UTexture2D* Icon, const FString& KeyTag,
        const FLinearColor& BorderColor, float CooldownFrac, bool bActive, UFont* FallbackFont);
    void DrawBiteTeeth(const FVector2D& Centre, float Spread, const FLinearColor& Color, float Impact);
    void DrawRing(const FVector2D& Centre, float Radius, float Thickness, const FLinearColor& Color);
    void DrawBottomCenterCluster(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode, UFont* FallbackFont);

    void DrawTitleHub(const ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawPauseModal(ANurseryPreviewMode* Mode, UFont* FallbackFont);
};
