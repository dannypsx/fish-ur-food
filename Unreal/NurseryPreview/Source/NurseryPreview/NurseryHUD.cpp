#include "NurseryHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Texture2D.h"
#include "GameFramework/PlayerController.h"
#include "NurseryAudio.h"
#include "NurseryPreviewMode.h"

namespace FgPalette
{
    const FLinearColor DarkBezel(0.025f, 0.030f, 0.038f, 0.92f);
    const FLinearColor DarkCard(0.015f, 0.020f, 0.028f, 0.80f);
    const FLinearColor RimLight(0.32f, 0.36f, 0.42f, 0.72f);
    const FLinearColor HealthRed(0.86f, 0.12f, 0.12f, 0.98f);
    const FLinearColor HealthEmpty(0.18f, 0.05f, 0.06f, 0.90f);
    const FLinearColor FoodGreen(0.46f, 0.86f, 0.14f, 0.98f);
    const FLinearColor FoodEmpty(0.07f, 0.15f, 0.05f, 0.90f);
    const FLinearColor StaminaGold(0.96f, 0.74f, 0.12f, 0.98f);
    const FLinearColor StaminaEmpty(0.07f, 0.09f, 0.12f, 0.92f);
    const FLinearColor ExpSilver(0.88f, 0.92f, 0.96f, 0.96f);
    const FLinearColor AquaAccent(0.24f, 0.90f, 0.94f, 0.98f);
    const FLinearColor GoldAccent(1.00f, 0.82f, 0.24f, 0.98f);
    const FLinearColor TextWhite(0.97f, 0.98f, 1.00f, 1.00f);
    const FLinearColor TextMuted(0.72f, 0.78f, 0.84f, 0.94f);
    const FLinearColor OutlineBlack(0.01f, 0.01f, 0.015f, 0.95f);
}

void ANurseryHUD::EnsureUITextures()
{
    if (bTriedLoadingTextures)
        return;
    bTriedLoadingTextures = true;
    LogoTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Imported/UI/T_UI_Logo.T_UI_Logo"));
    LungeIconTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Imported/UI/T_UI_Icon_Lunge.T_UI_Icon_Lunge"));
    DartIconTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Imported/UI/T_UI_Icon_Dart.T_UI_Icon_Dart"));
    CoilStrikeIconTexture = LoadObject<UTexture2D>(nullptr, TEXT("/Game/Imported/UI/T_UI_Icon_CoilStrike.T_UI_Icon_CoilStrike"));
}

void ANurseryHUD::DrawBoldText(const FString& Text, float X, float Y, const FLinearColor& Color,
    UFont* Font, float Scale, bool bThickOutline)
{
    const FLinearColor OutCol(0.01f, 0.01f, 0.015f, Color.A * 0.94f);
    if (bThickOutline)
    {
        const float O = FMath::Max(1.4f, Scale * 1.15f);
        DrawText(Text, OutCol, X - O, Y, Font, Scale);
        DrawText(Text, OutCol, X + O, Y, Font, Scale);
        DrawText(Text, OutCol, X, Y - O, Font, Scale);
        DrawText(Text, OutCol, X, Y + O, Font, Scale);
        DrawText(Text, OutCol, X + O, Y + O, Font, Scale);
    }
    else
    {
        DrawText(Text, OutCol, X + 1.5f, Y + 1.5f, Font, Scale);
    }
    DrawText(Text, Color, X, Y, Font, Scale);
}

void ANurseryHUD::DrawPill(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border)
{
    DrawRect(Fill, X, Y, W, H);
    Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X + W, Y), 1.4f, Border);
    Canvas->K2_DrawLine(FVector2D(X, Y + H), FVector2D(X + W, Y + H), 1.4f, Border);
    Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X, Y + H), 1.4f, Border);
    Canvas->K2_DrawLine(FVector2D(X + W, Y), FVector2D(X + W, Y + H), 1.4f, Border);
}

void ANurseryHUD::DrawArcSegment(const FVector2D& Centre, float InnerR, float OuterR,
    float StartAngleDeg, float EndAngleDeg, const FLinearColor& Fill, const FLinearColor& Border)
{
    constexpr int32 SubSteps = 5;
    for (int32 s = 0; s < SubSteps; ++s)
    {
        const float A0 = FMath::DegreesToRadians(FMath::Lerp(StartAngleDeg, EndAngleDeg, static_cast<float>(s) / SubSteps));
        const float A1 = FMath::DegreesToRadians(FMath::Lerp(StartAngleDeg, EndAngleDeg, static_cast<float>(s + 1) / SubSteps));
        const FVector2D In0(Centre.X + FMath::Cos(A0) * InnerR, Centre.Y - FMath::Sin(A0) * InnerR);
        const FVector2D Out0(Centre.X + FMath::Cos(A0) * OuterR, Centre.Y - FMath::Sin(A0) * OuterR);
        const FVector2D In1(Centre.X + FMath::Cos(A1) * InnerR, Centre.Y - FMath::Sin(A1) * InnerR);
        const FVector2D Out1(Centre.X + FMath::Cos(A1) * OuterR, Centre.Y - FMath::Sin(A1) * OuterR);

        FCanvasTriangleItem TriA(In0, Out0, Out1, GWhiteTexture);
        TriA.SetColor(Fill);
        TriA.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(TriA);

        FCanvasTriangleItem TriB(In0, Out1, In1, GWhiteTexture);
        TriB.SetColor(Fill);
        TriB.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(TriB);

        Canvas->K2_DrawLine(Out0, Out1, 1.4f, Border);
        Canvas->K2_DrawLine(In0, In1, 1.1f, Border);
    }
    const float R0 = FMath::DegreesToRadians(StartAngleDeg);
    const float R1 = FMath::DegreesToRadians(EndAngleDeg);
    Canvas->K2_DrawLine(
        FVector2D(Centre.X + FMath::Cos(R0) * InnerR, Centre.Y - FMath::Sin(R0) * InnerR),
        FVector2D(Centre.X + FMath::Cos(R0) * OuterR, Centre.Y - FMath::Sin(R0) * OuterR),
        1.4f, Border);
    Canvas->K2_DrawLine(
        FVector2D(Centre.X + FMath::Cos(R1) * InnerR, Centre.Y - FMath::Sin(R1) * InnerR),
        FVector2D(Centre.X + FMath::Cos(R1) * OuterR, Centre.Y - FMath::Sin(R1) * OuterR),
        1.4f, Border);
}

void ANurseryHUD::DrawSegmentedBar(float X, float Y, float Width, float Height, int32 Segments,
    float Fraction, const FLinearColor& ActiveColor, const FLinearColor& EmptyColor, bool bRightToLeft)
{
    const float Clamped = FMath::Clamp(Fraction, 0.f, 1.f);
    const float Gap = 3.f;
    const float SegW = (Width - Gap * (Segments - 1)) / Segments;

    // Beveled dark housing behind all blocks.
    DrawRect(FgPalette::DarkBezel, X - 4.f, Y - 3.f, Width + 8.f, Height + 6.f);
    Canvas->K2_DrawLine(FVector2D(X - 4.f, Y - 3.f), FVector2D(X + Width + 4.f, Y - 3.f), 1.4f, FgPalette::RimLight);
    Canvas->K2_DrawLine(FVector2D(X - 4.f, Y + Height + 3.f), FVector2D(X + Width + 4.f, Y + Height + 3.f), 1.4f, FgPalette::RimLight);

    const float ActiveUnits = Clamped * Segments;
    for (int32 i = 0; i < Segments; ++i)
    {
        const int32 OrderIdx = bRightToLeft ? (Segments - 1 - i) : i;
        const float Sx = X + OrderIdx * (SegW + Gap);
        const float SegFill = FMath::Clamp(ActiveUnits - i, 0.f, 1.f);

        DrawRect(EmptyColor, Sx, Y, SegW, Height);
        if (SegFill > 0.01f)
        {
            const float FillW = SegW * SegFill;
            const float FillX = bRightToLeft ? (Sx + SegW - FillW) : Sx;
            DrawRect(ActiveColor, FillX, Y, FillW, Height);
            // Crisp top specular highlight on each lit block.
            DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.28f), FillX, Y, FillW, FMath::Max(2.f, Height * 0.30f));
        }
    }
}

void ANurseryHUD::DrawIconBox(float X, float Y, float Size, UTexture2D* Icon, const FString& KeyTag,
    const FLinearColor& BorderColor, float CooldownFrac, bool bActive, UFont* SmallFont)
{
    const FLinearColor BoxFill = bActive
        ? FLinearColor(0.24f, 0.16f, 0.03f, 0.92f)
        : FLinearColor(0.02f, 0.03f, 0.045f, 0.92f);
    DrawPill(X, Y, Size, Size, BoxFill, bActive ? FgPalette::GoldAccent : BorderColor);

    if (Icon)
    {
        const float Pad = 4.f;
        const float ReadyAlpha = CooldownFrac > 0.01f ? 0.42f : 1.0f;
        Canvas->K2_DrawTexture(Icon, FVector2D(X + Pad, Y + Pad), FVector2D(Size - Pad * 2.f, Size - Pad * 2.f),
            FVector2D::ZeroVector, FVector2D::UnitVector, FLinearColor(1.f, 1.f, 1.f, ReadyAlpha), BLEND_Translucent);
    }

    if (CooldownFrac > 0.01f)
    {
        const float ShadeH = (Size - 2.f) * FMath::Clamp(CooldownFrac, 0.f, 1.f);
        DrawRect(FLinearColor(0.01f, 0.01f, 0.02f, 0.65f), X + 1.f, Y + 1.f, Size - 2.f, ShadeH);
    }

    if (!KeyTag.IsEmpty())
    {
        DrawBoldText(KeyTag, X - 12.f, Y - 2.f, FgPalette::TextWhite, SmallFont, 0.95f, true);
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

void ANurseryHUD::DrawBiteTeeth(const FVector2D& Centre, float Spread, const FLinearColor& Color, float Impact)
{
    if (!Canvas || Color.A <= 0.01f)
        return;

    const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const FVector2D Shake = Impact > 0.15f
        ? FVector2D(FMath::Sin(Time * 95.f) * Impact * 4.5f, FMath::Cos(Time * 112.f) * Impact * 3.8f)
        : FVector2D::ZeroVector;
    const FVector2D Origin = Centre + Shake;

    const FLinearColor OutlineColor(0.014f, 0.035f, 0.045f, Color.A * 0.92f);
    const float ScaleBoost = 1.f + Impact * 0.22f;

    for (int32 Side = -1; Side <= 1; Side += 2)
    {
        for (int32 Slot = 0; Slot < 6; ++Slot)
        {
            const float T = (Slot - 2.5f) / 2.5f;
            const float BaseX = Origin.X + T * 34.f * ScaleBoost;
            const float Arch = (1.f - T * T) * 5.f * ScaleBoost;
            const float BaseY = Origin.Y + Side * (Spread + 12.f - Arch);
            const float TipY = BaseY - Side * FMath::Lerp(15.f, 9.f, FMath::Abs(T)) * ScaleBoost;
            const float HalfWidth = FMath::Lerp(5.0f, 3.2f, FMath::Abs(T)) * ScaleBoost;

            const FVector2D A(BaseX - HalfWidth, BaseY);
            const FVector2D B(BaseX + HalfWidth, BaseY);
            const FVector2D C(BaseX - T * 2.5f, TipY);

            FCanvasTriangleItem Tri(A, B, C, GWhiteTexture);
            Tri.SetColor(Color);
            Tri.BlendMode = SE_BLEND_Translucent;
            Canvas->DrawItem(Tri);

            Canvas->K2_DrawLine(A, C, 1.3f, OutlineColor);
            Canvas->K2_DrawLine(B, C, 1.3f, OutlineColor);
        }
    }

    if (Impact > 0.05f)
    {
        const float RingRadius = FMath::Lerp(30.f, 58.f, 1.f - Impact);
        DrawRing(Origin, RingRadius, 2.4f, FLinearColor(1.f, 0.86f, 0.42f, Impact * 0.85f));
    }
}

void ANurseryHUD::DrawBottomCenterCluster(const ANurserySwimmer* Player,
    UFont* SmallFont, UFont* MediumFont, UFont* LargeFont)
{
    // Iconic Feed & Grow sculpted bottom-center gauge cluster!
    const float Cx = Canvas->SizeX * 0.5f;
    const float BaseY = Canvas->SizeY - 36.f;
    const int32 Stage = Player->GetStage();
    const EPlayerSpecies Species = Player->GetPlayerSpecies();

    // 1. Center semi-circular dark dome backing (radius 68px).
    const FVector2D DomeCentre(Cx, BaseY + 4.f);
    DrawArcSegment(DomeCentre, 0.f, 70.f, 0.f, 180.f, FgPalette::DarkBezel, FgPalette::RimLight);

    // 2. Curved 8-segment golden-yellow Stamina / Boost arc along the top rim of the dome.
    constexpr int32 ArcSegs = 8;
    const float StaminaFrac = FMath::Clamp(Player->GetStamina() / 100.f, 0.f, 1.f);
    const float ActiveArcSegs = StaminaFrac * ArcSegs;
    for (int32 i = 0; i < ArcSegs; ++i)
    {
        // Sweep left-to-right across the top (170° -> 10°).
        const float SegStart = 170.f - i * (160.f / ArcSegs);
        const float SegEnd = 170.f - (i + 1) * (160.f / ArcSegs) + 2.8f;
        const bool bLit = (i + 0.35f) <= ActiveArcSegs;
        DrawArcSegment(DomeCentre, 44.f, 64.f, SegEnd, SegStart,
            bLit ? FgPalette::StaminaGold : FgPalette::StaminaEmpty,
            FLinearColor(0.02f, 0.025f, 0.03f, 0.96f));
    }

    // 3. Left Wing: 10 Segmented Red Health Blocks.
    const float WingW = 166.f;
    const float WingH = 15.f;
    const float WingY = BaseY - 12.f;
    const float HealthFrac = Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth());
    DrawSegmentedBar(Cx - 74.f - WingW, WingY, WingW, WingH, 10,
        HealthFrac, FgPalette::HealthRed, FgPalette::HealthEmpty, true);

    // 4. Right Wing: 10 Segmented Bright-Green Stomach/Food Blocks.
    const float FoodFrac = Player->GetGut() / NurseryRules::StomachCapacity;
    DrawSegmentedBar(Cx + 74.f, WingY, WingW, WingH, 10,
        FoodFrac, FgPalette::FoodGreen, FgPalette::FoodEmpty, false);

    // 5. Center Big Bold Stage Level Number + Bite Damage right below (exact Feed & Grow style).
    const FString StageStr = FString::FromInt(Stage);
    float StgW = 0.f, StgH = 0.f;
    GetTextSize(StageStr, StgW, StgH, LargeFont, 1.95f);
    DrawBoldText(StageStr, Cx - StgW * 0.5f, BaseY - 40.f,
        Stage >= 4 ? FgPalette::GoldAccent : FgPalette::TextWhite, LargeFont, 1.95f, true);

    const FString DmgStr = FString::FromInt(Player->GetBiteDamage());
    float DmgW = 0.f, DmgH = 0.f;
    GetTextSize(DmgStr, DmgW, DmgH, SmallFont, 1.02f);
    DrawBoldText(DmgStr, Cx - DmgW * 0.5f, BaseY - 8.f, FLinearColor(1.f, 0.32f, 0.24f, 1.f), SmallFont, 1.02f, true);

    // 6. Square [E] Ability Icon Box tucked cleanly to the right shoulder of the center dome!
    UTexture2D* SkillIcon = Player->IsClownfish() ? DartIconTexture.Get()
        : (Player->IsMoray() ? CoilStrikeIconTexture.Get() : LungeIconTexture.Get());
    const FLinearColor SkillRim = Player->IsClownfish() ? FgPalette::AquaAccent
        : (Player->IsMoray() ? FLinearColor(0.24f, 0.94f, 0.48f, 1.f) : FgPalette::GoldAccent);
    const float CooldownFrac = Player->GetAbilityCooldownRemaining() / FMath::Max(0.1f, Player->GetAbilityCooldownDuration());
    const bool bAbilityActive = Player->IsAbilityActive();
    DrawIconBox(Cx + 76.f, BaseY - 64.f, 44.f, SkillIcon, TEXT("E"), SkillRim, CooldownFrac, bAbilityActive, SmallFont);
    if (Player->GetAbilityCooldownRemaining() > 0.05f && !bAbilityActive)
    {
        const FString CdStr = FString::Printf(TEXT("%.1f"), Player->GetAbilityCooldownRemaining());
        float CdW = 0.f, CdH = 0.f;
        GetTextSize(CdStr, CdW, CdH, SmallFont, 1.0f);
        DrawBoldText(CdStr, Cx + 76.f + (44.f - CdW) * 0.5f, BaseY - 49.f, FgPalette::TextWhite, SmallFont, 1.0f, true);
    }

    // 7. Bottom Crisp Horizontal Exp / Evolution Bar spanning the entire cluster base.
    const float ExpX = Cx - 74.f - WingW;
    const float ExpW = (WingW + 74.f) * 2.f;
    const float ExpY = BaseY + 12.f;
    const float PrevThreshold = NurseryRules::StageNutritionThreshold(Stage, Species);
    const float NextThreshold = NurseryRules::StageNutritionThreshold(Stage + 1, Species);
    const float ExpFrac = NextThreshold > PrevThreshold
        ? FMath::Clamp((Player->GetDigested() - PrevThreshold) / (NextThreshold - PrevThreshold), 0.f, 1.f)
        : 1.f;

    DrawBoldText(TEXT("Exp"), ExpX - 30.f, ExpY - 3.f, FgPalette::TextWhite, SmallFont, 0.90f, true);
    DrawRect(FgPalette::DarkBezel, ExpX - 2.f, ExpY - 1.f, ExpW + 4.f, 9.f);
    if (ExpFrac > 0.005f)
    {
        DrawRect(Stage >= 4 ? FgPalette::GoldAccent : FgPalette::ExpSilver, ExpX, ExpY + 1.f, ExpW * ExpFrac, 5.f);
    }
}

void ANurseryHUD::DrawTitleHub(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode,
    UFont* SmallFont, UFont* MediumFont, UFont* LargeFont)
{
    // Feed & Grow-style open-center 3D Fish Select Hub!
    // Center 60% of the screen stays COMPLETELY OPEN so the live 3D fish floats in the underwater reef!
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const bool bClown = Player->IsClownfish();
    const bool bMoray = Player->IsMoray();
    const bool bHind = !bClown && !bMoray;
    const FLinearColor MorayEmerald(0.24f, 0.94f, 0.48f, 1.f);

    // Soft dark left-edge & top-edge cinematic vignette strips (never covering the center fish!).
    for (int32 i = 0; i < 6; ++i)
    {
        const float StripW = 260.f - i * 38.f;
        DrawRect(FLinearColor(0.005f, 0.012f, 0.022f, 0.14f), 0.f, 0.f, StripW, H);
    }
    DrawRect(FLinearColor(0.005f, 0.012f, 0.022f, 0.42f), 0.f, 0.f, W, 86.f);

    // 1. TOP-LEFT: Real Custom FISH UR FOOD Emblem Logo!
    float LeftY = 26.f;
    if (LogoTexture)
    {
        const float LogoW = 228.f;
        const float LogoH = LogoW * (472.f / 512.f);
        Canvas->K2_DrawTexture(LogoTexture, FVector2D(28.f, LeftY), FVector2D(LogoW, LogoH),
            FVector2D::ZeroVector, FVector2D::UnitVector, FLinearColor::White, BLEND_Translucent);
        LeftY += LogoH + 28.f;
    }
    else
    {
        DrawBoldText(TEXT("FISH UR FOOD"), 34.f, LeftY + 12.f, FgPalette::AquaAccent, LargeFont, 1.9f, true);
        LeftY += 84.f;
    }

    // 2. LEFT NAVIGATION LIST (clean bold typography — ZERO boxy buttons!).
    const TCHAR* ModeName = Mode->GetDiveMode() == ENurseryDiveMode::FreeSwim ? TEXT("FREE SWIM")
        : Mode->GetDiveMode() == ENurseryDiveMode::Timed ? TEXT("TIMED 10:00") : TEXT("NURSERY");

    DrawBoldText(TEXT("Fish select  >"), 36.f, LeftY, FgPalette::TextWhite, LargeFont, 1.48f, true);
    DrawBoldText(TEXT("[Tab] Switch species"), 38.f, LeftY + 34.f, FgPalette::AquaAccent, SmallFont, 0.92f, true);
    LeftY += 74.f;

    DrawBoldText(FString::Printf(TEXT("Mode: %s"), ModeName), 36.f, LeftY, FgPalette::GoldAccent, MediumFont, 1.24f, true);
    DrawBoldText(TEXT("[M] Cycle game mode"), 38.f, LeftY + 26.f, FgPalette::TextMuted, SmallFont, 0.88f, true);
    LeftY += 62.f;

    DrawBoldText(TEXT("Controls  [H]"), 36.f, LeftY, FgPalette::TextWhite, MediumFont, 1.18f, true);
    LeftY += 42.f;

    DrawBoldText(TEXT("Quit  [Esc]"), 36.f, H - 54.f, FgPalette::TextMuted, MediumFont, 1.10f, true);

    // 3. TOP-CENTER: 3-Species Carousel Header (Coral Hind · Clownfish · Giant Moray).
    {
        const FString HindLabel = TEXT("CORAL HIND");
        const FString ClownLabel = TEXT("CLOWNFISH");
        const FString MorayLabel = TEXT("GIANT MORAY");
        const FString ActiveName = bClown ? TEXT("Ocellaris Clownfish")
            : (bMoray ? TEXT("Giant Moray Eel") : TEXT("Coral Hind Grouper"));

        float Hw = 0.f, Hh = 0.f, Cw = 0.f, Ch = 0.f, Mw = 0.f, Mh = 0.f, Aw = 0.f, Ah = 0.f;
        GetTextSize(HindLabel, Hw, Hh, MediumFont, bHind ? 1.18f : 0.98f);
        GetTextSize(ClownLabel, Cw, Ch, MediumFont, bClown ? 1.18f : 0.98f);
        GetTextSize(MorayLabel, Mw, Mh, MediumFont, bMoray ? 1.18f : 0.98f);
        GetTextSize(ActiveName, Aw, Ah, LargeFont, 1.72f);

        const float Gap = 38.f;
        const float RowW = Hw + Gap + Cw + Gap + Mw;
        const float RowX = (W - RowW) * 0.5f;
        DrawBoldText(HindLabel, RowX, 16.f,
            bHind ? FgPalette::GoldAccent : FgPalette::TextMuted, MediumFont, bHind ? 1.18f : 0.98f, true);
        DrawBoldText(ClownLabel, RowX + Hw + Gap, 16.f,
            bClown ? FgPalette::AquaAccent : FgPalette::TextMuted, MediumFont, bClown ? 1.18f : 0.98f, true);
        DrawBoldText(MorayLabel, RowX + Hw + Gap + Cw + Gap, 16.f,
            bMoray ? MorayEmerald : FgPalette::TextMuted, MediumFont, bMoray ? 1.18f : 0.98f, true);

        // Selected active species name prominently beneath.
        DrawBoldText(ActiveName, (W - Aw) * 0.5f, 44.f, FgPalette::TextWhite, LargeFont, 1.72f, true);
    }

    // 4. RIGHT COLUMN: Compact Feed & Grow "Stats" + "Abilities" Card!
    {
        const float CardW = 286.f;
        const float CardX = W - CardW - 26.f;
        const float CardY = H * 0.28f;
        const float CardH = 316.f;

        // Top dark tab "Stats".
        DrawRect(FgPalette::DarkBezel, CardX, CardY - 28.f, 108.f, 28.f);
        DrawBoldText(TEXT("Stats"), CardX + 26.f, CardY - 22.f, FgPalette::TextWhite, MediumFont, 1.15f, true);

        // Main dark translucent stats container.
        DrawRect(FgPalette::DarkCard, CardX, CardY, CardW, CardH);

        struct FStatLine { const TCHAR* Name; const TCHAR* Val; FLinearColor Col; };
        const FStatLine Rows[7] = {
            { TEXT("Health:"),      bMoray ? TEXT("135")      : TEXT("100"),      FLinearColor(0.96f, 0.34f, 0.24f, 1.f) },
            { TEXT("Damage:"),      bClown ? TEXT("8 - 13")   : (bMoray ? TEXT("24 - 54") : TEXT("17 - 29")), FLinearColor(0.98f, 0.56f, 0.16f, 1.f) },
            { TEXT("Weight:"),      bClown ? TEXT("0.18 KG")  : (bMoray ? TEXT("28.0 KG") : TEXT("2.40 KG")), FLinearColor(0.96f, 0.88f, 0.68f, 1.f) },
            { TEXT("Bite speed:"),  bClown ? TEXT("2.4/s")    : (bMoray ? TEXT("1.9/s") : TEXT("1.8/s")),     FgPalette::AquaAccent },
            { TEXT("Max speed:"),   bClown ? TEXT("8.2 m/s")  : (bMoray ? TEXT("13.2 m/s") : TEXT("9.8 m/s")), FLinearColor(0.68f, 0.94f, 0.26f, 1.f) },
            { TEXT("Passive:"),     bMoray ? TEXT("Crevice +35%") : (bClown ? TEXT("Tunnel Escape") : TEXT("Reef Hunter")), MorayEmerald },
            { TEXT("Playstyle:"),   bClown ? TEXT("Shelter & Brood") : (bMoray ? TEXT("Apex Ambush") : TEXT("Coral Hunter")), FgPalette::TextWhite },
        };

        float Sy = CardY + 14.f;
        for (const FStatLine& R : Rows)
        {
            DrawBoldText(R.Name, CardX + 14.f, Sy, R.Col, SmallFont, 0.98f, false);
            DrawBoldText(R.Val, CardX + 132.f, Sy, R.Col, SmallFont, 0.98f, false);
            Sy += 23.f;
        }

        // Abilities section with real custom PNG icon!
        Sy += 12.f;
        const FString AbilTitle = TEXT("Abilities");
        float AtW = 0.f, AtH = 0.f;
        GetTextSize(AbilTitle, AtW, AtH, MediumFont, 1.22f);
        DrawBoldText(AbilTitle, CardX + (CardW - AtW) * 0.5f, Sy, FgPalette::TextWhite, MediumFont, 1.22f, true);
        Sy += 30.f;

        UTexture2D* SkillIcon = bClown ? DartIconTexture.Get()
            : (bMoray ? CoilStrikeIconTexture.Get() : LungeIconTexture.Get());
        const float SlotSize = 62.f;
        const float SlotX = CardX + 18.f;
        DrawIconBox(SlotX, Sy, SlotSize, SkillIcon, TEXT(""), FgPalette::TextWhite, 0.f, false, SmallFont);

        DrawBoldText(bClown ? TEXT("Reef Dart [E]") : (bMoray ? TEXT("Coil Strike [E]") : TEXT("Ambush Lunge [E]")),
            SlotX + SlotSize + 14.f, Sy + 10.f,
            bClown ? FgPalette::AquaAccent : (bMoray ? MorayEmerald : FgPalette::GoldAccent), SmallFont, 1.02f, true);
        DrawBoldText(bClown ? TEXT("Quick evade & break aggro") : (bMoray ? TEXT("Fang burst +35% ambush") : TEXT("Burst lunge & wide bite")),
            SlotX + SlotSize + 14.f, Sy + 32.f, FgPalette::TextMuted, SmallFont, 0.85f, false);
    }

    // 5. BOTTOM-CENTER: Bold Iconic PLAY Button (exact Feed & Grow center-bottom CTA!).
    {
        const float Pulse = 1.f + 0.04f * FMath::Sin(TimeSec * 4.2f);
        const FString PlayText = TEXT("PLAY");
        float Pw = 0.f, Ph = 0.f;
        GetTextSize(PlayText, Pw, Ph, LargeFont, 2.25f * Pulse);
        const float PlayX = (W - Pw) * 0.5f + 16.f;
        const float PlayY = H - 108.f;

        // Crisp circular Play triangle icon to the left of PLAY.
        const FVector2D TriCenter(PlayX - 32.f, PlayY + Ph * 0.52f);
        DrawRing(TriCenter, 22.f * Pulse, 3.0f, FgPalette::TextWhite);
        FCanvasTriangleItem PlayTri(
            TriCenter + FVector2D(-6.f, -10.f) * Pulse,
            TriCenter + FVector2D(-6.f, 10.f) * Pulse,
            TriCenter + FVector2D(12.f, 0.f) * Pulse,
            GWhiteTexture);
        PlayTri.SetColor(FgPalette::TextWhite);
        PlayTri.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(PlayTri);

        DrawBoldText(PlayText, PlayX, PlayY, FgPalette::TextWhite, LargeFont, 2.25f * Pulse, true);

        const FString Hint = TEXT("PRESS [SPACE] OR [ENTER] TO DIVE");
        float Hw = 0.f, Hh = 0.f;
        GetTextSize(Hint, Hw, Hh, SmallFont, 0.96f);
        DrawBoldText(Hint, (W - Hw) * 0.5f, PlayY + Ph + 10.f, FgPalette::GoldAccent, SmallFont, 0.96f, true);
    }
}

void ANurseryHUD::DrawPauseModal(UFont* SmallFont, UFont* MediumFont, UFont* LargeFont)
{
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    DrawRect(FLinearColor(0.005f, 0.012f, 0.022f, 0.65f), 0.f, 0.f, W, H);

    const float ModalW = 360.f;
    const float ModalH = 228.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;
    DrawPill(Mx, My, ModalW, ModalH, FgPalette::DarkBezel, FgPalette::RimLight);

    const FString Title = TEXT("PAUSED");
    float Tw = 0.f, Th = 0.f;
    GetTextSize(Title, Tw, Th, LargeFont, 1.65f);
    DrawBoldText(Title, (W - Tw) * 0.5f, My + 22.f, FgPalette::TextWhite, LargeFont, 1.65f, true);

    DrawBoldText(TEXT("[P / Enter]   Resume Dive"), Mx + 52.f, My + 82.f, FgPalette::AquaAccent, MediumFont, 1.10f, true);
    DrawBoldText(TEXT("[R]           Restart Round"), Mx + 52.f, My + 114.f, FgPalette::TextWhite, MediumFont, 1.06f, true);
    DrawBoldText(TEXT("[Tab]         Switch Fish"), Mx + 52.f, My + 144.f, FgPalette::TextWhite, MediumFont, 1.06f, true);
    DrawBoldText(TEXT("[Esc]         Back to Main Menu"), Mx + 52.f, My + 174.f, FgPalette::GoldAccent, MediumFont, 1.06f, true);
}

void ANurseryHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GetWorld())
        return;

    EnsureUITextures();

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

    // 1. Open-Center Title / Fish Select Hub.
    if (Mode->GetSessionState() == ENurserySessionState::Title)
    {
        DrawTitleHub(Player, Mode, SmallFont, MediumFont, LargeFont);
        return;
    }

    // 2. Crimson Bite / Low-Vitality Edge Vignette + Underwater Heartbeat Audio.
    const float HealthFrac = Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth());
    const bool bLowHealth = HealthFrac < 0.35f && !Mode->IsRoundWon();
    const bool bPredatorAlert = !Mode->IsRoundWon()
        && (Mode->IsPlayerThreatened() || Mode->IsRivalContesting() || (Player->IsClownfish() && Mode->IsNestUnderThreat()));
    const float HurtAlpha = Player->GetOuchTime() > 0.f
        ? FMath::Clamp(Player->GetOuchTime() / 0.48f, 0.f, 1.f) * 0.42f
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
        const float Edge = bLowHealth || HurtAlpha > 0.01f ? 26.f : 18.f;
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

    // 3. Minimalist Top-Left Stat / Objective Whisper (clean floating bold text, zero clutter boxes — like Image 2!).
    {
        const ENurserySpecies SpecKind = Player->IsClownfish() ? ENurserySpecies::Clownfish
            : (Player->IsMoray() ? ENurserySpecies::Moray : ENurserySpecies::CoralHind);
        const float BaseCm = Player->IsMoray() ? 150.f : NurseryRules::GetProfile(SpecKind).BodyLengthCm;
        const float SizeCm = BaseCm * (Player->GetCurrentScale() / NurseryRules::StageScale(1, PlayerSpecies));
        DrawBoldText(FString::Printf(TEXT("Size: %.0f cm   ·   Depth: %.1fm"), SizeCm, DepthM),
            20.f, 16.f, FgPalette::TextWhite, SmallFont, 0.96f, true);
        DrawBoldText(Mode->GetObjectiveText(Player),
            20.f, 38.f, FgPalette::GoldAccent, SmallFont, 0.96f, true);

        if (Player->IsInCreviceAmbush() && !Mode->IsRoundWon())
        {
            DrawBoldText(TEXT("CREVICE AMBUSH  ·  +35% DMG · 2x STAMINA"),
                20.f, 60.f, FLinearColor(0.24f, 0.96f, 0.52f, 1.f), SmallFont, 0.96f, true);
        }
        else if (Mode->IsWhaleSharkOverhead(Player))
        {
            DrawBoldText(TEXT("WHALE SHARK GLIDING OVERHEAD"),
                20.f, 60.f, FgPalette::AquaAccent, SmallFont, 0.96f, true);
        }
        else if (Player->IsClownfish() && !Mode->IsRoundWon())
        {
            if (Mode->IsNestUnderThreat())
                DrawBoldText(TEXT("! NEST UNDER THREAT — RETURN"), 20.f, 60.f, FgPalette::HealthRed, SmallFont, 1.0f, true);
            else if (Mode->GetNestState() == ENestState::Eggs)
                DrawBoldText(FString::Printf(TEXT("Eggs Hatching: %.1fs"), Mode->GetEggTimeRemaining()), 20.f, 60.f, FgPalette::GoldAccent, SmallFont, 0.96f, true);
            else if (Mode->GetNestState() == ENestState::Fry)
                DrawBoldText(FString::Printf(TEXT("Fry Fed %d/3  ·  Food %d/3 ([F] Feed)"), Mode->GetBroodFed(), Mode->GetProvisions()), 20.f, 60.f, FgPalette::AquaAccent, SmallFont, 0.96f, true);
            else if (Mode->IsPlayerInShelter(Player->GetActorLocation()))
                DrawBoldText(TEXT("SAFE IN SHELTER"), 20.f, 60.f, FgPalette::FoodGreen, SmallFont, 0.96f, true);
        }
    }

    // 4. Minimalist Top-Right Pills (Feed & Grow Gold Biomass Coin + Timed Score + Optional F3 FPS!).
    {
        float RightX = Canvas->SizeX - 20.f;
        if (Mode->IsPerfVisible())
        {
            const float FrameMs = FMath::Max(0.1f, Mode->GetSmoothedFrameMs());
            const FString FpsStr = FString::Printf(TEXT("FPS: %.0f"), 1000.f / FrameMs);
            float Fw = 0.f, Fh = 0.f;
            GetTextSize(FpsStr, Fw, Fh, SmallFont, 1.02f);
            RightX -= (Fw + 20.f);
            DrawPill(RightX, 14.f, Fw + 20.f, 26.f, FgPalette::DarkCard, FgPalette::RimLight);
            DrawBoldText(FpsStr, RightX + 10.f, 19.f, FgPalette::TextWhite, SmallFont, 1.02f, false);
            RightX -= 10.f;
        }
        // Feed & Grow iconic gold coin biomass counter!
        {
            const FString BioStr = FString::FromInt(Player->GetBiomassScore());
            float Bw = 0.f, Bh = 0.f;
            GetTextSize(BioStr, Bw, Bh, SmallFont, 1.08f);
            const float PillW = Bw + 38.f;
            RightX -= PillW;
            DrawPill(RightX, 14.f, PillW, 26.f, FgPalette::DarkCard, FgPalette::GoldAccent);
            DrawArcSegment(FVector2D(RightX + 15.f, 27.f), 0.f, 7.f, 0.f, 360.f, FgPalette::GoldAccent, FLinearColor(0.95f, 0.45f, 0.08f, 1.f));
            DrawBoldText(BioStr, RightX + 28.f, 19.f, FgPalette::GoldAccent, SmallFont, 1.08f, false);
            RightX -= 10.f;
        }
        if (Mode->GetDiveMode() == ENurseryDiveMode::Timed)
        {
            const int32 TotalSec = FMath::CeilToInt(FMath::Max(0.f, Mode->GetTimedRemaining()));
            const FString TimeStr = FString::Printf(TEXT("%02d:%02d   ·   %d"), TotalSec / 60, TotalSec % 60, Mode->GetTimedScore(Player));
            float Tw = 0.f, Th = 0.f;
            GetTextSize(TimeStr, Tw, Th, SmallFont, 1.06f);
            RightX -= (Tw + 22.f);
            DrawPill(RightX, 14.f, Tw + 22.f, 26.f, FgPalette::DarkCard, FgPalette::GoldAccent);
            DrawBoldText(TimeStr, RightX + 11.f, 19.f, FgPalette::GoldAccent, SmallFont, 1.06f, false);
        }
    }

    // 5. Sculpted Feed & Grow Bottom-Center Gauge Cluster!
    DrawBottomCenterCluster(Player, SmallFont, MediumFont, LargeFont);

    // 6. World-Projected Shelter, Den & Guide Markers.
    if (Mode->IsRivalContesting())
    {
        const FVector ScreenPos = Project(Mode->GetHideoutLocation());
        if (ScreenPos.Z > 0.f)
        {
            const float Mx = FMath::Clamp(ScreenPos.X, 60.f, Canvas->SizeX - 160.f);
            const float My = FMath::Clamp(ScreenPos.Y, 80.f, Canvas->SizeY - 120.f);
            DrawBoldText(TEXT("HIDE SHELTER"), Mx, My, FgPalette::FoodGreen, SmallFont, 1.02f, true);
        }
    }

    if (Mode->GetDiveMode() == ENurseryDiveMode::Nursery && !Player->IsClownfish() && Stage == 3 && !Mode->IsRoundWon())
    {
        const FVector DenScreen = Project(Mode->GetDenLocation());
        if (DenScreen.Z > 0.f)
        {
            const float Mx = FMath::Clamp(DenScreen.X, 60.f, Canvas->SizeX - 160.f);
            const float My = FMath::Clamp(DenScreen.Y, 80.f, Canvas->SizeY - 120.f);
            DrawBoldText(Mode->IsDenGuardCleared() ? TEXT("DEN · HOLD 12s") : TEXT("DEN · GUARDED"),
                Mx, My, FgPalette::GoldAccent, SmallFont, 1.02f, true);
        }

        const float HoldFrac = FMath::Clamp(Mode->GetDenHoldTime() / NurseryRules::DenHoldRequiredSeconds, 0.f, 1.f);
        if (HoldFrac > 0.005f)
        {
            const float BarW = 220.f;
            const float Bx = (Canvas->SizeX - BarW) * 0.5f;
            const float By = 74.f;
            DrawPill(Bx, By, BarW, 14.f, FgPalette::DarkBezel, FgPalette::GoldAccent);
            DrawRect(FgPalette::GoldAccent, Bx + 2.f, By + 2.f, (BarW - 4.f) * HoldFrac, 10.f);
            DrawBoldText(FString::Printf(TEXT("CLAIMING DEN %.1fs"), Mode->GetDenHoldTime()),
                Bx + 44.f, By - 18.f, FgPalette::GoldAccent, SmallFont, 0.96f, true);
        }
    }

    FVector GuideWorld = FVector::ZeroVector;
    FString GuideLabel;
    FLinearColor GuideColor;
    if (Mode->TryGetGuideWaypoint(Player, GuideWorld, GuideLabel, GuideColor))
    {
        const FVector Screen = Project(GuideWorld + FVector(0.f, 0.f, 24.f));
        if (Screen.Z > 0.f && Screen.X > 40.f && Screen.X < Canvas->SizeX - 120.f
            && Screen.Y > 60.f && Screen.Y < Canvas->SizeY - 120.f)
        {
            DrawRing(FVector2D(Screen.X, Screen.Y), 6.f, 1.8f, GuideColor);
            DrawBoldText(GuideLabel, Screen.X + 12.f, Screen.Y - 8.f, GuideColor, SmallFont, 0.92f, true);
        }
    }

    // 7. Contextual Eat / Hold Prompts cleanly above the Bottom-Center Cluster (never colliding!).
    const FMealPrompt Meal = Mode->QueryPlayerMeal(Player);
    if (Mode->IsHoldingPrey() && !Mode->IsRoundWon())
    {
        const FString HoldText = FString::Printf(TEXT("HOLDING %s  ·  [RMB] SWALLOW  ·  RELEASE [LMB] DROP"),
            *Mode->GetHeldPreyName().ToUpper());
        float Tw = 0.f, Th = 0.f;
        GetTextSize(HoldText, Tw, Th, SmallFont, 1.0f);
        DrawBoldText(HoldText, (Canvas->SizeX - Tw) * 0.5f, Canvas->SizeY - 134.f, FgPalette::GoldAccent, SmallFont, 1.0f, true);
    }
    else if (Meal.bAvailable && !Mode->IsRoundWon())
    {
        const FString Prompt = FString::Printf(TEXT("[RMB] %s"), *Meal.Label.ToUpper());
        float Tw = 0.f, Th = 0.f;
        GetTextSize(Prompt, Tw, Th, SmallFont, 1.04f);
        DrawBoldText(Prompt, (Canvas->SizeX - Tw) * 0.5f, Canvas->SizeY - 134.f, FgPalette::AquaAccent, SmallFont, 1.04f, true);
    }

    // 8. Top-Center Victory / Evolution / Low-Health Banner.
    if (Mode->IsRoundWon())
    {
        const FString Banner = Mode->GetDiveMode() == ENurseryDiveMode::Timed
            ? FString::Printf(TEXT("VICTORY!  SCORE %d/100  ·  [R] PLAY AGAIN"), Mode->GetTimedScore(Player))
            : TEXT("APEX STAGE 4!  ·  PRESS [R] TO PLAY AGAIN");
        float Tw = 0.f, Th = 0.f;
        GetTextSize(Banner, Tw, Th, LargeFont, 1.35f);
        DrawBoldText(Banner, (Canvas->SizeX - Tw) * 0.5f, 38.f, FgPalette::GoldAccent, LargeFont, 1.35f, true);
    }
    else if (Mode->IsRoundLost())
    {
        const FString Banner = FString::Printf(TEXT("TIME UP  ·  SCORE %d/100  ·  [R] RETRY"), Mode->GetTimedScore(Player));
        float Tw = 0.f, Th = 0.f;
        GetTextSize(Banner, Tw, Th, LargeFont, 1.35f);
        DrawBoldText(Banner, (Canvas->SizeX - Tw) * 0.5f, 38.f, FgPalette::HealthRed, LargeFont, 1.35f, true);
    }
    else if (Player->GetGrowthBannerTime() > 0.f)
    {
        const FString Banner = FString::Printf(TEXT("STAGE %d  ·  DAMAGE %d"), Stage, Player->GetBiteDamage());
        float Tw = 0.f, Th = 0.f;
        GetTextSize(Banner, Tw, Th, LargeFont, 1.45f);
        DrawBoldText(Banner, (Canvas->SizeX - Tw) * 0.5f, 44.f, FgPalette::GoldAccent, LargeFont, 1.45f, true);
    }
    else if (bLowHealth)
    {
        const FString Warn = TEXT("LOW HEALTH — EAT OR RETREAT");
        float Tw = 0.f, Th = 0.f;
        GetTextSize(Warn, Tw, Th, MediumFont, 1.05f);
        DrawBoldText(Warn, (Canvas->SizeX - Tw) * 0.5f, 44.f, FgPalette::HealthRed, MediumFont, 1.05f, true);
    }
    else if (Mode->IsPlayerThreatened() && !Mode->IsRoundWon())
    {
        const FString Warn = TEXT("! PREDATOR STALKING — USE [E] OR EVADE");
        float Tw = 0.f, Th = 0.f;
        GetTextSize(Warn, Tw, Th, SmallFont, 1.02f);
        DrawBoldText(Warn, (Canvas->SizeX - Tw) * 0.5f, 44.f, FgPalette::GoldAccent, SmallFont, 1.02f, true);
    }

    // 9. Bite Teeth Crosshair, Suction Ring & Floating Damage Numbers.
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
            const FLinearColor Enamel = bHit
                ? FLinearColor(1.f, 0.80f, 0.40f, Fade)
                : FLinearColor(0.94f, 0.98f, 1.f, Fade * 0.78f);
            DrawBiteTeeth(FVector2D(Projected.X, Projected.Y), FMath::Lerp(3.f, 20.f, Open), Enamel, Impact);
        }
    }

    if (Player->GetSuctionTime() > 0.f)
    {
        const FVector Projected = Project(Player->GetMouthLocation());
        if (Projected.Z > 0.f)
        {
            const float T = FMath::Clamp(Player->GetSuctionTime() / 0.28f, 0.f, 1.f);
            DrawRing(FVector2D(Projected.X, Projected.Y), FMath::Lerp(10.f, 44.f, T), 2.2f,
                FLinearColor(0.36f, 0.96f, 0.92f, T * 0.78f));
        }
    }

    for (const FDamagePopup& Popup : Mode->GetDamagePopups())
    {
        const FVector ScreenPos = Project(Popup.WorldLocation + FVector(0.f, 0.f, 28.f));
        if (ScreenPos.Z <= 0.f)
            continue;
        const float Alpha = FMath::Clamp(Popup.TimeRemaining / 0.58f, 0.f, 1.f);
        DrawBoldText(FString::FromInt(Popup.Amount), ScreenPos.X, ScreenPos.Y - (1.f - Alpha) * 34.f,
            FLinearColor(1.f, 0.86f, 0.28f, Alpha), MediumFont, 1.38f, true);
    }

    // 10. Pause Modal.
    if (Mode->GetSessionState() == ENurserySessionState::Paused)
    {
        DrawPauseModal(SmallFont, MediumFont, LargeFont);
        return;
    }

    // 11. Toggleable Controls Overlay ([H]).
    if (Mode->IsHelpVisible())
    {
        const float Hx = 20.f;
        const float Hy = 92.f;
        DrawPill(Hx, Hy, 376.f, 192.f, FgPalette::DarkBezel, FgPalette::RimLight);
        DrawBoldText(TEXT("CONTROLS  ([H] CLOSE)"), Hx + 14.f, Hy + 10.f, FgPalette::GoldAccent, SmallFont, 1.0f, false);
        DrawBoldText(TEXT("W/S + Mouse/AD : Swim & steer  |  Shift : Sprint"), Hx + 14.f, Hy + 36.f, FgPalette::TextWhite, SmallFont, 0.92f, false);
        DrawBoldText(TEXT("Left Click     : Bite prey  |  Hold LMB : Grab & Hold"), Hx + 14.f, Hy + 58.f, FgPalette::TextWhite, SmallFont, 0.92f, false);
        DrawBoldText(TEXT("Right Click    : Swallow held / Suction eat"), Hx + 14.f, Hy + 80.f, FgPalette::TextWhite, SmallFont, 0.92f, false);
        DrawBoldText(TEXT("E              : Species Ability (Lunge / Reef Dart)"), Hx + 14.f, Hy + 102.f, FgPalette::GoldAccent, SmallFont, 0.92f, false);
        DrawBoldText(TEXT("Mouse Wheel    : Zoom camera in / out"), Hx + 14.f, Hy + 124.f, FgPalette::TextWhite, SmallFont, 0.92f, false);
        DrawBoldText(TEXT("F / Tab / M    : Nest / Switch Fish / Cycle Mode"), Hx + 14.f, Hy + 146.f, FgPalette::TextWhite, SmallFont, 0.92f, false);
        DrawBoldText(TEXT("P / R / F3     : Pause / Restart / FPS Counter"), Hx + 14.f, Hy + 168.f, FgPalette::AquaAccent, SmallFont, 0.92f, false);
    }
}
