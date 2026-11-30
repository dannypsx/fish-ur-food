#include "NurseryHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "NurseryAudio.h"
#include "NurseryPreviewMode.h"

namespace HUDPalette
{
    const FLinearColor DeepGlass(0.012f, 0.032f, 0.052f, 0.86f);
    const FLinearColor CardGlass(0.018f, 0.048f, 0.074f, 0.82f);
    const FLinearColor AquaGlow(0.26f, 0.92f, 0.86f, 0.90f);
    const FLinearColor AquaSoft(0.26f, 0.92f, 0.86f, 0.36f);
    const FLinearColor GoldGlow(1.00f, 0.80f, 0.36f, 0.98f);
    const FLinearColor CoralRed(0.92f, 0.24f, 0.24f, 0.96f);
    const FLinearColor AmberSta(0.98f, 0.76f, 0.22f, 0.96f);
    const FLinearColor NectarGut(0.96f, 0.48f, 0.16f, 0.96f);
    const FLinearColor EvoCyan(0.18f, 0.88f, 0.78f, 0.96f);
    const FLinearColor TextBright(0.94f, 0.98f, 1.00f, 0.98f);
    const FLinearColor TextMuted(0.64f, 0.79f, 0.85f, 0.92f);
    const FLinearColor ShadowCol(0.004f, 0.012f, 0.020f, 0.85f);
}

void ANurseryHUD::DrawShadowText(const FString& Text, float X, float Y, const FLinearColor& Color,
    UFont* Font, float Scale)
{
    DrawText(Text, FLinearColor(HUDPalette::ShadowCol.R, HUDPalette::ShadowCol.G, HUDPalette::ShadowCol.B, Color.A * 0.85f),
        X + 1.4f, Y + 1.4f, Font, Scale);
    DrawText(Text, Color, X, Y, Font, Scale);
}

void ANurseryHUD::DrawGlassPanel(float X, float Y, float W, float H, const FLinearColor& Fill,
    const FLinearColor& Border, bool bCornerAccents)
{
    // Main frosted glass body + subtle top glass sheen.
    DrawRect(Fill, X, Y, W, H);
    DrawRect(FLinearColor(0.55f, 0.88f, 0.96f, 0.045f), X + 1.f, Y + 1.f, W - 2.f, FMath::Min(H * 0.38f, 22.f));

    // Delicate outer frame.
    const FLinearColor SubtleBorder(Border.R, Border.G, Border.B, Border.A * 0.45f);
    Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X + W, Y), 1.2f, SubtleBorder);
    Canvas->K2_DrawLine(FVector2D(X, Y + H), FVector2D(X + W, Y + H), 1.2f, SubtleBorder);
    Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X, Y + H), 1.2f, SubtleBorder);
    Canvas->K2_DrawLine(FVector2D(X + W, Y), FVector2D(X + W, Y + H), 1.2f, SubtleBorder);

    // Ornate oceanic corner brackets.
    if (bCornerAccents)
    {
        const float L = FMath::Min(14.f, FMath::Min(W, H) * 0.32f);
        Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X + L, Y), 2.0f, Border);
        Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X, Y + L), 2.0f, Border);
        Canvas->K2_DrawLine(FVector2D(X + W - L, Y), FVector2D(X + W, Y), 2.0f, Border);
        Canvas->K2_DrawLine(FVector2D(X + W, Y), FVector2D(X + W, Y + L), 2.0f, Border);
        Canvas->K2_DrawLine(FVector2D(X, Y + H), FVector2D(X + L, Y + H), 2.0f, Border);
        Canvas->K2_DrawLine(FVector2D(X, Y + H - L), FVector2D(X, Y + H), 2.0f, Border);
        Canvas->K2_DrawLine(FVector2D(X + W - L, Y + H), FVector2D(X + W, Y + H), 2.0f, Border);
        Canvas->K2_DrawLine(FVector2D(X + W, Y + H - L), FVector2D(X + W, Y + H), 2.0f, Border);
    }
}

void ANurseryHUD::DrawDiamond(const FVector2D& Centre, float Radius, const FLinearColor& Fill, const FLinearColor& Border)
{
    const FVector2D Top(Centre.X, Centre.Y - Radius);
    const FVector2D Right(Centre.X + Radius, Centre.Y);
    const FVector2D Bottom(Centre.X, Centre.Y + Radius);
    const FVector2D Left(Centre.X - Radius, Centre.Y);

    FCanvasTriangleItem TriA(Top, Right, Bottom, GWhiteTexture);
    TriA.SetColor(Fill);
    TriA.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(TriA);

    FCanvasTriangleItem TriB(Top, Bottom, Left, GWhiteTexture);
    TriB.SetColor(Fill);
    TriB.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(TriB);

    Canvas->K2_DrawLine(Top, Right, 1.4f, Border);
    Canvas->K2_DrawLine(Right, Bottom, 1.4f, Border);
    Canvas->K2_DrawLine(Bottom, Left, 1.4f, Border);
    Canvas->K2_DrawLine(Left, Top, 1.4f, Border);
}

void ANurseryHUD::DrawHexBadge(const FVector2D& Centre, float Radius, const FLinearColor& Fill, const FLinearColor& Border)
{
    FVector2D Pts[6];
    for (int32 i = 0; i < 6; ++i)
    {
        const float Angle = FMath::DegreesToRadians(60.f * i - 30.f);
        Pts[i] = Centre + FVector2D(FMath::Cos(Angle) * Radius, FMath::Sin(Angle) * Radius);
    }
    for (int32 i = 0; i < 6; ++i)
    {
        FCanvasTriangleItem Tri(Centre, Pts[i], Pts[(i + 1) % 6], GWhiteTexture);
        Tri.SetColor(Fill);
        Tri.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Tri);
    }
    for (int32 i = 0; i < 6; ++i)
    {
        Canvas->K2_DrawLine(Pts[i], Pts[(i + 1) % 6], 2.0f, Border);
    }
}

void ANurseryHUD::DrawKeycap(float X, float Y, const FString& KeyLabel, UFont* Font)
{
    float W = 0.f, H = 0.f;
    GetTextSize(KeyLabel, W, H, Font, 0.92f);
    const float CapW = FMath::Max(24.f, W + 12.f);
    const float CapH = 19.f;
    DrawGlassPanel(X, Y, CapW, CapH, FLinearColor(0.05f, 0.14f, 0.20f, 0.92f), HUDPalette::AquaGlow, false);
    DrawShadowText(KeyLabel, X + (CapW - W) * 0.5f, Y + 2.f, HUDPalette::AquaGlow, Font, 0.92f);
}

void ANurseryHUD::DrawAAABar(float X, float Y, float Width, float Height, float Fraction,
    const FLinearColor& FillColor, const FString& Tag, const FString& ValueText, UFont* Font)
{
    const float Clamped = FMath::Clamp(Fraction, 0.f, 1.f);
    DrawShadowText(Tag, X, Y - 14.f, HUDPalette::TextMuted, Font, 0.85f);
    float ValW = 0.f, ValH = 0.f;
    GetTextSize(ValueText, ValW, ValH, Font, 0.85f);
    DrawShadowText(ValueText, X + Width - ValW, Y - 14.f, HUDPalette::TextBright, Font, 0.85f);

    // Recessed obsidian track + border.
    DrawRect(FLinearColor(0.008f, 0.022f, 0.038f, 0.88f), X, Y, Width, Height);
    Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X + Width, Y), 1.0f, HUDPalette::AquaSoft);
    Canvas->K2_DrawLine(FVector2D(X, Y + Height), FVector2D(X + Width, Y + Height), 1.0f, HUDPalette::AquaSoft);

    if (Clamped > 0.f)
    {
        const float FillW = (Width - 2.f) * Clamped;
        DrawRect(FillColor, X + 1.f, Y + 1.f, FillW, Height - 2.f);
        // Glossy top-edge specular sheen + leading bright tip.
        DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.28f), X + 1.f, Y + 1.f, FillW, FMath::Max(2.f, (Height - 2.f) * 0.36f));
        DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.65f), X + FillW - 1.f, Y + 1.f, 2.f, Height - 2.f);
    }

    // Subtle 25/50/75% graduation notches.
    for (int32 Tick = 1; Tick <= 3; ++Tick)
    {
        const float TickX = X + Width * (Tick * 0.25f);
        Canvas->K2_DrawLine(FVector2D(TickX, Y + 1.f), FVector2D(TickX, Y + Height - 1.f),
            1.0f, FLinearColor(0.01f, 0.03f, 0.05f, 0.42f));
    }
}

void ANurseryHUD::DrawRing(const FVector2D& Centre, float Radius, float Thickness, const FLinearColor& Color)
{
    if (!Canvas || Color.A <= 0.01f || Radius <= 1.f)
        return;

    constexpr int32 Segments = 24;
    for (int32 i = 0; i < Segments; ++i)
    {
        const float A0 = (i * UE_TWO_PI) / Segments;
        const float A1 = ((i + 1) * UE_TWO_PI) / Segments;
        const FVector2D P0(Centre.X + FMath::Cos(A0) * Radius, Centre.Y + FMath::Sin(A0) * Radius);
        const FVector2D P1(Centre.X + FMath::Cos(A1) * Radius, Centre.Y + FMath::Sin(A1) * Radius);
        Canvas->K2_DrawLine(P0, P1, Thickness, Color);
    }
}

void ANurseryHUD::DrawAbilitySlot(float X, float Y, const FString& AbilityName, const FLinearColor& Accent,
    float CooldownFrac, bool bActive, UFont* SmallFont)
{
    const float W = 176.f;
    const float H = 58.f;
    const float ReadyFrac = 1.f - FMath::Clamp(CooldownFrac, 0.f, 1.f);
    const bool bReady = ReadyFrac >= 0.999f;
    const FLinearColor BorderColor = bActive ? HUDPalette::GoldGlow
        : (bReady ? Accent : HUDPalette::AquaSoft);
    const FLinearColor FillColor = bActive
        ? FLinearColor(0.18f, 0.12f, 0.03f, 0.90f)
        : HUDPalette::DeepGlass;

    DrawGlassPanel(X, Y, W, H, FillColor, BorderColor, true);
    DrawKeycap(X + 10.f, Y + 10.f, TEXT("E"), SmallFont);
    DrawShadowText(AbilityName, X + 42.f, Y + 12.f,
        bReady || bActive ? HUDPalette::TextBright : HUDPalette::TextMuted, SmallFont, 0.88f);

    const FString StatusText = bActive ? TEXT("ACTIVE")
        : (bReady ? TEXT("READY") : FString::Printf(TEXT("RECHARGING %.0f%%"), ReadyFrac * 100.f));
    DrawShadowText(StatusText, X + 42.f, Y + 29.f,
        bActive ? HUDPalette::GoldGlow : (bReady ? Accent : HUDPalette::TextMuted), SmallFont, 0.78f);

    // Bottom charge / cooldown bar.
    const float BarX = X + 10.f;
    const float BarY = Y + H - 10.f;
    const float BarW = W - 20.f;
    DrawRect(FLinearColor(0.008f, 0.022f, 0.038f, 0.88f), BarX, BarY, BarW, 4.f);
    if (ReadyFrac > 0.f)
    {
        DrawRect(bActive ? HUDPalette::GoldGlow : Accent, BarX, BarY, BarW * ReadyFrac, 4.f);
    }
}

void ANurseryHUD::DrawBiteTeeth(const FVector2D& Centre, float Spread, const FLinearColor& Color, float Impact)
{
    if (!Canvas || Color.A <= 0.01f)
        return;

    const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const FVector2D Shake = Impact > 0.15f
        ? FVector2D(FMath::Sin(Time * 95.f) * Impact * 4.5f, FMath::Cos(Time * 112.f) * Impact * 3.8f)
        : FVector2D::ZeroVector;
    const FVector2D Origin = Centre + Shake;

    const FLinearColor OutlineColor(0.014f, 0.055f, 0.070f, Color.A * 0.90f);
    const float ScaleBoost = 1.f + Impact * 0.22f;

    for (int32 Side = -1; Side <= 1; Side += 2)
    {
        for (int32 Slot = 0; Slot < 6; ++Slot)
        {
            const float T = (Slot - 2.5f);
            const float AbsT = FMath::Abs(T);
            const float X = Origin.X + T * 10.5f * ScaleBoost + (Side > 0 ? 1.8f : 0.f);
            const float CurveY = AbsT * AbsT * 1.15f;
            const float Y = Origin.Y + Side * (Spread + 6.5f - CurveY) * ScaleBoost;
            const bool bCanine = (Slot == 1 || Slot == 4);
            const float Length = (bCanine ? 16.5f : (AbsT > 2.f ? 11.5f : 10.5f)) * ScaleBoost;
            const float HalfW = (bCanine ? 4.8f : 4.1f) * ScaleBoost;

            const float BaseY = Y + Side * (Length * 0.5f);
            const float TipY = Y - Side * (Length * 0.5f);

            FCanvasTriangleItem Outline(
                FVector2D(X - HalfW - 1.6f, BaseY + Side * 1.2f),
                FVector2D(X + HalfW + 1.6f, BaseY + Side * 1.2f),
                FVector2D(X, TipY - Side * 2.0f),
                GWhiteTexture);
            Outline.SetColor(OutlineColor);
            Outline.BlendMode = SE_BLEND_Translucent;
            Canvas->DrawItem(Outline);

            FCanvasTriangleItem Tooth(
                FVector2D(X - HalfW, BaseY),
                FVector2D(X + HalfW, BaseY),
                FVector2D(X, TipY),
                GWhiteTexture);
            Tooth.SetColor(Color);
            Tooth.BlendMode = SE_BLEND_Translucent;
            Canvas->DrawItem(Tooth);
        }
    }

    if (Impact > 0.05f)
    {
        const float Expand = 1.f - Impact;
        const float RingRadius = FMath::Lerp(16.f, 52.f, Expand);
        DrawRing(Origin, RingRadius, 2.4f * Impact + 0.8f,
            FLinearColor(1.f, 0.78f, 0.36f, Impact * 0.85f));
    }
}

void ANurseryHUD::DrawTitleHub(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode,
    UFont* SmallFont, UFont* MediumFont, UFont* LargeFont)
{
    const float Time = GetWorld()->GetTimeSeconds();
    const float Pulse = 0.75f + 0.25f * FMath::Sin(Time * 2.4f);

    // Subtle atmospheric vignette framing the live 3D ocean showcase.
    const float PanelW = FMath::Clamp(Canvas->SizeX * 0.36f, 400.f, 490.f);
    DrawRect(FLinearColor(0.008f, 0.024f, 0.042f, 0.90f), 0.f, 0.f, PanelW, Canvas->SizeY);
    DrawRect(FLinearColor(0.008f, 0.024f, 0.042f, 0.52f), PanelW, 0.f, 65.f, Canvas->SizeY);
    DrawRect(FLinearColor(0.008f, 0.024f, 0.042f, 0.20f), PanelW + 65.f, 0.f, 75.f, Canvas->SizeY);
    Canvas->K2_DrawLine(FVector2D(PanelW, 0.f), FVector2D(PanelW, Canvas->SizeY), 1.5f, HUDPalette::AquaSoft);

    const float X = 34.f;
    const float InnerW = PanelW - 68.f;
    float Y = 40.f;

    // Ornate oceanic title crest.
    DrawShadowText(TEXT("FISH UR FOOD"), X, Y, HUDPalette::TextBright, LargeFont, 1.55f);
    Y += 42.f;
    DrawShadowText(TEXT("ANDAMAN REEF CHRONICLES  ·  UNREAL 5"), X + 2.f, Y, HUDPalette::AquaGlow, SmallFont, 0.96f);
    Y += 24.f;

    // Filigree divider with glowing center diamond.
    Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X + InnerW * 0.45f, Y), 1.2f, HUDPalette::AquaSoft);
    DrawDiamond(FVector2D(X + InnerW * 0.5f, Y), 5.5f, HUDPalette::AquaGlow, HUDPalette::TextBright);
    Canvas->K2_DrawLine(FVector2D(X + InnerW * 0.55f, Y), FVector2D(X + InnerW, Y), 1.2f, HUDPalette::AquaSoft);
    Y += 26.f;

    // Expedition Mode Selector.
    DrawShadowText(TEXT("EXPEDITION MODE"), X, Y + 2.f, HUDPalette::TextMuted, SmallFont, 0.92f);
    DrawKeycap(X + InnerW - 62.f, Y, TEXT("M"), SmallFont);
    DrawShadowText(TEXT("Cycle"), X + InnerW - 34.f, Y + 2.f, HUDPalette::TextMuted, SmallFont, 0.88f);
    Y += 26.f;

    const TCHAR* Modes[] = { TEXT("NURSERY"), TEXT("FREE SWIM"), TEXT("TIMED 10:00") };
    const int32 ActiveModeIdx = static_cast<int32>(Mode->GetDiveMode());
    const float TabW = (InnerW - 12.f) / 3.f;
    for (int32 i = 0; i < 3; ++i)
    {
        const float TabX = X + i * (TabW + 6.f);
        const bool bSel = (i == ActiveModeIdx);
        DrawGlassPanel(TabX, Y, TabW, 34.f,
            bSel ? FLinearColor(0.06f, 0.28f, 0.34f, 0.94f) : HUDPalette::CardGlass,
            bSel ? HUDPalette::AquaGlow : HUDPalette::AquaSoft, bSel);
        if (bSel)
            DrawRect(HUDPalette::AquaGlow, TabX + 4.f, Y + 31.f, TabW - 8.f, 2.5f);
        DrawShadowText(Modes[i], TabX + 12.f, Y + 9.f,
            bSel ? HUDPalette::TextBright : HUDPalette::TextMuted, SmallFont, 0.92f);
    }
    Y += 54.f;

    // Species Selection Cards.
    DrawShadowText(TEXT("SELECT SPECIES"), X, Y + 2.f, HUDPalette::TextMuted, SmallFont, 0.92f);
    DrawKeycap(X + InnerW - 76.f, Y, TEXT("TAB"), SmallFont);
    DrawShadowText(TEXT("Switch"), X + InnerW - 38.f, Y + 2.f, HUDPalette::TextMuted, SmallFont, 0.88f);
    Y += 28.f;

    const bool bHind = !Player->IsClownfish();

    // Card 1: Coral Hind
    DrawGlassPanel(X, Y, InnerW, 92.f,
        bHind ? FLinearColor(0.16f, 0.08f, 0.05f, 0.92f) : HUDPalette::CardGlass,
        bHind ? HUDPalette::GoldGlow : HUDPalette::AquaSoft, bHind);
    DrawRect(bHind ? HUDPalette::GoldGlow : HUDPalette::AquaSoft, X, Y, 4.f, 92.f);
    const FString HindName = Mode->IsCoralHindCleared()
        ? TEXT("CORAL HIND   ★ CLEARED")
        : TEXT("CORAL HIND");
    DrawShadowText(HindName, X + 16.f, Y + 10.f, bHind ? HUDPalette::GoldGlow : HUDPalette::TextMuted, MediumFont, 1.05f);
    DrawShadowText(TEXT("APEX REEF PREDATOR  ·  GRAB, TEAR & CLAIM DEN"), X + 16.f, Y + 36.f, HUDPalette::AquaGlow, SmallFont, 0.84f);
    DrawShadowText(TEXT("Hold LMB to clamp prey, RMB to suction-swallow, hold deep den 12s."),
        X + 16.f, Y + 58.f, HUDPalette::TextMuted, SmallFont, 0.86f);
    Y += 104.f;

    // Card 2: Ocellaris Clownfish
    DrawGlassPanel(X, Y, InnerW, 92.f,
        !bHind ? FLinearColor(0.05f, 0.18f, 0.18f, 0.92f) : HUDPalette::CardGlass,
        !bHind ? HUDPalette::AquaGlow : HUDPalette::AquaSoft, !bHind);
    DrawRect(!bHind ? HUDPalette::AquaGlow : HUDPalette::AquaSoft, X, Y, 4.f, 92.f);
    const FString ClownName = Mode->IsClownfishCleared()
        ? TEXT("OCELLARIS CLOWNFISH   ★ CLEARED")
        : TEXT("OCELLARIS CLOWNFISH");
    DrawShadowText(ClownName, X + 16.f, Y + 10.f, !bHind ? HUDPalette::AquaGlow : HUDPalette::TextMuted, MediumFont, 1.05f);
    DrawShadowText(TEXT("SYMBIOTIC FORAGER  ·  SHELTER, NEST & RAISE BROOD"), X + 16.f, Y + 36.f, HUDPalette::GoldGlow, SmallFont, 0.84f);
    DrawShadowText(TEXT("Forage glowing plankton, shelter from predators, raise 3 fry."),
        X + 16.f, Y + 58.f, HUDPalette::TextMuted, SmallFont, 0.86f);
    Y += 110.f;

    // Best Timed Score Crest.
    if (Mode->GetBestTimedScore() > 0)
    {
        DrawGlassPanel(X, Y, InnerW, 30.f, FLinearColor(0.12f, 0.09f, 0.03f, 0.85f), HUDPalette::GoldGlow, false);
        DrawDiamond(FVector2D(X + 16.f, Y + 15.f), 5.f, HUDPalette::GoldGlow, HUDPalette::TextBright);
        DrawShadowText(FString::Printf(TEXT("BEST TIMED RECORD:  %d / 100 PTS"), Mode->GetBestTimedScore()),
            X + 30.f, Y + 7.f, HUDPalette::GoldGlow, SmallFont, 0.95f);
        Y += 44.f;
    }

    // Glowing Primary CTA: DIVE INTO THE REEF.
    const FLinearColor DiveRim(0.32f, 0.96f, 0.88f, Pulse);
    DrawGlassPanel(X, Y, InnerW, 50.f, FLinearColor(0.10f, 0.44f, 0.46f, 0.94f), DiveRim, true);
    DrawRect(FLinearColor(0.38f, 0.96f, 0.88f, 0.18f * Pulse), X + 2.f, Y + 2.f, InnerW - 4.f, 22.f);
    DrawShadowText(TEXT("DIVE INTO THE REEF"), X + 22.f, Y + 14.f, HUDPalette::TextBright, MediumFont, 1.15f);
    DrawKeycap(X + InnerW - 104.f, Y + 15.f, TEXT("ENTER / LMB"), SmallFont);

    // Subtle bottom-left build/control footer.
    DrawShadowText(TEXT("W/S Swim  ·  Mouse/A/D Steer  ·  Shift Sprint  ·  Wheel Zoom  ·  P Pause"),
        X, Canvas->SizeY - 30.f, FLinearColor(0.56f, 0.72f, 0.78f, 0.80f), SmallFont, 0.84f);
}

void ANurseryHUD::DrawPauseModal(UFont* SmallFont, UFont* MediumFont, UFont* LargeFont)
{
    DrawRect(FLinearColor(0.006f, 0.018f, 0.030f, 0.72f), 0.f, 0.f, Canvas->SizeX, Canvas->SizeY);
    const float BoxW = 460.f, BoxH = 264.f;
    const float BoxX = (Canvas->SizeX - BoxW) * 0.5f;
    const float BoxY = (Canvas->SizeY - BoxH) * 0.5f;

    DrawGlassPanel(BoxX, BoxY, BoxW, BoxH, HUDPalette::DeepGlass, HUDPalette::AquaGlow, true);
    DrawShadowText(TEXT("DIVE PAUSED"), BoxX + 158.f, BoxY + 20.f, HUDPalette::TextBright, LargeFont, 1.15f);
    Canvas->K2_DrawLine(FVector2D(BoxX + 36.f, BoxY + 56.f), FVector2D(BoxX + BoxW - 36.f, BoxY + 56.f),
        1.2f, HUDPalette::AquaSoft);

    DrawKeycap(BoxX + 42.f, BoxY + 74.f, TEXT("P / ENTER"), SmallFont);
    DrawShadowText(TEXT("Resume Underwater Dive"), BoxX + 144.f, BoxY + 76.f, HUDPalette::AquaGlow, SmallFont, 1.02f);

    DrawKeycap(BoxX + 42.f, BoxY + 108.f, TEXT("R"), SmallFont);
    DrawShadowText(TEXT("Restart Current Round"), BoxX + 144.f, BoxY + 110.f, HUDPalette::TextBright, SmallFont, 1.02f);

    DrawKeycap(BoxX + 42.f, BoxY + 142.f, TEXT("BACKSPACE"), SmallFont);
    DrawShadowText(TEXT("Return to Species & Mode Hub"), BoxX + 144.f, BoxY + 144.f, HUDPalette::TextBright, SmallFont, 1.02f);

    Canvas->K2_DrawLine(FVector2D(BoxX + 36.f, BoxY + 186.f), FVector2D(BoxX + BoxW - 36.f, BoxY + 186.f),
        1.0f, HUDPalette::AquaSoft);
    DrawShadowText(TEXT("Hold LMB: Grab & Hold Prey   |   RMB: Swallow / Suction"),
        BoxX + 44.f, BoxY + 202.f, HUDPalette::GoldGlow, SmallFont, 0.90f);
    DrawShadowText(TEXT("W/S: Swim  ·  A/D + Mouse: Steer  ·  Shift: Sprint  ·  Wheel: Zoom"),
        BoxX + 44.f, BoxY + 226.f, HUDPalette::TextMuted, SmallFont, 0.86f);
}

void ANurseryHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GetWorld())
        return;

    const APlayerController* PC = GetOwningPlayerController();
    const ANurserySwimmer* Player = PC ? Cast<ANurserySwimmer>(PC->GetPawn()) : nullptr;
    const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Player || !Mode)
        return;

    UFont* SmallFont = GEngine ? GEngine->GetSmallFont() : nullptr;
    UFont* MediumFont = GEngine ? GEngine->GetMediumFont() : SmallFont;
    UFont* LargeFont = GEngine ? GEngine->GetLargeFont() : MediumFont;

    const float DepthM = FMath::Max(0.f, (100.f - Player->GetActorLocation().Z) * 0.01f);
    NurseryAudio::UpdateUnderwaterAmbience(GetWorld(), DepthM, Mode->GetSessionState() != ENurserySessionState::Playing);

    // 1. Title Hub Screen.
    if (Mode->GetSessionState() == ENurserySessionState::Title)
    {
        DrawTitleHub(Player, Mode, SmallFont, MediumFont, LargeFont);
        return;
    }

    // 2. Crimson edge hurt vignette on predator bite + low-vitality / threat perimeter pulse.
    const float HealthFrac = Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth());
    const bool bLowHealth = HealthFrac < 0.35f && !Mode->IsRoundWon();
    const bool bPredatorAlert = !Mode->IsRoundWon()
        && (Mode->IsRivalContesting() || (Player->IsClownfish() && Mode->IsNestUnderThreat()));
    const float HurtAlpha = Player->GetOuchTime() > 0.f
        ? FMath::Clamp(Player->GetOuchTime() / 0.48f, 0.f, 1.f) * 0.40f
        : 0.f;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const float PulseWave = 0.5f + 0.5f * FMath::Sin(TimeSec * (bLowHealth ? 5.2f : 3.4f));
    const float DangerAlpha = bLowHealth ? (0.10f + 0.14f * PulseWave)
        : (bPredatorAlert ? (0.05f + 0.08f * PulseWave) : 0.f);
    const float EdgeAlpha = FMath::Max(HurtAlpha, DangerAlpha);
    if (EdgeAlpha > 0.01f)
    {
        const FLinearColor EdgeColor = (bLowHealth || HurtAlpha > 0.01f)
            ? FLinearColor(0.88f, 0.10f, 0.12f, EdgeAlpha)
            : FLinearColor(0.96f, 0.48f, 0.12f, EdgeAlpha);
        const float Edge = bLowHealth || HurtAlpha > 0.01f ? 28.f : 20.f;
        DrawRect(EdgeColor, 0.f, 0.f, Canvas->SizeX, Edge);
        DrawRect(EdgeColor, 0.f, Canvas->SizeY - Edge, Canvas->SizeX, Edge);
        DrawRect(EdgeColor, 0.f, Edge, Edge, Canvas->SizeY - Edge * 2.f);
        DrawRect(EdgeColor, Canvas->SizeX - Edge, Edge, Edge, Canvas->SizeY - Edge * 2.f);
    }
    if (bLowHealth && Mode->GetSessionState() == ENurserySessionState::Playing)
    {
        NurseryAudio::PlayDangerPulse(GetWorld());
    }

    const int32 Stage = Player->GetStage();
    const EPlayerSpecies PlayerSpecies = Player->GetPlayerSpecies();

    // 3. Top-Center Subnautica-style Depth & Biome Ribbon.
    {
        const TCHAR* BiomeName = DepthM < 5.5f ? TEXT("SUNLIT SHALLOWS")
            : DepthM < 9.5f ? TEXT("TWILIGHT REEF WALL") : TEXT("ABYSSAL DROP-OFF");
        const FLinearColor BiomeColor = DepthM < 5.5f ? HUDPalette::AquaGlow
            : DepthM < 9.5f ? FLinearColor(0.45f, 0.78f, 1.f, 0.96f)
            : FLinearColor(0.64f, 0.52f, 1.f, 0.96f);
        const FString Ribbon = FString::Printf(TEXT("DEPTH  %.1fm   ·   %s"), DepthM, BiomeName);
        float RibW = 0.f, RibH = 0.f;
        GetTextSize(Ribbon, RibW, RibH, SmallFont, 0.92f);
        const float PillW = RibW + 38.f;
        const float PillX = (Canvas->SizeX - PillW) * 0.5f;
        DrawGlassPanel(PillX, 16.f, PillW, 26.f, HUDPalette::DeepGlass, BiomeColor, false);
        DrawDiamond(FVector2D(PillX + 14.f, 29.f), 4.f, BiomeColor, HUDPalette::TextBright);
        DrawShadowText(Ribbon, PillX + 26.f, 22.f, BiomeColor, SmallFont, 0.92f);
    }

    // 4. Bottom-Left AAA Vitality & Evolution Cluster (Hex Stage Crest + 4 glossy beveled bars).
    {
        const float ClusterX = 24.f;
        const float ClusterW = 304.f;
        const float ClusterH = 148.f;
        const float ClusterY = Canvas->SizeY - ClusterH - 22.f;

        DrawGlassPanel(ClusterX, ClusterY, ClusterW, ClusterH, HUDPalette::DeepGlass, HUDPalette::AquaGlow, true);

        // Hexagonal Stage Crest on the left side of the cluster.
        const FVector2D HexCentre(ClusterX + 42.f, ClusterY + ClusterH * 0.5f);
        const FLinearColor StageAccent = Stage >= 4 ? HUDPalette::GoldGlow : HUDPalette::AquaGlow;
        DrawHexBadge(HexCentre, 28.f, FLinearColor(0.03f, 0.11f, 0.16f, 0.95f), StageAccent);
        DrawShadowText(TEXT("STG"), HexCentre.X - 11.f, HexCentre.Y - 16.f, HUDPalette::TextMuted, SmallFont, 0.78f);
        DrawShadowText(FString::FromInt(Stage), HexCentre.X - 6.f, HexCentre.Y - 3.f, StageAccent, LargeFont, 1.05f);
        DrawShadowText(FString::Printf(TEXT("DMG %d"), Player->GetBiteDamage()),
            ClusterX + 16.f, ClusterY + ClusterH - 22.f, HUDPalette::GoldGlow, SmallFont, 0.80f);

        // 4 Beveled Vital Bars on the right side of the cluster.
        const float BarX = ClusterX + 84.f;
        const float BarW = ClusterW - 98.f;
        const float BarH = 9.f;
        float BarY = ClusterY + 24.f;

        DrawAAABar(BarX, BarY, BarW, BarH, Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth()),
            HUDPalette::CoralRed, TEXT("VITALITY"),
            FString::Printf(TEXT("%.0f/%.0f"), Player->GetHealth(), Player->GetMaxHealth()), SmallFont);
        BarY += 32.f;

        DrawAAABar(BarX, BarY, BarW, BarH, Player->GetStamina() / 100.f,
            HUDPalette::AmberSta, TEXT("STAMINA"),
            FString::Printf(TEXT("%.0f%%"), Player->GetStamina()), SmallFont);
        BarY += 32.f;

        DrawAAABar(BarX, BarY, BarW, BarH, Player->GetGut() / NurseryRules::StomachCapacity,
            HUDPalette::NectarGut, TEXT("STOMACH"),
            FString::Printf(TEXT("%.0f%%"), (Player->GetGut() / NurseryRules::StomachCapacity) * 100.f), SmallFont);
        BarY += 32.f;

        const float PrevThreshold = NurseryRules::StageNutritionThreshold(Stage, PlayerSpecies);
        const float NextThreshold = NurseryRules::StageNutritionThreshold(Stage + 1, PlayerSpecies);
        const float GrowthFrac = NextThreshold > PrevThreshold
            ? (Player->GetDigested() - PrevThreshold) / (NextThreshold - PrevThreshold)
            : 1.f;
        DrawAAABar(BarX, BarY, BarW, BarH, GrowthFrac,
            HUDPalette::EvoCyan, TEXT("EVOLUTION"),
            Stage >= 4 ? TEXT("APEX") : FString::Printf(TEXT("%.0f%%"), FMath::Clamp(GrowthFrac, 0.f, 1.f) * 100.f), SmallFont);

        // Species Active Ability [E] slot docked beside the Vitality Cluster.
        const FString AbilityName = Player->IsClownfish() ? TEXT("REEF DART") : TEXT("AMBUSH LUNGE");
        const FLinearColor AbilityAccent = Player->IsClownfish() ? HUDPalette::AquaGlow : HUDPalette::GoldGlow;
        DrawAbilitySlot(ClusterX + ClusterW + 12.f, Canvas->SizeY - 80.f, AbilityName, AbilityAccent, 0.f, false, SmallFont);
    }

    // 5. Top-Right Ecosystem Quest Card.
    {
        const TCHAR* SpeciesLabel = Player->IsClownfish() ? TEXT("OCELLARIS CLOWNFISH") : TEXT("CORAL HIND");
        const TCHAR* ModeLabel = Mode->GetDiveMode() == ENurseryDiveMode::FreeSwim ? TEXT("FREE SWIM")
            : Mode->GetDiveMode() == ENurseryDiveMode::Timed ? TEXT("TIMED") : TEXT("NURSERY");
        const float CardW = 412.f;
        const float CardX = Canvas->SizeX - CardW - 22.f;
        const float CardY = 16.f;
        DrawGlassPanel(CardX, CardY, CardW, 66.f, HUDPalette::DeepGlass, HUDPalette::AquaGlow, true);
        DrawRect(Player->IsClownfish() ? HUDPalette::AquaGlow : HUDPalette::GoldGlow, CardX, CardY, 3.5f, 66.f);

        DrawShadowText(FString::Printf(TEXT("%s  ·  %s"), SpeciesLabel, ModeLabel),
            CardX + 14.f, CardY + 8.f, HUDPalette::GoldGlow, SmallFont, 0.94f);
        DrawShadowText(Mode->GetObjectiveText(Player),
            CardX + 14.f, CardY + 28.f, HUDPalette::TextBright, SmallFont, 0.90f);
        DrawShadowText(TEXT("[P] Pause   [H] Controls   [Tab] Fish   [F3] Perf"),
            CardX + 14.f, CardY + 48.f, HUDPalette::TextMuted, SmallFont, 0.80f);

        float SubY = CardY + 74.f;
        if (Mode->GetDiveMode() == ENurseryDiveMode::Timed)
        {
            const int32 TotalSec = FMath::CeilToInt(FMath::Max(0.f, Mode->GetTimedRemaining()));
            const int32 Min = TotalSec / 60;
            const int32 Sec = TotalSec % 60;
            DrawGlassPanel(CardX + CardW - 230.f, SubY, 230.f, 26.f, HUDPalette::DeepGlass, HUDPalette::GoldGlow, false);
            DrawShadowText(FString::Printf(TEXT("TIME %02d:%02d   ·   SCORE %d/100"), Min, Sec, Mode->GetTimedScore(Player)),
                CardX + CardW - 218.f, SubY + 6.f, HUDPalette::GoldGlow, SmallFont, 0.92f);
            SubY += 32.f;
        }

        if (Player->IsClownfish() && !Mode->IsRoundWon())
        {
            if (Mode->IsNestUnderThreat())
            {
                DrawGlassPanel(CardX + CardW - 250.f, SubY, 250.f, 26.f, FLinearColor(0.36f, 0.05f, 0.06f, 0.90f), HUDPalette::CoralRed, false);
                DrawShadowText(TEXT("! NEST UNDER THREAT — RETURN"), CardX + CardW - 238.f, SubY + 6.f, FLinearColor(1.f, 0.72f, 0.64f, 1.f), SmallFont, 0.92f);
            }
            else if (Mode->GetNestState() == ENestState::Eggs)
            {
                DrawGlassPanel(CardX + CardW - 220.f, SubY, 220.f, 26.f, HUDPalette::DeepGlass, HUDPalette::GoldGlow, false);
                DrawShadowText(FString::Printf(TEXT("EGGS HATCHING:  %.1fs"), Mode->GetEggTimeRemaining()),
                    CardX + CardW - 208.f, SubY + 6.f, HUDPalette::GoldGlow, SmallFont, 0.92f);
            }
            else if (Mode->GetNestState() == ENestState::Fry)
            {
                DrawGlassPanel(CardX + CardW - 270.f, SubY, 270.f, 26.f, HUDPalette::DeepGlass, HUDPalette::AquaGlow, false);
                DrawShadowText(FString::Printf(TEXT("FRY FED %d/3  ·  FOOD %d/3 ([F] FEED)"), Mode->GetBroodFed(), Mode->GetProvisions()),
                    CardX + CardW - 258.f, SubY + 6.f, HUDPalette::AquaGlow, SmallFont, 0.92f);
            }
        }
    }

    // Clownfish Safe Shelter indicator above vital cluster.
    if (Player->IsClownfish() && !Mode->IsRoundWon() && Mode->IsPlayerInShelter(Player->GetActorLocation()))
    {
        const float SafeY = Canvas->SizeY - 204.f;
        DrawGlassPanel(24.f, SafeY, 178.f, 24.f, FLinearColor(0.04f, 0.24f, 0.19f, 0.88f), HUDPalette::AquaGlow, false);
        DrawDiamond(FVector2D(38.f, SafeY + 12.f), 4.f, HUDPalette::AquaGlow, HUDPalette::TextBright);
        DrawShadowText(TEXT("SAFE IN SHELTER"), 50.f, SafeY + 5.f, HUDPalette::AquaGlow, SmallFont, 0.90f);
    }

    // 6. Rival Shelter & Stage 3 Den World Markers + Right-Edge Vertical Den Hold Bar.
    if (Mode->IsRivalContesting())
    {
        const FVector ScreenPos = Project(Mode->GetHideoutLocation());
        if (ScreenPos.Z > 0.f)
        {
            const float MarkerX = FMath::Clamp(ScreenPos.X, 60.f, Canvas->SizeX - 180.f);
            const float MarkerY = FMath::Clamp(ScreenPos.Y, 80.f, Canvas->SizeY - 60.f);
            DrawGlassPanel(MarkerX - 8.f, MarkerY - 6.f, 152.f, 24.f, FLinearColor(0.04f, 0.28f, 0.19f, 0.86f), HUDPalette::AquaGlow, false);
            DrawShadowText(TEXT("SHELTER (HIDE)"), MarkerX + 4.f, MarkerY - 1.f, HUDPalette::AquaGlow, SmallFont, 0.92f);
        }
    }

    if (Mode->GetDiveMode() == ENurseryDiveMode::Nursery && !Player->IsClownfish() && Stage == 3 && !Mode->IsRoundWon())
    {
        const FVector DenScreen = Project(Mode->GetDenLocation());
        if (DenScreen.Z > 0.f)
        {
            const float MarkerX = FMath::Clamp(DenScreen.X, 60.f, Canvas->SizeX - 170.f);
            const float MarkerY = FMath::Clamp(DenScreen.Y, 80.f, Canvas->SizeY - 60.f);
            const FString DenLabel = Mode->IsDenGuardCleared() ? TEXT("DEN · HOLD 12s") : TEXT("DEN · GUARDED");
            DrawGlassPanel(MarkerX - 8.f, MarkerY - 6.f, 146.f, 24.f, FLinearColor(0.24f, 0.16f, 0.04f, 0.88f), HUDPalette::GoldGlow, false);
            DrawShadowText(DenLabel, MarkerX + 4.f, MarkerY - 1.f, HUDPalette::GoldGlow, SmallFont, 0.92f);
        }

        const float HoldFrac = FMath::Clamp(Mode->GetDenHoldTime() / NurseryRules::DenHoldRequiredSeconds, 0.f, 1.f);
        const float BarRightX = Canvas->SizeX - 42.f;
        const float BarTopY = Canvas->SizeY * 0.30f;
        const float BarHeight = Canvas->SizeY * 0.40f;
        DrawGlassPanel(BarRightX, BarTopY, 18.f, BarHeight, HUDPalette::DeepGlass, HUDPalette::GoldGlow, false);
        if (HoldFrac > 0.f)
        {
            const float FillH = (BarHeight - 4.f) * HoldFrac;
            DrawRect(HUDPalette::GoldGlow, BarRightX + 2.f, BarTopY + BarHeight - 2.f - FillH, 14.f, FillH);
        }
        DrawShadowText(FString::Printf(TEXT("DEN %.1fs"), Mode->GetDenHoldTime()),
            BarRightX - 58.f, BarTopY + BarHeight + 8.f, HUDPalette::GoldGlow, SmallFont, 0.92f);
    }

    // 7. Contextual Bottom-Center Action Prompts (Eat / Swallow / Holding Prey).
    const FMealPrompt Meal = Mode->QueryPlayerMeal(Player);
    if (Meal.bAvailable && !Mode->IsRoundWon())
    {
        const FString Prompt = Meal.Label.ToUpper();
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(Prompt, TextW, TextH, SmallFont, 0.96f);
        const float PillW = TextW + 74.f;
        const float PillX = (Canvas->SizeX - PillW) * 0.5f;
        const float PillY = Canvas->SizeY - 68.f;
        DrawGlassPanel(PillX, PillY, PillW, 30.f, HUDPalette::DeepGlass, HUDPalette::AquaGlow, true);
        DrawKeycap(PillX + 10.f, PillY + 5.f, TEXT("RMB"), SmallFont);
        DrawShadowText(Prompt, PillX + 54.f, PillY + 7.f, HUDPalette::TextBright, SmallFont, 0.96f);
    }

    if (Mode->IsHoldingPrey() && !Mode->IsRoundWon())
    {
        const FString HoldText = FString::Printf(TEXT("HOLDING %s  ·  [RMB] SWALLOW  ·  RELEASE [LMB] TO DROP"),
            *Mode->GetHeldPreyName().ToUpper());
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(HoldText, TextW, TextH, SmallFont, 0.92f);
        const float PillW = TextW + 32.f;
        const float HoldX = (Canvas->SizeX - PillW) * 0.5f;
        const float HoldY = Canvas->SizeY - 106.f;
        DrawGlassPanel(HoldX, HoldY, PillW, 28.f, FLinearColor(0.20f, 0.11f, 0.03f, 0.90f), HUDPalette::GoldGlow, true);
        DrawShadowText(HoldText, HoldX + 16.f, HoldY + 6.f, HUDPalette::GoldGlow, SmallFont, 0.92f);
    }

    // 8. Celebration / Stage-Up / Time-Up Banner.
    if (Mode->IsRoundWon())
    {
        const FString Banner = Mode->GetDiveMode() == ENurseryDiveMode::Timed
            ? FString::Printf(TEXT("TIMED VICTORY!  ·  SCORE %d / 100  ·  PRESS [R] TO PLAY AGAIN"), Mode->GetTimedScore(Player))
            : Player->IsClownfish()
                ? TEXT("STAGE 4 APEX  ·  BROOD RAISED!  ·  PRESS [R] TO PLAY AGAIN")
                : TEXT("STAGE 4 APEX  ·  DEEP DEN CLAIMED!  ·  PRESS [R] TO PLAY AGAIN");
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(Banner, TextW, TextH, MediumFont, 1.08f);
        const float PillW = TextW + 56.f;
        const float BannerX = (Canvas->SizeX - PillW) * 0.5f;
        DrawGlassPanel(BannerX, 62.f, PillW, 40.f, FLinearColor(0.04f, 0.22f, 0.19f, 0.92f), HUDPalette::GoldGlow, true);
        DrawDiamond(FVector2D(BannerX + 18.f, 82.f), 5.f, HUDPalette::GoldGlow, HUDPalette::TextBright);
        DrawShadowText(Banner, BannerX + 32.f, 72.f, HUDPalette::GoldGlow, MediumFont, 1.08f);
    }
    else if (Mode->IsRoundLost())
    {
        const FString Banner = FString::Printf(TEXT("TIME EXPIRED  ·  SCORE %d / 100  ·  PRESS [R] TO RETRY"),
            Mode->GetTimedScore(Player));
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(Banner, TextW, TextH, MediumFont, 1.08f);
        const float PillW = TextW + 44.f;
        const float BannerX = (Canvas->SizeX - PillW) * 0.5f;
        DrawGlassPanel(BannerX, 62.f, PillW, 40.f, FLinearColor(0.32f, 0.06f, 0.06f, 0.92f), HUDPalette::CoralRed, true);
        DrawShadowText(Banner, BannerX + 22.f, 72.f, FLinearColor(1.f, 0.80f, 0.72f, 1.f), MediumFont, 1.08f);
    }
    else if (Player->GetGrowthBannerTime() > 0.f)
    {
        const FString Banner = FString::Printf(TEXT("EVOLVED TO STAGE %d  ·  BITE DAMAGE %d"),
            Stage, Player->GetBiteDamage());
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(Banner, TextW, TextH, MediumFont, 1.12f);
        const float PillW = TextW + 56.f;
        const float BannerX = (Canvas->SizeX - PillW) * 0.5f;
        DrawGlassPanel(BannerX, 62.f, PillW, 38.f, HUDPalette::DeepGlass, HUDPalette::AquaGlow, true);
        DrawDiamond(FVector2D(BannerX + 18.f, 81.f), 5.f, HUDPalette::AquaGlow, HUDPalette::TextBright);
        DrawShadowText(Banner, BannerX + 32.f, 71.f, HUDPalette::AquaGlow, MediumFont, 1.12f);
    }
    else if (bLowHealth)
    {
        const FString Warning = TEXT("! LOW VITALITY  ·  EVADE PREDATORS OR EAT TO RECOVER");
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(Warning, TextW, TextH, SmallFont, 0.96f);
        const float PillW = TextW + 38.f;
        const float BannerX = (Canvas->SizeX - PillW) * 0.5f;
        DrawGlassPanel(BannerX, 54.f, PillW, 28.f, FLinearColor(0.32f, 0.05f, 0.06f, 0.88f), HUDPalette::CoralRed, false);
        DrawShadowText(Warning, BannerX + 19.f, 60.f, FLinearColor(1.f, 0.78f, 0.72f, 1.f), SmallFont, 0.96f);
    }

    // 9. First-meal / Plankton / Nest diamond pin marker.
    FVector GuideWorld = FVector::ZeroVector;
    FString GuideLabel;
    FLinearColor GuideColor;
    if (Mode->TryGetGuideWaypoint(Player, GuideWorld, GuideLabel, GuideColor))
    {
        const FVector Screen = Project(GuideWorld + FVector(0.f, 0.f, 24.f));
        if (Screen.Z > 0.f && Screen.X > 40.f && Screen.X < Canvas->SizeX - 120.f
            && Screen.Y > 60.f && Screen.Y < Canvas->SizeY - 60.f)
        {
            DrawDiamond(FVector2D(Screen.X, Screen.Y), 6.f, HUDPalette::DeepGlass, GuideColor);
            DrawShadowText(GuideLabel, Screen.X + 11.f, Screen.Y - 7.f, GuideColor, SmallFont, 0.88f);
        }
    }

    // 10. High-Impact Bite Teeth Crosshair & Suction Ring (center screen stays clear while swimming).
    if (Player->IsBiteActive() || Mode->IsHoldingPrey())
    {
        const float ScaleRatio = Player->GetCurrentScale() / NurseryRules::StageScale(1, PlayerSpecies);
        const FVector BiteWorld = Player->GetMouthLocation() + Player->GetAimDirection() * (12.f * ScaleRatio);
        const FVector Projected = Project(BiteWorld);
        if (Projected.Z > 0.f)
        {
            const bool bHolding = Mode->IsHoldingPrey();
            const float Elapsed = Player->GetBiteElapsed();
            const float Windup = 0.14f;
            const float Open = bHolding ? 0.25f
                : (Elapsed < Windup
                    ? FMath::SmoothStep(0.f, 1.f, Elapsed / Windup)
                    : 1.f - FMath::SmoothStep(0.f, 1.f, (Elapsed - Windup) / 0.12f));
            const float Fade = bHolding ? 0.92f
                : (1.f - FMath::SmoothStep(0.f, 1.f, (Elapsed - 0.27f) / 0.18f));
            const float Impact = Player->GetBitePunch();
            const bool bHit = Impact > 0.f || bHolding;
            FLinearColor Enamel = bHit
                ? FLinearColor(1.f, 0.78f, 0.42f, Fade)
                : FLinearColor(0.93f, 0.97f, 0.98f, Fade * 0.72f);
            const float Spread = FMath::Lerp(3.f, 20.f, Open);
            DrawBiteTeeth(FVector2D(Projected.X, Projected.Y), Spread, Enamel, Impact);
        }
    }

    if (Player->GetSuctionTime() > 0.f)
    {
        const FVector Projected = Project(Player->GetMouthLocation());
        if (Projected.Z > 0.f)
        {
            const float T = FMath::Clamp(Player->GetSuctionTime() / 0.28f, 0.f, 1.f);
            DrawRing(FVector2D(Projected.X, Projected.Y), FMath::Lerp(10.f, 44.f, T), 2.0f,
                FLinearColor(0.45f, 0.96f, 0.88f, T * 0.75f));
        }
    }

    // 11. World-projected damage numbers on living fish hits.
    for (const FDamagePopup& Popup : Mode->GetDamagePopups())
    {
        const FVector ScreenPos = Project(Popup.WorldLocation + FVector(0.f, 0.f, 28.f));
        if (ScreenPos.Z <= 0.f)
            continue;
        const float Alpha = FMath::Clamp(Popup.TimeRemaining / 0.58f, 0.f, 1.f);
        DrawShadowText(FString::FromInt(Popup.Amount), ScreenPos.X, ScreenPos.Y - (1.f - Alpha) * 32.f,
            FLinearColor(1.f, 0.84f, 0.34f, Alpha), MediumFont, 1.28f);
    }

    // 12. Pause Modal.
    if (Mode->GetSessionState() == ENurserySessionState::Paused)
    {
        DrawPauseModal(SmallFont, MediumFont, LargeFont);
        return;
    }

    // 13. Toggleable Controls Overlay ([H]).
    if (Mode->IsHelpVisible())
    {
        const float HelpX = 24.f;
        const float HelpY = 22.f;
        DrawGlassPanel(HelpX, HelpY, 392.f, 196.f, HUDPalette::DeepGlass, HUDPalette::AquaGlow, true);
        DrawShadowText(TEXT("CONTROLS  ([H] CLOSE)"), HelpX + 14.f, HelpY + 10.f, HUDPalette::GoldGlow, SmallFont, 1.0f);
        DrawShadowText(TEXT("W/S + Mouse/AD : Swim & steer  |  Shift : Sprint"), HelpX + 14.f, HelpY + 36.f, HUDPalette::TextBright, SmallFont, 0.92f);
        DrawShadowText(TEXT("Left Click     : Bite prey  |  Hold LMB : Grab & Hold"), HelpX + 14.f, HelpY + 58.f, HUDPalette::TextBright, SmallFont, 0.92f);
        DrawShadowText(TEXT("Right Click    : Swallow held / Suction eat"), HelpX + 14.f, HelpY + 80.f, HUDPalette::TextBright, SmallFont, 0.92f);
        DrawShadowText(TEXT("E              : Species Ability (Lunge / Reef Dart)"), HelpX + 14.f, HelpY + 102.f, HUDPalette::GoldGlow, SmallFont, 0.92f);
        DrawShadowText(TEXT("Mouse Wheel    : Zoom camera in / out"), HelpX + 14.f, HelpY + 124.f, HUDPalette::TextBright, SmallFont, 0.92f);
        DrawShadowText(TEXT("F / Tab / M    : Nest / Switch Fish / Cycle Mode"), HelpX + 14.f, HelpY + 146.f, HUDPalette::TextBright, SmallFont, 0.92f);
        DrawShadowText(TEXT("P / R / F3     : Pause / Restart / FPS Telemetry"), HelpX + 14.f, HelpY + 168.f, HUDPalette::AquaGlow, SmallFont, 0.92f);
    }

    // 14. Live FPS / Frame-Time Telemetry Pill ([F3]).
    if (Mode->IsPerfVisible())
    {
        const float FrameMs = FMath::Max(0.1f, Mode->GetSmoothedFrameMs());
        const float Fps = 1000.f / FrameMs;
        const FString PerfText = FString::Printf(
            TEXT("FPS %.0f  ·  %.1f ms (max %.1f)  ·  Fish %d  ·  %.1fm"),
            Fps, FrameMs, Mode->GetWorstFrameMs(), Mode->GetLivingFishCount(), DepthM);
        const float PillW = 396.f;
        const float PillX = Canvas->SizeX - PillW - 22.f;
        const float PillY = Canvas->SizeY - 38.f;
        DrawGlassPanel(PillX, PillY, PillW, 24.f, HUDPalette::DeepGlass, HUDPalette::AquaSoft, false);
        DrawShadowText(PerfText, PillX + 12.f, PillY + 5.f, HUDPalette::AquaGlow, SmallFont, 0.88f);
    }
}
