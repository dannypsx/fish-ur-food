#include "NurseryHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "NurseryAudio.h"
#include "NurseryPreviewMode.h"

namespace FgPalette
{
    const FLinearColor DarkBezel(0.012f, 0.026f, 0.042f, 0.93f);
    const FLinearColor DarkCard(0.010f, 0.022f, 0.038f, 0.84f);
    const FLinearColor ButtonIdle(0.014f, 0.036f, 0.058f, 0.84f);
    const FLinearColor ButtonHover(0.040f, 0.125f, 0.185f, 0.94f);
    const FLinearColor ButtonActive(0.026f, 0.105f, 0.155f, 0.95f);
    const FLinearColor RimLight(0.30f, 0.50f, 0.62f, 0.78f);
    const FLinearColor HealthRed(0.90f, 0.16f, 0.18f, 0.98f);
    const FLinearColor HealthEmpty(0.18f, 0.05f, 0.06f, 0.90f);
    const FLinearColor FoodGreen(0.46f, 0.88f, 0.14f, 0.98f);
    const FLinearColor FoodEmpty(0.07f, 0.15f, 0.05f, 0.90f);
    const FLinearColor StaminaGold(0.98f, 0.76f, 0.12f, 0.98f);
    const FLinearColor StaminaEmpty(0.07f, 0.09f, 0.12f, 0.92f);
    const FLinearColor ExpSilver(0.90f, 0.94f, 0.98f, 0.96f);
    const FLinearColor AquaAccent(0.24f, 0.94f, 0.98f, 0.98f);
    const FLinearColor GoldAccent(1.00f, 0.82f, 0.24f, 0.98f);
    const FLinearColor AmberWarn(1.00f, 0.62f, 0.16f, 0.98f);
    const FLinearColor MorayEmerald(0.22f, 0.94f, 0.52f, 0.98f);
    const FLinearColor AbyssBlue(0.46f, 0.70f, 1.00f, 0.98f);
    const FLinearColor TextWhite(0.97f, 0.99f, 1.00f, 1.00f);
    const FLinearColor TextMuted(0.68f, 0.80f, 0.88f, 0.94f);

    inline const TCHAR* Loc(bool bThai, const TCHAR* En, const TCHAR* Th)
    {
        return bThai ? Th : En;
    }

    inline FLinearColor WithAlpha(const FLinearColor& C, float AlphaMult)
    {
        return FLinearColor(C.R, C.G, C.B, C.A * FMath::Clamp(AlphaMult, 0.f, 1.f));
    }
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

    const FString LatinBlack = FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Black.ttf");
    const FString LatinBold = FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Bold.ttf");
    const FString LatinPath = IFileManager::Get().FileExists(*LatinBlack) ? LatinBlack : LatinBold;
    const FString ThaiWin = TEXT("C:/Windows/Fonts/LeelaUIb.ttf");
    const FString ThaiEngine = FPaths::EngineContentDir() / TEXT("Slate/Fonts/NotoSansThai-Regular.ttf");
    const FString ThaiPath = IFileManager::Get().FileExists(*ThaiWin) ? ThaiWin : ThaiEngine;

    if (IFileManager::Get().FileExists(*LatinPath))
    {
        UFont* RuntimeFont = NewObject<UFont>(this);
        RuntimeFont->FontCacheType = EFontCacheType::Runtime;
        RuntimeFont->LegacyFontSize = 18;
        FCompositeFont& Comp = RuntimeFont->GetMutableInternalCompositeFont();
        FTypefaceEntry LatinEntry;
        LatinEntry.Name = FName("Default");
        LatinEntry.Font = FFontData(LatinPath, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
        Comp.DefaultTypeface.Fonts.Add(MoveTemp(LatinEntry));

        if (IFileManager::Get().FileExists(*ThaiPath))
        {
            FCompositeSubFont ThaiSub;
            ThaiSub.CharacterRanges.Add(FInt32Range::Inclusive(0x0E00, 0x0E7F));
            FTypefaceEntry ThaiEntry;
            ThaiEntry.Name = FName("Default");
            ThaiEntry.Font = FFontData(ThaiPath, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
            ThaiSub.Typeface.Fonts.Add(MoveTemp(ThaiEntry));
            Comp.SubTypefaces.Add(MoveTemp(ThaiSub));
        }
        VectorFont = RuntimeFont;
    }
}

FVector2D ANurseryHUD::MeasureVecText(const FString& Text, int32 PixelSize, UFont* FallbackFont) const
{
    const int32 EffPx = FMath::Clamp(FMath::RoundToInt(static_cast<float>(PixelSize) * CachedTextScale), 8, 42);
    if (VectorFont && FSlateApplication::IsInitialized())
    {
        if (FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer())
        {
            FSlateFontInfo FontInfo(VectorFont.Get(), EffPx);
            return Renderer->GetFontMeasureService()->Measure(Text, FontInfo);
        }
    }
    float W = 0.f, H = 0.f;
    GetTextSize(Text, W, H, FallbackFont, FMath::Max(0.75f, EffPx / 13.f));
    return FVector2D(W, H);
}

void ANurseryHUD::DrawVecText(const FString& Text, float X, float Y, const FLinearColor& Color,
    int32 PixelSize, UFont* FallbackFont, bool bOutline)
{
    if (!Canvas || Text.IsEmpty() || Color.A <= 0.01f)
        return;

    const int32 EffPx = FMath::Clamp(FMath::RoundToInt(static_cast<float>(PixelSize) * CachedTextScale), 8, 42);
    if (VectorFont && FSlateApplication::IsInitialized())
    {
        FSlateFontInfo FontInfo(VectorFont.Get(), EffPx);
        if (bOutline)
        {
            FontInfo.OutlineSettings.OutlineSize = FMath::Clamp(FMath::RoundToInt(EffPx * 0.085f), 1, 4);
            FontInfo.OutlineSettings.OutlineColor = FLinearColor(0.006f, 0.012f, 0.020f, Color.A * 0.96f);
        }
        FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Color);
        Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, Color.A * 0.68f), FVector2D(1.5f, 1.9f));
        Canvas->DrawItem(Item);
        return;
    }

    const float Scale = FMath::Max(0.75f, EffPx / 13.f);
    DrawText(Text, FLinearColor(0.01f, 0.01f, 0.015f, Color.A * 0.92f), X + 1.5f, Y + 1.5f, FallbackFont, Scale);
    DrawText(Text, Color, X, Y, FallbackFont, Scale);
}

void ANurseryHUD::DrawPill(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border)
{
    DrawRect(Fill, X, Y, W, H);
    Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X + W, Y), 1.5f, Border);
    Canvas->K2_DrawLine(FVector2D(X, Y + H), FVector2D(X + W, Y + H), 1.5f, Border);
    Canvas->K2_DrawLine(FVector2D(X, Y), FVector2D(X, Y + H), 1.5f, Border);
    Canvas->K2_DrawLine(FVector2D(X + W, Y), FVector2D(X + W, Y + H), 1.5f, Border);
}

void ANurseryHUD::DrawChamferPanel(float X, float Y, float W, float H, float Cut,
    const FLinearColor& Fill, const FLinearColor& Border, float SheenAlpha)
{
    if (!Canvas || W <= 2.f || H <= 2.f || (Fill.A <= 0.01f && Border.A <= 0.01f))
        return;

    const float C = FMath::Clamp(Cut, 0.f, FMath::Min(W, H) * 0.35f);
    const FVector2D Pts[8] = {
        FVector2D(X + C, Y),
        FVector2D(X + W - C, Y),
        FVector2D(X + W, Y + C),
        FVector2D(X + W, Y + H - C),
        FVector2D(X + W - C, Y + H),
        FVector2D(X + C, Y + H),
        FVector2D(X, Y + H - C),
        FVector2D(X, Y + C)
    };
    const FVector2D Center(X + W * 0.5f, Y + H * 0.5f);

    if (Fill.A > 0.01f)
    {
        for (int32 i = 0; i < 8; ++i)
        {
            FCanvasTriangleItem Tri(Center, Pts[i], Pts[(i + 1) % 8], GWhiteTexture);
            Tri.SetColor(Fill);
            Tri.BlendMode = SE_BLEND_Translucent;
            Canvas->DrawItem(Tri);
        }
    }

    if (SheenAlpha > 0.005f)
    {
        const float SheenH = FMath::Max(6.f, H * 0.26f);
        const FVector2D S0(X + C, Y + 1.f);
        const FVector2D S1(X + W - C, Y + 1.f);
        const FVector2D S2(X + W - 2.f, Y + SheenH);
        const FVector2D S3(X + 2.f, Y + SheenH);
        const FLinearColor SheenCol(0.86f, 0.97f, 1.00f, SheenAlpha);
        FCanvasTriangleItem T1(S0, S1, S2, GWhiteTexture);
        T1.SetColor(SheenCol);
        T1.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(T1);
        FCanvasTriangleItem T2(S0, S2, S3, GWhiteTexture);
        T2.SetColor(SheenCol);
        T2.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(T2);
    }

    if (Border.A > 0.01f)
    {
        for (int32 i = 0; i < 8; ++i)
        {
            Canvas->K2_DrawLine(Pts[i], Pts[(i + 1) % 8], 1.6f, Border);
        }
    }
}

void ANurseryHUD::DrawHGrad(float X, float Y, float W, float H, const FLinearColor& Color, float A0, float A1)
{
    if (!Canvas || W <= 1.f || H <= 1.f)
        return;
    const int32 Steps = FMath::Clamp(FMath::RoundToInt(W / 3.f), 12, 220);
    for (int32 i = 0; i < Steps; ++i)
    {
        const float X0 = FMath::FloorToFloat(X + W * i / Steps);
        const float X1 = FMath::FloorToFloat(X + W * (i + 1) / Steps);
        const float T = (i + 0.5f) / Steps;
        const float A = FMath::Lerp(A0, A1, FMath::SmoothStep(0.f, 1.f, T));
        if (A > 0.002f && X1 > X0)
            DrawRect(FLinearColor(Color.R, Color.G, Color.B, A), X0, Y, X1 - X0, H);
    }
}

void ANurseryHUD::DrawVGrad(float X, float Y, float W, float H, const FLinearColor& Color, float A0, float A1)
{
    if (!Canvas || W <= 1.f || H <= 1.f)
        return;
    const int32 Steps = FMath::Clamp(FMath::RoundToInt(H / 3.f), 12, 180);
    for (int32 i = 0; i < Steps; ++i)
    {
        const float Y0 = FMath::FloorToFloat(Y + H * i / Steps);
        const float Y1 = FMath::FloorToFloat(Y + H * (i + 1) / Steps);
        const float T = (i + 0.5f) / Steps;
        const float A = FMath::Lerp(A0, A1, FMath::SmoothStep(0.f, 1.f, T));
        if (A > 0.002f && Y1 > Y0)
            DrawRect(FLinearColor(Color.R, Color.G, Color.B, A), X, Y0, W, Y1 - Y0);
    }
}

void ANurseryHUD::DrawFlatVecText(const FString& Text, float X, float Y, const FLinearColor& Color,
    int32 PixelSize, UFont* FallbackFont)
{
    if (!Canvas || Text.IsEmpty() || Color.A <= 0.01f)
        return;
    const int32 EffPx = FMath::Clamp(FMath::RoundToInt(static_cast<float>(PixelSize) * CachedTextScale), 8, 42);
    if (VectorFont && FSlateApplication::IsInitialized())
    {
        FSlateFontInfo FontInfo(VectorFont.Get(), EffPx);
        FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Color);
        Canvas->DrawItem(Item);
        return;
    }
    DrawText(Text, Color, X, Y, FallbackFont, FMath::Max(0.75f, EffPx / 13.f));
}

void ANurseryHUD::DrawGlassCard(float X, float Y, float W, float H, float Cut,
    const FLinearColor& AccentColor, float Alpha, bool bHighlighted)
{
    if (!Canvas || Alpha <= 0.01f)
        return;
    const FLinearColor Fill = bHighlighted
        ? FLinearColor(0.014f, 0.044f, 0.068f, 0.88f * Alpha)
        : FLinearColor(0.007f, 0.018f, 0.032f, 0.84f * Alpha);
    const FLinearColor Border = bHighlighted
        ? FgPalette::WithAlpha(AccentColor, 0.72f * Alpha)
        : FLinearColor(0.55f, 0.76f, 0.90f, 0.22f * Alpha);
    DrawChamferPanel(X, Y, W, H, Cut, Fill, Border, (bHighlighted ? 0.06f : 0.03f) * Alpha);

    // Signature AAA v4 luminous top accent hairline + soft vertical tint wash!
    const float C = FMath::Clamp(Cut, 0.f, FMath::Min(W, H) * 0.35f);
    if (W > C * 2.f + 8.f)
    {
        DrawRect(FgPalette::WithAlpha(AccentColor, (bHighlighted ? 0.95f : 0.78f) * Alpha),
            X + C, Y + 1.f, W - C * 2.f, bHighlighted ? 2.5f : 2.f);
        DrawVGrad(X + 2.f, Y + 3.f, W - 4.f, FMath::Min(46.f, H * 0.35f), AccentColor,
            (bHighlighted ? 0.14f : 0.07f) * Alpha, 0.f);
    }
}

float ANurseryHUD::RegisterUiItem(float X, float Y, float W, float H, FName Action, int32 Payload, bool& bOutHover)
{
    const float Dt = GetWorld() ? FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.001f, 0.05f) : 0.016f;
    const bool bPadFocus = bGamepadNavActive && GamepadFocusIndex == Buttons.Num();
    const bool bMouse = MousePos.X >= X && MousePos.X <= X + W && MousePos.Y >= Y && MousePos.Y <= Y + H;
    const FString KeyId = FString::Printf(TEXT("%s_%d"), *Action.ToString(), Payload);
    Buttons.Add({X, Y, W, H, Action, Payload, KeyId});
    if (bMouse)
        ActiveHoveredKeyId = KeyId;
    bOutHover = bMouse || bPadFocus;
    float& L = ButtonHoverAnim.FindOrAdd(KeyId);
    L = FMath::FInterpTo(L, bOutHover ? 1.f : 0.f, Dt, 16.f);
    return L;
}

bool ANurseryHUD::DrawHeroCtaButton(float X, float Y, float W, float H, const FString& Label, const FString& SubLabel,
    FName Action, int32 Payload, const FLinearColor& BaseCol, const FLinearColor& HoverCol,
    UFont* FallbackFont, float Alpha, bool bShowPlayTri, bool bReducedMotion)
{
    bool bHover = false;
    const float L = RegisterUiItem(X, Y, W, H, Action, Payload, bHover);
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const float Breath = bReducedMotion ? 0.5f : (0.5f + 0.5f * FMath::Sin(TimeSec * 2.4f));
    const FLinearColor Fill = FMath::Lerp(BaseCol, HoverCol, L);

    // Diffused ambient glow halo (translucent filled layers — zero harsh wireframe rings!)
    DrawChamferPanel(X - 9.f, Y - 7.f, W + 18.f, H + 14.f, 15.f,
        FgPalette::WithAlpha(Fill, (0.06f + 0.05f * Breath + 0.07f * L) * Alpha), FLinearColor::Transparent, 0.f);
    DrawChamferPanel(X - 4.5f, Y - 3.5f, W + 9.f, H + 7.f, 12.f,
        FgPalette::WithAlpha(Fill, (0.12f + 0.08f * Breath + 0.12f * L) * Alpha), FLinearColor::Transparent, 0.f);
    DrawChamferPanel(X, Y, W, H, 10.f, FgPalette::WithAlpha(Fill, Fill.A * Alpha),
        FLinearColor(0.90f, 0.99f, 1.f, (0.50f + 0.38f * L) * Alpha), 0.10f * Alpha);

    if (!bReducedMotion)
    {
        const float SweepT = FMath::Fmod(TimeSec * 0.42f, 2.2f);
        if (SweepT <= 1.0f)
        {
            const float Sx = X + 10.f + SweepT * FMath::Max(16.f, W - 82.f);
            const float ShimmerBase = H >= 50.f ? 0.12f : 0.07f;
            DrawRect(FLinearColor(1.f, 1.f, 1.f, (ShimmerBase + 0.06f * L) * Alpha * FMath::Sin(SweepT * PI)),
                Sx, Y + 2.f, FMath::Min(62.f, W * 0.28f), H - 4.f);
        }
    }

    const FLinearColor Ink(0.008f, 0.032f, 0.056f, Alpha);
    const int32 MainPx = H >= 58.f ? 22 : (H >= 44.f ? 16 : 14);
    if (SubLabel.IsEmpty())
    {
        const FVector2D Lsz = MeasureVecText(Label, MainPx, FallbackFont);
        const float IconOffset = bShowPlayTri ? 14.f : 0.f;
        const float Tx = X + (W - Lsz.X) * 0.5f + IconOffset * 0.5f + 2.f * L;
        const float Ty = Y + (H - Lsz.Y) * 0.5f - 1.f;
        if (bShowPlayTri)
        {
            const FVector2D TriC(Tx - 18.f, Y + H * 0.5f);
            FCanvasTriangleItem PlayTri(TriC + FVector2D(-5.f, -7.5f), TriC + FVector2D(-5.f, 7.5f), TriC + FVector2D(7.5f, 0.f), GWhiteTexture);
            PlayTri.SetColor(Ink);
            PlayTri.BlendMode = SE_BLEND_Translucent;
            Canvas->DrawItem(PlayTri);
        }
        DrawFlatVecText(Label, Tx, Ty, Ink, MainPx, FallbackFont);
    }
    else
    {
        float TextStartX = X + (bShowPlayTri ? 48.f : 18.f) + 4.f * L;
        if (bShowPlayTri)
        {
            const FVector2D TriC(X + 26.f, Y + H * 0.5f);
            FCanvasTriangleItem PlayTri(TriC + FVector2D(-5.5f, -8.5f), TriC + FVector2D(-5.5f, 8.5f), TriC + FVector2D(8.5f, 0.f), GWhiteTexture);
            PlayTri.SetColor(Ink);
            PlayTri.BlendMode = SE_BLEND_Translucent;
            Canvas->DrawItem(PlayTri);
        }
        const float MaxSubW = (X + W - 36.f) - TextStartX;
        int32 SubPx = H >= 58.f ? 12 : 10;
        while (SubPx > 9 && MeasureVecText(SubLabel, SubPx, FallbackFont).X > MaxSubW)
            --SubPx;
        const int32 EffMainPx = H >= 58.f ? 22 : (H >= 44.f ? 15 : 13);
        const FVector2D Lsz = MeasureVecText(Label, EffMainPx, FallbackFont);
        const FVector2D Ssz = MeasureVecText(SubLabel, SubPx, FallbackFont);
        const float GapY = H >= 58.f ? 3.f : 1.f;
        const float TopY = Y + (H - (Lsz.Y + Ssz.Y + GapY)) * 0.5f - 1.f;
        DrawFlatVecText(Label, TextStartX, TopY, Ink, EffMainPx, FallbackFont);
        DrawFlatVecText(SubLabel, TextStartX + 1.f, TopY + Lsz.Y + GapY,
            FLinearColor(0.02f, 0.09f, 0.14f, 0.88f * Alpha), SubPx, FallbackFont);

        const float Cx = X + W - 22.f + 3.f * L;
        const float Cy = Y + H * 0.5f;
        Canvas->K2_DrawLine(FVector2D(Cx - 4.5f, Cy - 7.f), FVector2D(Cx + 3.f, Cy), 2.4f, Ink);
        Canvas->K2_DrawLine(FVector2D(Cx + 3.f, Cy), FVector2D(Cx - 4.5f, Cy + 7.f), 2.4f, Ink);
    }

    return bHover;
}

bool ANurseryHUD::DrawClickButton(float X, float Y, float W, float H, const FString& Label, const FString& SubLabel,
    FName Action, int32 Payload, bool bSelected, const FLinearColor& AccentColor, UFont* FallbackFont,
    int32 FontSize, float Alpha)
{
    const bool bHovered = MousePos.X >= X && MousePos.X <= (X + W)
        && MousePos.Y >= Y && MousePos.Y <= (Y + H);
    const FString KeyId = FString::Printf(TEXT("%s_%d"), *Action.ToString(), Payload);

    Buttons.Add({X, Y, W, H, Action, Payload, KeyId});
    if (bHovered)
        ActiveHoveredKeyId = KeyId;

    const float Dt = GetWorld() ? FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.001f, 0.05f) : 0.016f;
    float& HoverLerp = ButtonHoverAnim.FindOrAdd(KeyId);
    HoverLerp = FMath::FInterpTo(HoverLerp, bHovered ? 1.f : 0.f, Dt, 14.f);

    // Subtle organic hover glide (+4px) & glowing caustic ramp!
    const float DrawX = X + HoverLerp * 4.f;
    const FLinearColor BaseFill = bSelected ? FgPalette::ButtonActive : FgPalette::ButtonIdle;
    const FLinearColor HoverFill(
        FMath::Lerp(FgPalette::ButtonHover.R, AccentColor.R, 0.24f),
        FMath::Lerp(FgPalette::ButtonHover.G, AccentColor.G, 0.24f),
        FMath::Lerp(FgPalette::ButtonHover.B, AccentColor.B, 0.24f),
        0.96f);
    const FLinearColor Fill = FgPalette::WithAlpha(FMath::Lerp(BaseFill, HoverFill, HoverLerp), Alpha);

    const FLinearColor BaseBorder = bSelected
        ? FLinearColor(AccentColor.R, AccentColor.G, AccentColor.B, 0.92f)
        : FLinearColor(0.24f, 0.42f, 0.54f, 0.62f);
    const FLinearColor Border = FgPalette::WithAlpha(FMath::Lerp(BaseBorder, AccentColor, HoverLerp), Alpha);

    const float Cut = FMath::Clamp(H * 0.20f, 6.f, 11.f);
    DrawChamferPanel(DrawX, Y, W, H, Cut, Fill, Border, (0.045f + 0.095f * HoverLerp + (bSelected ? 0.04f : 0.f)) * Alpha);

    // Animated caustic light ribbon sweeping gently across hovered button!
    if (HoverLerp > 0.04f && GetWorld())
    {
        const float Sweep = FMath::Fmod(GetWorld()->GetTimeSeconds() * 0.95f, 1.4f) - 0.2f;
        const float Sx = DrawX + FMath::Clamp(Sweep, 0.f, 0.85f) * W;
        const float Sw = FMath::Min(W * 0.22f, (DrawX + W - Cut) - Sx);
        if (Sw > 4.f)
            DrawRect(FLinearColor(AccentColor.R, AccentColor.G, AccentColor.B, 0.14f * HoverLerp * Alpha),
                Sx, Y + 2.f, Sw, H - 4.f);
    }

    // Crisp left luminous accent strip for selected or hovered buttons.
    if (bSelected || HoverLerp > 0.02f)
    {
        const float BarW = bSelected ? 4.5f : (3.5f * HoverLerp);
        DrawRect(FgPalette::WithAlpha(AccentColor, (bSelected ? 1.f : HoverLerp) * Alpha),
            DrawX + 2.f, Y + Cut * 0.65f, BarW, H - Cut * 1.3f);
    }

    const FLinearColor LabelCol = FgPalette::WithAlpha(
        (bSelected || HoverLerp > 0.35f) ? FgPalette::TextWhite : FLinearColor(0.84f, 0.92f, 0.96f, 0.98f), Alpha);
    const FVector2D Lsz = MeasureVecText(Label, FontSize, FallbackFont);

    if (SubLabel.IsEmpty())
    {
        const float TextX = DrawX + (W - Lsz.X) * 0.5f;
        const float TextY = Y + (H - Lsz.Y) * 0.5f - 1.f;
        DrawVecText(Label, TextX, TextY,
            bSelected ? FgPalette::WithAlpha(AccentColor, Alpha) : LabelCol, FontSize, FallbackFont, true);
    }
    else
    {
        const int32 SubSize = FMath::Clamp(FontSize - 4, 10, 12);
        const FVector2D Ssz = MeasureVecText(SubLabel, SubSize, FallbackFont);
        const float TotalH = Lsz.Y + Ssz.Y + 2.f;
        const float TopY = Y + (H - TotalH) * 0.5f;
        DrawVecText(Label, DrawX + 16.f, TopY,
            bSelected ? FgPalette::WithAlpha(AccentColor, Alpha) : LabelCol, FontSize, FallbackFont, true);
        DrawVecText(SubLabel, DrawX + 16.f, TopY + Lsz.Y + 2.f,
            FgPalette::WithAlpha(FMath::Lerp(FgPalette::TextMuted, FgPalette::TextWhite, HoverLerp * 0.7f), Alpha),
            SubSize, FallbackFont, false);
    }

    return bHovered;
}

void ANurseryHUD::DrawVisualStatBar(float X, float Y, float W, const FString& Name, const FString& ValueText,
    float TargetFrac, int32 AnimSlot, const FLinearColor& BarColor, UFont* FallbackFont, float Alpha)
{
    const float Dt = GetWorld() ? FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.001f, 0.05f) : 0.016f;
    float Displayed = FMath::Clamp(TargetFrac, 0.f, 1.f);
    if (AnimSlot >= 0 && AnimSlot < 4)
    {
        AnimStatVals[AnimSlot] = FMath::FInterpTo(AnimStatVals[AnimSlot], Displayed, Dt, 8.5f);
        Displayed = AnimStatVals[AnimSlot];
    }

    DrawVecText(Name, X, Y, FgPalette::WithAlpha(FgPalette::TextMuted, Alpha), 12, FallbackFont, false);
    const FVector2D Vsz = MeasureVecText(ValueText, 13, FallbackFont);
    DrawVecText(ValueText, X + W - Vsz.X, Y - 1.f, FgPalette::WithAlpha(FgPalette::TextWhite, Alpha), 13, FallbackFont, true);

    const float BarY = Y + 19.f;
    const float BarH = 9.f;
    DrawRect(FgPalette::WithAlpha(FLinearColor(0.03f, 0.06f, 0.09f, 0.92f), Alpha), X, BarY, W, BarH);
    Canvas->K2_DrawLine(FVector2D(X, BarY + BarH), FVector2D(X + W, BarY + BarH), 1.f,
        FgPalette::WithAlpha(FLinearColor(0.24f, 0.42f, 0.54f, 0.48f), Alpha));

    const float FillW = W * FMath::Clamp(Displayed, 0.f, 1.f);
    if (FillW > 2.f)
    {
        DrawRect(FgPalette::WithAlpha(BarColor, Alpha), X, BarY + 1.f, FillW, BarH - 2.f);
        DrawRect(FgPalette::WithAlpha(FLinearColor(1.f, 1.f, 1.f, 0.35f), Alpha), X, BarY + 1.f, FillW, 2.5f);
        // Glowing cap at the leading edge of the stat bar!
        DrawRect(FgPalette::WithAlpha(FLinearColor(1.f, 1.f, 1.f, 0.92f), Alpha), X + FillW - 3.f, BarY, 3.f, BarH);
    }
}

void ANurseryHUD::DrawSettingSlider(float X, float Y, float W, const FString& Label, const FString& ValueText,
    FName SettingName, float CurrentVal, float MinVal, float MaxVal, const FLinearColor& AccentColor, UFont* FallbackFont)
{
    const float RowH = 54.f;
    const float TrackX = X + 16.f;
    const float TrackW = W - 32.f;
    const float TrackY = Y + 34.f;
    const float TrackH = 10.f;

    const bool bHovered = MousePos.X >= X && MousePos.X <= (X + W)
        && MousePos.Y >= Y && MousePos.Y <= (Y + RowH);
    const bool bDragging = ActiveDragSlider == SettingName;

    Sliders.Add({TrackX - 6.f, TrackY - 12.f, TrackW + 12.f, 34.f, SettingName, MinVal, MaxVal});
    if (bHovered)
        ActiveHoveredKeyId = FString::Printf(TEXT("Slider_%s"), *SettingName.ToString());

    DrawChamferPanel(X, Y, W, RowH, 7.f,
        (bHovered || bDragging) ? FgPalette::ButtonHover : FgPalette::ButtonIdle,
        (bHovered || bDragging) ? AccentColor : FLinearColor(0.24f, 0.40f, 0.52f, 0.62f), 0.06f);

    DrawVecText(Label, X + 16.f, Y + 8.f, FgPalette::TextWhite, 14, FallbackFont, true);
    const FVector2D Vsz = MeasureVecText(ValueText, 14, FallbackFont);
    DrawVecText(ValueText, X + W - 16.f - Vsz.X, Y + 8.f, AccentColor, 14, FallbackFont, true);

    const float Frac = FMath::Clamp((CurrentVal - MinVal) / FMath::Max(0.001f, MaxVal - MinVal), 0.f, 1.f);
    DrawRect(FLinearColor(0.02f, 0.045f, 0.07f, 0.95f), TrackX, TrackY, TrackW, TrackH);
    if (Frac > 0.005f)
    {
        DrawRect(AccentColor, TrackX, TrackY + 1.f, TrackW * Frac, TrackH - 2.f);
        DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.35f), TrackX, TrackY + 1.f, TrackW * Frac, 2.5f);
    }

    // Tactile diamond/knob handle
    const float KnobX = TrackX + TrackW * Frac;
    const float KnobY = TrackY + TrackH * 0.5f;
    const float KnobR = (bHovered || bDragging) ? 8.5f : 7.f;
    DrawArcSegment(FVector2D(KnobX, KnobY), 0.f, KnobR, 0.f, 360.f, FgPalette::TextWhite, AccentColor);
}

void ANurseryHUD::DrawCustomCursor(bool bHoveringInteractive, bool bOrbiting)
{
    if (!Canvas || !bHasValidMousePos)
        return;

    const FVector2D P = MousePos;
    const FLinearColor Accent = bOrbiting ? FgPalette::GoldAccent : FgPalette::AquaAccent;
    const float RingR = bOrbiting ? 15.f : (bHoveringInteractive ? 13.f : 9.f);
    DrawRing(P, RingR, bHoveringInteractive ? 2.0f : 1.4f, FLinearColor(Accent.R, Accent.G, Accent.B, bHoveringInteractive ? 0.85f : 0.45f));

    // Sleek chamfered bioluminescent chevron cursor with crisp dark contrast backing
    const FVector2D Tip = P;
    const FVector2D LeftWing = P + FVector2D(4.f, 18.f);
    const FVector2D Notch = P + FVector2D(8.5f, 12.f);
    const FVector2D RightWing = P + FVector2D(15.5f, 12.5f);

    const FLinearColor Outline(0.01f, 0.03f, 0.05f, 0.96f);
    const FLinearColor Fill = bHoveringInteractive ? FgPalette::AquaAccent : FgPalette::TextWhite;

    FCanvasTriangleItem T1(Tip, LeftWing, Notch, GWhiteTexture);
    T1.SetColor(Fill);
    T1.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(T1);

    FCanvasTriangleItem T2(Tip, Notch, RightWing, GWhiteTexture);
    T2.SetColor(FMath::Lerp(Fill, Accent, 0.35f));
    T2.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(T2);

    Canvas->K2_DrawLine(Tip, LeftWing, 1.5f, Outline);
    Canvas->K2_DrawLine(LeftWing, Notch, 1.5f, Outline);
    Canvas->K2_DrawLine(Notch, RightWing, 1.5f, Outline);
    Canvas->K2_DrawLine(RightWing, Tip, 1.5f, Outline);
}

void ANurseryHUD::ProcessMenuMouseAndRebind(APlayerController* PC, ANurserySwimmer* Player, ANurseryPreviewMode* Mode)
{
    if (!PC || !Mode)
        return;

    if (!PC->bShowMouseCursor)
        Mode->ApplyCursorModeForSession();

    // Subtle tactile droplet SFX when hovering into a new button or slider!
    if (!ActiveHoveredKeyId.IsEmpty() && ActiveHoveredKeyId != PrevHoveredKeyId)
    {
        NurseryAudio::PlayUiHover(GetWorld());
    }
    PrevHoveredKeyId = ActiveHoveredKeyId;

    // 1. Live Key Capture Mode
    const int32 RebindIdx = Mode->GetRebindingActionIndex();
    if (RebindIdx != INDEX_NONE)
    {
        if (PC->WasInputKeyJustPressed(EKeys::Escape))
        {
            Mode->SetRebindingActionIndex(INDEX_NONE);
            NurseryAudio::PlayUiClick(GetWorld());
            return;
        }

        TArray<FKey> AllKeys;
        EKeys::GetAllKeys(AllKeys);
        for (const FKey& Candidate : AllKeys)
        {
            if (!Candidate.IsValid() || Candidate == EKeys::AnyKey || Candidate == EKeys::Invalid
                || Candidate.IsAxis1D() || Candidate.IsAxis2D() || Candidate.IsAxis3D()
                || Candidate.IsTouch() || Candidate.IsGesture())
            {
                continue;
            }
            if (PC->WasInputKeyJustPressed(Candidate))
            {
                Mode->SetKeybind(static_cast<ENurseryKeyAction>(RebindIdx), Candidate);
                Mode->SetRebindingActionIndex(INDEX_NONE);
                NurseryAudio::PlayUiClick(GetWorld());
                return;
            }
        }
        return;
    }

    // 2. Active Slider Dragging (Audio / Sensitivity)
    const bool bLmbDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
    const bool bLmbPressed = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if (!bLmbDown)
    {
        ActiveDragSlider = NAME_None;
        bDraggingFish = false;
    }

    if (bLmbPressed)
    {
        for (const FUiSlider& S : Sliders)
        {
            if (MousePos.X >= S.X && MousePos.X <= (S.X + S.W)
                && MousePos.Y >= S.Y && MousePos.Y <= (S.Y + S.H))
            {
                ActiveDragSlider = S.SettingName;
                NurseryAudio::PlayUiClick(GetWorld());
                break;
            }
        }
    }

    if (!ActiveDragSlider.IsNone() && bLmbDown)
    {
        for (const FUiSlider& S : Sliders)
        {
            if (S.SettingName != ActiveDragSlider)
                continue;
            const float Frac = FMath::Clamp((MousePos.X - (S.X + 6.f)) / FMath::Max(1.f, S.W - 12.f), 0.f, 1.f);
            const float NewVal = FMath::Lerp(S.MinVal, S.MaxVal, Frac);
            if (S.SettingName == FName("MasterVolume")) Mode->SetMasterVolume(NewVal);
            else if (S.SettingName == FName("AmbienceVolume")) Mode->SetAmbienceVolume(NewVal);
            else if (S.SettingName == FName("SfxVolume")) Mode->SetSfxVolume(NewVal);
            else if (S.SettingName == FName("MouseSensitivity")) Mode->SetMouseSensitivity(NewVal);
            return;
        }
    }

    // 3. Left-Click Dispatch on Buttons (top-most first)
    bool bClickedUi = false;
    if (bLmbPressed)
    {
        for (int32 i = Buttons.Num() - 1; i >= 0; --i)
        {
            const FUiButton& Btn = Buttons[i];
            if (MousePos.X < Btn.X || MousePos.X > (Btn.X + Btn.W)
                || MousePos.Y < Btn.Y || MousePos.Y > (Btn.Y + Btn.H))
            {
                continue;
            }
            bClickedUi = true;
            bGamepadNavActive = false;
            ExecuteButtonAction(Btn, Player, Mode);
            return;
        }
    }

    // 4. Interactive 360-Degree Turntable Dragging on Empty Ocean Space (Home, Loadout & Photo Mode!)
    const bool bCanOrbit = Player != nullptr && (Mode->IsPhotoModeActive()
        || (Mode->GetSessionState() == ENurserySessionState::Title
            && !Mode->IsKeybindsModalOpen()
            && (Mode->GetHubView() == ENurseryHubView::Home || Mode->GetHubView() == ENurseryHubView::Loadout)));
    if (bCanOrbit)
    {
        if (bLmbPressed && !bClickedUi && ActiveDragSlider.IsNone())
        {
            bDraggingFish = true;
        }
        if (bDraggingFish && bLmbDown && bHasValidMousePos && LastMousePos.X > -1000.f)
        {
            const FVector2D Delta = MousePos - LastMousePos;
            if (!Delta.IsNearlyZero(0.05f))
                Player->AddHubOrbitInput(Delta.X * 0.42f, -Delta.Y * 0.25f);
        }
    }
}

void ANurseryHUD::ExecuteButtonAction(const FUiButton& Btn, ANurserySwimmer* Player, ANurseryPreviewMode* Mode)
{
    if (!Mode)
        return;

    if (Btn.Action == FName("SelectSpecies"))
    {
        if (Mode->GetSessionState() == ENurserySessionState::Title)
            Mode->SwitchPlayerSpecies(Player, static_cast<EPlayerSpecies>(Btn.Payload));
    }
    else if (Btn.Action == FName("SelectMap"))
    {
        if (Mode->GetSessionState() == ENurserySessionState::Title)
        {
            NurseryAudio::PlayUiClick(GetWorld());
            Mode->SetActiveMap(Player, static_cast<ENurseryMap>(Btn.Payload));
        }
    }
    else if (Btn.Action == FName("SelectMode"))
    {
        if (Mode->GetSessionState() == ENurserySessionState::Title)
        {
            NurseryAudio::PlayUiClick(GetWorld());
            Mode->SetDiveMode(Player, static_cast<ENurseryDiveMode>(Btn.Payload));
        }
    }
    else if (Btn.Action == FName("SelectDifficulty"))
    {
        if (Mode->GetSessionState() == ENurserySessionState::Title)
        {
            NurseryAudio::PlayUiClick(GetWorld());
            Mode->SetDifficulty(static_cast<ENurseryDifficulty>(Btn.Payload));
        }
    }
    else if (Btn.Action == FName("SelectTimeOfDay"))
    {
        if (Mode->GetSessionState() == ENurserySessionState::Title)
        {
            NurseryAudio::PlayUiClick(GetWorld());
            Mode->SetTimeOfDayPreset(static_cast<ETimeOfDayPreset>(Btn.Payload));
        }
    }
    else if (Btn.Action == FName("PhotoCycleTime"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->CycleTimeOfDayPreset();
    }
    else if (Btn.Action == FName("ToggleScreenShake"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetScreenShakeEnabled(!Mode->IsScreenShakeEnabled());
    }
    else if (Btn.Action == FName("ToggleHitStop"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetHitStopEnabled(!Mode->IsHitStopEnabled());
    }
    else if (Btn.Action == FName("CycleQuality"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->CycleGraphicsQuality();
    }
    else if (Btn.Action == FName("CycleColorblind"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->CycleColorblindMode();
    }
    else if (Btn.Action == FName("CycleTextScale"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->CycleUiTextScale();
    }
    else if (Btn.Action == FName("ToggleReducedMotion"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetReducedMotionEnabled(!Mode->IsReducedMotionEnabled());
    }
    else if (Btn.Action == FName("ToggleSubtitles"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetAudioSubtitlesEnabled(!Mode->IsAudioSubtitlesEnabled());
    }
    else if (Btn.Action == FName("ToggleHaptics"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetGamepadHapticsEnabled(!Mode->IsGamepadHapticsEnabled());
    }
    else if (Btn.Action == FName("OpenLoadout"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetHubView(ENurseryHubView::Loadout);
        GamepadFocusIndex = 0;
    }
    else if (Btn.Action == FName("OpenCodex"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetHubView(ENurseryHubView::Codex);
        GamepadFocusIndex = 0;
    }
    else if (Btn.Action == FName("OpenEvolution"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetEvolutionSpeciesTab(static_cast<int32>(Mode->GetActiveSpecies()));
        Mode->SetHubView(ENurseryHubView::Evolution);
        GamepadFocusIndex = 0;
    }
    else if (Btn.Action == FName("OpenTrophies"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetHubView(ENurseryHubView::Trophies);
        GamepadFocusIndex = 0;
    }
    else if (Btn.Action == FName("SetTrophyTab"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetTrophyTab(Btn.Payload);
    }
    else if (Btn.Action == FName("SetTrophyPage"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetTrophyPage(Btn.Payload);
    }
    else if (Btn.Action == FName("SelectEvoSpecies"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetEvolutionSpeciesTab(Btn.Payload);
    }
    else if (Btn.Action == FName("BuyEvolution"))
    {
        const EPlayerSpecies TargetSp = static_cast<EPlayerSpecies>(FMath::Clamp(Mode->GetEvolutionSpeciesTab(), 0, 2));
        const EEvolutionStat TargetSt = static_cast<EEvolutionStat>(FMath::Clamp(Btn.Payload, 0, 3));
        if (!Mode->PurchaseEvolution(TargetSp, TargetSt, Player))
            NurseryAudio::PlayUiHover(GetWorld());
    }
    else if (Btn.Action == FName("SelectMutation"))
    {
        const EPlayerSpecies TargetSp = static_cast<EPlayerSpecies>(FMath::Clamp(Mode->GetEvolutionSpeciesTab(), 0, 2));
        const EEvolutionMutation Mut = static_cast<EEvolutionMutation>(FMath::Clamp(Btn.Payload, 0, 3));
        if (!Mode->PurchaseOrEquipMutation(TargetSp, Mut, Player))
            NurseryAudio::PlayUiHover(GetWorld());
    }
    else if (Btn.Action == FName("UnequipMutation"))
    {
        const EPlayerSpecies TargetSp = static_cast<EPlayerSpecies>(FMath::Clamp(Mode->GetEvolutionSpeciesTab(), 0, 2));
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->UnequipMutation(TargetSp, Player);
    }
    else if (Btn.Action == FName("ResetTutorial"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->ResetTutorial();
    }
    else if (Btn.Action == FName("PhotoCapture"))
    {
        Mode->TriggerPhotoCapture();
    }
    else if (Btn.Action == FName("PhotoToggleDof"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->TogglePhotoDof();
    }
    else if (Btn.Action == FName("PhotoToggleBar"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->TogglePhotoToolbar();
    }
    else if (Btn.Action == FName("PhotoExit"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->TogglePhotoMode(Player);
    }
    else if (Btn.Action == FName("BackToHome"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetHubView(ENurseryHubView::Home);
        GamepadFocusIndex = 0;
    }
    else if (Btn.Action == FName("SelectCodex"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetCodexIndex(Btn.Payload);
    }
    else if (Btn.Action == FName("ToggleLang"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->ToggleLanguage();
    }
    else if (Btn.Action == FName("OpenKeybinds"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetKeybindsModalOpen(true);
        GamepadFocusIndex = 0;
    }
    else if (Btn.Action == FName("CloseKeybinds"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetKeybindsModalOpen(false);
        GamepadFocusIndex = 0;
    }
    else if (Btn.Action == FName("SetSettingsTab"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetSettingsTab(Btn.Payload);
    }
    else if (Btn.Action == FName("ToggleInvertY"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetInvertLookY(!Mode->IsInvertLookY());
    }
    else if (Btn.Action == FName("CycleWindowMode"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->CycleWindowMode();
    }
    else if (Btn.Action == FName("StartRebind"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetRebindingActionIndex(Btn.Payload);
    }
    else if (Btn.Action == FName("ResetKeybinds"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->ResetDefaultKeybinds();
        Mode->SetRebindingActionIndex(INDEX_NONE);
    }
    else if (Btn.Action == FName("PlayDive"))
    {
        Mode->SetKeybindsModalOpen(false);
        Mode->StartDive(Player);
    }
    else if (Btn.Action == FName("ResumeDive"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetKeybindsModalOpen(false);
        Mode->TogglePauseState();
    }
    else if (Btn.Action == FName("RestartDive"))
    {
        Mode->SetKeybindsModalOpen(false);
        Mode->StartDive(Player);
    }
    else if (Btn.Action == FName("ReturnHub"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetKeybindsModalOpen(false);
        Mode->ReturnToTitle(Player);
    }
    else if (Btn.Action == FName("QuitGame"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->QuitToDesktop();
    }
}

void ANurseryHUD::ProcessGamepadUiNavigation(APlayerController* PC, ANurserySwimmer* Player, ANurseryPreviewMode* Mode)
{
    if (!PC || !Mode || Buttons.Num() == 0 || Mode->GetRebindingActionIndex() != INDEX_NONE)
        return;

    const float Dt = GetWorld() ? GetWorld()->GetDeltaSeconds() : 0.016f;
    GamepadNavCooldown = FMath::Max(0.f, GamepadNavCooldown - Dt);

    if (bHasValidMousePos && LastMousePos.X > -1000.f && FVector2D::DistSquared(MousePos, LastMousePos) > 16.f)
        bGamepadNavActive = false;

    const float StickY = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
    const float StickX = PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
    const bool bUp = PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up) || (StickY > 0.58f && GamepadNavCooldown <= 0.f);
    const bool bDown = PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down) || (StickY < -0.58f && GamepadNavCooldown <= 0.f);
    const bool bLeft = PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left) || (StickX < -0.58f && GamepadNavCooldown <= 0.f);
    const bool bRight = PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right) || (StickX > 0.58f && GamepadNavCooldown <= 0.f);
    const bool bConfirm = PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom);
    const bool bBack = PC->WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Right);
    const bool bLB = PC->WasInputKeyJustPressed(EKeys::Gamepad_LeftShoulder);
    const bool bRB = PC->WasInputKeyJustPressed(EKeys::Gamepad_RightShoulder);

    if (bUp || bDown || bLeft || bRight)
    {
        bGamepadNavActive = true;
        GamepadNavCooldown = 0.20f;
        if (GamepadFocusIndex < 0 || GamepadFocusIndex >= Buttons.Num())
            GamepadFocusIndex = 0;
        else
        {
            const int32 Step = (bDown || bRight) ? 1 : -1;
            GamepadFocusIndex = (GamepadFocusIndex + Step + Buttons.Num()) % Buttons.Num();
        }
        NurseryAudio::PlayUiHover(GetWorld());
        Mode->TriggerGamepadHaptics(0.12f, 0.04f, false);
    }

    // LB / RB Tab Switching across Settings, Evolution Lab, Trophy Room & Loadout!
    if (bLB || bRB)
    {
        bGamepadNavActive = true;
        const int32 Dir = bRB ? 1 : -1;
        NurseryAudio::PlayUiClick(GetWorld());
        if (Mode->IsKeybindsModalOpen())
            Mode->SetSettingsTab((Mode->GetSettingsTab() + Dir + 3) % 3);
        else if (Mode->GetHubView() == ENurseryHubView::Evolution)
            Mode->SetEvolutionSpeciesTab((Mode->GetEvolutionSpeciesTab() + Dir + 3) % 3);
        else if (Mode->GetHubView() == ENurseryHubView::Trophies)
            Mode->SetTrophyTab((Mode->GetTrophyTab() + 1) % 2);
        else if (Mode->GetHubView() == ENurseryHubView::Loadout && Player)
            Mode->SwitchPlayerSpecies(Player, static_cast<EPlayerSpecies>((static_cast<int32>(Mode->GetActiveSpecies()) + Dir + 3) % 3));
        GamepadFocusIndex = 0;
        return;
    }

    // B / Circle: Smart Back Navigation
    if (bBack)
    {
        bGamepadNavActive = true;
        NurseryAudio::PlayUiClick(GetWorld());
        if (Mode->IsKeybindsModalOpen())
            Mode->SetKeybindsModalOpen(false);
        else if (Mode->IsPhotoModeActive())
            Mode->TogglePhotoMode(Player);
        else if (Mode->GetSessionState() == ENurserySessionState::Paused)
            Mode->TogglePauseState();
        else if (Mode->GetHubView() != ENurseryHubView::Home)
            Mode->SetHubView(ENurseryHubView::Home);
        GamepadFocusIndex = 0;
        return;
    }

    // A / Cross: Confirm Currently Focused Button
    if (bConfirm && bGamepadNavActive && Buttons.IsValidIndex(GamepadFocusIndex))
    {
        Mode->TriggerGamepadHaptics(0.24f, 0.06f, false);
        ExecuteButtonAction(Buttons[GamepadFocusIndex], Player, Mode);
        return;
    }

    // Draw Glowing Gold Gamepad Focus Ring (skipped on Hub Home where rows render native luminous focus) + Prompt Strip!
    if (bGamepadNavActive && Buttons.IsValidIndex(GamepadFocusIndex) && Canvas)
    {
        if (!bHubStyledFocus)
        {
            const FUiButton& F = Buttons[GamepadFocusIndex];
            const float Pulse = 0.65f + 0.35f * FMath::Sin((GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f) * 8.f);
            const FLinearColor FocusCol(1.0f, 0.84f, 0.24f, 0.85f + 0.15f * Pulse);
            DrawPill(F.X - 3.f, F.Y - 3.f, F.W + 6.f, F.H + 6.f, FLinearColor(1.f, 0.85f, 0.25f, 0.08f * Pulse), FocusCol);
        }

        UFont* FallbackFont = GEngine ? GEngine->GetSmallFont() : nullptr;
        const FString PadHint = Mode->IsThai()
            ? TEXT("[D-PAD] เลือก  ·  [A] ยืนยัน  ·  [B] ย้อนกลับ  ·  [LB/RB] เปลี่ยนแท็บ")
            : TEXT("[D-PAD] NAVIGATE  ·  [A] SELECT  ·  [B] BACK  ·  [LB/RB] SWITCH TAB");
        const FVector2D Hsz = MeasureVecText(PadHint, 11, FallbackFont);
        DrawChamferPanel((Canvas->SizeX - Hsz.X - 28.f) * 0.5f, Canvas->SizeY - 32.f, Hsz.X + 28.f, 24.f, 5.f,
            FgPalette::DarkBezel, FgPalette::GoldAccent, 0.04f);
        DrawVecText(PadHint, (Canvas->SizeX - Hsz.X) * 0.5f, Canvas->SizeY - 27.f, FgPalette::GoldAccent, 11, FallbackFont, true);
    }
}

void ANurseryHUD::DrawTitleSanctuary(const ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont, float UiAlpha)
{
    // AAA Hub v4 — Cinematic Editorial Sanctuary (Subnautica / Forza / Horizon style):
    // Band-free smooth gradient scrims, one unmistakable luminous Hero CTA, sleek borderless
    // typographic list with right-aligned progress badges, contextual status/description line,
    // value-over-label top-right stats strip & documentary bottom-right species title card.
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const float Dt = GetWorld() ? FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.001f, 0.05f) : 0.016f;
    const bool bThai = Mode->IsThai();
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();
    const FLinearColor Navy(0.002f, 0.012f, 0.028f, 1.f);

    if (Mode->GetHubView() == ENurseryHubView::Home && !Mode->IsKeybindsModalOpen())
        bHubStyledFocus = true;

    // ---- Band-free SmoothStep gradient scrim helpers (< 1 LSB per step) --------------------
    auto HGrad = [this](float X, float Y, float Wd, float Ht, const FLinearColor& C, float A0, float A1)
    {
        const int32 Steps = FMath::Clamp(FMath::RoundToInt(Wd / 3.f), 12, 220);
        for (int32 i = 0; i < Steps; ++i)
        {
            const float X0 = FMath::FloorToFloat(X + Wd * i / Steps);
            const float X1 = FMath::FloorToFloat(X + Wd * (i + 1) / Steps);
            const float T = (i + 0.5f) / Steps;
            const float A = FMath::Lerp(A0, A1, FMath::SmoothStep(0.f, 1.f, T));
            if (A > 0.002f && X1 > X0)
                DrawRect(FLinearColor(C.R, C.G, C.B, A), X0, Y, X1 - X0, Ht);
        }
    };
    auto VGrad = [this](float X, float Y, float Wd, float Ht, const FLinearColor& C, float A0, float A1)
    {
        const int32 Steps = FMath::Clamp(FMath::RoundToInt(Ht / 3.f), 12, 180);
        for (int32 i = 0; i < Steps; ++i)
        {
            const float Y0 = FMath::FloorToFloat(Y + Ht * i / Steps);
            const float Y1 = FMath::FloorToFloat(Y + Ht * (i + 1) / Steps);
            const float T = (i + 0.5f) / Steps;
            const float A = FMath::Lerp(A0, A1, FMath::SmoothStep(0.f, 1.f, T));
            if (A > 0.002f && Y1 > Y0)
                DrawRect(FLinearColor(C.R, C.G, C.B, A), X, Y0, Wd, Y1 - Y0);
        }
    };
    // Crisp shadow-free ink typography for dark labels on bright luminous fills.
    auto DrawFlatText = [this, FallbackFont](const FString& Text, float X, float Y, const FLinearColor& Color, int32 Px)
    {
        if (!Canvas || Text.IsEmpty() || Color.A <= 0.01f)
            return;
        const int32 EffPx = FMath::Clamp(FMath::RoundToInt(static_cast<float>(Px) * CachedTextScale), 8, 42);
        if (VectorFont && FSlateApplication::IsInitialized())
        {
            FSlateFontInfo FontInfo(VectorFont.Get(), EffPx);
            FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Color);
            Canvas->DrawItem(Item);
            return;
        }
        DrawText(Text, Color, X, Y, FallbackFont, FMath::Max(0.75f, EffPx / 13.f));
    };
    // Registers a hit-box and returns smoothed hover/gamepad-focus interpolation (0..1).
    auto RegisterItem = [this, Dt](float X, float Y, float Wd, float Ht, FName Action, int32 Payload, bool& bOutHover) -> float
    {
        const bool bPadFocus = bGamepadNavActive && GamepadFocusIndex == Buttons.Num();
        const bool bMouse = MousePos.X >= X && MousePos.X <= X + Wd && MousePos.Y >= Y && MousePos.Y <= Y + Ht;
        const FString KeyId = FString::Printf(TEXT("%s_%d"), *Action.ToString(), Payload);
        Buttons.Add({X, Y, Wd, Ht, Action, Payload, KeyId});
        if (bMouse)
            ActiveHoveredKeyId = KeyId;
        bOutHover = bMouse || bPadFocus;
        float& L = ButtonHoverAnim.FindOrAdd(KeyId);
        L = FMath::FInterpTo(L, bOutHover ? 1.f : 0.f, Dt, 16.f);
        return L;
    };
    auto Stagger = [this, UiAlpha](int32 Index) -> float
    {
        return UiAlpha * FMath::SmoothStep(0.f, 1.f, FMath::Clamp((ColdBootTime - 0.14f - Index * 0.032f) / 0.24f, 0.f, 1.f));
    };

    // ---- 1. Cinematic ocean vignette scrims (zero banding, 65%+ pure open water) -----------
    HGrad(0.f, 0.f, FMath::Min(610.f, W * 0.48f), H, Navy, 0.80f * UiAlpha, 0.f);
    VGrad(0.f, 0.f, W, 124.f, Navy, 0.54f * UiAlpha, 0.f);
    VGrad(0.f, H - 205.f, W, 205.f, Navy, 0.f, 0.74f * UiAlpha);
    HGrad(W - 240.f, 0.f, 240.f, H, Navy, 0.f, 0.30f * UiAlpha);

    const float Slide = (1.f - FMath::SmoothStep(0.f, 1.f, ColdBootTime / 0.65f)) * -22.f;
    const float LeftX = 52.f + Slide;
    const float MenuW = 352.f;

    // ---- 2. Top-left iconic FISH UR FOOD emblem --------------------------------------------
    float CurY = 26.f;
    if (LogoTexture)
    {
        const float LogoW = 152.f;
        const float LogoH = LogoW * (472.f / 512.f);
        Canvas->K2_DrawTexture(LogoTexture, FVector2D(LeftX - 4.f, CurY), FVector2D(LogoW, LogoH),
            FVector2D::ZeroVector, FVector2D::UnitVector, FLinearColor(1.f, 1.f, 1.f, UiAlpha), BLEND_Translucent);
        CurY += LogoH + 24.f;
    }
    else
    {
        DrawVecText(TEXT("FISH UR FOOD"), LeftX, CurY + 10.f, FgPalette::WithAlpha(FgPalette::AquaAccent, UiAlpha), 30, FallbackFont, true);
        CurY += 74.f;
    }

    // Build crisp 1-line live loadout summary for the Hero DIVE button.
    const TCHAR* SpecShort = Player->IsClownfish()
        ? FgPalette::Loc(bThai, TEXT("Clownfish"), TEXT("ปลาการ์ตูน"))
        : (Player->IsMoray()
            ? FgPalette::Loc(bThai, TEXT("Giant Moray"), TEXT("มอเรย์ยักษ์"))
            : FgPalette::Loc(bThai, TEXT("Coral Hind"), TEXT("ปลากะรัง")));
    const FString MapShort = ANurseryPreviewMode::GetMapDisplayName(Mode->GetActiveMap(), bThai);
    const TCHAR* ModeShort = Mode->GetDiveMode() == ENurseryDiveMode::FreeSwim
        ? FgPalette::Loc(bThai, TEXT("Free Swim"), TEXT("ว่ายอิสระ"))
        : (Mode->GetDiveMode() == ENurseryDiveMode::Timed
            ? FgPalette::Loc(bThai, TEXT("Timed"), TEXT("จับเวลา"))
            : (Mode->GetDiveMode() == ENurseryDiveMode::Survival
                ? FgPalette::Loc(bThai, TEXT("Survival"), TEXT("เอาตัวรอด"))
                : FgPalette::Loc(bThai, TEXT("Campaign"), TEXT("ภารกิจ"))));
    const FString LoadoutLine = FString::Printf(TEXT("%s · %s · %s"), SpecShort, *MapShort, ModeShort);

    // ---- 3. Hero CTA: One unmistakable luminous DIVE NOW button ----------------------------
    {
        const float A = Stagger(0);
        const float BtnH = 66.f;
        bool bHover = false;
        const float L = RegisterItem(LeftX, CurY, MenuW, BtnH, FName("PlayDive"), 0, bHover);
        const float Breath = bReducedMotion ? 0.5f : (0.5f + 0.5f * FMath::Sin(TimeSec * 2.4f));
        const FLinearColor Fill = FMath::Lerp(FLinearColor(0.14f, 0.82f, 0.90f, 0.96f), FLinearColor(1.00f, 0.80f, 0.24f, 0.98f), L);

        // Soft diffused ambient glow halo (translucent filled layers — zero harsh wireframe rings!).
        DrawChamferPanel(LeftX - 10.f, CurY - 8.f, MenuW + 20.f, BtnH + 16.f, 16.f,
            FgPalette::WithAlpha(Fill, (0.06f + 0.05f * Breath + 0.07f * L) * A), FLinearColor::Transparent, 0.f);
        DrawChamferPanel(LeftX - 5.f, CurY - 4.f, MenuW + 10.f, BtnH + 8.f, 13.f,
            FgPalette::WithAlpha(Fill, (0.12f + 0.08f * Breath + 0.12f * L) * A), FLinearColor::Transparent, 0.f);
        DrawChamferPanel(LeftX, CurY, MenuW, BtnH, 10.f, FgPalette::WithAlpha(Fill, Fill.A * A),
            FLinearColor(0.86f, 0.99f, 1.f, (0.52f + 0.38f * L) * A), 0.10f * A);

        // Gentle caustic light sweep across the hero CTA.
        if (!bReducedMotion)
        {
            const float SweepT = FMath::Fmod(TimeSec * 0.42f, 2.2f);
            if (SweepT <= 1.0f)
            {
                const float Sx = LeftX + 10.f + SweepT * (MenuW - 86.f);
                DrawRect(FLinearColor(1.f, 1.f, 1.f, (0.14f + 0.08f * L) * A * FMath::Sin(SweepT * PI)),
                    Sx, CurY + 2.f, 64.f, BtnH - 4.f);
            }
        }

        const FLinearColor Ink(0.008f, 0.035f, 0.060f, A);
        const FVector2D TriC(LeftX + 28.f, CurY + BtnH * 0.5f);
        FCanvasTriangleItem PlayTri(TriC + FVector2D(-5.5f, -8.5f), TriC + FVector2D(-5.5f, 8.5f), TriC + FVector2D(8.5f, 0.f), GWhiteTexture);
        PlayTri.SetColor(Ink);
        PlayTri.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(PlayTri);

        const float TextStartX = LeftX + 50.f + 4.f * L;
        DrawFlatText(FgPalette::Loc(bThai, TEXT("DIVE NOW"), TEXT("เริ่มดำน้ำเลย")), TextStartX, CurY + 8.f, Ink, 24);

        // Auto-fit subtitle size so even the longest biome+species+mode never touches the right chevron!
        const float MaxSubW = (LeftX + MenuW - 38.f) - TextStartX;
        int32 SubPx = 12;
        while (SubPx > 9 && MeasureVecText(LoadoutLine, SubPx, FallbackFont).X > MaxSubW)
            --SubPx;
        DrawFlatText(LoadoutLine, TextStartX + 1.f, CurY + 41.f, FLinearColor(0.02f, 0.09f, 0.14f, 0.88f * A), SubPx);

        // Crisp right directional chevron.
        const float Cx = LeftX + MenuW - 24.f + 4.f * L;
        const float Cy = CurY + BtnH * 0.5f;
        Canvas->K2_DrawLine(FVector2D(Cx - 5.f, Cy - 7.5f), FVector2D(Cx + 3.f, Cy), 2.5f, Ink);
        Canvas->K2_DrawLine(FVector2D(Cx + 3.f, Cy), FVector2D(Cx - 5.f, Cy + 7.5f), 2.5f, Ink);
        CurY += BtnH + 20.f;
    }

    // ---- 4. Sleek borderless typographic navigation list with progress badges --------------
    struct FHubItem
    {
        FString Label;
        FString Desc;
        FString Badge;
        FName Action;
        FLinearColor Accent;
        bool bPearlBadge;
    };
    const int32 DiscCount = Mode->GetDiscoveredSpeciesCount();
    const int32 DiscPct = FMath::RoundToInt((static_cast<float>(DiscCount) / static_cast<float>(NurseryRules::CodexSpeciesCount)) * 100.f);
    const int32 AchCount = Mode->GetUnlockedAchievementCount();
    const int32 BossCount = Mode->GetDefeatedBossCount();

    TArray<FHubItem> Items;
    Items.Add({ FgPalette::Loc(bThai, TEXT("FISH & REEF PREP"), TEXT("เลือกปลา & แผนที่")),
        FgPalette::Loc(bThai, TEXT("Choose species, 4 ocean biomes, 4 dive modes & difficulty"), TEXT("เลือกสายพันธุ์ปลา แผนที่ทั้ง 4 โซน 4 โหมด และระดับความยาก")),
        TEXT("3 · 4 · 4"), FName("OpenLoadout"), FgPalette::AquaAccent, false });
    Items.Add({ FgPalette::Loc(bThai, TEXT("EVOLUTION LAB"), TEXT("ศูนย์วิวัฒนาการ")),
        FgPalette::Loc(bThai, TEXT("Spend Pearls on 4 upgrade trees & live GPU mutation sets"), TEXT("ใช้ไข่มุกอัปเกรด 4 สายพลัง และปลดล็อกชุดกลายพันธุ์")),
        FString::FromInt(Mode->GetPearls()), FName("OpenEvolution"), FgPalette::GoldAccent, true });
    Items.Add({ FgPalette::Loc(bThai, TEXT("REEF CODEX"), TEXT("สารานุกรมทะเล")),
        bThai ? FString::Printf(TEXT("ค้นพบแล้ว %d จาก 7 สายพันธุ์ (%d%%) · นิสัยและจุดอ่อน"), DiscCount, DiscPct)
              : FString::Printf(TEXT("Discovered %d of 7 species (%d%%) · habits, size & weak points"), DiscCount, DiscPct),
        FString::Printf(TEXT("%d/7"), DiscCount), FName("OpenCodex"), FgPalette::MorayEmerald, false });
    Items.Add({ FgPalette::Loc(bThai, TEXT("TROPHIES & STATS"), TEXT("ถ้วยรางวัล & สถิติ")),
        bThai ? FString::Printf(TEXT("ปลดล็อก %d/30 ถ้วย · ปราบบอส %d/4 · สถิติตลอดชีวิต"), AchCount, BossCount)
              : FString::Printf(TEXT("%d/30 trophies · %d/4 apex bosses · lifetime career stats"), AchCount, BossCount),
        FString::Printf(TEXT("%d/30"), AchCount), FName("OpenTrophies"), FgPalette::AmberWarn, false });
    Items.Add({ FgPalette::Loc(bThai, TEXT("SETTINGS & ACCESS"), TEXT("ตั้งค่า & ช่วยเหลือ")),
        FgPalette::Loc(bThai, TEXT("15 keybinds, 3D audio, display, gamepad & colorblind options"), TEXT("15 ปุ่มควบคุม เสียง 3 มิติ ภาพ จอย และโหมดตาบอดสี")),
        TEXT(""), FName("OpenKeybinds"), FgPalette::AbyssBlue, false });

    const float ItemH = 44.f;
    int32 HoveredItem = INDEX_NONE;
    for (int32 i = 0; i < Items.Num(); ++i)
    {
        const FHubItem& It = Items[i];
        const float A = Stagger(i + 1);
        const float Y = CurY + i * ItemH;
        bool bHover = false;
        const float L = RegisterItem(LeftX, Y, MenuW, ItemH, It.Action, 0, bHover);
        if (bHover)
            HoveredItem = i;

        // Delicate translucent hairline separator.
        DrawRect(FLinearColor(0.72f, 0.90f, 1.f, 0.08f * A), LeftX, Y + ItemH - 1.f, MenuW, 1.f);

        // Hover / Gamepad Focus: luminous gradient wash fading right + crisp accent rail.
        if (L > 0.01f)
        {
            HGrad(LeftX, Y + 2.f, MenuW, ItemH - 4.f, It.Accent, 0.28f * L * A, 0.0f);
            DrawRect(FgPalette::WithAlpha(It.Accent, L * A), LeftX, Y + 7.f, 3.5f, ItemH - 14.f);
        }

        const FLinearColor LabelCol = FMath::Lerp(FLinearColor(0.84f, 0.91f, 0.96f, 0.90f), FgPalette::TextWhite, L);
        const FVector2D Lsz = MeasureVecText(It.Label, 18, FallbackFont);
        DrawVecText(It.Label, LeftX + 14.f + 8.f * L, Y + (ItemH - Lsz.Y) * 0.5f - 1.f, FgPalette::WithAlpha(LabelCol, A), 18, FallbackFont, true);

        if (!It.Badge.IsEmpty())
        {
            const FVector2D Bsz = MeasureVecText(It.Badge, 13, FallbackFont);
            const float Bx = LeftX + MenuW - 12.f - Bsz.X;
            const float By = Y + (ItemH - Bsz.Y) * 0.5f - 1.f;
            const FLinearColor BCol = FMath::Lerp(FgPalette::TextMuted, It.Accent, 0.60f + 0.40f * L);
            DrawVecText(It.Badge, Bx, By, FgPalette::WithAlpha(BCol, A), 13, FallbackFont, true);
            if (It.bPearlBadge)
            {
                DrawArcSegment(FVector2D(Bx - 11.f, Y + ItemH * 0.5f), 0.f, 5.f, 0.f, 360.f,
                    FgPalette::WithAlpha(FgPalette::GoldAccent, A),
                    FgPalette::WithAlpha(FLinearColor(0.95f, 0.45f, 0.08f, 1.f), A));
            }
        }
    }
    CurY += Items.Num() * ItemH + 16.f;

    // ---- 5. Progressive-disclosure description / live biome status caption -----------------
    {
        const float A = Stagger(Items.Num() + 1);
        FLinearColor DashCol = FgPalette::AquaAccent;
        FString Caption;
        if (Items.IsValidIndex(HoveredItem))
        {
            DashCol = Items[HoveredItem].Accent;
            Caption = Items[HoveredItem].Desc;
        }
        else
        {
            const EApexBossId MapBoss = Mode->GetActiveMap() == ENurseryMap::AbyssalDropOff ? EApexBossId::Phantom
                : (Mode->GetActiveMap() == ENurseryMap::SunkenShipwreck ? EApexBossId::Ironjaw
                    : (Mode->GetActiveMap() == ENurseryMap::MangroveNursery ? EApexBossId::MangroveKing : EApexBossId::OldScar));
            const FString BossName = ANurseryPreviewMode::GetBossName(MapBoss, bThai);
            Caption = bThai
                ? FString::Printf(TEXT("เป้าหมายบอสโซนนี้: %s  ·  ปราบแล้ว %d/4 ตัว"), *BossName, BossCount)
                : FString::Printf(TEXT("Biome Apex Target: %s  ·  %d/4 Bosses Slain"), *BossName, BossCount);
            DashCol = Mode->IsBossDefeatedEver(MapBoss) ? FgPalette::MorayEmerald : FgPalette::GoldAccent;
        }
        DrawRect(FgPalette::WithAlpha(DashCol, 0.92f * A), LeftX + 2.f, CurY + 7.f, 16.f, 2.f);
        DrawVecText(Caption, LeftX + 25.f, CurY, FgPalette::WithAlpha(FLinearColor(0.80f, 0.90f, 0.96f, 0.92f), A), 12, FallbackFont, true);
    }

    // ---- 6. Quiet understated footer: Language + Quit links --------------------------------
    {
        const float A = Stagger(Items.Num() + 2);
        const float FootY = H - 48.f;
        float Fx = LeftX;
        auto FooterLink = [&](const FString& Label, FName Action, const FLinearColor& Accent)
        {
            const FVector2D Sz = MeasureVecText(Label, 12, FallbackFont);
            const float Bw = Sz.X + 24.f;
            bool bHover = false;
            const float L = RegisterItem(Fx, FootY, Bw, 28.f, Action, 0, bHover);
            DrawChamferPanel(Fx, FootY, Bw, 28.f, 5.f,
                FLinearColor(FMath::Lerp(0.008f, Accent.R * 0.20f, L), FMath::Lerp(0.024f, Accent.G * 0.20f, L),
                    FMath::Lerp(0.044f, Accent.B * 0.20f, L), (0.44f + 0.40f * L) * A),
                FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.55f, 0.76f, 0.90f, 0.24f), Accent, L), A), 0.03f * A);
            DrawVecText(Label, Fx + 12.f, FootY + (28.f - Sz.Y) * 0.5f - 1.f,
                FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.80f, 0.88f, 0.94f, 0.86f), FgPalette::TextWhite, L), A), 12, FallbackFont, true);
            Fx += Bw + 10.f;
        };
        FooterLink(FgPalette::Loc(bThai, TEXT("LANGUAGE: ENGLISH"), TEXT("ภาษา: ไทย")), FName("ToggleLang"), FgPalette::AbyssBlue);
        FooterLink(FgPalette::Loc(bThai, TEXT("QUIT GAME"), TEXT("ออกจากเกม")), FName("QuitGame"), FgPalette::HealthRed);
    }

    // ---- 7. Top-right editorial stat strip (value-over-label typography) -------------------
    {
        struct FStatBlock { FString Value; FString Label; FLinearColor Col; bool bPearl; };
        TArray<FStatBlock> Blocks;
        Blocks.Add({ FString::FromInt(Mode->GetPearls()), FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก")), FgPalette::GoldAccent, true });
        Blocks.Add({ FString::Printf(TEXT("%d/3"), Mode->GetApexClearedCount()), FgPalette::Loc(bThai, TEXT("APEX"), TEXT("พิชิต")), FgPalette::TextWhite, false });
        Blocks.Add({ FString::FromInt(Mode->GetBestTimedScore()), FgPalette::Loc(bThai, TEXT("BEST"), TEXT("สถิติ")), FgPalette::TextWhite, false });
        Blocks.Add({ FString::FromInt(Mode->GetSavedTotalKills()), FgPalette::Loc(bThai, TEXT("HUNTED"), TEXT("ล่าแล้ว")), FgPalette::TextWhite, false });

        float Rx = W - 38.f;
        const float Ty = 24.f;
        for (int32 i = Blocks.Num() - 1; i >= 0; --i)
        {
            const FStatBlock& B = Blocks[i];
            const FVector2D Vsz = MeasureVecText(B.Value, 22, FallbackFont);
            const FVector2D Lsz = MeasureVecText(B.Label, 10, FallbackFont);
            const float IconW = B.bPearl ? 17.f : 0.f;
            const float BlockW = FMath::Max(Vsz.X + IconW, Lsz.X);
            const float Bx = Rx - BlockW;
            DrawVecText(B.Value, Rx - Vsz.X, Ty, FgPalette::WithAlpha(B.Col, UiAlpha), 22, FallbackFont, true);
            DrawVecText(B.Label, Rx - Lsz.X, Ty + Vsz.Y + 1.f, FgPalette::WithAlpha(FgPalette::TextMuted, 0.92f * UiAlpha), 10, FallbackFont, true);
            if (B.bPearl)
            {
                DrawArcSegment(FVector2D(Rx - Vsz.X - 10.f, Ty + Vsz.Y * 0.5f + 1.f), 0.f, 5.5f, 0.f, 360.f,
                    FgPalette::WithAlpha(FgPalette::GoldAccent, UiAlpha),
                    FgPalette::WithAlpha(FLinearColor(0.95f, 0.45f, 0.08f, 1.f), UiAlpha));
            }
            Rx = Bx - 22.f;
            if (i > 0)
                DrawRect(FLinearColor(0.76f, 0.92f, 1.f, 0.18f * UiAlpha), Rx + 11.f, Ty + 4.f, 1.f, 36.f);
        }
    }

    // ---- 8. Bottom-right documentary species title card ------------------------------------
    {
        const bool bClown = Player->IsClownfish();
        const bool bMoray = Player->IsMoray();
        const bool bCleared = bClown ? Mode->IsClownfishCleared() : (bMoray ? Mode->IsMorayCleared() : Mode->IsCoralHindCleared());
        const FString Tag = bCleared
            ? FgPalette::Loc(bThai, TEXT("APEX CLEARED  ·  YOUR PREDATOR"), TEXT("พิชิตแล้ว  ·  ปลาของคุณ"))
            : FgPalette::Loc(bThai, TEXT("YOUR PREDATOR"), TEXT("ปลาของคุณ"));
        const FString HeroTitle = bClown
            ? FgPalette::Loc(bThai, TEXT("OCELLARIS CLOWNFISH"), TEXT("ปลาการ์ตูนส้มขาว"))
            : (bMoray
                ? FgPalette::Loc(bThai, TEXT("GIANT MORAY EEL"), TEXT("ปลาไหลมอเรย์ยักษ์"))
                : FgPalette::Loc(bThai, TEXT("CORAL HIND GROUPER"), TEXT("ปลากะรังแดงจุดฟ้า")));
        const FString Latin = bClown ? TEXT("Amphiprion ocellaris") : (bMoray ? TEXT("Gymnothorax javanicus") : TEXT("Cephalopholis miniata"));
        const FString OrbitHint = FgPalette::Loc(bThai,
            TEXT("DRAG  rotate 360°   ·   SCROLL  zoom"),
            TEXT("ลากเมาส์ หมุนดู 360°   ·   ลูกกลิ้ง ซูม"));

        const float Rx = W - 38.f;
        const FVector2D TagSz = MeasureVecText(Tag, 11, FallbackFont);
        const FVector2D NameSz = MeasureVecText(HeroTitle, 30, FallbackFont);
        const FVector2D LatSz = MeasureVecText(Latin, 13, FallbackFont);
        const FVector2D HintSz = MeasureVecText(OrbitHint, 11, FallbackFont);
        const float BaseY = H - 134.f;

        DrawVecText(Tag, Rx - TagSz.X, BaseY, FgPalette::WithAlpha(bCleared ? FgPalette::GoldAccent : FgPalette::AquaAccent, UiAlpha), 11, FallbackFont, true);
        DrawVecText(HeroTitle, Rx - NameSz.X, BaseY + 15.f, FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha), 30, FallbackFont, true);
        DrawVecText(Latin, Rx - LatSz.X, BaseY + 16.f + NameSz.Y, FgPalette::WithAlpha(FgPalette::TextMuted, 0.94f * UiAlpha), 13, FallbackFont, true);
        const float LineY = BaseY + 23.f + NameSz.Y + LatSz.Y;
        DrawRect(FgPalette::WithAlpha(FgPalette::AquaAccent, 0.90f * UiAlpha), Rx - 68.f, LineY, 68.f, 2.f);
        DrawRect(FLinearColor(0.76f, 0.92f, 1.f, 0.22f * UiAlpha), Rx - 230.f, LineY, 162.f, 1.f);
        DrawVecText(OrbitHint, Rx - HintSz.X, LineY + 9.f, FgPalette::WithAlpha(FLinearColor(0.76f, 0.90f, 0.97f, 0.86f), UiAlpha), 11, FallbackFont, true);
    }
}

void ANurseryHUD::DrawLoadoutPrep(const ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont, float UiAlpha)
{
    // AAA v4 Glass-Editorial Fish & Reef Prep:
    // Band-free 4-edge scrims keeping the central 3D aquarium crystal clear, underlined species switcher,
    // borderless mode list, glass biome/difficulty chips, floating biology dossier & luminous DIVE CTA.
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();
    const bool bClown = Player->IsClownfish();
    const bool bMoray = Player->IsMoray();
    const bool bHind = !bClown && !bMoray;
    const ENurseryMap ActiveMap = Mode->GetActiveMap();
    const ENurseryDiveMode DiveMode = Mode->GetDiveMode();
    const FLinearColor Navy(0.002f, 0.012f, 0.028f, 1.f);
    const FLinearColor SpeciesCol = bClown ? FgPalette::AquaAccent : (bMoray ? FgPalette::MorayEmerald : FgPalette::GoldAccent);

    if (!Mode->IsKeybindsModalOpen())
        bHubStyledFocus = true;

    // 0. Band-free 4-edge cinematic scrims (leaves wide center ocean pure for 360° 3D turntable!)
    DrawVGrad(0.f, 0.f, W, 134.f, Navy, 0.72f * UiAlpha, 0.f);
    DrawHGrad(0.f, 0.f, 355.f, H, Navy, 0.80f * UiAlpha, 0.f);
    DrawHGrad(W - 360.f, 0.f, 360.f, H, Navy, 0.f, 0.80f * UiAlpha);
    DrawVGrad(0.f, H - 150.f, W, 150.f, Navy, 0.f, 0.76f * UiAlpha);

    // Subtle glass chip helper matching AAA Hub v4 footer language
    auto DrawGlassChip = [&](float X, float Y, float Wd, float Ht, const FString& Label, const FString& Sub,
        FName Action, int32 Payload, bool bSelected, const FLinearColor& Accent, int32 Px)
    {
        bool bHover = false;
        const float L = RegisterUiItem(X, Y, Wd, Ht, Action, Payload, bHover);
        const float Mix = bSelected ? 1.f : L;
        const FLinearColor Fill(
            FMath::Lerp(0.008f, Accent.R * 0.16f, Mix * (bSelected ? 1.f : 0.7f)),
            FMath::Lerp(0.022f, Accent.G * 0.16f, Mix * (bSelected ? 1.f : 0.7f)),
            FMath::Lerp(0.040f, Accent.B * 0.16f, Mix * (bSelected ? 1.f : 0.7f)),
            (bSelected ? 0.88f : (0.54f + 0.30f * L)) * UiAlpha);
        const FLinearColor Border = bSelected
            ? FgPalette::WithAlpha(Accent, 0.88f * UiAlpha)
            : FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.55f, 0.76f, 0.90f, 0.24f), Accent, L), UiAlpha);
        DrawChamferPanel(X, Y, Wd, Ht, 6.f, Fill, Border, (bSelected ? 0.08f : 0.03f * L) * UiAlpha);
        if (bSelected || L > 0.05f)
            DrawRect(FgPalette::WithAlpha(Accent, (bSelected ? 0.96f : 0.75f * L) * UiAlpha), X + 6.f, Y + 1.f, Wd - 12.f, 2.f);

        if (Sub.IsEmpty())
        {
            int32 FitPx = Px;
            while (FitPx > 9 && MeasureVecText(Label, FitPx, FallbackFont).X > (Wd - 12.f))
                --FitPx;
            const FVector2D Lsz = MeasureVecText(Label, FitPx, FallbackFont);
            const FLinearColor TxtCol = bSelected ? Accent : FMath::Lerp(FLinearColor(0.82f, 0.90f, 0.96f, 0.90f), FgPalette::TextWhite, L);
            DrawVecText(Label, X + (Wd - Lsz.X) * 0.5f, Y + (Ht - Lsz.Y) * 0.5f - 1.f,
                FgPalette::WithAlpha(TxtCol, UiAlpha), FitPx, FallbackFont, true);
        }
        else
        {
            const FLinearColor TxtCol = bSelected ? Accent : FMath::Lerp(FLinearColor(0.86f, 0.92f, 0.97f, 0.92f), FgPalette::TextWhite, L);
            DrawVecText(Label, X + 11.f, Y + 7.f, FgPalette::WithAlpha(TxtCol, UiAlpha), Px, FallbackFont, true);
            int32 SubPx = 10;
            while (SubPx > 8 && MeasureVecText(Sub, SubPx, FallbackFont).X > (Wd - 20.f))
                --SubPx;
            DrawVecText(Sub, X + 11.f, Y + 26.f,
                FgPalette::WithAlpha(bSelected ? FgPalette::TextWhite : FgPalette::TextMuted, 0.90f * UiAlpha), SubPx, FallbackFont, false);
        }
    };

    // 1. TOP-LEFT Back Chip & TOP-RIGHT Editorial Pearl Counter
    DrawGlassChip(28.f, 18.f, 164.f, 34.f,
        FgPalette::Loc(bThai, TEXT("<  SANCTUARY"), TEXT("<  กลับหน้าหลัก")), TEXT(""),
        FName("BackToHome"), 0, false, FgPalette::AquaAccent, 12);

    {
        const float Rx = W - 28.f;
        const FString PVal = FString::FromInt(Mode->GetPearls());
        const FString PLab = FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก"));
        const FVector2D Vsz = MeasureVecText(PVal, 22, FallbackFont);
        const FVector2D Lsz = MeasureVecText(PLab, 10, FallbackFont);
        DrawVecText(PVal, Rx - Vsz.X, 14.f, FgPalette::WithAlpha(FgPalette::GoldAccent, UiAlpha), 22, FallbackFont, true);
        DrawVecText(PLab, Rx - Lsz.X, 15.f + Vsz.Y, FgPalette::WithAlpha(FgPalette::TextMuted, 0.90f * UiAlpha), 10, FallbackFont, true);
        DrawArcSegment(FVector2D(Rx - Vsz.X - 11.f, 14.f + Vsz.Y * 0.5f + 1.f), 0.f, 5.5f, 0.f, 360.f,
            FgPalette::WithAlpha(FgPalette::GoldAccent, UiAlpha),
            FgPalette::WithAlpha(FLinearColor(0.95f, 0.45f, 0.08f, 1.f), UiAlpha));
    }

    // 2. TOP-CENTER: Sleek Underlined Editorial Species Tabs (zero bulky boxes!)
    {
        struct FSpTab { EPlayerSpecies Sp; FString Name; FString Tag; FLinearColor Col; bool bActive; bool bCleared; };
        TArray<FSpTab> Tabs;
        Tabs.Add({ EPlayerSpecies::CoralHind,
            FgPalette::Loc(bThai, TEXT("CORAL HIND"), TEXT("ปลากะรังจุดฟ้า")),
            Mode->IsCoralHindCleared() ? FgPalette::Loc(bThai, TEXT("APEX CLEARED"), TEXT("พิชิต Stage 4 แล้ว")) : FgPalette::Loc(bThai, TEXT("CORAL PREDATOR"), TEXT("นักล่าแนวปะการัง")),
            FgPalette::GoldAccent, bHind, Mode->IsCoralHindCleared() });
        Tabs.Add({ EPlayerSpecies::Clownfish,
            FgPalette::Loc(bThai, TEXT("CLOWNFISH"), TEXT("ปลาการ์ตูน")),
            Mode->IsClownfishCleared() ? FgPalette::Loc(bThai, TEXT("APEX CLEARED"), TEXT("พิชิต Stage 4 แล้ว")) : FgPalette::Loc(bThai, TEXT("SHELTER & BROOD"), TEXT("หลบภัย & เลี้ยงลูก")),
            FgPalette::AquaAccent, bClown, Mode->IsClownfishCleared() });
        Tabs.Add({ EPlayerSpecies::MorayEel,
            FgPalette::Loc(bThai, TEXT("GIANT MORAY"), TEXT("มอเรย์ยักษ์")),
            Mode->IsMorayCleared() ? FgPalette::Loc(bThai, TEXT("APEX CLEARED"), TEXT("พิชิต Stage 4 แล้ว")) : FgPalette::Loc(bThai, TEXT("APEX AMBUSH"), TEXT("ซุ่มฉกระดับจ่าฝูง")),
            FgPalette::MorayEmerald, bMoray, Mode->IsMorayCleared() });

        const float TabW = 192.f;
        const float Gap = 18.f;
        const float TotalW = TabW * 3.f + Gap * 2.f;
        const float StartX = (W - TotalW) * 0.5f;
        const float TabY = 12.f;
        const float TabH = 52.f;

        // Delicate full-width baseline under species tabs
        DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.14f * UiAlpha), StartX, TabY + TabH, TotalW, 1.f);

        for (int32 i = 0; i < Tabs.Num(); ++i)
        {
            const FSpTab& T = Tabs[i];
            const float Tx = StartX + i * (TabW + Gap);
            bool bHover = false;
            const float L = RegisterUiItem(Tx, TabY, TabW, TabH, FName("SelectSpecies"), static_cast<int32>(T.Sp), bHover);
            const float Glow = T.bActive ? 1.f : (0.55f * L);
            if (Glow > 0.02f)
            {
                DrawVGrad(Tx, TabY + 6.f, TabW, TabH - 6.f, T.Col, 0.f, (T.bActive ? 0.22f : 0.14f * L) * UiAlpha);
                DrawRect(FgPalette::WithAlpha(T.Col, (T.bActive ? 0.98f : 0.72f * L) * UiAlpha), Tx, TabY + TabH - 2.f, TabW, T.bActive ? 3.f : 2.f);
            }
            const FVector2D TagSz = MeasureVecText(T.Tag, 10, FallbackFont);
            const FLinearColor TagCol = T.bCleared ? FgPalette::GoldAccent : (T.bActive ? T.Col : FgPalette::TextMuted);
            DrawVecText(T.Tag, Tx + (TabW - TagSz.X) * 0.5f, TabY + 5.f, FgPalette::WithAlpha(TagCol, 0.92f * UiAlpha), 10, FallbackFont, true);

            const FVector2D Nsz = MeasureVecText(T.Name, 17, FallbackFont);
            const FLinearColor NameCol = T.bActive ? FgPalette::TextWhite : FMath::Lerp(FLinearColor(0.74f, 0.84f, 0.90f, 0.82f), FgPalette::TextWhite, L);
            DrawVecText(T.Name, Tx + (TabW - Nsz.X) * 0.5f, TabY + 21.f, FgPalette::WithAlpha(NameCol, UiAlpha), 17, FallbackFont, true);
        }

        const FString Scientific = bClown
            ? FgPalette::Loc(bThai, TEXT("Ocellaris Clownfish  ·  Amphiprion ocellaris"), TEXT("ปลาการ์ตูนส้มขาว  ·  Amphiprion ocellaris"))
            : (bMoray
                ? FgPalette::Loc(bThai, TEXT("Giant Moray Eel  ·  Gymnothorax javanicus"), TEXT("ปลาไหลมอเรย์ยักษ์  ·  Gymnothorax javanicus"))
                : FgPalette::Loc(bThai, TEXT("Coral Hind Grouper  ·  Cephalopholis miniata"), TEXT("ปลากะรังแดงจุดฟ้า  ·  Cephalopholis miniata")));
        const FVector2D Ssz = MeasureVecText(Scientific, 13, FallbackFont);
        DrawVecText(Scientific, (W - Ssz.X) * 0.5f, 72.f, FgPalette::WithAlpha(FgPalette::TextMuted, 0.94f * UiAlpha), 13, FallbackFont, true);
    }

    // 3. LEFT EDITORIAL CONFIGURATION RAIL (Biomes, Borderless Modes, Difficulty, Time of Day)
    {
        const float LeftX = 28.f;
        const float PanelW = 284.f;
        float CurY = 104.f;

        auto DrawSectionHead = [&](const FString& Title, const FString& RightTag, const FLinearColor& Accent)
        {
            DrawRect(FgPalette::WithAlpha(Accent, 0.90f * UiAlpha), LeftX, CurY + 5.f, 12.f, 2.f);
            DrawVecText(Title, LeftX + 18.f, CurY, FgPalette::WithAlpha(Accent, UiAlpha), 11, FallbackFont, true);
            if (!RightTag.IsEmpty())
            {
                const FVector2D Rsz = MeasureVecText(RightTag, 10, FallbackFont);
                DrawVecText(RightTag, LeftX + PanelW - Rsz.X, CurY + 1.f, FgPalette::WithAlpha(FgPalette::TextMuted, 0.90f * UiAlpha), 10, FallbackFont, true);
            }
            CurY += 18.f;
        };

        // 3a. 4 Ocean Biomes (2x2 sleek glass tiles)
        DrawSectionHead(FgPalette::Loc(bThai, TEXT("OCEAN BIOME"), TEXT("แผนที่มหาสมุทร")),
            FgPalette::Loc(bThai, TEXT("4 ZONES"), TEXT("4 โซน")), FgPalette::AquaAccent);

        const float TileW = (PanelW - 8.f) * 0.5f;
        const auto BiomeSub = [&](EApexBossId BId, const TCHAR* En, const TCHAR* Th) -> FString
        {
            if (Mode->IsBossDefeatedEver(BId))
                return FgPalette::Loc(bThai, TEXT("SLAIN · BOUNTY DONE"), TEXT("ปราบบอสโซนนี้แล้ว"));
            return FgPalette::Loc(bThai, En, Th);
        };
        DrawGlassChip(LeftX, CurY, TileW, 46.f,
            FgPalette::Loc(bThai, TEXT("Lagoon"), TEXT("อ่าวปะการัง")),
            BiomeSub(EApexBossId::OldScar, TEXT("Boss: Old Scar"), TEXT("บอส: ไอ้แผลเป็น")),
            FName("SelectMap"), static_cast<int32>(ENurseryMap::AndamanLagoon),
            ActiveMap == ENurseryMap::AndamanLagoon, FgPalette::AquaAccent, 13);
        DrawGlassChip(LeftX + TileW + 8.f, CurY, TileW, 46.f,
            FgPalette::Loc(bThai, TEXT("Abyss"), TEXT("ร่องน้ำลึก")),
            BiomeSub(EApexBossId::Phantom, TEXT("Boss: Phantom"), TEXT("บอส: เงามรณะ")),
            FName("SelectMap"), static_cast<int32>(ENurseryMap::AbyssalDropOff),
            ActiveMap == ENurseryMap::AbyssalDropOff, FgPalette::AbyssBlue, 13);
        CurY += 54.f;

        DrawGlassChip(LeftX, CurY, TileW, 46.f,
            FgPalette::Loc(bThai, TEXT("Shipwreck"), TEXT("ซากเรือจม")),
            BiomeSub(EApexBossId::Ironjaw, TEXT("Boss: Ironjaw"), TEXT("บอส: เขี้ยวเหล็ก")),
            FName("SelectMap"), static_cast<int32>(ENurseryMap::SunkenShipwreck),
            ActiveMap == ENurseryMap::SunkenShipwreck, FgPalette::AmberWarn, 13);
        DrawGlassChip(LeftX + TileW + 8.f, CurY, TileW, 46.f,
            FgPalette::Loc(bThai, TEXT("Mangrove"), TEXT("ป่าชายเลน")),
            BiomeSub(EApexBossId::MangroveKing, TEXT("Boss: King"), TEXT("บอส: ราชันย์")),
            FName("SelectMap"), static_cast<int32>(ENurseryMap::MangroveNursery),
            ActiveMap == ENurseryMap::MangroveNursery, FgPalette::MorayEmerald, 13);
        CurY += 62.f;

        // 3b. 4 Game Modes — sleek borderless list rows matching Hub v4!
        DrawSectionHead(FgPalette::Loc(bThai, TEXT("GAME MODE"), TEXT("โหมดการเล่น")), TEXT(""), FgPalette::GoldAccent);

        struct FModeRow { ENurseryDiveMode M; FString Name; FString Sub; FLinearColor Accent; };
        TArray<FModeRow> Modes;
        Modes.Add({ ENurseryDiveMode::FreeSwim,
            FgPalette::Loc(bThai, TEXT("Free Swim"), TEXT("ว่ายอิสระ (Chill)")),
            FgPalette::Loc(bThai, TEXT("Endless open-reef exploration"), TEXT("สำรวจล่าเหยื่อเติบโตอิสระ")), FgPalette::AquaAccent });
        Modes.Add({ ENurseryDiveMode::Nursery,
            FgPalette::Loc(bThai, TEXT("Nursery Campaign"), TEXT("โหมดภารกิจเติบโต")),
            FgPalette::Loc(bThai, TEXT("Grow Stage 1-4 · Claim Den/Nest"), TEXT("เติบโต Stage 1-4 · ยึดโพรง/เลี้ยงลูก")), FgPalette::GoldAccent });
        Modes.Add({ ENurseryDiveMode::Timed,
            FgPalette::Loc(bThai, TEXT("Timed 10:00"), TEXT("จับเวลา 10 นาที")),
            FgPalette::Loc(bThai, TEXT("Race to Apex Stage 4 High Score"), TEXT("ทำเวลาพิชิต Stage 4 สะสมคะแนน")), FgPalette::AmberWarn });
        Modes.Add({ ENurseryDiveMode::Survival,
            FgPalette::Loc(bThai, TEXT("Survival (1 Life)"), TEXT("เอาตัวรอด (1 ชีวิต)")),
            FgPalette::Loc(bThai, TEXT("No respawn · Escalating threats"), TEXT("ห้ามตาย · นักล่าดุขึ้นตามเวลา")), FgPalette::HealthRed });

        const float ModeH = 42.f;
        for (int32 i = 0; i < Modes.Num(); ++i)
        {
            const FModeRow& MR = Modes[i];
            const bool bActive = DiveMode == MR.M;
            bool bHover = false;
            const float L = RegisterUiItem(LeftX, CurY, PanelW, ModeH, FName("SelectMode"), static_cast<int32>(MR.M), bHover);
            const float Glow = bActive ? 1.f : L;
            DrawRect(FLinearColor(0.72f, 0.90f, 1.f, 0.08f * UiAlpha), LeftX, CurY + ModeH - 1.f, PanelW, 1.f);
            if (Glow > 0.02f)
            {
                DrawHGrad(LeftX, CurY + 2.f, PanelW, ModeH - 4.f, MR.Accent, (bActive ? 0.28f : 0.18f * L) * UiAlpha, 0.f);
                DrawRect(FgPalette::WithAlpha(MR.Accent, (bActive ? 1.f : 0.78f * L) * UiAlpha), LeftX, CurY + 6.f, 3.5f, ModeH - 12.f);
            }
            const float ShiftX = bActive ? 14.f : (12.f + 5.f * L);
            const FLinearColor TitleCol = bActive ? MR.Accent : FMath::Lerp(FLinearColor(0.84f, 0.91f, 0.96f, 0.90f), FgPalette::TextWhite, L);
            DrawVecText(MR.Name, LeftX + ShiftX, CurY + 5.f, FgPalette::WithAlpha(TitleCol, UiAlpha), 14, FallbackFont, true);
            DrawVecText(MR.Sub, LeftX + ShiftX, CurY + 23.f, FgPalette::WithAlpha(bActive ? FgPalette::TextWhite : FgPalette::TextMuted, 0.86f * UiAlpha), 10, FallbackFont, false);
            CurY += ModeH;
        }
        CurY += 18.f;

        // 3c. Difficulty (3 glass segmented chips)
        DrawSectionHead(FgPalette::Loc(bThai, TEXT("DIFFICULTY"), TEXT("ระดับความยาก")), TEXT(""), FgPalette::MorayEmerald);
        const float DiffW = (PanelW - 12.f) / 3.f;
        const ENurseryDifficulty Diff = Mode->GetDifficulty();
        DrawGlassChip(LeftX, CurY, DiffW, 32.f,
            FgPalette::Loc(bThai, TEXT("CHILL"), TEXT("ชิลล์")), TEXT(""),
            FName("SelectDifficulty"), static_cast<int32>(ENurseryDifficulty::Chill),
            Diff == ENurseryDifficulty::Chill, FgPalette::MorayEmerald, 12);
        DrawGlassChip(LeftX + DiffW + 6.f, CurY, DiffW, 32.f,
            FgPalette::Loc(bThai, TEXT("NORMAL"), TEXT("ปกติ")), TEXT(""),
            FName("SelectDifficulty"), static_cast<int32>(ENurseryDifficulty::Normal),
            Diff == ENurseryDifficulty::Normal, FgPalette::AquaAccent, 12);
        DrawGlassChip(LeftX + (DiffW + 6.f) * 2.f, CurY, DiffW, 32.f,
            FgPalette::Loc(bThai, TEXT("APEX"), TEXT("โหด")), TEXT(""),
            FName("SelectDifficulty"), static_cast<int32>(ENurseryDifficulty::Apex),
            Diff == ENurseryDifficulty::Apex, FgPalette::HealthRed, 12);
        CurY += 46.f;

        // 3d. Time of Day (4 glass segmented chips)
        DrawSectionHead(FgPalette::Loc(bThai, TEXT("TIME OF DAY"), TEXT("ช่วงเวลา")),
            FgPalette::Loc(bThai, TEXT("NIGHT +25% PEARLS"), TEXT("กลางคืน +25% ไข่มุก")), FgPalette::AquaAccent);
        const float TodW = (PanelW - 15.f) / 4.f;
        const ETimeOfDayPreset Tod = Mode->GetTimeOfDayPreset();
        DrawGlassChip(LeftX, CurY, TodW, 30.f,
            FgPalette::Loc(bThai, TEXT("CYCLE"), TEXT("วนรอบ")), TEXT(""),
            FName("SelectTimeOfDay"), static_cast<int32>(ETimeOfDayPreset::DynamicCycle),
            Tod == ETimeOfDayPreset::DynamicCycle, FgPalette::AquaAccent, 10);
        DrawGlassChip(LeftX + (TodW + 5.f), CurY, TodW, 30.f,
            FgPalette::Loc(bThai, TEXT("DAY"), TEXT("กลางวัน")), TEXT(""),
            FName("SelectTimeOfDay"), static_cast<int32>(ETimeOfDayPreset::SunlitDay),
            Tod == ETimeOfDayPreset::SunlitDay, FgPalette::GoldAccent, 10);
        DrawGlassChip(LeftX + (TodW + 5.f) * 2.f, CurY, TodW, 30.f,
            FgPalette::Loc(bThai, TEXT("DUSK"), TEXT("เย็น")), TEXT(""),
            FName("SelectTimeOfDay"), static_cast<int32>(ETimeOfDayPreset::GoldenDusk),
            Tod == ETimeOfDayPreset::GoldenDusk, FgPalette::AmberWarn, 10);
        DrawGlassChip(LeftX + (TodW + 5.f) * 3.f, CurY, TodW, 30.f,
            FgPalette::Loc(bThai, TEXT("NIGHT"), TEXT("กลางคืน")), TEXT(""),
            FName("SelectTimeOfDay"), static_cast<int32>(ETimeOfDayPreset::BiolumNight),
            Tod == ETimeOfDayPreset::BiolumNight, FgPalette::MorayEmerald, 10);

        // Quiet shortcut to Evolution Lab at bottom-left
        DrawGlassChip(LeftX, H - 52.f, PanelW, 34.f,
            FgPalette::Loc(bThai, TEXT("EVOLUTION LAB & MUTATIONS  >"), TEXT("ศูนย์วิวัฒนาการ & กลายพันธุ์  >")), TEXT(""),
            FName("OpenEvolution"), 0, false, FgPalette::GoldAccent, 12);
    }

    // 4. RIGHT COLUMN: Translucent Glass Biology Dossier (zero nested boxes!)
    {
        const float CardW = 294.f;
        const float CardX = W - CardW - 28.f;
        const float CardY = 104.f;
        const float CardH = 524.f;

        DrawGlassCard(CardX, CardY, CardW, CardH, 10.f, SpeciesCol, UiAlpha, false);

        DrawVecText(FgPalette::Loc(bThai, TEXT("SPECIES DOSSIER"), TEXT("ข้อมูลสายพันธุ์")),
            CardX + 18.f, CardY + 12.f, FgPalette::WithAlpha(SpeciesCol, UiAlpha), 10, FallbackFont, true);
        DrawVecText(FgPalette::Loc(bThai, TEXT("BIOLOGY & COMBAT"), TEXT("ชีววิทยา & พลังต่อสู้")),
            CardX + 18.f, CardY + 26.f, FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha), 16, FallbackFont, true);
        DrawRect(FgPalette::WithAlpha(SpeciesCol, 0.85f * UiAlpha), CardX + 18.f, CardY + 50.f, 54.f, 2.f);
        DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.16f * UiAlpha), CardX + 72.f, CardY + 50.f, CardW - 90.f, 1.f);

        float Sy = CardY + 60.f;
        const float BarW = CardW - 36.f;
        const EPlayerSpecies CurSp = Player->GetPlayerSpecies();
        const float VitM = Mode->GetEvolutionVitalityMult(CurSp);
        const float JawM = Mode->GetEvolutionJawMult(CurSp);
        const float FinM = Mode->GetEvolutionFinsMult(CurSp);
        const float GilM = Mode->GetEvolutionGillsMult(CurSp);

        const int32 EffHp = FMath::RoundToInt((bMoray ? 135.f : 100.f) * VitM);
        const int32 MinDmg = FMath::RoundToInt((bClown ? 8.f : (bMoray ? 24.f : 17.f)) * JawM);
        const int32 MaxDmg = FMath::RoundToInt((bClown ? 13.f : (bMoray ? 54.f : 29.f)) * JawM);
        const float EffSpd = (bClown ? 8.2f : (bMoray ? 13.2f : 9.8f)) * FinM;

        DrawVisualStatBar(CardX + 18.f, Sy, BarW,
            FgPalette::Loc(bThai, TEXT("VITALITY"), TEXT("พลังชีวิต")),
            FString::Printf(TEXT("%d HP"), EffHp),
            FMath::Clamp(static_cast<float>(EffHp) / 189.f, 0.25f, 1.f), 0, FgPalette::HealthRed, FallbackFont, UiAlpha);
        Sy += 42.f;

        DrawVisualStatBar(CardX + 18.f, Sy, BarW,
            FgPalette::Loc(bThai, TEXT("BITE POWER"), TEXT("พลังกัด")),
            FString::Printf(TEXT("%d - %d"), MinDmg, MaxDmg),
            FMath::Clamp(static_cast<float>(MaxDmg) / 73.f, 0.20f, 1.f), 1, FgPalette::AmberWarn, FallbackFont, UiAlpha);
        Sy += 42.f;

        DrawVisualStatBar(CardX + 18.f, Sy, BarW,
            FgPalette::Loc(bThai, TEXT("TOP SPEED"), TEXT("ความเร็วสูงสุด")),
            FString::Printf(TEXT("%.1f m/s"), EffSpd),
            FMath::Clamp(EffSpd / 16.f, 0.35f, 1.f), 2, FgPalette::FoodGreen, FallbackFont, UiAlpha);
        Sy += 42.f;

        DrawVisualStatBar(CardX + 18.f, Sy, BarW,
            FgPalette::Loc(bThai, TEXT("STAMINA & GILLS"), TEXT("สตามินา & เหงือก")),
            FString::Printf(TEXT("+%d%%"), FMath::RoundToInt((GilM - 1.f) * 100.f)),
            FMath::Clamp((bClown ? 0.72f : (bMoray ? 0.62f : 0.58f)) + (GilM - 1.f) * 0.65f, 0.4f, 1.f), 3, FgPalette::AquaAccent, FallbackFont, UiAlpha);
        Sy += 44.f;

        // Clean 2-column hairline Weight + Passive readout (zero nested box clutter!)
        DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.12f * UiAlpha), CardX + 18.f, Sy, BarW, 1.f);
        Sy += 10.f;
        DrawVecText(FgPalette::Loc(bThai, TEXT("WEIGHT"), TEXT("น้ำหนัก")), CardX + 18.f, Sy, FgPalette::WithAlpha(FgPalette::TextMuted, UiAlpha), 10, FallbackFont, true);
        DrawVecText(bClown ? TEXT("0.18 KG") : (bMoray ? TEXT("28.0 KG") : TEXT("2.40 KG")),
            CardX + 18.f, Sy + 14.f, FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha), 14, FallbackFont, true);

        const float MidX = CardX + 110.f;
        DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.14f * UiAlpha), MidX - 10.f, Sy + 2.f, 1.f, 30.f);
        DrawVecText(FgPalette::Loc(bThai, TEXT("PASSIVE TRAIT"), TEXT("สกิลติดตัว")), MidX, Sy, FgPalette::WithAlpha(FgPalette::TextMuted, UiAlpha), 10, FallbackFont, true);
        const FString PassStr = bMoray ? FgPalette::Loc(bThai, TEXT("Crevice Ambush +35%"), TEXT("ซุ่มซอกหิน +35%"))
            : (bClown ? FgPalette::Loc(bThai, TEXT("Tunnel Escape"), TEXT("มุดถ้ำหลบนักล่า"))
                      : FgPalette::Loc(bThai, TEXT("Reef Hunter"), TEXT("นักล่าแนวปะการัง")));
        DrawVecText(PassStr, MidX, Sy + 14.f, FgPalette::WithAlpha(FgPalette::MorayEmerald, UiAlpha), 13, FallbackFont, true);
        Sy += 44.f;

        // Signature Ability strip
        DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.12f * UiAlpha), CardX + 18.f, Sy, BarW, 1.f);
        Sy += 10.f;
        DrawVecText(FgPalette::Loc(bThai, TEXT("SIGNATURE ABILITY"), TEXT("สกิลประจำสายพันธุ์")),
            CardX + 18.f, Sy, FgPalette::WithAlpha(FgPalette::TextMuted, UiAlpha), 10, FallbackFont, true);
        Sy += 18.f;

        UTexture2D* SkillIcon = bClown ? DartIconTexture.Get()
            : (bMoray ? CoilStrikeIconTexture.Get() : LungeIconTexture.Get());
        DrawIconBox(CardX + 18.f, Sy, 52.f, SkillIcon, TEXT(""), SpeciesCol, 0.f, false, FallbackFont);

        const FString AbilKey = Mode->GetKeybindLabel(ENurseryKeyAction::Ability);
        const FString SkillName = bClown
            ? FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Reef Dart"), TEXT("พุ่งหลบภัย")), *AbilKey)
            : (bMoray
                ? FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Coil Strike"), TEXT("ฉกสายฟ้า")), *AbilKey)
                : FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Ambush Lunge"), TEXT("พุ่งกัดจู่โจม")), *AbilKey));
        const FString SkillDesc = bClown
            ? FgPalette::Loc(bThai, TEXT("Quick evade & drop aggro"), TEXT("พุ่งหนีเร็ว + หลุดระยะนักล่า"))
            : (bMoray ? FgPalette::Loc(bThai, TEXT("Fang burst +35% ambush"), TEXT("พุ่งฉกแรง +35% + คืนสตามินา"))
                      : FgPalette::Loc(bThai, TEXT("Burst lunge & wide bite"), TEXT("พุ่งกัดระยะกว้าง + ดูดเหยื่อ")));
        DrawVecText(SkillName, CardX + 80.f, Sy + 5.f, FgPalette::WithAlpha(SpeciesCol, UiAlpha), 14, FallbackFont, true);
        int32 SdPx = 11;
        while (SdPx > 9 && MeasureVecText(SkillDesc, SdPx, FallbackFont).X > (CardW - 96.f))
            --SdPx;
        DrawVecText(SkillDesc, CardX + 80.f, Sy + 26.f, FgPalette::WithAlpha(FgPalette::TextMuted, UiAlpha), SdPx, FallbackFont, false);
        Sy += 64.f;

        // Active Mutation & Biome Apex Bounty footer strip with glowing accent bar
        DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.12f * UiAlpha), CardX + 18.f, Sy, BarW, 1.f);
        Sy += 12.f;

        const EEvolutionMutation EqMut = Mode->GetEquippedMutation(CurSp);
        const FLinearColor MutCol = EqMut == EEvolutionMutation::BioLuminous ? FgPalette::AquaAccent
            : (EqMut == EEvolutionMutation::ArmoredBone ? FgPalette::GoldAccent
            : (EqMut == EEvolutionMutation::AbyssShadow ? FLinearColor(0.78f, 0.34f, 1.0f, 1.f) : FgPalette::TextMuted));
        const FString MutLabel = EqMut == EEvolutionMutation::BioLuminous ? FgPalette::Loc(bThai, TEXT("BIO-LUMINOUS · +12% DMG / -25% CD"), TEXT("เรืองแสง · กัด +12% / คูลดาวน์ -25%"))
            : (EqMut == EEvolutionMutation::ArmoredBone ? FgPalette::Loc(bThai, TEXT("ARMORED BONE · +15% HP / -28% DMG"), TEXT("เกราะกระดูก · เลือด +15% / กัน 28%"))
            : (EqMut == EEvolutionMutation::AbyssShadow ? FgPalette::Loc(bThai, TEXT("ABYSS SHADOW · +14% SPD / HEAL"), TEXT("เงาเหวลึก · ไว +14% / ดูดเลือด"))
                                                        : FgPalette::Loc(bThai, TEXT("Natural Reef (Unlock in Evolution Lab)"), TEXT("ธรรมชาติเดิม (ปลดล็อกที่ศูนย์วิวัฒนาการ)"))));
        DrawRect(FgPalette::WithAlpha(MutCol, 0.90f * UiAlpha), CardX + 18.f, Sy + 2.f, 3.f, 34.f);
        DrawVecText(FgPalette::Loc(bThai, TEXT("EQUIPPED MUTATION"), TEXT("ชุดกลายพันธุ์ที่สวมใส่")),
            CardX + 28.f, Sy, FgPalette::WithAlpha(FgPalette::TextMuted, UiAlpha), 10, FallbackFont, true);
        int32 MutPx = 11;
        while (MutPx > 9 && MeasureVecText(MutLabel, MutPx, FallbackFont).X > (CardW - 44.f))
            --MutPx;
        DrawVecText(MutLabel, CardX + 28.f, Sy + 16.f, FgPalette::WithAlpha(MutCol, UiAlpha), MutPx, FallbackFont, true);
        Sy += 46.f;

        const EApexBossId MapBoss = NurseryRules::BossForMap(ActiveMap);
        const bool bBossSlain = Mode->IsBossDefeatedEver(MapBoss);
        const FLinearColor BossCol = bBossSlain ? FgPalette::MorayEmerald : FgPalette::HealthRed;
        DrawRect(FgPalette::WithAlpha(BossCol, 0.90f * UiAlpha), CardX + 18.f, Sy + 2.f, 3.f, 34.f);
        DrawVecText(FgPalette::Loc(bThai, TEXT("BIOME APEX BOUNTY"), TEXT("บอสประจำโซนนี้")),
            CardX + 28.f, Sy, FgPalette::WithAlpha(FgPalette::TextMuted, UiAlpha), 10, FallbackFont, true);
        const FString BossLine = FString::Printf(TEXT("%s  %s"),
            *ANurseryPreviewMode::GetBossName(MapBoss, bThai),
            bBossSlain ? FgPalette::Loc(bThai, TEXT("[SLAIN]"), TEXT("[พิชิตแล้ว]")) : TEXT(""));
        int32 BossPx = 12;
        while (BossPx > 9 && MeasureVecText(BossLine, BossPx, FallbackFont).X > (CardW - 44.f))
            --BossPx;
        DrawVecText(BossLine, CardX + 28.f, Sy + 16.f, FgPalette::WithAlpha(BossCol, UiAlpha), BossPx, FallbackFont, true);
    }

    // 5. BOTTOM-CENTER: Signature AAA v4 Luminous DIVE NOW Hero CTA + Turntable Whisper
    {
        const float BtnW = 296.f;
        const float BtnH = 58.f;
        const float BtnX = (W - BtnW) * 0.5f;
        const float BtnY = H - 94.f;
        DrawHeroCtaButton(BtnX, BtnY, BtnW, BtnH,
            FgPalette::Loc(bThai, TEXT("DIVE NOW"), TEXT("เริ่มดำน้ำเลย")), TEXT(""),
            FName("PlayDive"), 0,
            FLinearColor(0.14f, 0.82f, 0.90f, 0.96f), FLinearColor(1.00f, 0.80f, 0.24f, 0.98f),
            FallbackFont, UiAlpha, true, bReducedMotion);

        const FString Hint = FgPalette::Loc(bThai,
            TEXT("DRAG  rotate 360°   ·   SCROLL  zoom"),
            TEXT("ลากเมาส์ หมุนดู 360°   ·   ลูกกลิ้ง ซูม"));
        const FVector2D Hsz = MeasureVecText(Hint, 11, FallbackFont);
        DrawVecText(Hint, (W - Hsz.X) * 0.5f, BtnY + BtnH + 10.f,
            FgPalette::WithAlpha(FLinearColor(0.76f, 0.90f, 0.97f, 0.86f), UiAlpha), 11, FallbackFont, true);
    }
}

void ANurseryHUD::DrawCodexModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;
    Buttons.Reset();
    Sliders.Reset();
    bHubStyledFocus = true;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const bool bThai = Mode->IsThai();
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();
    const FLinearColor Navy(0.002f, 0.010f, 0.022f, 1.f);

    DrawRect(FLinearColor(0.002f, 0.009f, 0.020f, 0.84f), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 110.f, Navy, 0.55f, 0.f);
    DrawVGrad(0.f, H - 110.f, W, 110.f, Navy, 0.f, 0.55f);

    const float ModalW = FMath::Min(912.f, W - 40.f);
    const float ModalH = 566.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawGlassCard(Mx, My, ModalW, ModalH, 12.f, FgPalette::MorayEmerald, 1.f, false);
    DrawVGrad(Mx + 2.f, My + 3.f, ModalW - 4.f, 82.f, FgPalette::MorayEmerald, 0.12f, 0.f);

    // Editorial Header
    DrawVecText(FgPalette::Loc(bThai, TEXT("MARINE FIELD GUIDE"), TEXT("คู่มือสำรวจชีววิทยาทางทะเล")),
        Mx + 28.f, My + 14.f, FgPalette::MorayEmerald, 10, FallbackFont, true);
    DrawVecText(FgPalette::Loc(bThai, TEXT("ANDAMAN REEF CODEX"), TEXT("สารานุกรมสัตว์ทะเลอันดามัน")),
        Mx + 28.f, My + 28.f, FgPalette::TextWhite, 24, FallbackFont, true);
    DrawVecText(FgPalette::Loc(bThai,
        TEXT("Swim near marine life during dives to scan & unlock (+25 Pearls each)"),
        TEXT("ว่ายเข้าใกล้สัตว์ทะเลระหว่างดำน้ำเพื่อสแกนปลดล็อก (+25 ไข่มุกต่อชนิด)")),
        Mx + 28.f, My + 59.f, FgPalette::TextMuted, 11, FallbackFont, false);

    // Top-right Editorial Value-Over-Label Discovery Counter + Mini Progress Bar
    const int32 DiscCount = Mode->GetDiscoveredSpeciesCount();
    const int32 DiscPct = FMath::RoundToInt((static_cast<float>(DiscCount) / static_cast<float>(NurseryRules::CodexSpeciesCount)) * 100.f);
    {
        const float Rx = Mx + ModalW - 28.f;
        const FString CVal = FString::Printf(TEXT("%d / 7"), DiscCount);
        const FString CLab = bThai ? FString::Printf(TEXT("สแกนแล้ว %d%%"), DiscPct)
                                   : FString::Printf(TEXT("%d%% SCANNED"), DiscPct);
        const FVector2D Vsz = MeasureVecText(CVal, 24, FallbackFont);
        const FVector2D Lsz = MeasureVecText(CLab, 10, FallbackFont);
        DrawVecText(CVal, Rx - Vsz.X, My + 12.f, FgPalette::MorayEmerald, 24, FallbackFont, true);
        DrawVecText(CLab, Rx - Lsz.X, My + 46.f, FgPalette::TextMuted, 10, FallbackFont, true);
        const float BarW = 112.f;
        DrawRect(FLinearColor(0.08f, 0.14f, 0.19f, 0.90f), Rx - BarW, My + 64.f, BarW, 4.f);
        DrawRect(FgPalette::MorayEmerald, Rx - BarW, My + 64.f, BarW * (static_cast<float>(DiscCount) / 7.f), 4.f);
    }
    DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.12f), Mx + 26.f, My + 82.f, ModalW - 52.f, 1.f);

    struct FCodexEntry
    {
        const TCHAR* NameEn;
        const TCHAR* NameTh;
        const TCHAR* Latin;
        const TCHAR* RoleEn;
        const TCHAR* RoleTh;
        const TCHAR* SizeStr;
        const TCHAR* HabitatEn;
        const TCHAR* HabitatTh;
        const TCHAR* DietEn;
        const TCHAR* DietTh;
        const TCHAR* TipEn;
        const TCHAR* TipTh;
        float DangerFrac;
        float SpeedFrac;
        FLinearColor Accent;
    };

    static const FCodexEntry Entries[7] = {
        { TEXT("Coral Hind Grouper"), TEXT("ปลากะรังแดงจุดฟ้า"), TEXT("Cephalopholis miniata"),
          TEXT("PLAYABLE · REEF HUNTER"), TEXT("เล่นได้ · นักล่าแนวปะการัง"), TEXT("42 – 110 cm"),
          TEXT("Sunlit Coral Reefs & Limestone Overhangs"), TEXT("แนวปะการังน้ำใสและเพิงหินปูน"),
          TEXT("Chromis, Reef Fish & Fresh Carcasses"), TEXT("ปลาฝูง Chromis และเนื้อเหยื่อ"),
          TEXT("Use Ambush Lunge [E] to widen bite reach & pull floating flesh into your jaws."),
          TEXT("ใช้สกิลพุ่งกัด [E] เพื่อขยายระยะกัดและดูดชิ้นเนื้อเข้าปากได้ไกลขึ้น"),
          0.62f, 0.72f, FgPalette::GoldAccent },
        { TEXT("Ocellaris Clownfish"), TEXT("ปลาการ์ตูนส้มขาว"), TEXT("Amphiprion ocellaris"),
          TEXT("PLAYABLE · SHELTER & BROOD"), TEXT("เล่นได้ · หลบภัย & เลี้ยงลูก"), TEXT("18 – 34 cm"),
          TEXT("Anemone Tunnels & Narrow Karst Crevices"), TEXT("กอดอกไม้ทะเลและอุโมงค์หินแคบ"),
          TEXT("Bioluminescent Zooplankton Spores"), TEXT("แพลงก์ตอนเรืองแสงในน้ำ"),
          TEXT("You are small enough to slip through narrow rock tunnels that block big predators!"),
          TEXT("ตัวเล็กพอจะมุดผ่านช่องหินแคบที่ปลานักล่าตัวใหญ่ว่ายตามเข้ามาไม่ได้!"),
          0.22f, 0.65f, FgPalette::AquaAccent },
        { TEXT("Giant Moray Eel"), TEXT("ปลาไหลมอเรย์ยักษ์"), TEXT("Gymnothorax javanicus"),
          TEXT("PLAYABLE · APEX AMBUSH"), TEXT("เล่นได้ · นักซุ่มฉกระดับจ่าฝูง"), TEXT("150 – 285 cm"),
          TEXT("Deep Karst Caverns & Outer Reef Drop-Offs"), TEXT("โพรงหินลึกและหน้าผาปะการัง"),
          TEXT("Reef Predators, Groupers & Schooling Fish"), TEXT("ปลานักล่า ปลากะรัง และปลาฝูง"),
          TEXT("Hug the seabed (<1.4m) to activate Crevice Ambush: +35% bite damage & 2x stamina regen!"),
          TEXT("ว่ายแนบพื้นทราย (<1.4ม.) เพื่อเปิดโหมดซุ่มซอกหิน: กัดแรงขึ้น +35% และฟื้นสตามินา 2 เท่า!"),
          0.86f, 0.88f, FgPalette::MorayEmerald },
        { TEXT("Blue-Green Chromis"), TEXT("ปลาเดมเซลเขียวฟ้า"), TEXT("Chromis viridis"),
          TEXT("PREY · LIQUID SCHOOL"), TEXT("เหยื่อ · ปลาฝูงว่ายพริ้ว"), TEXT("14 – 24 cm"),
          TEXT("Upper Coral Terraces & Lagoon Shallows"), TEXT("ยอดปะการังน้ำตื้นและลากูน"),
          TEXT("Micro-Plankton & Reef Drift"), TEXT("แพลงก์ตอนขนาดจิ๋วในกระแสน้ำ"),
          TEXT("Schools flow in tight ribbons and scatter on alarm — cut across their turn arc to catch them!"),
          TEXT("ว่ายเป็นสายน้ำและแตกฮือเมื่อตกใจ — ให้ว่ายดักวงเลี้ยวของฝูงจะงับง่ายกว่าไล่ตามตรงๆ"),
          0.10f, 0.70f, FgPalette::AquaAccent },
        { TEXT("Great Barracuda"), TEXT("ปลาสากยักษ์ (บาราคูดา)"), TEXT("Sphyraena barracuda"),
          TEXT("APEX · TORPEDO SPRINTER"), TEXT("นักล่า · ตอร์ปิโดความเร็วสูง"), TEXT("165 cm"),
          TEXT("Open Blue Water & Abyssal Drop-Off Rim"), TEXT("น่านน้ำเปิดและขอบร่องน้ำลึก"),
          TEXT("Medium Reef Fish & Unwary Hunters"), TEXT("ปลาปะการังขนาดกลางและเหยื่อในน้ำเปิด"),
          TEXT("Drawn from afar by blood scent — dodge sideways when it telegraphs a torpedo rush."),
          TEXT("ได้กลิ่นเลือดจากระยะไกล — ให้เลี้ยวฉากออกด้านข้างจังหวะมันตั้งท่าพุ่งเป็นเส้นตรง"),
          0.84f, 0.96f, FgPalette::AbyssBlue },
        { TEXT("Blacktip Reef Shark"), TEXT("ฉลามครีบดำแนวปะการัง"), TEXT("Carcharhinus melanopterus"),
          TEXT("APEX · OBLIGATE CRUISER"), TEXT("นักล่า · เจ้าแห่งกระแสน้ำ"), TEXT("220 cm"),
          TEXT("Outer Lagoon & Abyssal Drop-Off Patrols"), TEXT("แนวปะการังนอกและร่องน้ำลึก"),
          TEXT("Everything Smaller — Driven by Blood Frenzy"), TEXT("เหยื่อทุกชนิดที่เล็กกว่า — คลั่งกลิ่นเลือด"),
          TEXT("Never stops cruising and circles in wide arcs; hide in Karst Arches or Whale Shark slipstream!"),
          TEXT("ว่ายวนเป็นวงกว้างตลอดเวลา หลบเข้าซุ้มหินหรือว่ายเกาะกระแสน้ำข้างตัวฉลามวาฬเพื่อความปลอดภัย"),
          0.95f, 0.92f, FgPalette::HealthRed },
        { TEXT("Andaman Whale Shark"), TEXT("ฉลามวาฬยักษ์อันดามัน"), TEXT("Rhincodon typus"),
          TEXT("GENTLE LEVIATHAN · SAFE REFUGE"), TEXT("ยักษ์ใหญ่ใจดี · เขตปลอดภัย"), TEXT("880 cm (8.8m)"),
          TEXT("Sunlit Upper Lagoon Water Column"), TEXT("ผิวน้ำตอนบนรับแสงแดดกลางอ่าว"),
          TEXT("Filter-Feeds Plankton & Drifting Krill"), TEXT("กรองกินแพลงก์ตอนและเคยลอยน้ำ"),
          TEXT("Too massive to harm — swim close alongside its flanks for +28% Slipstream speed & predator immunity!"),
          TEXT("ตัวใหญ่เกินกว่าจะกัดได้ — ว่ายเกาะด้านข้างลำตัวจะได้บัฟกระแสน้ำเร็วขึ้น +28% และนักล่าไม่กล้าเข้าใกล้!"),
          0.15f, 0.45f, FgPalette::GoldAccent }
    };

    // Left Column: Sleek Borderless Species Index (matching AAA Hub v4 list style!)
    const int32 ActiveIdx = FMath::Clamp(Mode->GetCodexIndex(), 0, 6);
    const float ListX = Mx + 26.f;
    const float ListW = 272.f;
    const float RowH = 54.f;
    float Ry = My + 96.f;

    for (int32 i = 0; i < 7; ++i)
    {
        const bool bDisc = Mode->IsCodexSpeciesDiscovered(i);
        const bool bSelected = (i == ActiveIdx);
        const FLinearColor RowAccent = bDisc ? Entries[i].Accent : FLinearColor(0.42f, 0.56f, 0.66f, 1.f);
        bool bHover = false;
        const float L = RegisterUiItem(ListX, Ry, ListW, RowH, FName("SelectCodex"), i, bHover);
        const float Glow = bSelected ? 1.f : L;

        DrawRect(FLinearColor(0.74f, 0.90f, 1.f, 0.08f), ListX, Ry + RowH - 1.f, ListW, 1.f);
        if (Glow > 0.02f)
        {
            DrawHGrad(ListX, Ry + 2.f, ListW, RowH - 4.f, RowAccent, bSelected ? 0.28f : 0.18f * L, 0.f);
            DrawRect(FgPalette::WithAlpha(RowAccent, bSelected ? 1.f : 0.78f * L), ListX, Ry + 7.f, 3.5f, RowH - 14.f);
        }

        const FString EntryTitle = bDisc
            ? FgPalette::Loc(bThai, Entries[i].NameEn, Entries[i].NameTh)
            : FgPalette::Loc(bThai, TEXT("???  UNDISCOVERED"), TEXT("???  ยังไม่ค้นพบ"));
        const FString EntrySub = bDisc
            ? FString(Entries[i].SizeStr)
            : FgPalette::Loc(bThai, TEXT("Swim closer to scan"), TEXT("ว่ายเข้าใกล้เพื่อสแกน"));
        const float ShiftX = bSelected ? 14.f : (12.f + 5.f * L);
        const FLinearColor TCol = bSelected ? RowAccent : (bDisc ? FMath::Lerp(FLinearColor(0.86f, 0.92f, 0.97f, 0.90f), FgPalette::TextWhite, L) : FgPalette::TextMuted);
        DrawVecText(EntryTitle, ListX + ShiftX, Ry + 9.f, TCol, 14, FallbackFont, true);
        DrawVecText(EntrySub, ListX + ShiftX, Ry + 30.f, bSelected ? FgPalette::TextWhite : FgPalette::TextMuted, 11, FallbackFont, false);

        // Crisp solid diamond status pip on right edge
        const float PipX = ListX + ListW - 18.f;
        const float PipY = Ry + RowH * 0.5f - 4.f;
        DrawChamferPanel(PipX, PipY, 8.f, 8.f, 2.5f,
            bDisc ? RowAccent : FLinearColor(0.18f, 0.26f, 0.34f, 0.80f),
            bDisc ? FLinearColor(1.f, 1.f, 1.f, 0.55f) : FLinearColor(0.45f, 0.60f, 0.72f, 0.35f), 0.f);
        Ry += RowH;
    }

    // Right Column: National Geographic Marine Field Dossier
    const FCodexEntry& E = Entries[ActiveIdx];
    const bool bActiveDisc = Mode->IsCodexSpeciesDiscovered(ActiveIdx);
    const float DetX = ListX + ListW + 22.f;
    const float DetW = ModalW - (DetX - Mx) - 26.f;
    const float DetY = My + 96.f;
    const float DetH = 382.f;

    if (!bActiveDisc)
    {
        const FLinearColor LockCol(0.46f, 0.66f, 0.78f, 1.f);
        DrawGlassCard(DetX, DetY, DetW, DetH, 10.f, LockCol, 1.f, false);
        DrawVecText(FgPalette::Loc(bThai, TEXT("UNSCANNED MARINE SPECIMEN"), TEXT("สิ่งมีชีวิตที่ยังไม่ได้สแกน")),
            DetX + 24.f, DetY + 18.f, FgPalette::AmberWarn, 11, FallbackFont, true);
        DrawVecText(FgPalette::Loc(bThai, TEXT("CLASSIFIED DOSSIER"), TEXT("ข้อมูลสายพันธุ์ถูกล็อก")),
            DetX + 24.f, DetY + 36.f, FgPalette::TextWhite, 24, FallbackFont, true);
        DrawRect(FgPalette::WithAlpha(LockCol, 0.75f), DetX + 24.f, DetY + 72.f, 64.f, 2.f);
        DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.14f), DetX + 88.f, DetY + 72.f, DetW - 112.f, 1.f);

        // Animated Sonar Scan Reticle
        const float SonarPulse = bReducedMotion ? 0.5f : (0.5f + 0.5f * FMath::Sin(TimeSec * 2.8f));
        const FVector2D SonarC(DetX + DetW * 0.5f, DetY + 162.f);
        DrawRing(SonarC, 46.f + 5.f * SonarPulse, 1.6f, FgPalette::WithAlpha(FgPalette::AquaAccent, 0.30f + 0.25f * SonarPulse));
        DrawRing(SonarC, 29.f, 1.8f, FgPalette::WithAlpha(FgPalette::AquaAccent, 0.72f));
        const FVector2D Qsz = MeasureVecText(TEXT("?"), 32, FallbackFont);
        DrawVecText(TEXT("?"), SonarC.X - Qsz.X * 0.5f, SonarC.Y - Qsz.Y * 0.5f - 1.f, FgPalette::AquaAccent, 32, FallbackFont, true);

        auto DrawClueRow = [&](float Y, const FLinearColor& BarCol, const FString& Text)
        {
            DrawRect(BarCol, DetX + 24.f, Y + 2.f, 3.f, 18.f);
            DrawVecText(Text, DetX + 36.f, Y, BarCol == FgPalette::TextWhite ? FgPalette::TextWhite : BarCol, 12, FallbackFont, true);
        };
        DrawClueRow(DetY + 240.f, FgPalette::TextWhite, FgPalette::Loc(bThai,
            TEXT("HOW TO UNLOCK: Swim within 8m of this species during any dive"),
            TEXT("วิธีปลดล็อก: ว่ายเข้าใกล้สัตว์ชนิดนี้ในระยะ 8 เมตรระหว่างดำน้ำ")));
        DrawClueRow(DetY + 276.f, FgPalette::AquaAccent, FString::Printf(TEXT("%s  %s"),
            FgPalette::Loc(bThai, TEXT("HABITAT CLUE:"), TEXT("เบาะแสถิ่นอาศัย:")),
            FgPalette::Loc(bThai, E.HabitatEn, E.HabitatTh)));
        DrawClueRow(DetY + 312.f, FgPalette::GoldAccent, FgPalette::Loc(bThai,
            TEXT("FIRST DISCOVERY REWARD: +25 PEARLS  +  FULL ECOLOGY GUIDE"),
            TEXT("รางวัลค้นพบครั้งแรก: +25 ไข่มุก  +  ปลดล็อกข้อมูลและเคล็ดลับฉบับเต็ม")));
    }
    else
    {
        DrawGlassCard(DetX, DetY, DetW, DetH, 10.f, E.Accent, 1.f, false);
        DrawVecText(FgPalette::Loc(bThai, E.RoleEn, E.RoleTh), DetX + 24.f, DetY + 14.f, E.Accent, 11, FallbackFont, true);
        DrawVecText(FgPalette::Loc(bThai, E.NameEn, E.NameTh), DetX + 24.f, DetY + 30.f, FgPalette::TextWhite, 25, FallbackFont, true);
        DrawVecText(E.Latin, DetX + 24.f, DetY + 62.f, FgPalette::TextMuted, 13, FallbackFont, false);
        DrawRect(FgPalette::WithAlpha(E.Accent, 0.90f), DetX + 24.f, DetY + 86.f, 68.f, 2.f);
        DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.14f), DetX + 92.f, DetY + 86.f, DetW - 116.f, 1.f);

        float Dy = DetY + 98.f;
        const float HalfBarW = (DetW - 64.f) * 0.5f;
        DrawVisualStatBar(DetX + 24.f, Dy, HalfBarW,
            FgPalette::Loc(bThai, TEXT("THREAT LEVEL"), TEXT("ระดับความอันตราย")),
            FString::Printf(TEXT("%d%%"), FMath::RoundToInt(E.DangerFrac * 100.f)),
            E.DangerFrac, -1, FgPalette::HealthRed, FallbackFont);
        DrawVisualStatBar(DetX + 40.f + HalfBarW, Dy, HalfBarW,
            FgPalette::Loc(bThai, TEXT("CRUISE SPEED"), TEXT("ความเร็วในการว่าย")),
            FString::Printf(TEXT("%d%%"), FMath::RoundToInt(E.SpeedFrac * 100.f)),
            E.SpeedFrac, -1, FgPalette::AquaAccent, FallbackFont);
        Dy += 48.f;

        auto DrawMeta = [&](const TCHAR* KeyEn, const TCHAR* KeyTh, const FString& Val, const FLinearColor& ValCol)
        {
            DrawVecText(FgPalette::Loc(bThai, KeyEn, KeyTh), DetX + 24.f, Dy, FgPalette::TextMuted, 11, FallbackFont, true);
            DrawVecText(Val, DetX + 112.f, Dy - 1.f, ValCol, 13, FallbackFont, true);
            Dy += 26.f;
        };
        DrawMeta(TEXT("LENGTH"), TEXT("ขนาดลำตัว"), FString(E.SizeStr), FgPalette::GoldAccent);
        DrawMeta(TEXT("HABITAT"), TEXT("ถิ่นอาศัย"), FgPalette::Loc(bThai, E.HabitatEn, E.HabitatTh), FgPalette::TextWhite);
        DrawMeta(TEXT("DIET"), TEXT("อาหารหลัก"), FgPalette::Loc(bThai, E.DietEn, E.DietTh), FgPalette::TextWhite);
        Dy += 12.f;

        // Tinted left-stripe Survival & Ecology Note (zero heavy nested box!)
        const float NoteH = 98.f;
        DrawHGrad(DetX + 24.f, Dy, DetW - 48.f, NoteH, E.Accent, 0.14f, 0.02f);
        DrawRect(FgPalette::WithAlpha(E.Accent, 0.95f), DetX + 24.f, Dy, 3.5f, NoteH);
        DrawVecText(FgPalette::Loc(bThai, TEXT("SURVIVAL & ECOLOGY NOTE"), TEXT("เคล็ดลับการเอาตัวรอด")),
            DetX + 38.f, Dy + 10.f, E.Accent, 11, FallbackFont, true);

        const FString TipFull = FgPalette::Loc(bThai, E.TipEn, E.TipTh);
        const float MaxTipW = DetW - 76.f;
        int32 SplitAt = INDEX_NONE;
        if (MeasureVecText(TipFull, 13, FallbackFont).X > MaxTipW)
        {
            SplitAt = TipFull.Find(TEXT(" "), ESearchCase::IgnoreCase, ESearchDir::FromStart, TipFull.Len() / 2 - 4);
            if (SplitAt == INDEX_NONE)
                SplitAt = TipFull.Len() / 2;
        }
        if (SplitAt != INDEX_NONE)
        {
            DrawVecText(TipFull.Left(SplitAt).TrimEnd(), DetX + 38.f, Dy + 34.f, FgPalette::TextWhite, 13, FallbackFont, false);
            DrawVecText(TipFull.Mid(SplitAt).TrimStart(), DetX + 38.f, Dy + 56.f, FgPalette::TextWhite, 13, FallbackFont, false);
        }
        else
        {
            DrawVecText(TipFull, DetX + 38.f, Dy + 40.f, FgPalette::TextWhite, 13, FallbackFont, false);
        }
    }

    // Bottom Quiet Chamfered Glass Back Chip
    {
        const float Bw = 218.f, Bh = 38.f;
        const float Bx = Mx + ModalW - Bw - 26.f;
        const float By = My + ModalH - 54.f;
        bool bHover = false;
        const float L = RegisterUiItem(Bx, By, Bw, Bh, FName("BackToHome"), 0, bHover);
        DrawChamferPanel(Bx, By, Bw, Bh, 7.f,
            FLinearColor(FMath::Lerp(0.010f, 0.04f, L), FMath::Lerp(0.032f, 0.16f, L), FMath::Lerp(0.044f, 0.11f, L), 0.72f + 0.22f * L),
            FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.45f, 0.78f, 0.62f, 0.55f), FgPalette::MorayEmerald, L), 1.f), 0.05f);
        const FString BackLbl = FgPalette::Loc(bThai, TEXT("<  BACK TO SANCTUARY"), TEXT("<  กลับหน้าหลัก"));
        const FVector2D Bsz = MeasureVecText(BackLbl, 13, FallbackFont);
        DrawVecText(BackLbl, Bx + (Bw - Bsz.X) * 0.5f, By + (Bh - Bsz.Y) * 0.5f - 1.f,
            FMath::Lerp(FLinearColor(0.84f, 0.95f, 0.90f, 0.94f), FgPalette::TextWhite, L), 13, FallbackFont, true);
    }
}

void ANurseryHUD::DrawEvolutionModal(ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;
    Buttons.Reset();
    Sliders.Reset();
    bHubStyledFocus = true;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();
    const FLinearColor Navy(0.002f, 0.010f, 0.022f, 1.f);

    DrawRect(FLinearColor(0.002f, 0.009f, 0.020f, 0.85f), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 96.f, Navy, 0.55f, 0.f);
    DrawVGrad(0.f, H - 96.f, W, 96.f, Navy, 0.f, 0.55f);

    const float ModalW = FMath::Min(918.f, W - 36.f);
    const float ModalH = 656.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawGlassCard(Mx, My, ModalW, ModalH, 12.f, FgPalette::GoldAccent, 1.f, false);
    DrawVGrad(Mx + 2.f, My + 3.f, ModalW - 4.f, 76.f, FgPalette::GoldAccent, 0.11f, 0.f);

    // Editorial Header + Top-Right Value-Over-Label Pearl Vault
    DrawVecText(FgPalette::Loc(bThai, TEXT("BIOLOGY UPGRADE CHAMBER"), TEXT("ห้องทดลองวิวัฒนาการ")),
        Mx + 28.f, My + 12.f, FgPalette::GoldAccent, 10, FallbackFont, true);
    DrawVecText(FgPalette::Loc(bThai, TEXT("EVOLUTION LAB & MUTATIONS"), TEXT("ศูนย์วิวัฒนาการ & ชุดกลายพันธุ์")),
        Mx + 28.f, My + 25.f, FgPalette::TextWhite, 22, FallbackFont, true);
    const FString Sub = Mode->GetDefeatedBossCount() > 0
        ? FgPalette::Loc(bThai,
            TEXT("Apex Hunter Discount (-25% Mutations) Active  ·  4 Upgrade Trees + 3 Live Shader Sets"),
            TEXT("ส่วนลดนักล่าบอส (-25% ชุดกลายพันธุ์) เปิดใช้แล้ว  ·  4 สายพลัง + ชุดกลายพันธุ์ 3 แบบ"))
        : FgPalette::Loc(bThai,
            TEXT("Evolve 4 biology trees & unlock live GPU Mutation Sets (Slay any Apex Boss for -25%)"),
            TEXT("อัปเกรด 4 สายพลังและปลดล็อกชุดกลายพันธุ์เปลี่ยนสีสด (พิชิตบอสลดราคา 25%)"));
    DrawVecText(Sub, Mx + 28.f, My + 53.f, Mode->GetDefeatedBossCount() > 0 ? FgPalette::MorayEmerald : FgPalette::TextMuted, 11, FallbackFont, false);

    {
        const float Rx = Mx + ModalW - 28.f;
        const FString PVal = FString::FromInt(Mode->GetPearls());
        const FString PLab = FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก"));
        const FVector2D Vsz = MeasureVecText(PVal, 24, FallbackFont);
        const FVector2D Lsz = MeasureVecText(PLab, 10, FallbackFont);
        DrawVecText(PVal, Rx - Vsz.X, My + 12.f, FgPalette::GoldAccent, 24, FallbackFont, true);
        DrawVecText(PLab, Rx - Lsz.X, My + 46.f, FgPalette::TextMuted, 10, FallbackFont, true);
        DrawArcSegment(FVector2D(Rx - Vsz.X - 12.f, My + 12.f + Vsz.Y * 0.5f + 1.f), 0.f, 6.f, 0.f, 360.f,
            FgPalette::GoldAccent, FLinearColor(0.95f, 0.45f, 0.08f, 1.f));
    }

    // Sleek Underlined Species Tabs
    const int32 TabIdx = FMath::Clamp(Mode->GetEvolutionSpeciesTab(), 0, 2);
    const EPlayerSpecies SelectedSp = static_cast<EPlayerSpecies>(TabIdx);
    const float TabY = My + 74.f;
    const float TabH = 34.f;
    const float TabW = (ModalW - 56.f) / 3.f;
    const TCHAR* SpNamesEn[3] = { TEXT("CORAL HIND"), TEXT("CLOWNFISH"), TEXT("GIANT MORAY") };
    const TCHAR* SpNamesTh[3] = { TEXT("ปลากะรังแดงจุดฟ้า"), TEXT("ปลาการ์ตูนส้มขาว"), TEXT("ปลาไหลมอเรย์ยักษ์") };
    const FLinearColor SpCols[3] = { FgPalette::GoldAccent, FgPalette::AquaAccent, FgPalette::MorayEmerald };
    DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.14f), Mx + 28.f, TabY + TabH, ModalW - 56.f, 1.f);
    for (int32 s = 0; s < 3; ++s)
    {
        const float Tx = Mx + 28.f + s * TabW;
        const bool bAct = (TabIdx == s);
        bool bHover = false;
        const float L = RegisterUiItem(Tx, TabY, TabW, TabH, FName("SelectEvoSpecies"), s, bHover);
        if (bAct || L > 0.02f)
        {
            DrawVGrad(Tx, TabY + 2.f, TabW, TabH - 2.f, SpCols[s], 0.f, bAct ? 0.22f : 0.12f * L);
            DrawRect(FgPalette::WithAlpha(SpCols[s], bAct ? 0.98f : 0.72f * L), Tx + 8.f, TabY + TabH - 2.f, TabW - 16.f, bAct ? 3.f : 2.f);
        }
        const FString SpLbl = FgPalette::Loc(bThai, SpNamesEn[s], SpNamesTh[s]);
        const FVector2D Nsz = MeasureVecText(SpLbl, 14, FallbackFont);
        DrawVecText(SpLbl, Tx + (TabW - Nsz.X) * 0.5f, TabY + (TabH - Nsz.Y) * 0.5f - 1.f,
            bAct ? FgPalette::TextWhite : FMath::Lerp(FLinearColor(0.72f, 0.82f, 0.88f, 0.82f), FgPalette::TextWhite, L), 14, FallbackFont, true);
    }

    // 4 Borderless Frosted Biology Upgrade Trees (Vitality, Jaw, Fins, Gills)
    struct FEvoRowDef
    {
        EEvolutionStat Stat;
        const TCHAR* NameEn;
        const TCHAR* NameTh;
        const TCHAR* DescEn;
        const TCHAR* DescTh;
        int32 PctPerTier;
        FLinearColor Accent;
    };
    static const FEvoRowDef Rows[4] = {
        { EEvolutionStat::Vitality, TEXT("VITALITY SCALES"), TEXT("เกราะเกล็ดเพิ่มเลือด"),
          TEXT("+8% Max Health per tier"), TEXT("เพิ่มเลือดสูงสุด +8% ต่อขั้น"), 8, FgPalette::HealthRed },
        { EEvolutionStat::Jaw, TEXT("APEX JAWS"), TEXT("กรามนักล่าเพิ่มพลังกัด"),
          TEXT("+7% Bite Damage per tier"), TEXT("เพิ่มพลังกัด +7% ต่อขั้น"), 7, FgPalette::AmberWarn },
        { EEvolutionStat::Fins, TEXT("HYDRO FINS"), TEXT("ครีบไฮโดรเพิ่มความเร็ว"),
          TEXT("+4% Swim & Sprint Speed per tier"), TEXT("เพิ่มความเร็วว่ายและพุ่ง +4% ต่อขั้น"), 4, FgPalette::FoodGreen },
        { EEvolutionStat::Gills, TEXT("OXYGEN GILLS"), TEXT("เหงือกพลังสูงฟื้นสตามินา"),
          TEXT("+12% Stamina Recovery per tier"), TEXT("เพิ่มอัตราฟื้นสตามินา +12% ต่อขั้น"), 12, FgPalette::AquaAccent }
    };

    float RowY = TabY + TabH + 10.f;
    const float RowX = Mx + 28.f;
    const float RowW = ModalW - 56.f;
    const float RowH = 60.f;
    for (int32 r = 0; r < 4; ++r)
    {
        const FEvoRowDef& Def = Rows[r];
        const int32 CurLvl = Mode->GetEvolutionLevel(SelectedSp, Def.Stat);
        const bool bMax = CurLvl >= NurseryRules::MaxEvolutionTier;
        const int32 Cost = NurseryRules::EvolutionCostForTier(CurLvl);
        const bool bCanBuy = Mode->CanPurchaseEvolution(SelectedSp, Def.Stat);

        DrawHGrad(RowX, RowY + 2.f, RowW, RowH - 4.f, bMax ? FgPalette::MorayEmerald : Def.Accent, 0.11f, 0.01f);
        DrawRect(FgPalette::WithAlpha(bMax ? FgPalette::MorayEmerald : Def.Accent, 0.92f), RowX, RowY + 8.f, 3.5f, RowH - 16.f);
        DrawRect(FLinearColor(0.74f, 0.90f, 1.f, 0.08f), RowX, RowY + RowH - 1.f, RowW, 1.f);

        DrawVecText(FgPalette::Loc(bThai, Def.NameEn, Def.NameTh), RowX + 16.f, RowY + 9.f, Def.Accent, 14, FallbackFont, true);
        const FString BonusLine = FString::Printf(TEXT("%s  ·  %s +%d%%"),
            FgPalette::Loc(bThai, Def.DescEn, Def.DescTh),
            FgPalette::Loc(bThai, TEXT("NOW"), TEXT("ปัจจุบัน")), CurLvl * Def.PctPerTier);
        DrawVecText(BonusLine, RowX + 16.f, RowY + 32.f, FgPalette::TextWhite, 11, FallbackFont, false);

        // Center: 5 Glowing Chamfered Energy Cells
        const float PipStartX = RowX + 398.f;
        const float PipY = RowY + 17.f;
        for (int32 p = 0; p < NurseryRules::MaxEvolutionTier; ++p)
        {
            const bool bFilled = p < CurLvl;
            DrawChamferPanel(PipStartX + p * 36.f, PipY, 28.f, 13.f, 3.f,
                bFilled ? Def.Accent : FLinearColor(0.06f, 0.12f, 0.18f, 0.85f),
                bFilled ? FLinearColor(1.f, 1.f, 1.f, 0.65f) : FgPalette::WithAlpha(Def.Accent, 0.30f),
                bFilled ? 0.16f : 0.f);
        }
        DrawVecText(FString::Printf(TEXT("TIER %d / %d"), CurLvl, NurseryRules::MaxEvolutionTier),
            PipStartX, RowY + 37.f, FgPalette::TextMuted, 10, FallbackFont, true);

        // Right: Luminous Upgrade CTA or Max Badge
        const float BuyW = 212.f;
        const float BuyX = RowX + RowW - BuyW - 6.f;
        if (bMax)
        {
            DrawChamferPanel(BuyX, RowY + 10.f, BuyW, 40.f, 7.f,
                FLinearColor(0.04f, 0.22f, 0.14f, 0.90f), FgPalette::MorayEmerald, 0.06f);
            const FString MaxStr = FgPalette::Loc(bThai, TEXT("MAX EVOLVED"), TEXT("อัปเกรดสูงสุดแล้ว"));
            const FVector2D Msz = MeasureVecText(MaxStr, 13, FallbackFont);
            DrawVecText(MaxStr, BuyX + (BuyW - Msz.X) * 0.5f, RowY + 21.f, FgPalette::MorayEmerald, 13, FallbackFont, true);
        }
        else if (bCanBuy)
        {
            const FString BuyTitle = FgPalette::Loc(bThai, TEXT("EVOLVE"), TEXT("อัปเกรด"));
            const FString BuySub = FString::Printf(TEXT("%d %s"), Cost, FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก")));
            DrawHeroCtaButton(BuyX, RowY + 10.f, BuyW, 40.f, BuyTitle, BuySub,
                FName("BuyEvolution"), r,
                FLinearColor(0.95f, 0.76f, 0.20f, 0.95f), FLinearColor(0.20f, 0.88f, 0.94f, 0.98f),
                FallbackFont, 1.f, false, bReducedMotion);
        }
        else
        {
            bool bHover = false;
            const float L = RegisterUiItem(BuyX, RowY + 10.f, BuyW, 40.f, FName("BuyEvolution"), r, bHover);
            DrawChamferPanel(BuyX, RowY + 10.f, BuyW, 40.f, 7.f,
                FLinearColor(0.02f, 0.04f, 0.06f, 0.70f + 0.15f * L), FLinearColor(0.45f, 0.56f, 0.66f, 0.35f), 0.02f);
            const FString NeedStr = FString::Printf(TEXT("%s · %d"), FgPalette::Loc(bThai, TEXT("NEED"), TEXT("ต้องใช้")), Cost);
            const FVector2D Nsz = MeasureVecText(NeedStr, 12, FallbackFont);
            DrawVecText(NeedStr, BuyX + (BuyW - Nsz.X) * 0.5f, RowY + 22.f, FgPalette::TextMuted, 12, FallbackFont, true);
        }

        RowY += RowH + 4.f;
    }

    // #148 EVOLUTION MUTATION SETS (3 Showcase Translucent Glass Cards!)
    RowY += 10.f;
    DrawRect(FgPalette::AquaAccent, RowX, RowY + 5.f, 14.f, 2.f);
    DrawVecText(FgPalette::Loc(bThai, TEXT("EVOLUTION MUTATION SETS  ·  LIVE COSMETIC SHADER + PERK"),
        TEXT("ชุดกลายพันธุ์วิวัฒนาการ  ·  เปลี่ยนเฉดเดอร์สีสด + โบนัสพิเศษ")),
        RowX + 20.f, RowY, FgPalette::AquaAccent, 11, FallbackFont, true);

    const EEvolutionMutation EquippedMut = Mode->GetEquippedMutation(SelectedSp);
    if (EquippedMut != EEvolutionMutation::None)
    {
        const float Rx = RowX + RowW - 168.f;
        bool bHover = false;
        const float L = RegisterUiItem(Rx, RowY - 5.f, 168.f, 24.f, FName("UnequipMutation"), 0, bHover);
        DrawChamferPanel(Rx, RowY - 5.f, 168.f, 24.f, 5.f,
            FLinearColor(0.015f, 0.036f, 0.056f, 0.70f + 0.20f * L),
            FgPalette::WithAlpha(FMath::Lerp(FgPalette::RimLight, FgPalette::TextWhite, L), 0.72f), 0.04f);
        const FString RstLbl = FgPalette::Loc(bThai, TEXT("RESET NATURAL"), TEXT("กลับเป็นสีธรรมชาติ"));
        const FVector2D Rsz = MeasureVecText(RstLbl, 10, FallbackFont);
        DrawVecText(RstLbl, Rx + (168.f - Rsz.X) * 0.5f, RowY + 1.f, FgPalette::TextWhite, 10, FallbackFont, true);
    }

    struct FMutCardDef
    {
        EEvolutionMutation Mut;
        const TCHAR* NameEn;
        const TCHAR* NameTh;
        const TCHAR* CosmeticEn;
        const TCHAR* CosmeticTh;
        const TCHAR* PerkEn;
        const TCHAR* PerkTh;
        FLinearColor Accent;
    };
    static const FMutCardDef MutDefs[3] = {
        { EEvolutionMutation::BioLuminous, TEXT("BIO-LUMINOUS"), TEXT("เรืองแสงชีวภาพ"),
          TEXT("Electric cyan veins + Dive Headlamp"), TEXT("ลายเส้นไฟฟ้าเรืองแสง + ไฟฉายใต้น้ำ"),
          TEXT("+12% Bite · -25% Skill CD · Shock Recoil"), TEXT("กัดแรง +12% · สกิลไว 25% · ช็อตกระเด็น"),
          FgPalette::AquaAccent },
        { EEvolutionMutation::ArmoredBone, TEXT("ARMORED BONE"), TEXT("เกราะกระดูกปะการัง"),
          TEXT("Calcified ivory-gold dermal plating"), TEXT("เกล็ดเกราะกระดูกสีทอง-งาช้าง"),
          TEXT("+15% Max HP · -28% Incoming Damage"), TEXT("เลือดสูงสุด +15% · ลดดาเมจที่โดน 28%"),
          FgPalette::GoldAccent },
        { EEvolutionMutation::AbyssShadow, TEXT("ABYSS SHADOW"), TEXT("เงามืดหุบเหว"),
          TEXT("Obsidian scales + crimson-violet aura"), TEXT("เกล็ดนิลมืด + ออร่าม่วงแดงเรืองแสง"),
          TEXT("+14% Speed · +8% Kill Heal · Stealth"), TEXT("ว่ายเร็ว +14% · ฆ่าดูดเลือด 8% · พรางตัว"),
          FLinearColor(0.78f, 0.34f, 1.0f, 1.f) }
    };

    const float MutY = RowY + 24.f;
    const float MutCardW = (RowW - 24.f) / 3.f;
    const float MutCardH = 152.f;
    for (int32 m = 0; m < 3; ++m)
    {
        const FMutCardDef& MD = MutDefs[m];
        const float Cx = RowX + m * (MutCardW + 12.f);
        const bool bUnlocked = Mode->IsMutationUnlocked(SelectedSp, MD.Mut);
        const bool bEquipped = EquippedMut == MD.Mut;
        const int32 Cost = Mode->GetMutationCost(MD.Mut);
        const bool bCanAfford = Mode->GetPearls() >= Cost;

        DrawGlassCard(Cx, MutY, MutCardW, MutCardH, 9.f, bEquipped ? FgPalette::MorayEmerald : MD.Accent, 1.f, bEquipped);

        DrawVecText(FgPalette::Loc(bThai, MD.NameEn, MD.NameTh), Cx + 14.f, MutY + 12.f, MD.Accent, 15, FallbackFont, true);
        const FString CosStr = FgPalette::Loc(bThai, MD.CosmeticEn, MD.CosmeticTh);
        const FString PrkStr = FgPalette::Loc(bThai, MD.PerkEn, MD.PerkTh);
        int32 CosPx = 11;
        while (CosPx > 9 && MeasureVecText(CosStr, CosPx, FallbackFont).X > (MutCardW - 28.f)) --CosPx;
        int32 PrkPx = 11;
        while (PrkPx > 9 && MeasureVecText(PrkStr, PrkPx, FallbackFont).X > (MutCardW - 28.f)) --PrkPx;
        DrawVecText(CosStr, Cx + 14.f, MutY + 38.f, FgPalette::TextWhite, CosPx, FallbackFont, false);
        DrawVecText(PrkStr, Cx + 14.f, MutY + 60.f, FgPalette::GoldAccent, PrkPx, FallbackFont, true);

        const float BtnY = MutY + MutCardH - 48.f;
        if (bEquipped)
        {
            DrawChamferPanel(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f, 7.f,
                FLinearColor(0.04f, 0.24f, 0.15f, 0.92f), FgPalette::MorayEmerald, 0.06f);
            const FString EqStr = FgPalette::Loc(bThai, TEXT("EQUIPPED  [ACTIVE]"), TEXT("สวมใส่อยู่  [ใช้งาน]"));
            const FVector2D Esz = MeasureVecText(EqStr, 12, FallbackFont);
            DrawVecText(EqStr, Cx + (MutCardW - Esz.X) * 0.5f, BtnY + 10.f, FgPalette::MorayEmerald, 12, FallbackFont, true);
        }
        else if (bUnlocked)
        {
            DrawHeroCtaButton(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f,
                FgPalette::Loc(bThai, TEXT("EQUIP MUTATION"), TEXT("สวมใส่ชุดนี้")), TEXT(""),
                FName("SelectMutation"), static_cast<int32>(MD.Mut),
                MD.Accent, FgPalette::TextWhite, FallbackFont, 1.f, false, bReducedMotion);
        }
        else if (bCanAfford)
        {
            const FString UnlTitle = FgPalette::Loc(bThai, TEXT("UNLOCK"), TEXT("ปลดล็อก"));
            const FString UnlSub = FString::Printf(TEXT("%d %s"), Cost, FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก")));
            DrawHeroCtaButton(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f, UnlTitle, UnlSub,
                FName("SelectMutation"), static_cast<int32>(MD.Mut),
                MD.Accent, FgPalette::GoldAccent, FallbackFont, 1.f, false, bReducedMotion);
        }
        else
        {
            bool bHover = false;
            const float L = RegisterUiItem(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f, FName("SelectMutation"), static_cast<int32>(MD.Mut), bHover);
            DrawChamferPanel(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f, 7.f,
                FLinearColor(0.02f, 0.04f, 0.06f, 0.72f + 0.14f * L), FLinearColor(0.45f, 0.56f, 0.66f, 0.35f), 0.02f);
            const FString NeedStr = FString::Printf(TEXT("%s · %d %s"),
                FgPalette::Loc(bThai, TEXT("UNLOCK"), TEXT("ปลดล็อก")), Cost, FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก")));
            const FVector2D Nsz = MeasureVecText(NeedStr, 11, FallbackFont);
            DrawVecText(NeedStr, Cx + (MutCardW - Nsz.X) * 0.5f, BtnY + 11.f, FgPalette::TextMuted, 11, FallbackFont, true);
        }
    }

    // Bottom Navigation: Quiet Glass Back + Luminous Prep CTA
    const float FootY = My + ModalH - 54.f;
    {
        const float Bw = 224.f, Bh = 38.f;
        bool bHover = false;
        const float L = RegisterUiItem(RowX, FootY, Bw, Bh, FName("BackToHome"), 0, bHover);
        DrawChamferPanel(RowX, FootY, Bw, Bh, 7.f,
            FLinearColor(FMath::Lerp(0.010f, 0.04f, L), FMath::Lerp(0.028f, 0.14f, L), FMath::Lerp(0.048f, 0.18f, L), 0.72f + 0.22f * L),
            FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.50f, 0.76f, 0.90f, 0.40f), FgPalette::AquaAccent, L), 1.f), 0.04f);
        const FString BackLbl = FgPalette::Loc(bThai, TEXT("<  BACK TO SANCTUARY"), TEXT("<  กลับหน้าหลัก"));
        const FVector2D Bsz = MeasureVecText(BackLbl, 13, FallbackFont);
        DrawVecText(BackLbl, RowX + (Bw - Bsz.X) * 0.5f, FootY + (Bh - Bsz.Y) * 0.5f - 1.f,
            FMath::Lerp(FLinearColor(0.84f, 0.92f, 0.96f, 0.92f), FgPalette::TextWhite, L), 13, FallbackFont, true);
    }
    DrawHeroCtaButton(RowX + RowW - 236.f, FootY, 236.f, 38.f,
        FgPalette::Loc(bThai, TEXT("FISH & REEF PREP  >"), TEXT("ไปเตรียมตัวลงน้ำ  >")), TEXT(""),
        FName("OpenLoadout"), 0,
        FLinearColor(0.14f, 0.82f, 0.90f, 0.96f), FLinearColor(1.00f, 0.80f, 0.24f, 0.98f),
        FallbackFont, 1.f, false, bReducedMotion);
}

void ANurseryHUD::DrawDiveReportModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;
    Buttons.Reset();
    Sliders.Reset();
    bHubStyledFocus = true;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();
    const FDiveReportSummary& R = Mode->GetLastDiveReport();
    const FLinearColor Navy(0.002f, 0.010f, 0.022f, 1.f);

    DrawRect(FLinearColor(0.002f, 0.009f, 0.020f, 0.86f), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 110.f, Navy, 0.55f, 0.f);
    DrawVGrad(0.f, H - 110.f, W, 110.f, Navy, 0.f, 0.55f);

    const float ModalW = FMath::Min(844.f, W - 40.f);
    const float ModalH = 544.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    const FLinearColor HeadAccent = R.bVictory ? FgPalette::GoldAccent : (R.bDied ? FgPalette::HealthRed : FgPalette::AquaAccent);
    DrawGlassCard(Mx, My, ModalW, ModalH, 12.f, HeadAccent, 1.f, true);
    DrawVGrad(Mx + 2.f, My + 3.f, ModalW - 4.f, 92.f, HeadAccent, 0.16f, 0.f);

    // Editorial Debrief Header
    const FString Eyebrow = FgPalette::Loc(bThai, TEXT("POST-DIVE DEBRIEF"), TEXT("สรุปภารกิจใต้น้ำ"));
    const FVector2D Ebsz = MeasureVecText(Eyebrow, 10, FallbackFont);
    DrawVecText(Eyebrow, Mx + (ModalW - Ebsz.X) * 0.5f, My + 12.f, HeadAccent, 10, FallbackFont, true);

    const FString Header = R.bVictory
        ? FgPalette::Loc(bThai, TEXT("APEX VICTORY!"), TEXT("พิชิตน่านน้ำสำเร็จ!"))
        : (R.bDied
            ? FgPalette::Loc(bThai, TEXT("DEVOURED IN THE REEF"), TEXT("สิ้นชีพในแนวปะการัง"))
            : FgPalette::Loc(bThai, TEXT("RETURNED TO SANCTUARY"), TEXT("กลับสู่หน้าหลักอย่างปลอดภัย")));
    const FVector2D Hsz = MeasureVecText(Header, 25, FallbackFont);
    DrawVecText(Header, Mx + (ModalW - Hsz.X) * 0.5f, My + 23.f, FgPalette::TextWhite, 25, FallbackFont, true);

    const TCHAR* SpStr = R.Species == EPlayerSpecies::Clownfish ? FgPalette::Loc(bThai, TEXT("Clownfish"), TEXT("ปลาการ์ตูน"))
        : (R.Species == EPlayerSpecies::MorayEel ? FgPalette::Loc(bThai, TEXT("Giant Moray"), TEXT("มอเรย์ยักษ์"))
                                                 : FgPalette::Loc(bThai, TEXT("Coral Hind"), TEXT("ปลากะรัง")));
    const FString MapStr = ANurseryPreviewMode::GetMapDisplayName(R.Map, bThai);
    const FString SubStr = FString::Printf(TEXT("%s  ·  %s  ·  %s %d"),
        SpStr, *MapStr, FgPalette::Loc(bThai, TEXT("Total Dives:"), TEXT("ดำน้ำสะสม:")), Mode->GetTotalDivesCompleted());
    const FVector2D Ssz = MeasureVecText(SubStr, 12, FallbackFont);
    DrawVecText(SubStr, Mx + (ModalW - Ssz.X) * 0.5f, My + 61.f, FgPalette::TextMuted, 12, FallbackFont, false);
    DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.14f), Mx + 26.f, My + 84.f, ModalW - 52.f, 1.f);

    // Left Column: 2x3 Editorial Glass Metric Tiles
    const float ColGap = 20.f;
    const float LeftX = Mx + 26.f;
    const float LeftW = 384.f;
    const float TopY = My + 98.f;
    const float TileW = (LeftW - 12.f) * 0.5f;
    const float TileH = 108.f;

    const int32 DurSec = FMath::FloorToInt(R.DurationSeconds);
    const FString MetricLabelsEn[6] = { TEXT("DIVE TIME"), TEXT("PREY HUNTED"), TEXT("PEAK STAGE"), TEXT("MAX COMBO"), TEXT("FRENZIES"), TEXT("DISCOVERIES") };
    const FString MetricLabelsTh[6] = { TEXT("เวลาดำน้ำ"), TEXT("ล่าเหยื่อ"), TEXT("ขั้นสูงสุด"), TEXT("คอมโบสูงสุด"), TEXT("โหมดคลั่ง"), TEXT("ค้นพบใหม่") };
    const FString MetricVals[6] = {
        FString::Printf(TEXT("%02d:%02d"), DurSec / 60, DurSec % 60),
        FString::FromInt(R.Kills),
        FString::Printf(TEXT("STAGE %d"), R.MaxStage),
        FString::Printf(TEXT("x%d"), R.MaxCombo),
        FString::FromInt(R.FrenzyCount),
        FString::Printf(TEXT("+%d"), R.NewDiscoveries)
    };
    const FLinearColor MetricCols[6] = {
        FgPalette::AquaAccent, FgPalette::FoodGreen, FgPalette::GoldAccent,
        FgPalette::AmberWarn, FgPalette::HealthRed, FgPalette::MorayEmerald
    };

    for (int32 m = 0; m < 6; ++m)
    {
        const float Tx = LeftX + (m % 2) * (TileW + 12.f);
        const float Ty = TopY + (m / 2) * (TileH + 12.f);
        DrawGlassCard(Tx, Ty, TileW, TileH, 8.f, MetricCols[m], 1.f, false);
        DrawVecText(bThai ? MetricLabelsTh[m] : MetricLabelsEn[m], Tx + 16.f, Ty + 16.f, FgPalette::TextMuted, 11, FallbackFont, true);
        DrawVecText(MetricVals[m], Tx + 16.f, Ty + 44.f, MetricCols[m], 28, FallbackFont, true);
    }

    // Right Column: Translucent Glass Pearl Earnings Ledger
    const float RightX = LeftX + LeftW + ColGap;
    const float RightW = ModalW - (RightX - Mx) - 26.f;
    const float LedgerH = 348.f;
    DrawGlassCard(RightX, TopY, RightW, LedgerH, 10.f, FgPalette::GoldAccent, 1.f, false);
    DrawVecText(FgPalette::Loc(bThai, TEXT("REWARD LEDGER"), TEXT("รายการรางวัล")),
        RightX + 20.f, TopY + 12.f, FgPalette::TextMuted, 10, FallbackFont, true);
    DrawVecText(FgPalette::Loc(bThai, TEXT("PEARLS EARNED THIS DIVE"), TEXT("ไข่มุกที่ได้รับจากรอบนี้")),
        RightX + 20.f, TopY + 26.f, FgPalette::GoldAccent, 15, FallbackFont, true);
    DrawRect(FLinearColor(1.f, 0.84f, 0.28f, 0.25f), RightX + 20.f, TopY + 50.f, RightW - 40.f, 1.f);

    auto DrawLedgerRow = [&](float Y, const FString& Label, int32 Val, const FLinearColor& ValCol)
    {
        DrawVecText(Label, RightX + 20.f, Y, FgPalette::TextWhite, 12, FallbackFont, false);
        const FString VStr = FString::Printf(TEXT("+%d"), Val);
        const FVector2D Vsz = MeasureVecText(VStr, 13, FallbackFont);
        DrawVecText(VStr, RightX + RightW - 20.f - Vsz.X, Y, ValCol, 13, FallbackFont, true);
    };

    float Ly = TopY + 58.f;
    DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Hunting & Kills"), TEXT("การล่าเหยื่อ")), R.HuntPearls, FgPalette::FoodGreen); Ly += 23.f;
    DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Growth & Stage Bonus"), TEXT("การเติบโต & ชัยชนะ")), R.GrowthPearls, FgPalette::AquaAccent); Ly += 23.f;
    DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Combo & Frenzy Bonus"), TEXT("โบนัสคอมโบ & คลั่ง")), R.ComboPearls, FgPalette::AmberWarn); Ly += 23.f;
    DrawLedgerRow(Ly, bThai ? FString::Printf(TEXT("ภารกิจ (%d/3)"), R.ContractsCompleted) : FString::Printf(TEXT("Contracts (%d/3)"), R.ContractsCompleted), R.ContractPearls, FgPalette::GoldAccent); Ly += 23.f;
    DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Codex Discoveries"), TEXT("สแกนสัตว์ทะเลใหม่")), R.DiscoveryPearls, FgPalette::MorayEmerald); Ly += 23.f;
    if (R.BountyPearls > 0)
    {
        DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Apex Bounty Boss Slain!"), TEXT("สังหารบอสค่าหัว Apex!")), R.BountyPearls, FgPalette::HealthRed); Ly += 23.f;
    }
    if (R.NightBonusPearls > 0)
    {
        DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Biolum Night Bonus (+25%)"), TEXT("โบนัสดำกลางคืน (+25%)")), R.NightBonusPearls, FgPalette::AquaAccent); Ly += 23.f;
    }
    if (R.TutorialPearls > 0)
    {
        DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("First-Dive Training"), TEXT("โบนัสฝึกดำน้ำครั้งแรก")), R.TutorialPearls, FgPalette::GoldAccent);
    }

    // Highlighted Total Payout Strip
    const float TotY = TopY + 250.f;
    DrawHGrad(RightX + 16.f, TotY, RightW - 32.f, 48.f, FgPalette::GoldAccent, 0.16f, 0.04f);
    DrawRect(FgPalette::GoldAccent, RightX + 16.f, TotY, 3.5f, 48.f);
    DrawVecText(FgPalette::Loc(bThai, TEXT("TOTAL EARNED"), TEXT("ได้รับทั้งหมด")), RightX + 28.f, TotY + 14.f, FgPalette::TextWhite, 15, FallbackFont, true);
    const FString TotStr = FString::Printf(TEXT("+%d"), R.TotalPearls);
    const FVector2D Totsz = MeasureVecText(TotStr, 24, FallbackFont);
    DrawVecText(TotStr, RightX + RightW - 22.f - Totsz.X, TotY + 9.f, FgPalette::GoldAccent, 24, FallbackFont, true);
    DrawArcSegment(FVector2D(RightX + RightW - 34.f - Totsz.X, TotY + 24.f), 0.f, 6.f, 0.f, 360.f,
        FgPalette::GoldAccent, FLinearColor(0.95f, 0.45f, 0.08f, 1.f));

    const FString VaultStr = FString::Printf(TEXT("%s: %d %s"),
        FgPalette::Loc(bThai, TEXT("PEARL VAULT BALANCE"), TEXT("ไข่มุกสะสมในคลัง")),
        Mode->GetPearls(), FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก")));
    DrawVecText(VaultStr, RightX + 20.f, TopY + 312.f, FgPalette::AquaAccent, 13, FallbackFont, true);

    // Bottom Actions: Quiet Glass Sanctuary Chip + Luminous Gold Evolution CTA
    const float FootY = My + ModalH - 64.f;
    {
        const float Bw = 264.f, Bh = 44.f;
        bool bHover = false;
        const float L = RegisterUiItem(Mx + 26.f, FootY, Bw, Bh, FName("BackToHome"), 0, bHover);
        DrawChamferPanel(Mx + 26.f, FootY, Bw, Bh, 7.f,
            FLinearColor(FMath::Lerp(0.010f, 0.04f, L), FMath::Lerp(0.028f, 0.14f, L), FMath::Lerp(0.048f, 0.18f, L), 0.72f + 0.22f * L),
            FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.50f, 0.76f, 0.90f, 0.40f), FgPalette::AquaAccent, L), 1.f), 0.04f);
        const FString ContLbl = FgPalette::Loc(bThai, TEXT("CONTINUE TO SANCTUARY"), TEXT("กลับหน้าเมนูหลัก"));
        const FVector2D Csz = MeasureVecText(ContLbl, 14, FallbackFont);
        DrawVecText(ContLbl, Mx + 26.f + (Bw - Csz.X) * 0.5f, FootY + (Bh - Csz.Y) * 0.5f - 1.f,
            FMath::Lerp(FLinearColor(0.84f, 0.92f, 0.96f, 0.92f), FgPalette::TextWhite, L), 14, FallbackFont, true);
    }
    DrawHeroCtaButton(Mx + ModalW - 26.f - 292.f, FootY, 292.f, 44.f,
        FgPalette::Loc(bThai, TEXT("VISIT EVOLUTION LAB  >"), TEXT("อัปเกรดที่ศูนย์วิวัฒนาการ  >")), TEXT(""),
        FName("OpenEvolution"), 0,
        FLinearColor(0.96f, 0.78f, 0.22f, 0.96f), FLinearColor(0.16f, 0.86f, 0.92f, 0.98f),
        FallbackFont, 1.f, false, bReducedMotion);
}

void ANurseryHUD::DrawTrophyRoomModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;
    Buttons.Reset();
    Sliders.Reset();

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();
    const int32 Tab = Mode->GetTrophyTab();
    const int32 Page = Mode->GetTrophyPage();
    const int32 Unlocked = Mode->GetUnlockedAchievementCount();
    const int32 Pct = FMath::RoundToInt((static_cast<float>(Unlocked) / 30.f) * 100.f);

    DrawRect(FLinearColor(0.003f, 0.010f, 0.020f, 0.82f), 0.f, 0.f, W, H);

    const float ModalW = FMath::Min(896.f, W - 40.f);
    const float ModalH = 620.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawChamferPanel(Mx, My, ModalW, ModalH, 12.f, FgPalette::DarkBezel, FgPalette::GoldAccent, 0.05f);
    DrawRect(FLinearColor(1.0f, 0.78f, 0.20f, 0.09f), Mx + 12.f, My + 2.f, ModalW - 24.f, 58.f);

    const FString Title = FgPalette::Loc(bThai, TEXT("TROPHY ROOM & CAREER STATS"), TEXT("ห้องถ้วยรางวัล & สถิติตลอดชีวิต"));
    DrawVecText(Title, Mx + 26.f, My + 10.f, FgPalette::TextWhite, 22, FallbackFont, true);
    const FString Sub = bThai
        ? FString::Printf(TEXT("ปลดล็อกถ้วยรางวัลแล้ว %d / 30 (%d%%)  ·  ทุกถ้วยมอบโบนัส +20 ไข่มุก"), Unlocked, Pct)
        : FString::Printf(TEXT("Unlocked %d / 30 Achievements (%d%%)  ·  Each Trophy grants +20 Bonus Pearls"), Unlocked, Pct);
    DrawVecText(Sub, Mx + 26.f, My + 38.f, FgPalette::GoldAccent, 11, FallbackFont, false);

    // Top 2-Tab Switcher
    const float TabY = My + 66.f;
    const float TabW = (ModalW - 56.f) * 0.5f;
    DrawClickButton(Mx + 22.f, TabY, TabW, 38.f,
        bThai ? FString::Printf(TEXT("ถ้วยรางวัล (%d / 30)"), Unlocked) : FString::Printf(TEXT("ACHIEVEMENTS (%d / 30)"), Unlocked),
        TEXT(""), FName("SetTrophyTab"), 0, Tab == 0, FgPalette::GoldAccent, FallbackFont, 14);
    DrawClickButton(Mx + 34.f + TabW, TabY, TabW, 38.f,
        FgPalette::Loc(bThai, TEXT("CAREER STATS (LIFETIME)"), TEXT("สถิติตลอดชีวิต (CAREER STATS)")),
        TEXT(""), FName("SetTrophyTab"), 1, Tab == 1, FgPalette::AquaAccent, FallbackFont, 14);

    if (Tab == 0)
    {
        // Page Switcher (3 pages x 10 achievements = 30 Achievements!)
        const float PageY = TabY + 46.f;
        const float PageW = (ModalW - 68.f) / 3.f;
        const TCHAR* PageEn[3] = { TEXT("1 · HUNT & FRENZY (1-10)"), TEXT("2 · EXPLORE & MASTERY (11-20)"), TEXT("3 · BOSSES & META (21-30)") };
        const TCHAR* PageTh[3] = { TEXT("หน้า 1 · ล่า & คลั่ง (1-10)"), TEXT("หน้า 2 · สำรวจ & สายพันธุ์ (11-20)"), TEXT("หน้า 3 · บอส & วิวัฒนาการ (21-30)") };
        for (int32 p = 0; p < 3; ++p)
        {
            DrawClickButton(Mx + 22.f + p * (PageW + 12.f), PageY, PageW, 30.f,
                FgPalette::Loc(bThai, PageEn[p], PageTh[p]), TEXT(""),
                FName("SetTrophyPage"), p, Page == p, FgPalette::AquaAccent, FallbackFont, 11);
        }

        const float GridY = PageY + 40.f;
        const float ColGap = 14.f;
        const float CardW = (ModalW - 44.f - ColGap) * 0.5f;
        const float CardH = 74.f;
        const int32 StartIdx = Page * 10;

        for (int32 i = 0; i < 10; ++i)
        {
            const int32 AchIdx = StartIdx + i;
            if (AchIdx >= 30) break;
            const EAchievementId Id = static_cast<EAchievementId>(AchIdx);
            const bool bDone = Mode->IsAchievementUnlocked(Id);
            const int32 Col = i / 5;
            const int32 Row = i % 5;
            const float Cx = Mx + 22.f + Col * (CardW + ColGap);
            const float Cy = GridY + Row * (CardH + 8.f);

            const FLinearColor BorderCol = bDone ? FgPalette::GoldAccent : FLinearColor(0.20f, 0.30f, 0.38f, 0.65f);
            const FLinearColor FillCol = bDone ? FLinearColor(0.06f, 0.13f, 0.16f, 0.95f) : FgPalette::DarkCard;
            DrawChamferPanel(Cx, Cy, CardW, CardH, 7.f, FillCol, BorderCol, bDone ? 0.07f : 0.02f);

            // Trophy Medallion Emblem
            const FVector2D MedC(Cx + 28.f, Cy + CardH * 0.5f);
            DrawArcSegment(MedC, 0.f, 15.f, 0.f, 360.f,
                bDone ? FgPalette::GoldAccent : FLinearColor(0.12f, 0.18f, 0.24f, 0.9f),
                bDone ? FLinearColor(0.95f, 0.45f, 0.08f, 1.f) : FLinearColor(0.24f, 0.34f, 0.42f, 0.8f));
            const FString NumBadge = FString::Printf(TEXT("%02d"), AchIdx + 1);
            const FVector2D Nsz = MeasureVecText(NumBadge, 11, FallbackFont);
            DrawVecText(NumBadge, MedC.X - Nsz.X * 0.5f, MedC.Y - Nsz.Y * 0.5f,
                bDone ? FLinearColor(0.02f, 0.04f, 0.06f, 1.f) : FgPalette::TextMuted, 11, FallbackFont, false);

            DrawVecText(ANurseryPreviewMode::GetAchievementName(Id, bThai), Cx + 52.f, Cy + 12.f,
                bDone ? FgPalette::GoldAccent : FgPalette::TextWhite, 13, FallbackFont, true);
            DrawVecText(ANurseryPreviewMode::GetAchievementDesc(Id, bThai), Cx + 52.f, Cy + 36.f,
                bDone ? FgPalette::TextWhite : FgPalette::TextMuted, 10, FallbackFont, false);

            const FString Tag = bDone
                ? FgPalette::Loc(bThai, TEXT("UNLOCKED"), TEXT("ปลดล็อกแล้ว"))
                : FgPalette::Loc(bThai, TEXT("LOCKED"), TEXT("ยังไม่ปลดล็อก"));
            const FVector2D Tgsz = MeasureVecText(Tag, 10, FallbackFont);
            DrawVecText(Tag, Cx + CardW - Tgsz.X - 12.f, Cy + 13.f,
                bDone ? FgPalette::MorayEmerald : FLinearColor(0.45f, 0.54f, 0.62f, 0.85f), 10, FallbackFont, true);
        }
    }
    else
    {
        // Tab 1: Executive 12-Tile Lifetime Career Stats Dashboard (3 rows x 4 cols)
        const int32 TotalSec = FMath::FloorToInt(Mode->GetLifetimeDiveSeconds());
        const int32 BestSurv = FMath::FloorToInt(Mode->GetBestSurvivalSeconds());
        const int32 DiscPct = FMath::RoundToInt((static_cast<float>(Mode->GetDiscoveredSpeciesCount()) / 7.f) * 100.f);

        const FString LabelsEn[12] = {
            TEXT("TOTAL DIVE TIME"), TEXT("PREY HUNTED"), TEXT("APEX BOSSES"), TEXT("ACHIEVEMENTS"),
            TEXT("BEST BITE COMBO"), TEXT("TOTAL FRENZIES"), TEXT("CONTRACTS DONE"), TEXT("LIFETIME PEARLS"),
            TEXT("CODEX SCANNED"), TEXT("MUTATIONS OWNED"), TEXT("BEST TIMED SCORE"), TEXT("BEST SURVIVAL")
        };
        const FString LabelsTh[12] = {
            TEXT("เวลาดำน้ำสะสม"), TEXT("ล่าเหยื่อรวม"), TEXT("บอสที่สังหาร"), TEXT("ถ้วยรางวัล"),
            TEXT("คอมโบสูงสุด"), TEXT("โหมดคลั่งรวม"), TEXT("ภารกิจสำเร็จ"), TEXT("ไข่มุกสะสมรวม"),
            TEXT("สแกน CODEX"), TEXT("ชุดกลายพันธุ์"), TEXT("คะแนนจับเวลา"), TEXT("เอาตัวรอดนานสุด")
        };
        const FString Vals[12] = {
            FString::Printf(TEXT("%dh %02dm"), TotalSec / 3600, (TotalSec % 3600) / 60),
            FString::FromInt(Mode->GetSavedTotalKills()),
            FString::Printf(TEXT("%d / 4"), Mode->GetDefeatedBossCount()),
            FString::Printf(TEXT("%d / 30"), Unlocked),
            FString::Printf(TEXT("x%d"), Mode->GetBestComboEver()),
            FString::FromInt(Mode->GetLifetimeFrenzies()),
            FString::FromInt(Mode->GetLifetimeContractsDone()),
            FString::FromInt(FMath::Max(Mode->GetLifetimePearlsEarned(), Mode->GetPearls())),
            FString::Printf(TEXT("%d%%"), DiscPct),
            FString::Printf(TEXT("%d / 9"), Mode->GetUnlockedMutationTotalCount()),
            FString::FromInt(Mode->GetBestTimedScore()),
            FString::Printf(TEXT("%02d:%02d"), BestSurv / 60, BestSurv % 60)
        };
        const FLinearColor Cols[12] = {
            FgPalette::AquaAccent, FgPalette::FoodGreen, FgPalette::HealthRed, FgPalette::GoldAccent,
            FgPalette::AmberWarn, FgPalette::HealthRed, FgPalette::MorayEmerald, FgPalette::GoldAccent,
            FgPalette::MorayEmerald, FLinearColor(0.78f, 0.34f, 1.0f, 1.f), FgPalette::AquaAccent, FgPalette::AmberWarn
        };

        const float GridY = TabY + 54.f;
        const float Gap = 14.f;
        const float TileW = (ModalW - 44.f - Gap * 3.f) / 4.f;
        const float TileH = 118.f;
        for (int32 m = 0; m < 12; ++m)
        {
            const float Tx = Mx + 22.f + (m % 4) * (TileW + Gap);
            const float Ty = GridY + (m / 4) * (TileH + 14.f);
            DrawChamferPanel(Tx, Ty, TileW, TileH, 8.f, FgPalette::DarkCard, FgPalette::WithAlpha(Cols[m], 0.72f), 0.04f);
            DrawVecText(bThai ? LabelsTh[m] : LabelsEn[m], Tx + 14.f, Ty + 16.f, FgPalette::TextMuted, 11, FallbackFont, false);
            DrawVecText(Vals[m], Tx + 14.f, Ty + 52.f, Cols[m], 24, FallbackFont, true);
        }
    }

    const float FootY = My + ModalH - 52.f;
    DrawClickButton(Mx + 22.f, FootY, 224.f, 38.f,
        FgPalette::Loc(bThai, TEXT("<  BACK TO SANCTUARY"), TEXT("<  กลับหน้าหลัก")), TEXT(""),
        FName("BackToHome"), 0, false, FgPalette::AquaAccent, FallbackFont, 14);
}

void ANurseryHUD::DrawPhotoModeOverlay(ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();

    // Crisp shutter flash animation
    if (Mode->GetPhotoFlashAlpha() > 0.01f)
        DrawRect(FLinearColor(1.f, 1.f, 1.f, Mode->GetPhotoFlashAlpha()), 0.f, 0.f, W, H);

    // Saved confirmation toast
    if (Mode->GetPhotoSavedToastTime() > 0.f)
    {
        const FString Saved = FgPalette::Loc(bThai, TEXT("PHOTO SAVED TO SCREENSHOTS FOLDER (1920x1080)"),
            TEXT("บันทึกภาพถ่ายความละเอียดสูงแล้ว (Saved/Screenshots)"));
        const FVector2D Ssz = MeasureVecText(Saved, 15, FallbackFont);
        const float Pw = Ssz.X + 36.f;
        DrawChamferPanel((W - Pw) * 0.5f, 24.f, Pw, 36.f, 8.f, FgPalette::DarkBezel, FgPalette::MorayEmerald, 0.06f);
        DrawVecText(Saved, (W - Ssz.X) * 0.5f, 33.f, FgPalette::MorayEmerald, 15, FallbackFont, true);
    }

    if (Mode->IsPhotoToolbarHidden())
        return;

    // Minimalist Photo Mode Toolbar at Bottom
    const float BarW = 838.f;
    const float BarH = 56.f;
    const float Bx = (W - BarW) * 0.5f;
    const float By = H - BarH - 22.f;
    DrawChamferPanel(Bx, By, BarW, BarH, 10.f, FgPalette::DarkBezel, FgPalette::AquaAccent, 0.05f);

    DrawVecText(FgPalette::Loc(bThai, TEXT("PHOTO MODE · Drag Orbit · Scroll Zoom"),
        TEXT("โหมดถ่ายภาพ · ลากหมุน 360° · ซูมด้วยลูกกลิ้ง")),
        Bx + 18.f, By + 19.f, FgPalette::TextWhite, 13, FallbackFont, true);

    float Cx = Bx + BarW - 504.f;
    DrawClickButton(Cx, By + 10.f, 114.f, 36.f,
        FgPalette::Loc(bThai, TEXT("SHOT [SPACE]"), TEXT("ถ่ายภาพ")), TEXT(""),
        FName("PhotoCapture"), 0, true, FgPalette::GoldAccent, FallbackFont, 12);
    Cx += 120.f;
    DrawClickButton(Cx, By + 10.f, 100.f, 36.f,
        FgPalette::Loc(bThai, TEXT("TIME [T]"), TEXT("เวลา [T]")), TEXT(""),
        FName("PhotoCycleTime"), 0, Mode->IsNightDiveActive(), FgPalette::MorayEmerald, FallbackFont, 12);
    Cx += 106.f;
    DrawClickButton(Cx, By + 10.f, 92.f, 36.f,
        FString::Printf(TEXT("DOF: %s"), Mode->IsPhotoDofEnabled() ? TEXT("ON") : TEXT("OFF")), TEXT(""),
        FName("PhotoToggleDof"), 0, Mode->IsPhotoDofEnabled(), FgPalette::AquaAccent, FallbackFont, 12);
    Cx += 98.f;
    DrawClickButton(Cx, By + 10.f, 84.f, 36.f,
        FgPalette::Loc(bThai, TEXT("HIDE [H]"), TEXT("ซ่อน [H]")), TEXT(""),
        FName("PhotoToggleBar"), 0, false, FgPalette::AbyssBlue, FallbackFont, 12);
    Cx += 90.f;
    DrawClickButton(Cx, By + 10.f, 80.f, 36.f,
        FgPalette::Loc(bThai, TEXT("EXIT"), TEXT("ออก")), TEXT(""),
        FName("PhotoExit"), 0, false, FgPalette::HealthRed, FallbackFont, 12);
}

void ANurseryHUD::DrawSettingsModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;

    Buttons.Reset();
    Sliders.Reset();

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();
    const int32 Tab = Mode->GetSettingsTab();
    const int32 RebindIdx = Mode->GetRebindingActionIndex();
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

    DrawRect(FLinearColor(0.003f, 0.010f, 0.020f, 0.80f), 0.f, 0.f, W, H);

    const float ModalW = FMath::Min(820.f, W - 44.f);
    const float ModalH = 562.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawChamferPanel(Mx, My, ModalW, ModalH, 12.f, FgPalette::DarkBezel, FgPalette::AquaAccent, 0.05f);
    DrawRect(FLinearColor(0.24f, 0.94f, 0.98f, 0.10f), Mx + 12.f, My + 2.f, ModalW - 24.f, 54.f);

    const FString Title = FgPalette::Loc(bThai, TEXT("SETTINGS & KEYBINDS"), TEXT("ตั้งค่าระบบและปุ่มควบคุม"));
    const FVector2D Tsz = MeasureVecText(Title, 22, FallbackFont);
    DrawVecText(Title, Mx + (ModalW - Tsz.X) * 0.5f, My + 14.f, FgPalette::TextWhite, 22, FallbackFont, true);

    // Top 3-Tab Switcher: [KEYBINDS (15)] | [AUDIO & DISPLAY] | [ACCESSIBILITY & GAMEPAD]
    const float TabY = My + 64.f;
    const float TabW = (ModalW - 72.f) / 3.f;
    DrawClickButton(Mx + 24.f, TabY, TabW, 38.f,
        FgPalette::Loc(bThai, TEXT("KEYBINDS (15)"), TEXT("ปุ่มควบคุม (15)")), TEXT(""),
        FName("SetSettingsTab"), 0, Tab == 0, FgPalette::AquaAccent, FallbackFont, 13);
    DrawClickButton(Mx + 36.f + TabW, TabY, TabW, 38.f,
        FgPalette::Loc(bThai, TEXT("AUDIO & DISPLAY"), TEXT("เสียง & หน้าจอ")), TEXT(""),
        FName("SetSettingsTab"), 1, Tab == 1, FgPalette::GoldAccent, FallbackFont, 13);
    DrawClickButton(Mx + 48.f + TabW * 2.f, TabY, TabW, 38.f,
        FgPalette::Loc(bThai, TEXT("ACCESSIBILITY"), TEXT("การเข้าถึง & จอย")), TEXT(""),
        FName("SetSettingsTab"), 2, Tab == 2, FgPalette::MorayEmerald, FallbackFont, 13);

    if (Tab == 0)
    {
        // Subtitle or live duplicate-key conflict alert!
        const bool bConflictBanner = Mode->GetConflictNoticeTime() > 0.f && !Mode->GetLastConflictNotice().IsEmpty();
        const FString Sub = RebindIdx != INDEX_NONE
            ? FgPalette::Loc(bThai, TEXT("PRESS ANY KEY OR MOUSE BUTTON TO BIND  (ESC CANCELS)"),
                TEXT("กดปุ่มคีย์บอร์ดหรือปุ่มเมาส์ใหม่ที่ต้องการ  (ESC เพื่อยกเลิก)"))
            : (bConflictBanner
                ? Mode->GetLastConflictNotice()
                : FgPalette::Loc(bThai, TEXT("Click any action to rebind · Amber badge marks duplicate keys"),
                    TEXT("คลิกที่คำสั่งเพื่อเปลี่ยนปุ่ม · ปุ่มสีส้มแสดงว่าตั้งซ้ำกัน")));
        const FVector2D Ssz = MeasureVecText(Sub, 12, FallbackFont);
        DrawVecText(Sub, Mx + (ModalW - Ssz.X) * 0.5f, TabY + 46.f,
            (RebindIdx != INDEX_NONE || bConflictBanner) ? FgPalette::AmberWarn : FgPalette::TextMuted, 12, FallbackFont, true);

        const int32 TotalActions = static_cast<int32>(ENurseryKeyAction::Count);
        const int32 RowsPerCol = (TotalActions + 1) / 2;
        const float PadX = 24.f;
        const float ColGap = 18.f;
        const float ColW = (ModalW - PadX * 2.f - ColGap) * 0.5f;
        const float RowH = 39.f;
        const float RowGap = 6.f;
        const float GridY = TabY + 66.f;

        for (int32 i = 0; i < TotalActions; ++i)
        {
            const int32 Col = i / RowsPerCol;
            const int32 Row = i % RowsPerCol;
            const float Rx = Mx + PadX + Col * (ColW + ColGap);
            const float Ry = GridY + Row * (RowH + RowGap);

            const ENurseryKeyAction Action = static_cast<ENurseryKeyAction>(i);
            const bool bListening = (RebindIdx == i);
            const bool bConflict = Mode->HasKeybindConflict(Action);
            const bool bHovered = MousePos.X >= Rx && MousePos.X <= (Rx + ColW)
                && MousePos.Y >= Ry && MousePos.Y <= (Ry + RowH);
            const FString KeyId = FString::Printf(TEXT("Rebind_%d"), i);
            Buttons.Add({Rx, Ry, ColW, RowH, FName("StartRebind"), i, KeyId});
            if (bHovered)
                ActiveHoveredKeyId = KeyId;

            const float Pulse = 0.5f + 0.5f * FMath::Sin(TimeSec * 8.f);
            const FLinearColor RowFill = bListening
                ? FLinearColor(0.24f, 0.16f, 0.03f, 0.95f)
                : (bConflict ? FLinearColor(0.18f, 0.10f, 0.03f, 0.90f)
                             : (bHovered ? FgPalette::ButtonHover : FgPalette::ButtonIdle));
            const FLinearColor RowBorder = bListening
                ? FLinearColor(1.f, 0.82f, 0.24f, 0.65f + 0.35f * Pulse)
                : (bConflict ? FgPalette::AmberWarn
                             : (bHovered ? FgPalette::AquaAccent : FLinearColor(0.24f, 0.38f, 0.48f, 0.60f)));

            DrawChamferPanel(Rx, Ry, ColW, RowH, 6.f, RowFill, RowBorder, bHovered ? 0.09f : 0.04f);

            const FString ActionName = ANurseryPreviewMode::GetActionDisplayName(Action, bThai);
            const FVector2D Asz = MeasureVecText(ActionName, 14, FallbackFont);
            DrawVecText(ActionName, Rx + 14.f, Ry + (RowH - Asz.Y) * 0.5f,
                bListening ? FgPalette::GoldAccent : FgPalette::TextWhite, 14, FallbackFont, true);

            const FString BadgeStr = bListening
                ? FgPalette::Loc(bThai, TEXT("PRESS KEY..."), TEXT("กดปุ่มใหม่..."))
                : (bConflict ? FString::Printf(TEXT("! %s"), *Mode->GetKeybindLabel(Action)) : Mode->GetKeybindLabel(Action));
            const FVector2D Bsz = MeasureVecText(BadgeStr, 13, FallbackFont);
            const float BadgeW = FMath::Max(94.f, Bsz.X + 20.f);
            const float BadgeH = 28.f;
            const float Bx = Rx + ColW - BadgeW - 10.f;
            const float By = Ry + (RowH - BadgeH) * 0.5f;
            DrawChamferPanel(Bx, By, BadgeW, BadgeH, 5.f,
                bListening ? FLinearColor(0.36f, 0.24f, 0.04f, 0.96f) : FLinearColor(0.01f, 0.02f, 0.035f, 0.96f),
                (bListening || bConflict) ? FgPalette::AmberWarn : (bHovered ? FgPalette::AquaAccent : FgPalette::RimLight), 0.05f);
            DrawVecText(BadgeStr, Bx + (BadgeW - Bsz.X) * 0.5f, By + (BadgeH - Bsz.Y) * 0.5f - 1.f,
                (bListening || bConflict) ? FgPalette::GoldAccent : FgPalette::AquaAccent, 13, FallbackFont, true);
        }

        const float FootY = My + ModalH - 56.f;
        DrawClickButton(Mx + 24.f, FootY, 210.f, 40.f,
            FgPalette::Loc(bThai, TEXT("RESET DEFAULTS"), TEXT("รีเซ็ตปุ่มเริ่มต้น")), TEXT(""),
            FName("ResetKeybinds"), 0, false, FgPalette::GoldAccent, FallbackFont, 14);
        DrawClickButton(Mx + ModalW - 24.f - 210.f, FootY, 210.f, 40.f,
            FgPalette::Loc(bThai, TEXT("DONE / CLOSE"), TEXT("เสร็จสิ้น / ปิด")), TEXT(""),
            FName("CloseKeybinds"), 0, true, FgPalette::AquaAccent, FallbackFont, 15);
    }
    else if (Tab == 1)
    {
        // Tab 1: Interactive Audio, Mouse & Display Sliders + Toggles!
        const float PadX = 36.f;
        const float ContentW = ModalW - PadX * 2.f;
        float Sy = TabY + 56.f;

        DrawSettingSlider(Mx + PadX, Sy, ContentW,
            FgPalette::Loc(bThai, TEXT("Master Volume"), TEXT("ระดับเสียงรวมทั้งหมด (Master)")),
            FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Mode->GetMasterVolume() * 100.f)),
            FName("MasterVolume"), Mode->GetMasterVolume(), 0.f, 1.f, FgPalette::AquaAccent, FallbackFont);
        Sy += 64.f;

        DrawSettingSlider(Mx + PadX, Sy, ContentW,
            FgPalette::Loc(bThai, TEXT("Chill Hub Music & Ocean Ambience"), TEXT("เสียงเพลงชิลล์ & บรรยากาศใต้ทะเล")),
            FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Mode->GetAmbienceVolume() * 100.f)),
            FName("AmbienceVolume"), Mode->GetAmbienceVolume(), 0.f, 1.f, FgPalette::MorayEmerald, FallbackFont);
        Sy += 64.f;

        DrawSettingSlider(Mx + PadX, Sy, ContentW,
            FgPalette::Loc(bThai, TEXT("Sound Effects & UI Feedback"), TEXT("เสียงเอฟเฟกต์การกัด & เสียงคลิก")),
            FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Mode->GetSfxVolume() * 100.f)),
            FName("SfxVolume"), Mode->GetSfxVolume(), 0.f, 1.f, FgPalette::GoldAccent, FallbackFont);
        Sy += 64.f;

        DrawSettingSlider(Mx + PadX, Sy, ContentW,
            FgPalette::Loc(bThai, TEXT("Mouse Look Sensitivity"), TEXT("ความไวการหันกล้องเมาส์")),
            FString::Printf(TEXT("%.2fx"), Mode->GetMouseSensitivity()),
            FName("MouseSensitivity"), Mode->GetMouseSensitivity(), 0.25f, 2.5f, FgPalette::AbyssBlue, FallbackFont);
        Sy += 74.f;

        // Bottom Toggle Grid (2 rows x 3 cols): Invert Y | Display | Quality (#90) + Screen Shake (#59) | Hit Stop (#59) | Language!
        const float TogW = (ContentW - 24.f) / 3.f;
        DrawClickButton(Mx + PadX, Sy, TogW, 40.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("INVERT Y"), TEXT("กลับแกน Y")),
                Mode->IsInvertLookY() ? TEXT("ON") : TEXT("OFF")), TEXT(""),
            FName("ToggleInvertY"), 0, Mode->IsInvertLookY(), FgPalette::AquaAccent, FallbackFont, 12);

        const int32 WinIdx = Mode->GetWindowModeIndex();
        const TCHAR* WinLabel = WinIdx == 2 ? FgPalette::Loc(bThai, TEXT("FULLSCREEN"), TEXT("เต็มจอ"))
            : (WinIdx == 1 ? FgPalette::Loc(bThai, TEXT("BORDERLESS"), TEXT("ไร้ขอบ"))
                           : FgPalette::Loc(bThai, TEXT("WINDOWED"), TEXT("หน้าต่าง")));
        DrawClickButton(Mx + PadX + TogW + 12.f, Sy, TogW, 40.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("DISPLAY"), TEXT("จอ")), WinLabel), TEXT(""),
            FName("CycleWindowMode"), 0, WinIdx != 0, FgPalette::GoldAccent, FallbackFont, 12);

        const int32 QualIdx = Mode->GetGraphicsQuality();
        const TCHAR* QualLabel = QualIdx == 0 ? FgPalette::Loc(bThai, TEXT("LOW"), TEXT("ต่ำ"))
            : (QualIdx == 1 ? FgPalette::Loc(bThai, TEXT("MEDIUM"), TEXT("กลาง"))
                            : FgPalette::Loc(bThai, TEXT("HIGH"), TEXT("สูง")));
        DrawClickButton(Mx + PadX + (TogW + 12.f) * 2.f, Sy, TogW, 40.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("QUALITY"), TEXT("กราฟิก")), QualLabel), TEXT(""),
            FName("CycleQuality"), 0, QualIdx == 2, FgPalette::AbyssBlue, FallbackFont, 12);

        Sy += 48.f;
        DrawClickButton(Mx + PadX, Sy, TogW, 40.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("SHAKE"), TEXT("จอสั่น")),
                Mode->IsScreenShakeEnabled() ? TEXT("ON") : TEXT("OFF")), TEXT(""),
            FName("ToggleScreenShake"), 0, Mode->IsScreenShakeEnabled(), FgPalette::AquaAccent, FallbackFont, 12);

        DrawClickButton(Mx + PadX + TogW + 12.f, Sy, TogW, 40.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("HIT STOP"), TEXT("จังหวะกระแทก")),
                Mode->IsHitStopEnabled() ? TEXT("ON") : TEXT("OFF")), TEXT(""),
            FName("ToggleHitStop"), 0, Mode->IsHitStopEnabled(), FgPalette::GoldAccent, FallbackFont, 12);

        DrawClickButton(Mx + PadX + (TogW + 12.f) * 2.f, Sy, TogW, 40.f,
            FgPalette::Loc(bThai, TEXT("LANG : ENGLISH"), TEXT("ภาษา : ไทย")), TEXT(""),
            FName("ToggleLang"), 0, bThai, FgPalette::MorayEmerald, FallbackFont, 12);

        const float FootY = My + ModalH - 56.f;
        DrawClickButton(Mx + 24.f, FootY, 224.f, 40.f,
            FgPalette::Loc(bThai, TEXT("REPLAY TUTORIAL"), TEXT("เล่นบทสอนอีกครั้ง")), TEXT(""),
            FName("ResetTutorial"), 0, !Mode->IsTutorialCompleted(), FgPalette::MorayEmerald, FallbackFont, 13);
        DrawClickButton(Mx + ModalW - 24.f - 210.f, FootY, 210.f, 40.f,
            FgPalette::Loc(bThai, TEXT("DONE / CLOSE"), TEXT("เสร็จสิ้น / ปิด")), TEXT(""),
            FName("CloseKeybinds"), 0, true, FgPalette::AquaAccent, FallbackFont, 15);
    }
    else
    {
        // Tab 2 (#150 Gamepad + #151 Accessibility): Colorblind Filter, UI Text Scale, Reduced Motion, Directional Subtitles, Haptics!
        const float PadX = 32.f;
        const float RowW = ModalW - PadX * 2.f;
        float Ry = TabY + 54.f;
        const float RowH = 56.f;
        const float BtnW = 248.f;

        auto DrawAccessRow = [&](const FString& Label, const FString& Desc, const FString& ValText,
            FName Action, bool bActive, const FLinearColor& Accent)
        {
            DrawChamferPanel(Mx + PadX, Ry, RowW, RowH, 7.f, FgPalette::DarkCard,
                bActive ? Accent : FLinearColor(0.24f, 0.38f, 0.48f, 0.65f), 0.04f);
            DrawVecText(Label, Mx + PadX + 16.f, Ry + 9.f, FgPalette::TextWhite, 14, FallbackFont, true);
            DrawVecText(Desc, Mx + PadX + 16.f, Ry + 31.f, FgPalette::TextMuted, 11, FallbackFont, false);
            DrawClickButton(Mx + PadX + RowW - BtnW - 10.f, Ry + 8.f, BtnW, 40.f, ValText, TEXT(""),
                Action, 0, bActive, Accent, FallbackFont, 13);
            Ry += RowH + 10.f;
        };

        const EColorblindMode Cb = Mode->GetColorblindMode();
        const TCHAR* CbName = Cb == EColorblindMode::Protanopia ? FgPalette::Loc(bThai, TEXT("PROTANOPIA (ตาบอดแดง)"), TEXT("PROTANOPIA (ตาบอดแดง)"))
            : (Cb == EColorblindMode::Deuteranopia ? FgPalette::Loc(bThai, TEXT("DEUTERANOPIA (ตาบอดเขียว)"), TEXT("DEUTERANOPIA (ตาบอดเขียว)"))
            : (Cb == EColorblindMode::Tritanopia ? FgPalette::Loc(bThai, TEXT("TRITANOPIA (ตาบอดน้ำเงิน)"), TEXT("TRITANOPIA (ตาบอดน้ำเงิน)"))
                                                 : FgPalette::Loc(bThai, TEXT("OFF (STANDARD)"), TEXT("ปิด (สีปกติ)"))));
        DrawAccessRow(
            FgPalette::Loc(bThai, TEXT("COLORBLIND FILTER"), TEXT("โหมดปรับสีสำหรับผู้ตาบอดสี")),
            FgPalette::Loc(bThai, TEXT("Real-time Daltonization camera grading across all 4 ocean biomes"),
                TEXT("ปรับจูนเฉดสีกล้องใต้น้ำแบบเรียลไทม์ทั้ง 4 แมพ")),
            CbName, FName("CycleColorblind"), Cb != EColorblindMode::Off, FgPalette::AquaAccent);

        const EUiTextScale Ts = Mode->GetUiTextScale();
        const TCHAR* TsName = Ts == EUiTextScale::Small ? FgPalette::Loc(bThai, TEXT("SMALL (90%)"), TEXT("เล็ก (90%)"))
            : (Ts == EUiTextScale::Large ? FgPalette::Loc(bThai, TEXT("LARGE (116%)"), TEXT("ใหญ่ (116%)"))
                                         : FgPalette::Loc(bThai, TEXT("NORMAL (100%)"), TEXT("ปกติ (100%)")));
        DrawAccessRow(
            FgPalette::Loc(bThai, TEXT("UI TEXT SCALE"), TEXT("ขนาดตัวอักษร UI")),
            FgPalette::Loc(bThai, TEXT("Scales HUD, Hub, Codex, Contracts & Subtitle legibility"),
                TEXT("ปรับขนาดตัวอักษรทั้งหน้าจอเมนู ภารกิจ และคำบรรยาย")),
            TsName, FName("CycleTextScale"), Ts != EUiTextScale::Normal, FgPalette::GoldAccent);

        DrawAccessRow(
            FgPalette::Loc(bThai, TEXT("REDUCED FLASH & MOTION"), TEXT("โหมดลดแสงกระพริบและจอสั่น")),
            FgPalette::Loc(bThai, TEXT("Disables strobe pulses, photo flash & dampens shake by 75%"),
                TEXT("ปิดแสงแฟลช/ขอบจอกระพริบ และลดแรงสั่นของกล้องลง 75%")),
            Mode->IsReducedMotionEnabled() ? FgPalette::Loc(bThai, TEXT("ON (COMFORT)"), TEXT("เปิด (ถนอมสายตา)"))
                                           : FgPalette::Loc(bThai, TEXT("OFF"), TEXT("ปิด")),
            FName("ToggleReducedMotion"), Mode->IsReducedMotionEnabled(), FgPalette::MorayEmerald);

        DrawAccessRow(
            FgPalette::Loc(bThai, TEXT("DIRECTIONAL AUDIO SUBTITLES"), TEXT("คำบรรยายเสียงเตือนทิศทาง")),
            FgPalette::Loc(bThai, TEXT("Shows [< LEFT] / [RIGHT >] visual captions for predator & boss cues"),
                TEXT("แสดงข้อความบอกทิศทาง [< ซ้าย] / [ขวา >] เมื่อนักล่าหรือบอสเข้าใกล้")),
            Mode->IsAudioSubtitlesEnabled() ? FgPalette::Loc(bThai, TEXT("ON (ENABLED)"), TEXT("เปิดใช้งาน"))
                                            : FgPalette::Loc(bThai, TEXT("OFF"), TEXT("ปิด")),
            FName("ToggleSubtitles"), Mode->IsAudioSubtitlesEnabled(), FgPalette::AmberWarn);

        DrawAccessRow(
            FgPalette::Loc(bThai, TEXT("GAMEPAD HAPTICS & RUMBLE"), TEXT("ระบบสั่นจอยเกม (HAPTICS)")),
            FgPalette::Loc(bThai, TEXT("Controller vibration on bites, kills, Frenzy & Apex Boss hits"),
                TEXT("สั่นจอยตอนกัด ฆ่าเหยื่อ โหมดคลั่ง และปะทะบอส (ใช้ D-Pad/A/B/LB/RB คุมเมนูได้ทุกหน้า)")),
            Mode->IsGamepadHapticsEnabled() ? FgPalette::Loc(bThai, TEXT("ON (ACTIVE)"), TEXT("เปิดใช้งาน"))
                                            : FgPalette::Loc(bThai, TEXT("OFF"), TEXT("ปิด")),
            FName("ToggleHaptics"), Mode->IsGamepadHapticsEnabled(), FgPalette::AbyssBlue);

        const float FootY = My + ModalH - 56.f;
        DrawVecText(FgPalette::Loc(bThai,
            TEXT("Gamepad UI: [D-Pad/Stick] Move · [A] Select · [B] Back · [LB/RB] Switch Tabs"),
            TEXT("คุมเมนูด้วยจอย: [D-Pad/แกนซ้าย] เลื่อน · [A] ตกลง · [B] ย้อนกลับ · [LB/RB] เปลี่ยนแท็บ")),
            Mx + 26.f, FootY + 12.f, FgPalette::GoldAccent, 11, FallbackFont, true);
        DrawClickButton(Mx + ModalW - 24.f - 210.f, FootY, 210.f, 40.f,
            FgPalette::Loc(bThai, TEXT("DONE / CLOSE"), TEXT("เสร็จสิ้น / ปิด")), TEXT(""),
            FName("CloseKeybinds"), 0, true, FgPalette::AquaAccent, FallbackFont, 15);
    }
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
            DrawRect(FLinearColor(1.f, 1.f, 1.f, 0.28f), FillX, Y, FillW, FMath::Max(2.f, Height * 0.30f));
        }
    }
}

void ANurseryHUD::DrawIconBox(float X, float Y, float Size, UTexture2D* Icon, const FString& KeyTag,
    const FLinearColor& BorderColor, float CooldownFrac, bool bActive, UFont* FallbackFont)
{
    const FLinearColor BoxFill = bActive
        ? FLinearColor(0.24f, 0.16f, 0.03f, 0.92f)
        : FLinearColor(0.02f, 0.03f, 0.045f, 0.92f);
    DrawChamferPanel(X, Y, Size, Size, 6.f, BoxFill, bActive ? FgPalette::GoldAccent : BorderColor, 0.06f);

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
        const FVector2D Ksz = MeasureVecText(KeyTag, 13, FallbackFont);
        DrawVecText(KeyTag, X - Ksz.X - 6.f, Y - 2.f, FgPalette::TextWhite, 13, FallbackFont, true);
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

void ANurseryHUD::DrawBottomCenterCluster(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    const float Cx = Canvas->SizeX * 0.5f;
    const float BaseY = Canvas->SizeY - 38.f;
    const int32 Stage = Player->GetStage();
    const EPlayerSpecies Species = Player->GetPlayerSpecies();

    const FVector2D DomeCentre(Cx, BaseY + 4.f);
    DrawArcSegment(DomeCentre, 0.f, 72.f, 0.f, 180.f, FgPalette::DarkBezel, FgPalette::RimLight);

    constexpr int32 ArcSegs = 8;
    const float StaminaFrac = FMath::Clamp(Player->GetStamina() / 100.f, 0.f, 1.f);
    const float ActiveArcSegs = StaminaFrac * ArcSegs;
    for (int32 i = 0; i < ArcSegs; ++i)
    {
        const float SegStart = 170.f - i * (160.f / ArcSegs);
        const float SegEnd = 170.f - (i + 1) * (160.f / ArcSegs) + 2.8f;
        const bool bLit = (i + 0.35f) <= ActiveArcSegs;
        DrawArcSegment(DomeCentre, 46.f, 66.f, SegEnd, SegStart,
            bLit ? FgPalette::StaminaGold : FgPalette::StaminaEmpty,
            FLinearColor(0.02f, 0.025f, 0.03f, 0.96f));
    }

    const float WingW = 172.f;
    const float WingH = 16.f;
    const float WingY = BaseY - 12.f;
    const float HealthFrac = Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth());
    DrawSegmentedBar(Cx - 76.f - WingW, WingY, WingW, WingH, 10,
        HealthFrac, FgPalette::HealthRed, FgPalette::HealthEmpty, true);

    const float FoodFrac = Player->GetGut() / NurseryRules::StomachCapacity;
    DrawSegmentedBar(Cx + 76.f, WingY, WingW, WingH, 10,
        FoodFrac, FgPalette::FoodGreen, FgPalette::FoodEmpty, false);

    const FString StageStr = FString::FromInt(Stage);
    const FVector2D StgSz = MeasureVecText(StageStr, 30, FallbackFont);
    DrawVecText(StageStr, Cx - StgSz.X * 0.5f, BaseY - 46.f,
        Stage >= 4 ? FgPalette::GoldAccent : FgPalette::TextWhite, 30, FallbackFont, true);

    const FString DmgStr = FString::FromInt(Player->GetBiteDamage());
    const FVector2D DmgSz = MeasureVecText(DmgStr, 15, FallbackFont);
    DrawVecText(DmgStr, Cx - DmgSz.X * 0.5f, BaseY - 11.f, FLinearColor(1.f, 0.34f, 0.26f, 1.f), 15, FallbackFont, true);

    UTexture2D* SkillIcon = Player->IsClownfish() ? DartIconTexture.Get()
        : (Player->IsMoray() ? CoilStrikeIconTexture.Get() : LungeIconTexture.Get());
    const FLinearColor SkillRim = Player->IsClownfish() ? FgPalette::AquaAccent
        : (Player->IsMoray() ? FgPalette::MorayEmerald : FgPalette::GoldAccent);
    const float CooldownFrac = Player->GetAbilityCooldownRemaining() / FMath::Max(0.1f, Player->GetAbilityCooldownDuration());
    const bool bAbilityActive = Player->IsAbilityActive();
    const FString AbilityKey = Mode ? Mode->GetKeybindLabel(ENurseryKeyAction::Ability) : TEXT("E");
    DrawIconBox(Cx + 78.f, BaseY - 66.f, 46.f, SkillIcon, AbilityKey, SkillRim, CooldownFrac, bAbilityActive, FallbackFont);
    if (Player->GetAbilityCooldownRemaining() > 0.05f && !bAbilityActive)
    {
        const FString CdStr = FString::Printf(TEXT("%.1f"), Player->GetAbilityCooldownRemaining());
        const FVector2D CdSz = MeasureVecText(CdStr, 15, FallbackFont);
        DrawVecText(CdStr, Cx + 78.f + (46.f - CdSz.X) * 0.5f, BaseY - 52.f, FgPalette::TextWhite, 15, FallbackFont, true);
    }

    const float ExpX = Cx - 76.f - WingW;
    const float ExpW = (WingW + 76.f) * 2.f;
    const float ExpY = BaseY + 13.f;
    const float PrevThreshold = NurseryRules::StageNutritionThreshold(Stage, Species);
    const float NextThreshold = NurseryRules::StageNutritionThreshold(Stage + 1, Species);
    const float ExpFrac = NextThreshold > PrevThreshold
        ? FMath::Clamp((Player->GetDigested() - PrevThreshold) / (NextThreshold - PrevThreshold), 0.f, 1.f)
        : 1.f;

    DrawVecText(TEXT("Exp"), ExpX - 36.f, ExpY - 5.f, FgPalette::TextWhite, 13, FallbackFont, true);
    DrawRect(FgPalette::DarkBezel, ExpX - 2.f, ExpY - 1.f, ExpW + 4.f, 9.f);
    if (ExpFrac > 0.005f)
    {
        DrawRect(Stage >= 4 ? FgPalette::GoldAccent : FgPalette::ExpSilver, ExpX, ExpY + 1.f, ExpW * ExpFrac, 5.f);
    }
}

void ANurseryHUD::DrawPauseModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;

    if (Mode->IsKeybindsModalOpen())
    {
        DrawSettingsModal(Mode, FallbackFont);
        return;
    }

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();

    DrawRect(FLinearColor(0.004f, 0.012f, 0.024f, 0.74f), 0.f, 0.f, W, H);

    const float ModalW = 442.f;
    const float ModalH = 442.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;
    DrawChamferPanel(Mx, My, ModalW, ModalH, 12.f, FgPalette::DarkBezel, FgPalette::AquaAccent, 0.05f);
    DrawRect(FLinearColor(0.24f, 0.94f, 0.98f, 0.10f), Mx + 12.f, My + 2.f, ModalW - 24.f, 68.f);

    const FString Title = FgPalette::Loc(bThai, TEXT("PAUSED"), TEXT("พักเกมชั่วคราว"));
    const FVector2D Tsz = MeasureVecText(Title, 28, FallbackFont);
    DrawVecText(Title, (W - Tsz.X) * 0.5f, My + 14.f, FgPalette::TextWhite, 28, FallbackFont, true);

    const FString LockNote = FgPalette::Loc(bThai,
        TEXT("Return to Main Hub to switch Fish, Map, or Mode"),
        TEXT("กลับหน้าหลักก่อนเท่านั้นจึงจะเปลี่ยนปลา แผนที่ หรือโหมดได้"));
    const FVector2D Nsz = MeasureVecText(LockNote, 12, FallbackFont);
    DrawVecText(LockNote, (W - Nsz.X) * 0.5f, My + 48.f, FgPalette::GoldAccent, 12, FallbackFont, false);

    const float BtnX = Mx + 32.f;
    const float BtnW = ModalW - 64.f;
    float By = My + 86.f;

    DrawClickButton(BtnX, By, BtnW, 50.f,
        FgPalette::Loc(bThai, TEXT("RESUME DIVE"), TEXT("เล่นต่อ")),
        FString::Printf(TEXT("[%s]"), *Mode->GetKeybindLabel(ENurseryKeyAction::Pause)),
        FName("ResumeDive"), 0, true, FgPalette::AquaAccent, FallbackFont, 16);
    By += 62.f;

    DrawClickButton(BtnX, By, BtnW, 48.f,
        FgPalette::Loc(bThai, TEXT("RESTART CURRENT DIVE"), TEXT("เริ่มดำน้ำรอบนี้ใหม่")),
        FgPalette::Loc(bThai, TEXT("Fresh start with current Fish, Map & Mode"), TEXT("เริ่มใหม่ทันทีด้วยปลา แผนที่ และโหมดเดิม")),
        FName("RestartDive"), 0, false, FgPalette::AbyssBlue, FallbackFont, 15);
    By += 60.f;

    DrawClickButton(BtnX, By, BtnW, 50.f,
        FgPalette::Loc(bThai, TEXT("SETTINGS & KEYBINDS"), TEXT("ตั้งค่าปุ่ม เสียง & เมาส์")),
        FgPalette::Loc(bThai, TEXT("15 Keybinds · Audio · Sensitivity · Display"), TEXT("ปรับ 15 ปุ่ม · เสียง · ความไวเมาส์ · หน้าจอ")),
        FName("OpenKeybinds"), 0, false, FgPalette::GoldAccent, FallbackFont, 15);
    By += 62.f;

    DrawClickButton(BtnX, By, BtnW, 54.f,
        FgPalette::Loc(bThai, TEXT("RETURN TO MAIN HUB"), TEXT("กลับหน้าเมนูหลัก")),
        FgPalette::Loc(bThai, TEXT("Collect Dive Report Pearls & Switch Fish/Map"), TEXT("รับไข่มุกสรุปผล & ออกไปเปลี่ยนปลา/แผนที่")),
        FName("ReturnHub"), 0, false, FgPalette::MorayEmerald, FallbackFont, 15);
    By += 66.f;

    DrawClickButton(BtnX, By, BtnW, 44.f,
        FgPalette::Loc(bThai, TEXT("QUIT TO DESKTOP"), TEXT("ออกจากเกม")), TEXT(""),
        FName("QuitGame"), 0, false, FgPalette::HealthRed, FallbackFont, 15);
}

void ANurseryHUD::DrawHUD()
{
    Super::DrawHUD();
    if (!Canvas || !GetWorld())
        return;

    EnsureUITextures();
    Buttons.Reset();
    Sliders.Reset();
    ActiveHoveredKeyId.Reset();
    bHubStyledFocus = false;

    const float Dt = FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.001f, 0.05f);
    ColdBootTime = FMath::Min(2.0f, ColdBootTime + Dt);

    APlayerController* PC = GetOwningPlayerController();
    ANurserySwimmer* Player = PC ? Cast<ANurserySwimmer>(PC->GetPawn()) : nullptr;
    ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Player || !Mode)
        return;

    CachedTextScale = Mode->GetUiTextScaleFactor();
    CachedColorblindMode = static_cast<int32>(Mode->GetColorblindMode());
    const ENurserySessionState Session = Mode->GetSessionState();
    const bool bInMenu = Session != ENurserySessionState::Playing || Mode->IsPhotoModeActive();
    if (bInMenu && PC)
    {
        float Mx = -9999.f, My = -9999.f;
        if (PC->GetMousePosition(Mx, My))
        {
            MousePos = FVector2D(Mx, My);
            bHasValidMousePos = true;
        }
        else
        {
            MousePos = FVector2D(-9999.f, -9999.f);
            bHasValidMousePos = false;
        }
    }
    else
    {
        MousePos = FVector2D(-9999.f, -9999.f);
        bHasValidMousePos = false;
        bDraggingFish = false;
        ActiveDragSlider = NAME_None;
    }

    UFont* FallbackFont = GEngine ? GEngine->GetSmallFont() : nullptr;
    const bool bThai = Mode->IsThai();

    const float DepthM = FMath::Max(0.f, (100.f - Player->GetActorLocation().Z) * 0.01f);
    const float HealthFracAudio = Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth());
    const bool bMusicThreatened = !Mode->IsRoundWon()
        && (Mode->IsPlayerThreatened() || Mode->IsRivalContesting() || HealthFracAudio < 0.35f
            || (Player->IsClownfish() && Mode->IsNestUnderThreat()));
    NurseryAudio::UpdateUnderwaterAmbience(GetWorld(), DepthM,
        Session == ENurserySessionState::Paused || Mode->IsPhotoModeActive(),
        Session == ENurserySessionState::Title,
        bMusicThreatened,
        Player->IsFrenzyActive());

    // 1. Two-Layer AAA Chill Sanctuary Hub + Aquarium Prep + Evolution Lab + Dive Report + Reef Codex + Tabbed Settings
    if (Session == ENurserySessionState::Title)
    {
        const float UiAlpha = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((ColdBootTime - 0.15f) / 0.55f, 0.f, 1.f));
        if (Mode->GetHubView() == ENurseryHubView::Loadout)
            DrawLoadoutPrep(Player, Mode, FallbackFont, UiAlpha);
        else
            DrawTitleSanctuary(Player, Mode, FallbackFont, UiAlpha);

        if (Mode->GetHubView() == ENurseryHubView::Codex)
            DrawCodexModal(Mode, FallbackFont);
        else if (Mode->GetHubView() == ENurseryHubView::Evolution)
            DrawEvolutionModal(Player, Mode, FallbackFont);
        else if (Mode->GetHubView() == ENurseryHubView::DiveReport)
            DrawDiveReportModal(Mode, FallbackFont);
        else if (Mode->GetHubView() == ENurseryHubView::Trophies)
            DrawTrophyRoomModal(Mode, FallbackFont);

        if (Mode->IsKeybindsModalOpen())
            DrawSettingsModal(Mode, FallbackFont);

        // #152 AAA Achievement Unlocked Toast (visible even in Hub/Evolution Lab!)
        if (Mode->GetAchievementToastTime() > 0.f)
        {
            const float Alpha = FMath::Clamp(Mode->GetAchievementToastTime() / 0.7f, 0.f, 1.f);
            const float Tw = 356.f, Th = 62.f;
            const float Tx = Canvas->SizeX - Tw - 22.f;
            const float Ty = Canvas->SizeY - Th - 22.f;
            DrawChamferPanel(Tx, Ty, Tw, Th, 9.f,
                FLinearColor(0.05f, 0.09f, 0.14f, 0.95f * Alpha),
                FgPalette::WithAlpha(FgPalette::GoldAccent, Alpha), 0.10f * Alpha);
            DrawArcSegment(FVector2D(Tx + 28.f, Ty + 31.f), 0.f, 14.f, 0.f, 360.f,
                FgPalette::WithAlpha(FgPalette::GoldAccent, Alpha),
                FgPalette::WithAlpha(FLinearColor(0.95f, 0.45f, 0.08f, 1.f), Alpha));
            DrawVecText(FgPalette::Loc(bThai, TEXT("TROPHY UNLOCKED  ·  +20 PEARLS"), TEXT("ปลดล็อกถ้วยรางวัล  ·  +20 ไข่มุก")),
                Tx + 52.f, Ty + 8.f, FgPalette::WithAlpha(FgPalette::GoldAccent, Alpha), 10, FallbackFont, true);
            DrawVecText(Mode->GetAchievementToastTitle(), Tx + 52.f, Ty + 24.f,
                FgPalette::WithAlpha(FgPalette::TextWhite, Alpha), 14, FallbackFont, true);
            DrawVecText(Mode->GetAchievementToastDesc(), Tx + 52.f, Ty + 43.f,
                FgPalette::WithAlpha(FgPalette::AquaAccent, Alpha), 10, FallbackFont, false);
        }

        // Smooth Cold-Boot Deep Ocean Fade-In Curtain (first 0.75s)
        if (ColdBootTime < 0.75f)
        {
            const float CurtainAlpha = 1.f - FMath::SmoothStep(0.f, 1.f, ColdBootTime / 0.75f);
            DrawRect(FLinearColor(0.004f, 0.016f, 0.032f, CurtainAlpha), 0.f, 0.f, Canvas->SizeX, Canvas->SizeY);
        }

        ProcessMenuMouseAndRebind(PC, Player, Mode);
        ProcessGamepadUiNavigation(PC, Player, Mode);
        if (!bGamepadNavActive)
            DrawCustomCursor(!ActiveHoveredKeyId.IsEmpty(), bDraggingFish);
        LastMousePos = MousePos;
        return;
    }

    // #139 Photo Mode Overlay (clean zero-HUD freeze, 360 orbit, DOF toggle, 1080p capture!)
    if (Mode->IsPhotoModeActive())
    {
        DrawPhotoModeOverlay(Player, Mode, FallbackFont);
        ProcessMenuMouseAndRebind(PC, Player, Mode);
        ProcessGamepadUiNavigation(PC, Player, Mode);
        if (!Mode->IsPhotoToolbarHidden() && !bGamepadNavActive)
            DrawCustomCursor(!ActiveHoveredKeyId.IsEmpty(), bDraggingFish);
        LastMousePos = MousePos;
        return;
    }

    // Seamless Dive Plunge Transition: gently skip gameplay clutter during first moments of camera plunge!
    if (Session == ENurserySessionState::Playing && Player->GetShowcaseBlend() > 0.65f)
    {
        LastMousePos = MousePos;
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
    if (bLowHealth && Session == ENurserySessionState::Playing)
    {
        NurseryAudio::PlayDangerPulse(GetWorld());
    }

    const int32 Stage = Player->GetStage();
    const EPlayerSpecies PlayerSpecies = Player->GetPlayerSpecies();
    const FString BiteKey = Mode->GetKeybindLabel(ENurseryKeyAction::Bite);
    const FString SwallowKey = Mode->GetKeybindLabel(ENurseryKeyAction::Swallow);
    const FString AbilKey = Mode->GetKeybindLabel(ENurseryKeyAction::Ability);
    const FString InteractKey = Mode->GetKeybindLabel(ENurseryKeyAction::Interact);
    const FString PauseKey = Mode->GetKeybindLabel(ENurseryKeyAction::Pause);
    const FString HelpKey = Mode->GetKeybindLabel(ENurseryKeyAction::Help);

    // 3. Minimalist Top-Left Stat / Objective Whisper
    {
        const ENurserySpecies SpecKind = Player->IsClownfish() ? ENurserySpecies::Clownfish
            : (Player->IsMoray() ? ENurserySpecies::Moray : ENurserySpecies::CoralHind);
        const float BaseCm = Player->IsMoray() ? 150.f : NurseryRules::GetProfile(SpecKind).BodyLengthCm;
        const float SizeCm = BaseCm * (Player->GetCurrentScale() / NurseryRules::StageScale(1, PlayerSpecies));
        const FString MapTag = ANurseryPreviewMode::GetMapDisplayName(Mode->GetActiveMap(), bThai);
        DrawVecText(FString::Printf(TEXT("%s: %.0f cm   ·   %s: %.1fm   ·   %s   ·   %s   ·   [%s] %s"),
            FgPalette::Loc(bThai, TEXT("Size"), TEXT("ขนาด")), SizeCm,
            FgPalette::Loc(bThai, TEXT("Depth"), TEXT("ลึก")), DepthM, *MapTag,
            *Mode->GetTimeOfDayLabel(bThai),
            *PauseKey, FgPalette::Loc(bThai, TEXT("Menu"), TEXT("เมนู"))),
            20.f, 14.f, Mode->IsNightDiveActive() ? FgPalette::AquaAccent : FgPalette::TextWhite, 14, FallbackFont, true);
        DrawVecText(Mode->GetObjectiveText(Player),
            20.f, 38.f, FgPalette::GoldAccent, 14, FallbackFont, true);

        if (Player->IsInCreviceAmbush() && !Mode->IsRoundWon())
        {
            DrawVecText(FgPalette::Loc(bThai, TEXT("CREVICE AMBUSH  ·  +35% DMG · 2x STAMINA"),
                TEXT("ซุ่มซอกหิน  ·  พลังกัด +35% · ฟื้นสตามินา 2×")),
                20.f, 62.f, FgPalette::MorayEmerald, 14, FallbackFont, true);
        }
        else if (Player->IsInWhaleSlipstream())
        {
            DrawVecText(FgPalette::Loc(bThai,
                TEXT("WHALE SHARK SLIPSTREAM  ·  +28% SPEED · SAFE REFUGE"),
                TEXT("เกาะกระแสน้ำฉลามวาฬ  ·  เร็วขึ้น +28% · ปลอดภัยจากนักล่า")),
                20.f, 62.f, FgPalette::AquaAccent, 14, FallbackFont, true);
        }
        else if (Mode->IsWhaleSharkOverhead(Player))
        {
            DrawVecText(FgPalette::Loc(bThai, TEXT("WHALE SHARK GLIDING OVERHEAD"), TEXT("ฉลามวาฬยักษ์กำลังว่ายผ่านด้านบน")),
                20.f, 62.f, FgPalette::AquaAccent, 14, FallbackFont, true);
        }
        else if (Player->IsClownfish() && !Mode->IsRoundWon())
        {
            if (Mode->IsNestUnderThreat())
                DrawVecText(FgPalette::Loc(bThai, TEXT("! NEST UNDER THREAT — RETURN"), TEXT("! รังกำลังถูกคุกคาม — รีบกลับรัง")),
                    20.f, 62.f, FgPalette::HealthRed, 15, FallbackFont, true);
            else if (Mode->GetNestState() == ENestState::Eggs)
                DrawVecText(FString::Printf(TEXT("%s: %.1fs"), FgPalette::Loc(bThai, TEXT("Eggs Hatching"), TEXT("ไข่กำลังฟัก")), Mode->GetEggTimeRemaining()),
                    20.f, 62.f, FgPalette::GoldAccent, 14, FallbackFont, true);
            else if (Mode->GetNestState() == ENestState::Fry)
                DrawVecText(FString::Printf(TEXT("%s %d/3  ·  %s %d/3 ([%s])"),
                    FgPalette::Loc(bThai, TEXT("Fry Fed"), TEXT("ป้อนลูกปลา")), Mode->GetBroodFed(),
                    FgPalette::Loc(bThai, TEXT("Food"), TEXT("อาหาร")), Mode->GetProvisions(), *InteractKey),
                    20.f, 62.f, FgPalette::AquaAccent, 14, FallbackFont, true);
            else if (Mode->IsPlayerInShelter(Player->GetActorLocation()))
                DrawVecText(FgPalette::Loc(bThai, TEXT("SAFE IN SHELTER"), TEXT("ปลอดภัยในที่หลบภัย")),
                    20.f, 62.f, FgPalette::FoodGreen, 14, FallbackFont, true);
        }
    }

    // 4. Minimalist Top-Right Pills (Gold Biomass Coin + Timed Score + Optional FPS)
    {
        float RightX = Canvas->SizeX - 20.f;
        if (Mode->IsPerfVisible())
        {
            const float FrameMs = FMath::Max(0.1f, Mode->GetSmoothedFrameMs());
            const FString FpsStr = FString::Printf(TEXT("FPS: %.0f"), 1000.f / FrameMs);
            const FVector2D Fsz = MeasureVecText(FpsStr, 15, FallbackFont);
            RightX -= (Fsz.X + 20.f);
            DrawChamferPanel(RightX, 14.f, Fsz.X + 20.f, 28.f, 6.f, FgPalette::DarkCard, FgPalette::RimLight, 0.04f);
            DrawVecText(FpsStr, RightX + 10.f, 18.f, FgPalette::TextWhite, 15, FallbackFont, false);
            RightX -= 10.f;
        }
        {
            const FString BioStr = FString::FromInt(Player->GetBiomassScore());
            const FVector2D Bsz = MeasureVecText(BioStr, 16, FallbackFont);
            const float PillW = Bsz.X + 38.f;
            RightX -= PillW;
            DrawChamferPanel(RightX, 14.f, PillW, 28.f, 6.f, FgPalette::DarkCard, FgPalette::GoldAccent, 0.05f);
            DrawArcSegment(FVector2D(RightX + 15.f, 28.f), 0.f, 7.f, 0.f, 360.f, FgPalette::GoldAccent, FLinearColor(0.95f, 0.45f, 0.08f, 1.f));
            DrawVecText(BioStr, RightX + 28.f, 17.f, FgPalette::GoldAccent, 16, FallbackFont, false);
            RightX -= 10.f;
        }
        if (Mode->GetDiveMode() == ENurseryDiveMode::Timed)
        {
            const int32 TotalSec = FMath::CeilToInt(FMath::Max(0.f, Mode->GetTimedRemaining()));
            const FString TimeStr = FString::Printf(TEXT("%02d:%02d   ·   %d"), TotalSec / 60, TotalSec % 60, Mode->GetTimedScore(Player));
            const FVector2D Tsz = MeasureVecText(TimeStr, 15, FallbackFont);
            RightX -= (Tsz.X + 22.f);
            DrawChamferPanel(RightX, 14.f, Tsz.X + 22.f, 28.f, 6.f, FgPalette::DarkCard, FgPalette::GoldAccent, 0.05f);
            DrawVecText(TimeStr, RightX + 11.f, 18.f, FgPalette::GoldAccent, 15, FallbackFont, false);
        }
        else if (Mode->GetDiveMode() == ENurseryDiveMode::Survival)
        {
            const int32 CurSec = FMath::FloorToInt(Mode->GetSurvivalElapsed());
            const int32 BestSec = FMath::FloorToInt(Mode->GetBestSurvivalSeconds());
            const FString SurvStr = FString::Printf(TEXT("SURV %02d:%02d  ·  BEST %02d:%02d"),
                CurSec / 60, CurSec % 60, BestSec / 60, BestSec % 60);
            const FVector2D Ssz = MeasureVecText(SurvStr, 14, FallbackFont);
            RightX -= (Ssz.X + 22.f);
            DrawChamferPanel(RightX, 14.f, Ssz.X + 22.f, 28.f, 6.f, FgPalette::DarkCard, FgPalette::HealthRed, 0.05f);
            DrawVecText(SurvStr, RightX + 11.f, 18.f, FgPalette::HealthRed, 14, FallbackFont, false);
        }

        // #134 Compact Dive Contracts Tracker (3 whisper-clean rows top-right below pills!)
        const TArray<FDiveContract>& Contracts = Mode->GetActiveContracts();
        if (Contracts.Num() > 0 && Session == ENurserySessionState::Playing)
        {
            const float Cw = 276.f;
            const float Cx = Canvas->SizeX - Cw - 20.f;
            float Cy = 50.f;
            DrawVecText(FgPalette::Loc(bThai, TEXT("DIVE CONTRACTS"), TEXT("ภารกิจรอบนี้")),
                Cx + 6.f, Cy, FgPalette::GoldAccent, 11, FallbackFont, true);
            Cy += 16.f;
            for (const FDiveContract& C : Contracts)
            {
                const FLinearColor BorderCol = C.bCompleted ? FgPalette::MorayEmerald : FgPalette::WithAlpha(FgPalette::RimLight, 0.50f);
                DrawChamferPanel(Cx, Cy, Cw, 26.f, 5.f, FgPalette::WithAlpha(FgPalette::DarkCard, 0.84f), BorderCol, 0.03f);
                const FString Desc = ANurseryPreviewMode::GetContractDescription(C, bThai);
                DrawVecText(Desc, Cx + 10.f, Cy + 5.f, C.bCompleted ? FgPalette::MorayEmerald : FgPalette::TextWhite, 11, FallbackFont, false);
                const FString Prog = C.bCompleted
                    ? FString::Printf(TEXT("DONE +%d"), C.RewardPearls)
                    : FString::Printf(TEXT("%d/%d"), C.Progress, C.Target);
                const FVector2D Psz = MeasureVecText(Prog, 11, FallbackFont);
                DrawVecText(Prog, Cx + Cw - Psz.X - 10.f, Cy + 5.f, C.bCompleted ? FgPalette::GoldAccent : FgPalette::AquaAccent, 11, FallbackFont, true);
                Cy += 30.f;
            }
        }
    }

    // 4B. #146 AAA Top-Center Named Apex Boss HP Bar & Apex Bounty Slain Celebration Banner!
    if (Session == ENurserySessionState::Playing)
    {
        FString BossName, BossTitle;
        int32 BossCurHp = 0, BossMaxHp = 1;
        bool bBossEnraged = false;
        EApexBossId BossId = EApexBossId::None;
        if (Mode->HasActiveBossNearby(Player, BossName, BossTitle, BossCurHp, BossMaxHp, bBossEnraged, BossId))
        {
            const float Bw = FMath::Min(530.f, Canvas->SizeX - 560.f);
            const float Bh = 58.f;
            const float Bx = (Canvas->SizeX - Bw) * 0.5f;
            const float By = 68.f;
            const float Frac = FMath::Clamp(static_cast<float>(BossCurHp) / static_cast<float>(FMath::Max(1, BossMaxHp)), 0.f, 1.f);
            const float Pulse = 0.65f + 0.35f * FMath::Sin(TimeSec * (bBossEnraged ? 11.f : 4.f));
            const FLinearColor BorderCol = bBossEnraged
                ? FLinearColor(1.0f, 0.16f + 0.25f * Pulse, 0.14f, 1.f)
                : FgPalette::GoldAccent;

            DrawChamferPanel(Bx, By, Bw, Bh, 8.f,
                FLinearColor(0.06f, 0.014f, 0.020f, 0.90f), BorderCol, bBossEnraged ? 0.12f : 0.06f);

            const FString HeadLine = bBossEnraged
                ? FString::Printf(TEXT("%s  ·  %s"), *BossName, FgPalette::Loc(bThai, TEXT("ENRAGED!"), TEXT("คลั่งดุเดือด!")))
                : FString::Printf(TEXT("%s  ·  %s"), *BossName, *BossTitle);
            DrawVecText(HeadLine, Bx + 14.f, By + 8.f, bBossEnraged ? FgPalette::HealthRed : FgPalette::GoldAccent, 12, FallbackFont, true);

            const FString HpStr = FString::Printf(TEXT("%d / %d HP"), BossCurHp, BossMaxHp);
            const FVector2D Hpsz = MeasureVecText(HpStr, 12, FallbackFont);
            DrawVecText(HpStr, Bx + Bw - Hpsz.X - 14.f, By + 8.f, FgPalette::TextWhite, 12, FallbackFont, true);

            const float BarX = Bx + 14.f;
            const float BarY = By + 30.f;
            const float BarW = Bw - 28.f;
            const float BarH = 16.f;
            DrawRect(FLinearColor(0.03f, 0.02f, 0.03f, 0.96f), BarX, BarY, BarW, BarH);
            const FLinearColor FillCol = bBossEnraged
                ? FLinearColor(1.0f, 0.22f, 0.14f, 1.f)
                : FLinearColor(0.88f, 0.16f, 0.20f, 1.f);
            DrawRect(FillCol, BarX + 1.f, BarY + 1.f, (BarW - 2.f) * Frac, BarH - 2.f);
            DrawRect(FLinearColor(1.f, 0.72f, 0.45f, 0.35f), BarX + 1.f, BarY + 1.f, (BarW - 2.f) * Frac, 4.f);
            // 50% Enrage Phase notch marker!
            Canvas->K2_DrawLine(FVector2D(BarX + BarW * 0.5f, BarY - 2.f), FVector2D(BarX + BarW * 0.5f, BarY + BarH + 2.f),
                2.f, FgPalette::GoldAccent);
        }

        if (Mode->GetBossBannerTime() > 0.f)
        {
            const float Alpha = FMath::Clamp(Mode->GetBossBannerTime() / 0.8f, 0.f, 1.f);
            const FString BText = Mode->GetBossBannerText();
            const FVector2D Bsz = MeasureVecText(BText, 18, FallbackFont);
            const float Pw = Bsz.X + 46.f;
            const float Px = (Canvas->SizeX - Pw) * 0.5f;
            const float Py = 136.f;
            DrawChamferPanel(Px, Py, Pw, 44.f, 9.f,
                FLinearColor(0.14f, 0.04f, 0.02f, 0.94f * Alpha),
                FgPalette::WithAlpha(FgPalette::GoldAccent, Alpha), 0.10f * Alpha);
            DrawVecText(BText, Px + 23.f, Py + 11.f, FgPalette::WithAlpha(FgPalette::GoldAccent, Alpha), 18, FallbackFont, true);
        }
    }

    // 5. Sculpted Bottom-Center Gauge Cluster + #132 Feeding Frenzy Combo Bar
    DrawBottomCenterCluster(Player, Mode, FallbackFont);
    if (Session == ENurserySessionState::Playing && (Player->IsFrenzyActive() || Player->GetComboStreak() > 0))
    {
        const float Cx = Canvas->SizeX * 0.5f;
        const float Fy = Canvas->SizeY - 122.f;
        if (Player->IsFrenzyActive())
        {
            const float Frac = FMath::Clamp(Player->GetFrenzyTimeRemaining() / NurseryRules::FrenzyDurationSeconds, 0.f, 1.f);
            const float Pulse = 0.72f + 0.28f * FMath::Sin(TimeSec * 12.f);
            const FLinearColor FrenzyCol(1.0f, 0.62f + 0.22f * Pulse, 0.14f, 1.f);
            const float Bw = 340.f;
            DrawChamferPanel(Cx - Bw * 0.5f, Fy - 26.f, Bw, 42.f, 7.f,
                FLinearColor(0.16f, 0.06f, 0.01f, 0.90f), FrenzyCol, 0.10f);
            const FString Label = bThai
                ? FString::Printf(TEXT("โหมดคลั่ง FRENZY!  x%d  ·  %.1fวิ  ·  ดาเมจ +50%%"), Player->GetComboStreak(), Player->GetFrenzyTimeRemaining())
                : FString::Printf(TEXT("FEEDING FRENZY!  x%d  ·  %.1fs  ·  +50%% DMG"), Player->GetComboStreak(), Player->GetFrenzyTimeRemaining());
            const FVector2D Lsz = MeasureVecText(Label, 13, FallbackFont);
            DrawVecText(Label, Cx - Lsz.X * 0.5f, Fy - 22.f, FrenzyCol, 13, FallbackFont, true);
            DrawRect(FLinearColor(0.06f, 0.03f, 0.01f, 0.95f), Cx - Bw * 0.5f + 12.f, Fy + 2.f, Bw - 24.f, 8.f);
            DrawRect(FrenzyCol, Cx - Bw * 0.5f + 12.f, Fy + 2.f, (Bw - 24.f) * Frac, 8.f);
            // Subtle warm golden screen edge shimmer while in Frenzy (suppressed under Reduced Motion Accessibility mode!)
            if (!Mode->IsReducedMotionEnabled())
            {
                DrawRect(FLinearColor(1.0f, 0.68f, 0.12f, 0.12f * Pulse), 0.f, 0.f, Canvas->SizeX, 12.f);
                DrawRect(FLinearColor(1.0f, 0.68f, 0.12f, 0.12f * Pulse), 0.f, Canvas->SizeY - 12.f, Canvas->SizeX, 12.f);
            }
        }
        else
        {
            const float DecayFrac = FMath::Clamp(Player->GetComboTimer() / NurseryRules::ComboWindowSeconds, 0.f, 1.f);
            const float ChargeFrac = FMath::Clamp(static_cast<float>(Player->GetFrenzyCharge()) / static_cast<float>(NurseryRules::FrenzyChargeTarget), 0.f, 1.f);
            const float Bw = 248.f;
            DrawChamferPanel(Cx - Bw * 0.5f, Fy - 22.f, Bw, 36.f, 6.f, FgPalette::DarkCard, FgPalette::GoldAccent, 0.06f);
            const FString Label = FString::Printf(TEXT("COMBO x%d   ·   FRENZY %d/%d"),
                Player->GetComboStreak(), Player->GetFrenzyCharge(), NurseryRules::FrenzyChargeTarget);
            const FVector2D Lsz = MeasureVecText(Label, 12, FallbackFont);
            DrawVecText(Label, Cx - Lsz.X * 0.5f, Fy - 18.f, FgPalette::GoldAccent, 12, FallbackFont, true);
            DrawRect(FLinearColor(0.06f, 0.10f, 0.14f, 0.90f), Cx - Bw * 0.5f + 10.f, Fy + 2.f, Bw - 20.f, 5.f);
            DrawRect(FgPalette::AmberWarn, Cx - Bw * 0.5f + 10.f, Fy + 2.f, (Bw - 20.f) * ChargeFrac, 5.f);
            DrawRect(FgPalette::AquaAccent, Cx - Bw * 0.5f + 10.f, Fy + 8.f, (Bw - 20.f) * DecayFrac, 2.f);
        }
    }

    // #138 / #49 Interactive First-Dive Tutorial Card (Bottom-Left — zero center clutter!)
    if (Session == ENurserySessionState::Playing && Mode->IsTutorialActive() && !Mode->IsHelpVisible())
    {
        const int32 Step = Mode->GetTutorialStep();
        const float Tw = 356.f;
        const float Th = 92.f;
        const float Tx = 20.f;
        const float Ty = Canvas->SizeY - Th - 20.f;
        DrawChamferPanel(Tx, Ty, Tw, Th, 8.f, FgPalette::DarkBezel, FgPalette::AquaAccent, 0.05f);

        const FString HeaderStr = bThai
            ? FString::Printf(TEXT("ฝึกดำน้ำครั้งแรก  ·  ขั้นที่ %d / 5"), Step + 1)
            : FString::Printf(TEXT("FIRST DIVE TRAINING  ·  STEP %d / 5"), Step + 1);
        DrawVecText(HeaderStr, Tx + 14.f, Ty + 10.f, FgPalette::AquaAccent, 12, FallbackFont, true);
        DrawVecText(FgPalette::Loc(bThai, TEXT("[TAB] Skip"), TEXT("[TAB] ข้าม")),
            Tx + Tw - 78.f, Ty + 10.f, FgPalette::TextMuted, 11, FallbackFont, false);

        const FString FwdKey = Mode->GetKeybindLabel(ENurseryKeyAction::SwimForward);
        const FString SprKey = Mode->GetKeybindLabel(ENurseryKeyAction::Sprint);
        FString StepPrompt;
        if (Step == 0)
            StepPrompt = bThai ? FString::Printf(TEXT("กด [%s] ว่ายไปข้างหน้าและเลื่อนเมาส์หันทิศ"), *FwdKey)
                               : FString::Printf(TEXT("Swim forward with [%s] & steer with Mouse"), *FwdKey);
        else if (Step == 1)
            StepPrompt = bThai ? FString::Printf(TEXT("กด [%s] ค้างขณะว่ายเพื่อพุ่งเร่งความเร็ว"), *SprKey)
                               : FString::Printf(TEXT("Hold [%s] while swimming to Sprint Boost"), *SprKey);
        else if (Step == 2)
            StepPrompt = bThai ? FString::Printf(TEXT("กด [%s] เพื่อกัดเหยื่อ (กดค้างเพื่อคาบ)"), *BiteKey)
                               : FString::Printf(TEXT("Press [%s] to Bite prey (Hold to grab!)"), *BiteKey);
        else if (Step == 3)
            StepPrompt = bThai ? FString::Printf(TEXT("กด [%s] ใกล้อาหารหรือเหยื่อเพื่อกลืนและโตขึ้น"), *SwallowKey)
                               : FString::Printf(TEXT("Press [%s] near food/prey to Swallow & Grow"), *SwallowKey);
        else
            StepPrompt = bThai ? FString::Printf(TEXT("กด [%s] ใช้สกิลประจำสายพันธุ์ (รับ +40 ไข่มุก!)"), *AbilKey)
                               : FString::Printf(TEXT("Press [%s] to unleash Species Ability (+40 Pearls!)"), *AbilKey);

        DrawVecText(StepPrompt, Tx + 14.f, Ty + 34.f, FgPalette::TextWhite, 13, FallbackFont, true);
        const float StepBarFrac = Step <= 1 ? Mode->GetTutorialStepFrac() : (static_cast<float>(Step) / 5.f);
        DrawRect(FLinearColor(0.06f, 0.12f, 0.16f, 0.90f), Tx + 14.f, Ty + 66.f, Tw - 28.f, 8.f);
        DrawRect(FgPalette::GoldAccent, Tx + 14.f, Ty + 66.f, (Tw - 28.f) * FMath::Clamp(StepBarFrac, 0.08f, 1.f), 8.f);
    }

    // 6. World-Projected Shelter, Den & Guide Markers
    if (Mode->IsRivalContesting())
    {
        const FVector ScreenPos = Project(Mode->GetHideoutLocation());
        if (ScreenPos.Z > 0.f)
        {
            const float Mx = FMath::Clamp(ScreenPos.X, 60.f, Canvas->SizeX - 160.f);
            const float My = FMath::Clamp(ScreenPos.Y, 80.f, Canvas->SizeY - 120.f);
            DrawVecText(FgPalette::Loc(bThai, TEXT("HIDE SHELTER"), TEXT("ที่หลบภัย")), Mx, My, FgPalette::FoodGreen, 14, FallbackFont, true);
        }
    }

    if (Mode->GetDiveMode() == ENurseryDiveMode::Nursery && !Player->IsClownfish() && Stage == 3 && !Mode->IsRoundWon())
    {
        const FVector DenScreen = Project(Mode->GetDenLocation());
        if (DenScreen.Z > 0.f)
        {
            const float Mx = FMath::Clamp(DenScreen.X, 60.f, Canvas->SizeX - 160.f);
            const float My = FMath::Clamp(DenScreen.Y, 80.f, Canvas->SizeY - 120.f);
            DrawVecText(Mode->IsDenGuardCleared()
                ? FgPalette::Loc(bThai, TEXT("DEN · HOLD 12s"), TEXT("โพรงจ่าฝูง · ยึด 12 วิ"))
                : FgPalette::Loc(bThai, TEXT("DEN · GUARDED"), TEXT("โพรงจ่าฝูง · มีผู้เฝ้า")),
                Mx, My, FgPalette::GoldAccent, 14, FallbackFont, true);
        }

        const float HoldFrac = FMath::Clamp(Mode->GetDenHoldTime() / NurseryRules::DenHoldRequiredSeconds, 0.f, 1.f);
        if (HoldFrac > 0.005f)
        {
            const float BarW = 220.f;
            const float Bx = (Canvas->SizeX - BarW) * 0.5f;
            const float By = 78.f;
            DrawPill(Bx, By, BarW, 14.f, FgPalette::DarkBezel, FgPalette::GoldAccent);
            DrawRect(FgPalette::GoldAccent, Bx + 2.f, By + 2.f, (BarW - 4.f) * HoldFrac, 10.f);
            DrawVecText(FString::Printf(TEXT("%s %.1fs"), FgPalette::Loc(bThai, TEXT("CLAIMING DEN"), TEXT("กำลังยึดโพรง")), Mode->GetDenHoldTime()),
                Bx + 34.f, By - 22.f, FgPalette::GoldAccent, 14, FallbackFont, true);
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
            DrawVecText(GuideLabel, Screen.X + 12.f, Screen.Y - 10.f, GuideColor, 13, FallbackFont, true);
        }
    }

    // 7. Contextual Eat / Hold Prompts
    const FMealPrompt Meal = Mode->QueryPlayerMeal(Player);
    if (Mode->IsHoldingPrey() && !Mode->IsRoundWon())
    {
        const FString HoldText = FString::Printf(TEXT("%s %s  ·  [%s] %s  ·  %s [%s]"),
            FgPalette::Loc(bThai, TEXT("HOLDING"), TEXT("กำลังคาบ")),
            *Mode->GetHeldPreyName().ToUpper(),
            *SwallowKey,
            FgPalette::Loc(bThai, TEXT("SWALLOW"), TEXT("กลืน")),
            FgPalette::Loc(bThai, TEXT("RELEASE"), TEXT("ปล่อย")),
            *BiteKey);
        const FVector2D Tsz = MeasureVecText(HoldText, 15, FallbackFont);
        DrawVecText(HoldText, (Canvas->SizeX - Tsz.X) * 0.5f, Canvas->SizeY - 140.f, FgPalette::GoldAccent, 15, FallbackFont, true);
    }
    else if (Meal.bAvailable && !Mode->IsRoundWon())
    {
        const FString Prompt = FString::Printf(TEXT("[%s] %s"), *SwallowKey, *Meal.Label.ToUpper());
        const FVector2D Tsz = MeasureVecText(Prompt, 15, FallbackFont);
        DrawVecText(Prompt, (Canvas->SizeX - Tsz.X) * 0.5f, Canvas->SizeY - 140.f, FgPalette::AquaAccent, 15, FallbackFont, true);
    }

    // 8. Top-Center Victory / Evolution / Threat Banner
    if (Mode->IsRoundWon())
    {
        const FString Banner = Mode->GetDiveMode() == ENurseryDiveMode::Timed
            ? FString::Printf(TEXT("%s %d/100  ·  [R]"), FgPalette::Loc(bThai, TEXT("VICTORY! SCORE"), TEXT("ชนะแล้ว! คะแนน")), Mode->GetTimedScore(Player))
            : FgPalette::Loc(bThai, TEXT("APEX STAGE 4!  ·  PRESS [R] TO PLAY AGAIN"), TEXT("ถึงขั้นสูงสุด STAGE 4!  ·  กด [R] เล่นอีกครั้ง"));
        const FVector2D Tsz = MeasureVecText(Banner, 24, FallbackFont);
        DrawVecText(Banner, (Canvas->SizeX - Tsz.X) * 0.5f, 38.f, FgPalette::GoldAccent, 24, FallbackFont, true);
    }
    else if (Mode->IsRoundLost())
    {
        const int32 SurvSec = FMath::FloorToInt(Mode->GetSurvivalElapsed());
        const FString Banner = Mode->GetDiveMode() == ENurseryDiveMode::Survival
            ? FString::Printf(TEXT("%s %02d:%02d  ·  [R]"), FgPalette::Loc(bThai, TEXT("DEVOURED · SURVIVED"), TEXT("ถูกกินแล้ว · รอดชีวิตได้")), SurvSec / 60, SurvSec % 60)
            : FString::Printf(TEXT("%s %d/100  ·  [R]"), FgPalette::Loc(bThai, TEXT("TIME UP · SCORE"), TEXT("หมดเวลา · คะแนน")), Mode->GetTimedScore(Player));
        const FVector2D Tsz = MeasureVecText(Banner, 24, FallbackFont);
        DrawVecText(Banner, (Canvas->SizeX - Tsz.X) * 0.5f, 38.f, FgPalette::HealthRed, 24, FallbackFont, true);
    }
    else if (Mode->GetOceanEventBannerTime() > 0.f)
    {
        const FString EvText = Mode->GetOceanEventBannerText();
        const FVector2D Esv = MeasureVecText(EvText, 18, FallbackFont);
        const float PillW = Esv.X + 36.f;
        const float PillX = (Canvas->SizeX - PillW) * 0.5f;
        const FLinearColor EvAccent = Mode->GetActiveOceanEvent() == EOceanEventKind::SharkRaid
            ? FgPalette::HealthRed
            : (Mode->GetActiveOceanEvent() == EOceanEventKind::GiantCarcass ? FgPalette::GoldAccent : FgPalette::AquaAccent);
        DrawChamferPanel(PillX, 34.f, PillW, 38.f, 8.f, FgPalette::DarkBezel, EvAccent, 0.06f);
        DrawVecText(EvText, PillX + 18.f, 43.f, EvAccent, 18, FallbackFont, true);
    }
    else if (Mode->GetDiscoveryBannerTime() > 0.f)
    {
        const FString DiscText = Mode->GetDiscoveryBannerText();
        const FVector2D Dsz = MeasureVecText(DiscText, 17, FallbackFont);
        const float PillW = Dsz.X + 36.f;
        const float PillX = (Canvas->SizeX - PillW) * 0.5f;
        DrawChamferPanel(PillX, 34.f, PillW, 38.f, 8.f, FgPalette::DarkBezel, FgPalette::MorayEmerald, 0.07f);
        DrawVecText(DiscText, PillX + 18.f, 43.f, FgPalette::MorayEmerald, 17, FallbackFont, true);
    }
    else if (Mode->GetContractToastTime() > 0.f)
    {
        const FString CText = Mode->GetContractToastText();
        const FVector2D Csz = MeasureVecText(CText, 16, FallbackFont);
        const float PillW = Csz.X + 36.f;
        const float PillX = (Canvas->SizeX - PillW) * 0.5f;
        DrawChamferPanel(PillX, 34.f, PillW, 38.f, 8.f, FgPalette::DarkBezel, FgPalette::GoldAccent, 0.07f);
        DrawVecText(CText, PillX + 18.f, 44.f, FgPalette::GoldAccent, 16, FallbackFont, true);
    }
    else if (Mode->GetTutorialDoneBannerTime() > 0.f)
    {
        const FString TText = FgPalette::Loc(bThai,
            TEXT("FIRST DIVE TRAINING COMPLETE!  +40 PEARLS FOR EVOLUTION LAB"),
            TEXT("ผ่านการฝึกดำน้ำครั้งแรกแล้ว!  รับ +40 ไข่มุกไว้อัปเกรดที่ศูนย์วิวัฒนาการ"));
        const FVector2D Tsz = MeasureVecText(TText, 16, FallbackFont);
        const float PillW = Tsz.X + 36.f;
        const float PillX = (Canvas->SizeX - PillW) * 0.5f;
        DrawChamferPanel(PillX, 34.f, PillW, 38.f, 8.f, FgPalette::DarkBezel, FgPalette::GoldAccent, 0.08f);
        DrawVecText(TText, PillX + 18.f, 44.f, FgPalette::GoldAccent, 16, FallbackFont, true);
    }
    else if (Player->GetGrowthBannerTime() > 0.f)
    {
        const FString Banner = FString::Printf(TEXT("STAGE %d  ·  %s %d"), Stage, FgPalette::Loc(bThai, TEXT("DAMAGE"), TEXT("พลังกัด")), Player->GetBiteDamage());
        const FVector2D Tsz = MeasureVecText(Banner, 26, FallbackFont);
        DrawVecText(Banner, (Canvas->SizeX - Tsz.X) * 0.5f, 42.f, FgPalette::GoldAccent, 26, FallbackFont, true);
    }
    else if (bLowHealth)
    {
        const FString Warn = FgPalette::Loc(bThai, TEXT("LOW HEALTH — EAT OR RETREAT"), TEXT("เลือดต่ำมาก — รีบหาอาหารหรือหนี!"));
        const FVector2D Tsz = MeasureVecText(Warn, 18, FallbackFont);
        DrawVecText(Warn, (Canvas->SizeX - Tsz.X) * 0.5f, 44.f, FgPalette::HealthRed, 18, FallbackFont, true);
    }
    else if (Player->GetLeviathanDeflectTime() > 0.f)
    {
        const FString Warn = FgPalette::Loc(bThai,
            TEXT("WHALE SHARK TOO MASSIVE TO BITE! RIDE ITS SLIPSTREAM INSTEAD"),
            TEXT("ฉลามวาฬตัวใหญ่เกินกว่าจะกัดได้! ว่ายเกาะกระแสน้ำด้านข้างเพื่อเร่งความเร็ว"));
        const FVector2D Tsz = MeasureVecText(Warn, 16, FallbackFont);
        DrawVecText(Warn, (Canvas->SizeX - Tsz.X) * 0.5f, 44.f, FgPalette::AquaAccent, 16, FallbackFont, true);
    }
    else if (Mode->IsPlayerThreatened() && !Mode->IsRoundWon())
    {
        const FString Warn = FString::Printf(TEXT("%s [%s] %s"),
            FgPalette::Loc(bThai, TEXT("! PREDATOR STALKING — USE"), TEXT("! นักล่ากำลังไล่ล่า — กด")),
            *AbilKey,
            FgPalette::Loc(bThai, TEXT("OR EVADE"), TEXT("หรือหลบหนี")));
        const FVector2D Tsz = MeasureVecText(Warn, 16, FallbackFont);
        DrawVecText(Warn, (Canvas->SizeX - Tsz.X) * 0.5f, 44.f, FgPalette::GoldAccent, 16, FallbackFont, true);
    }

    // 9. Bite Teeth Crosshair, Suction Ring & Floating Damage Numbers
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
        DrawVecText(FString::FromInt(Popup.Amount), ScreenPos.X, ScreenPos.Y - (1.f - Alpha) * 36.f,
            FLinearColor(1.f, 0.86f, 0.28f, Alpha), 22, FallbackFont, true);
    }

    // 9B. #151 Directional Accessibility Audio Subtitles (bottom-center above gauge cluster) & #152 Achievement Unlocked Toast!
    if (Session == ENurserySessionState::Playing && Mode->IsAudioSubtitlesEnabled())
    {
        const TArray<FAudioSubtitleEntry>& Subs = Mode->GetActiveSubtitles();
        float SubY = Canvas->SizeY - 178.f;
        for (int32 s = Subs.Num() - 1; s >= 0; --s)
        {
            const FAudioSubtitleEntry& E = Subs[s];
            const float Alpha = FMath::Clamp(E.TimeRemaining / 0.65f, 0.f, 1.f);
            const FVector2D Ssz = MeasureVecText(E.Text, 13, FallbackFont);
            const float Pw = Ssz.X + 28.f;
            const float Px = (Canvas->SizeX - Pw) * 0.5f;
            DrawChamferPanel(Px, SubY, Pw, 26.f, 5.f,
                FLinearColor(0.008f, 0.014f, 0.024f, 0.88f * Alpha),
                FgPalette::WithAlpha(E.Color, 0.78f * Alpha), 0.03f * Alpha);
            DrawVecText(E.Text, Px + 14.f, SubY + 5.f, FgPalette::WithAlpha(E.Color, Alpha), 13, FallbackFont, true);
            SubY -= 30.f;
        }
    }

    if (Mode->GetAchievementToastTime() > 0.f)
    {
        const float Alpha = FMath::Clamp(Mode->GetAchievementToastTime() / 0.7f, 0.f, 1.f);
        const float Tw = 356.f, Th = 62.f;
        const float Tx = Canvas->SizeX - Tw - 22.f;
        const float Ty = Canvas->SizeY - Th - 22.f;
        DrawChamferPanel(Tx, Ty, Tw, Th, 9.f,
            FLinearColor(0.05f, 0.09f, 0.14f, 0.95f * Alpha),
            FgPalette::WithAlpha(FgPalette::GoldAccent, Alpha), 0.10f * Alpha);
        DrawArcSegment(FVector2D(Tx + 28.f, Ty + 31.f), 0.f, 14.f, 0.f, 360.f,
            FgPalette::WithAlpha(FgPalette::GoldAccent, Alpha),
            FgPalette::WithAlpha(FLinearColor(0.95f, 0.45f, 0.08f, 1.f), Alpha));
        DrawVecText(FgPalette::Loc(bThai, TEXT("TROPHY UNLOCKED  ·  +20 PEARLS"), TEXT("ปลดล็อกถ้วยรางวัล  ·  +20 ไข่มุก")),
            Tx + 52.f, Ty + 8.f, FgPalette::WithAlpha(FgPalette::GoldAccent, Alpha), 10, FallbackFont, true);
        DrawVecText(Mode->GetAchievementToastTitle(), Tx + 52.f, Ty + 24.f,
            FgPalette::WithAlpha(FgPalette::TextWhite, Alpha), 14, FallbackFont, true);
        DrawVecText(Mode->GetAchievementToastDesc(), Tx + 52.f, Ty + 43.f,
            FgPalette::WithAlpha(FgPalette::AquaAccent, Alpha), 10, FallbackFont, false);
    }

    // 10. Pause Modal (Mouse-Clickable + Full Gamepad Navigation + Tabbed Settings + Custom Aquatic Cursor!)
    if (Session == ENurserySessionState::Paused)
    {
        DrawPauseModal(Mode, FallbackFont);
        ProcessMenuMouseAndRebind(PC, Player, Mode);
        ProcessGamepadUiNavigation(PC, Player, Mode);
        if (!bGamepadNavActive)
            DrawCustomCursor(!ActiveHoveredKeyId.IsEmpty(), false);
        LastMousePos = MousePos;
        return;
    }

    // 11. Toggleable Dynamic Controls Overlay ([H])
    if (Mode->IsHelpVisible())
    {
        const float Hx = 20.f;
        const float Hy = 94.f;
        DrawChamferPanel(Hx, Hy, 464.f, 236.f, 8.f, FgPalette::DarkBezel, FgPalette::RimLight, 0.04f);
        DrawVecText(FString::Printf(TEXT("%s  ([%s] %s)"),
            FgPalette::Loc(bThai, TEXT("CONTROLS"), TEXT("ปุ่มควบคุม")),
            *HelpKey, FgPalette::Loc(bThai, TEXT("CLOSE"), TEXT("ปิด"))),
            Hx + 16.f, Hy + 10.f, FgPalette::GoldAccent, 15, FallbackFont, false);

        const FString MoveLine = FString::Printf(TEXT("[%s/%s/%s/%s] %s  |  [%s/%s] %s"),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimForward),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimBackward),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SteerLeft),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SteerRight),
            FgPalette::Loc(bThai, TEXT("Swim & Steer"), TEXT("ว่ายและเลี้ยว")),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimUp),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimDown),
            FgPalette::Loc(bThai, TEXT("Up/Down"), TEXT("ขึ้น/ลง")));
        DrawVecText(MoveLine, Hx + 16.f, Hy + 40.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] %s"),
            *Mode->GetKeybindLabel(ENurseryKeyAction::Sprint),
            FgPalette::Loc(bThai, TEXT("Sprint"), TEXT("เร่งว่าย")),
            *BiteKey,
            FgPalette::Loc(bThai, TEXT("Bite / Hold Prey"), TEXT("กัด / คาบเหยื่อ"))),
            Hx + 16.f, Hy + 66.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] %s"),
            *SwallowKey,
            FgPalette::Loc(bThai, TEXT("Swallow / Eat"), TEXT("กลืน / กินอาหาร")),
            *InteractKey,
            FgPalette::Loc(bThai, TEXT("Tend Nest"), TEXT("วางไข่ / ป้อนลูกปลา"))),
            Hx + 16.f, Hy + 92.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s"),
            *AbilKey,
            FgPalette::Loc(bThai, TEXT("Species Ability (Lunge / Dart / Coil)"), TEXT("สกิลสายพันธุ์ (พุ่งกัด / พุ่งหนี / ฉก)"))),
            Hx + 16.f, Hy + 118.f, FgPalette::GoldAccent, 13, FallbackFont, false);

        DrawVecText(FgPalette::Loc(bThai, TEXT("Mouse Wheel : Zoom camera in / out"), TEXT("ลูกกลิ้งเมาส์ : ซูมกล้องเข้า-ออก")),
            Hx + 16.f, Hy + 144.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] %s  |  [%s] FPS"),
            *PauseKey,
            FgPalette::Loc(bThai, TEXT("Pause"), TEXT("พักเกม")),
            *Mode->GetKeybindLabel(ENurseryKeyAction::PhotoMode),
            FgPalette::Loc(bThai, TEXT("Photo Mode"), TEXT("ถ่ายภาพ")),
            *Mode->GetKeybindLabel(ENurseryKeyAction::PerfFps)),
            Hx + 16.f, Hy + 170.f, FgPalette::AquaAccent, 13, FallbackFont, false);

        DrawVecText(FgPalette::Loc(bThai,
            TEXT("Tip: Press Pause -> Main Hub to change Fish, Map, or Mode"),
            TEXT("หมายเหตุ: กดพักเกม -> กลับหน้าหลัก เพื่อเปลี่ยนปลา แผนที่ หรือโหมด")),
            Hx + 16.f, Hy + 198.f, FgPalette::MorayEmerald, 12, FallbackFont, false);
    }

    LastMousePos = MousePos;
}
