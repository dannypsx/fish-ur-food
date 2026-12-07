#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "Misc/Crc.h"
#include "NurseryTypes.h"
#include "NurseryHUD.generated.h"

class ANurserySwimmer;
class ANurseryPreviewMode;
class UFont;
class UTexture2D;

struct FNurseryTextMeasureKey
{
    FString Text;
    int32 EffPx = 0;
    int32 StyleKey = 0;

    bool operator==(const FNurseryTextMeasureKey& Other) const
    {
        return EffPx == Other.EffPx && StyleKey == Other.StyleKey
            && Text.Equals(Other.Text, ESearchCase::CaseSensitive);
    }
};

inline uint32 GetTypeHash(const FNurseryTextMeasureKey& Key)
{
    const uint32 TextHash = FCrc::StrCrc32Len(*Key.Text, Key.Text.Len());
    return HashCombine(HashCombine(TextHash, static_cast<uint32>(Key.EffPx)), static_cast<uint32>(Key.StyleKey));
}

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

    UPROPERTY(Transient)
    TObjectPtr<UFont> LightFont = nullptr;

    struct FUiButton
    {
        float X = 0.f;
        float Y = 0.f;
        float W = 0.f;
        float H = 0.f;
        FName Action;
        int32 Payload = 0;
        FString KeyId;
    };

    struct FUiSlider
    {
        float X = 0.f;
        float Y = 0.f;
        float W = 0.f;
        float H = 0.f;
        FName SettingName;
        float MinVal = 0.f;
        float MaxVal = 1.f;
    };

    TArray<FUiButton> Buttons;
    TArray<FUiSlider> Sliders;
    TMap<FString, float> ButtonHoverAnim;
    FString PrevHoveredKeyId;
    FString ActiveHoveredKeyId;

    FVector2D MousePos = FVector2D(-9999.f, -9999.f);
    FVector2D LastMousePos = FVector2D(-9999.f, -9999.f);
    bool bHasValidMousePos = false;
    bool bDraggingFish = false;
    FName ActiveDragSlider;

    float ColdBootTime = 0.f;
    float AnimStatVals[4] = { 0.75f, 0.55f, 0.74f, 0.72f };
    bool bTriedLoadingTextures = false;

    void EnsureUITextures();
    FVector2D MeasureVecText(const FString& Text, int32 PixelSize, UFont* FallbackFont) const;
    void DrawVecText(const FString& Text, float X, float Y, const FLinearColor& Color,
        int32 PixelSize, UFont* FallbackFont, bool bOutline = true);
    void DrawHGrad(float X, float Y, float W, float H, const FLinearColor& Color, float A0, float A1);
    void DrawVGrad(float X, float Y, float W, float H, const FLinearColor& Color, float A0, float A1);
    void DrawFlatVecText(const FString& Text, float X, float Y, const FLinearColor& Color,
        int32 PixelSize, UFont* FallbackFont);
    void DrawSoftVecText(const FString& Text, float X, float Y, const FLinearColor& Color,
        int32 PixelSize, UFont* FallbackFont, float ShadowAlpha = 0.56f);
    FVector2D MeasureAiryText(const FString& Text, int32 PixelSize, UFont* FallbackFont, int32 LetterSpacing = 0) const;
    void DrawAiryText(const FString& Text, float X, float Y, const FLinearColor& Color,
        int32 PixelSize, UFont* FallbackFont, int32 LetterSpacing = 0, float ShadowAlpha = 0.54f);
    void DrawSoftPill(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border);
    void DrawSoftRoundPanel(float X, float Y, float W, float H, float Radius,
        const FLinearColor& Fill, const FLinearColor& Border, float TopSheenAlpha = 0.06f);
    void DrawFantasyStar(const FVector2D& Centre, float Radius, const FLinearColor& Color);
    void DrawSoftGlowOrb(const FVector2D& Centre, float Radius, const FLinearColor& Color);
    void DrawGlassCard(float X, float Y, float W, float H, float Radius,
        const FLinearColor& AccentColor, float Alpha = 1.f, bool bHighlighted = false);
    void DrawPrestigeStarBadge(float RightX, float TopY, int32 PrestigeLevel, bool bThai, UFont* FallbackFont, float Alpha = 1.f);
    float RegisterUiItem(float X, float Y, float W, float H, FName Action, int32 Payload, bool& bOutHover);
    bool DrawHeroCtaButton(float X, float Y, float W, float H, const FString& Label, const FString& SubLabel,
        FName Action, int32 Payload, const FLinearColor& BaseCol, const FLinearColor& HoverCol,
        UFont* FallbackFont, float Alpha = 1.f, bool bShowPlayTri = true, bool bReducedMotion = false);
    bool DrawClickButton(float X, float Y, float W, float H, const FString& Label, const FString& SubLabel,
        FName Action, int32 Payload, bool bSelected, const FLinearColor& AccentColor, UFont* FallbackFont,
        int32 FontSize = 16, float Alpha = 1.f);
    void DrawVisualStatBar(float X, float Y, float W, const FString& Name, const FString& ValueText,
        float TargetFrac, int32 AnimSlot, const FLinearColor& BarColor, UFont* FallbackFont, float Alpha = 1.f);
    void DrawSettingSlider(float X, float Y, float W, const FString& Label, const FString& ValueText,
        FName SettingName, float CurrentVal, float MinVal, float MaxVal, const FLinearColor& AccentColor, UFont* FallbackFont);
    void DrawCustomCursor(bool bHoveringInteractive, bool bOrbiting);

    void ProcessMenuMouseAndRebind(APlayerController* PC, ANurserySwimmer* Player, ANurseryPreviewMode* Mode);
    void DrawTitleSanctuary(const ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont, float UiAlpha);
    void DrawLoadoutPrep(const ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont, float UiAlpha);
    void DrawCodexModal(ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawEvolutionModal(ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawDiveReportModal(ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawTrophyRoomModal(ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawPhotoModeOverlay(ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawSettingsModal(ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawPauseModal(ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawBugReportToast(ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawDeathModal(ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void DrawOvergrowthFinaleModal(ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont);
    void ProcessGamepadUiNavigation(APlayerController* PC, ANurserySwimmer* Player, ANurseryPreviewMode* Mode);
    void ExecuteButtonAction(const FUiButton& Btn, ANurserySwimmer* Player, ANurseryPreviewMode* Mode);

    int32 GamepadFocusIndex = INDEX_NONE;
    bool bGamepadNavActive = false;
    bool bHubStyledFocus = false;
    float GamepadNavCooldown = 0.f;
    float CachedTextScale = 1.f;
    int32 CachedColorblindMode = 0;
    mutable TMap<FNurseryTextMeasureKey, FVector2D> TextMeasureCache;
    mutable float CachedMeasureTextScale = -1.f;

    // AAA v4 Gameplay HUD animated states (delayed damage ghost trails + smooth vitals interpolation)
    float HealthTrailFrac = 1.f;
    float BossHpTrailFrac = 1.f;
    int32 LastBossTrailId = 0;
    float SmoothedStaminaFrac = 1.f;
    float SmoothedGutFrac = 0.f;
    float SmoothedExpFrac = 0.f;

    // Bioluminescent Organic Contextual HUD auto-fade & reveal states (DESIGN.md: 80%+ breathing ocean)
    bool bHudDiveInitialized = false;
    float HudDiveElapsed = 0.f;
    float PrevModeDiveElapsed = 0.f;
    float StaminaFullHoldTime = 1.6f;
    float StaminaAlpha = 0.f;
    float HealthAlpha = 0.28f;
    float StomachAlpha = 0.26f;
    float AbilityAlpha = 0.62f;
    float ExpRevealTimer = 0.f;
    float ExpAlpha = 0.f;
    float LastDigestedSnapshot = 0.f;
    int32 LastStageSnapshot = 1;

    float ZoneWhisperTimer = 0.f;
    float ZoneWhisperAlpha = 0.f;
    FString ZoneWhisperPrimary;
    FString ZoneWhisperSecondary;
    ENurseryMap LastWhisperMap = ENurseryMap::AndamanLagoon;
    bool bLastNightState = false;

    FString LastObjectiveSnapshot;
    float ObjectiveIdleTimer = 0.f;
    float ObjectiveAlpha = 1.f;

    int32 LastBiomassSnapshot = 0;
    int32 LastContractProgressSum = 0;
    float TopRightRevealTimer = 0.f;
    float TopRightRevealAlpha = 0.f;
    float OvergrowthFinaleElapsed = 0.f;

    void DrawDiamondMarker(const FVector2D& Centre, float Radius, const FLinearColor& Fill, const FLinearColor& Border);
    void DrawPeripheralThreatArc(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode);
    void DrawArcSegment(const FVector2D& Centre, float InnerR, float OuterR,
        float StartAngleDeg, float EndAngleDeg, const FLinearColor& Fill, const FLinearColor& Border);
    void DrawSegmentedBar(float X, float Y, float Width, float Height, int32 Segments,
        float Fraction, const FLinearColor& ActiveColor, const FLinearColor& EmptyColor, bool bRightToLeft);
    void DrawIconBox(float X, float Y, float Size, UTexture2D* Icon, const FString& KeyTag,
        const FLinearColor& BorderColor, float CooldownFrac, bool bActive, UFont* FallbackFont);
    void DrawBiteTeeth(const FVector2D& Centre, float Spread, const FLinearColor& Color, float Impact);
    void DrawRing(const FVector2D& Centre, float Radius, float Thickness, const FLinearColor& Color);
    void DrawBottomCenterCluster(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode, UFont* FallbackFont);
};
