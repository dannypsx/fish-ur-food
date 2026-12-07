#include "NurseryHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Fonts/CompositeFont.h"
#include "Fonts/FontCache.h"
#include "Fonts/FontMeasure.h"
#include "Fonts/SlateFontInfo.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "GameFramework/PlayerController.h"
#include "HAL/FileManager.h"
#include "InputCoreTypes.h"
#include "Misc/Paths.h"
#include "NurseryAudio.h"
#include "NurseryPreviewMode.h"

namespace FgPalette
{
    // Canonical Fantasy Soft Ocean Sanctuary palette (DESIGN.md: ABZU x Ori x Endless Ocean)
    const FLinearColor SeaMist(0.006f, 0.048f, 0.072f, 1.00f);
    const FLinearColor Ivory(0.99f, 0.98f, 0.94f, 1.00f);
    const FLinearColor PearlGold(0.99f, 0.88f, 0.58f, 1.00f);
    const FLinearColor OpalFoam(0.68f, 0.97f, 0.91f, 1.00f);
    const FLinearColor SoftMint(0.88f, 0.97f, 0.95f, 1.00f);
    const FLinearColor CoralPeach(1.00f, 0.76f, 0.66f, 1.00f);
    const FLinearColor DeepInk(0.016f, 0.062f, 0.086f, 1.00f);

    const FLinearColor DarkBezel(0.006f, 0.042f, 0.064f, 0.90f);
    const FLinearColor DarkCard(0.008f, 0.038f, 0.058f, 0.84f);
    const FLinearColor ButtonIdle(0.008f, 0.046f, 0.070f, 0.78f);
    const FLinearColor ButtonHover(0.018f, 0.098f, 0.132f, 0.90f);
    const FLinearColor ButtonActive(0.014f, 0.088f, 0.120f, 0.92f);
    const FLinearColor RimLight(0.68f, 0.95f, 0.90f, 0.42f);
    const FLinearColor HealthRed(0.90f, 0.16f, 0.18f, 0.98f);
    const FLinearColor HealthEmpty(0.18f, 0.05f, 0.06f, 0.90f);
    const FLinearColor FoodGreen(0.46f, 0.88f, 0.14f, 0.98f);
    const FLinearColor FoodEmpty(0.07f, 0.15f, 0.05f, 0.90f);
    const FLinearColor StaminaGold(0.98f, 0.76f, 0.12f, 0.98f);
    const FLinearColor StaminaEmpty(0.07f, 0.09f, 0.12f, 0.92f);
    const FLinearColor ExpSilver(0.90f, 0.94f, 0.98f, 0.96f);
    const FLinearColor AquaAccent(0.24f, 0.94f, 0.98f, 0.98f);
    const FLinearColor GoldAccent(0.99f, 0.86f, 0.46f, 0.98f);
    const FLinearColor AmberWarn(1.00f, 0.68f, 0.28f, 0.98f);
    const FLinearColor MorayEmerald(0.28f, 0.94f, 0.62f, 0.98f);
    const FLinearColor AbyssBlue(0.54f, 0.78f, 1.00f, 0.98f);
    const FLinearColor TextWhite(0.99f, 0.98f, 0.94f, 1.00f);
    const FLinearColor TextMuted(0.82f, 0.94f, 0.92f, 0.88f);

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

    // Dedicated sleek Regular/Light editorial font for frameless Subnautica 2 / ABZU typography (zero chunky wall of bold!)
    const FString LatinReg = FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Regular.ttf");
    const FString LatinLight = FPaths::EngineContentDir() / TEXT("Slate/Fonts/Roboto-Light.ttf");
    const FString LightLatinPath = IFileManager::Get().FileExists(*LatinReg) ? LatinReg : (IFileManager::Get().FileExists(*LatinLight) ? LatinLight : LatinPath);
    const FString ThaiWinReg = TEXT("C:/Windows/Fonts/LeelawUI.ttf");
    const FString LightThaiPath = IFileManager::Get().FileExists(*ThaiWinReg) ? ThaiWinReg : ThaiPath;
    if (IFileManager::Get().FileExists(*LightLatinPath))
    {
        UFont* EditorialFont = NewObject<UFont>(this);
        EditorialFont->FontCacheType = EFontCacheType::Runtime;
        EditorialFont->LegacyFontSize = 18;
        FCompositeFont& Comp = EditorialFont->GetMutableInternalCompositeFont();
        FTypefaceEntry LatinEntry;
        LatinEntry.Name = FName("Default");
        LatinEntry.Font = FFontData(LightLatinPath, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
        Comp.DefaultTypeface.Fonts.Add(MoveTemp(LatinEntry));

        if (IFileManager::Get().FileExists(*LightThaiPath))
        {
            FCompositeSubFont ThaiSub;
            ThaiSub.CharacterRanges.Add(FInt32Range::Inclusive(0x0E00, 0x0E7F));
            FTypefaceEntry ThaiEntry;
            ThaiEntry.Name = FName("Default");
            ThaiEntry.Font = FFontData(LightThaiPath, EFontHinting::Default, EFontLoadingPolicy::LazyLoad);
            ThaiSub.Typeface.Fonts.Add(MoveTemp(ThaiEntry));
            Comp.SubTypefaces.Add(MoveTemp(ThaiSub));
        }
        LightFont = EditorialFont;
    }
}

FVector2D ANurseryHUD::MeasureVecText(const FString& Text, int32 PixelSize, UFont* FallbackFont) const
{
    const int32 EffPx = FMath::Clamp(FMath::RoundToInt(static_cast<float>(PixelSize) * CachedTextScale), 8, 42);
    if (VectorFont && FSlateApplication::IsInitialized())
    {
        if (!FMath::IsNearlyEqual(CachedMeasureTextScale, CachedTextScale, 0.001f) || TextMeasureCache.Num() > 512)
        {
            TextMeasureCache.Reset();
            CachedMeasureTextScale = CachedTextScale;
        }
        const FNurseryTextMeasureKey CacheKey{ Text, EffPx, 0 };
        if (const FVector2D* Cached = TextMeasureCache.Find(CacheKey))
        {
            return *Cached;
        }
        if (FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer())
        {
            FSlateFontInfo FontInfo(VectorFont.Get(), EffPx);
            const FVector2D Measured = Renderer->GetFontMeasureService()->Measure(Text, FontInfo);
            TextMeasureCache.Add(CacheKey, Measured);
            return Measured;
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
        if (FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer())
        {
            FShapedGlyphSequenceRef Shaped = Renderer->GetFontCache()->ShapeUnidirectionalText(
                Text, FontInfo, 1.0f, TextBiDi::ETextDirection::LeftToRight, ETextShapingMethod::FullShaping);
            FCanvasShapedTextItem Item(FVector2D(X, Y), Shaped, Color);
            Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, Color.A * 0.68f), FVector2D(1.5f, 1.9f));
            Canvas->DrawItem(Item);
            return;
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

void ANurseryHUD::DrawHGrad(float X, float Y, float W, float H, const FLinearColor& Color, float A0, float A1)
{
    if (!Canvas || W <= 1.f || H <= 1.f || (A0 <= 0.002f && A1 <= 0.002f))
        return;
    // Single batched smoothstep vertex-colored triangle strip (1 DrawItem instead of up to 220 DrawRect calls!)
    constexpr int32 Segs = 8;
    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(Segs * 2);
    for (int32 i = 0; i < Segs; ++i)
    {
        const float T0 = static_cast<float>(i) / static_cast<float>(Segs);
        const float T1 = static_cast<float>(i + 1) / static_cast<float>(Segs);
        const float Alpha0 = FMath::Lerp(A0, A1, FMath::SmoothStep(0.f, 1.f, T0));
        const float Alpha1 = FMath::Lerp(A0, A1, FMath::SmoothStep(0.f, 1.f, T1));
        if (Alpha0 <= 0.001f && Alpha1 <= 0.001f)
            continue;
        const float X0 = X + W * T0;
        const float X1 = X + W * T1;
        const FLinearColor C0(Color.R, Color.G, Color.B, Alpha0);
        const FLinearColor C1(Color.R, Color.G, Color.B, Alpha1);
        FCanvasUVTri TriA, TriB;
        TriA.V0_Pos = FVector2D(X0, Y);     TriA.V0_Color = C0;
        TriA.V1_Pos = FVector2D(X1, Y);     TriA.V1_Color = C1;
        TriA.V2_Pos = FVector2D(X1, Y + H); TriA.V2_Color = C1;
        TriB.V0_Pos = FVector2D(X0, Y);     TriB.V0_Color = C0;
        TriB.V1_Pos = FVector2D(X1, Y + H); TriB.V1_Color = C1;
        TriB.V2_Pos = FVector2D(X0, Y + H); TriB.V2_Color = C0;
        TriA.V0_UV = TriA.V1_UV = TriA.V2_UV = TriB.V0_UV = TriB.V1_UV = TriB.V2_UV = FVector2D::ZeroVector;
        Tris.Add(TriA);
        Tris.Add(TriB);
    }
    if (Tris.Num() > 0)
    {
        FCanvasTriangleItem Batch(Tris, GWhiteTexture);
        Batch.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Batch);
    }
}

void ANurseryHUD::DrawVGrad(float X, float Y, float W, float H, const FLinearColor& Color, float A0, float A1)
{
    if (!Canvas || W <= 1.f || H <= 1.f || (A0 <= 0.002f && A1 <= 0.002f))
        return;
    // Single batched smoothstep vertex-colored triangle strip (1 DrawItem instead of up to 180 DrawRect calls!)
    constexpr int32 Segs = 8;
    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(Segs * 2);
    for (int32 i = 0; i < Segs; ++i)
    {
        const float T0 = static_cast<float>(i) / static_cast<float>(Segs);
        const float T1 = static_cast<float>(i + 1) / static_cast<float>(Segs);
        const float Alpha0 = FMath::Lerp(A0, A1, FMath::SmoothStep(0.f, 1.f, T0));
        const float Alpha1 = FMath::Lerp(A0, A1, FMath::SmoothStep(0.f, 1.f, T1));
        if (Alpha0 <= 0.001f && Alpha1 <= 0.001f)
            continue;
        const float Y0 = Y + H * T0;
        const float Y1 = Y + H * T1;
        const FLinearColor C0(Color.R, Color.G, Color.B, Alpha0);
        const FLinearColor C1(Color.R, Color.G, Color.B, Alpha1);
        FCanvasUVTri TriA, TriB;
        TriA.V0_Pos = FVector2D(X, Y0);     TriA.V0_Color = C0;
        TriA.V1_Pos = FVector2D(X + W, Y0); TriA.V1_Color = C0;
        TriA.V2_Pos = FVector2D(X + W, Y1); TriA.V2_Color = C1;
        TriB.V0_Pos = FVector2D(X, Y0);     TriB.V0_Color = C0;
        TriB.V1_Pos = FVector2D(X + W, Y1); TriB.V1_Color = C1;
        TriB.V2_Pos = FVector2D(X, Y1);     TriB.V2_Color = C1;
        TriA.V0_UV = TriA.V1_UV = TriA.V2_UV = TriB.V0_UV = TriB.V1_UV = TriB.V2_UV = FVector2D::ZeroVector;
        Tris.Add(TriA);
        Tris.Add(TriB);
    }
    if (Tris.Num() > 0)
    {
        FCanvasTriangleItem Batch(Tris, GWhiteTexture);
        Batch.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Batch);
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
        if (FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer())
        {
            FShapedGlyphSequenceRef Shaped = Renderer->GetFontCache()->ShapeUnidirectionalText(
                Text, FontInfo, 1.0f, TextBiDi::ETextDirection::LeftToRight, ETextShapingMethod::FullShaping);
            FCanvasShapedTextItem Item(FVector2D(X, Y), Shaped, Color);
            Canvas->DrawItem(Item);
            return;
        }
        FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Color);
        Canvas->DrawItem(Item);
        return;
    }
    DrawText(Text, Color, X, Y, FallbackFont, FMath::Max(0.75f, EffPx / 13.f));
}

void ANurseryHUD::DrawSoftVecText(const FString& Text, float X, float Y, const FLinearColor& Color,
    int32 PixelSize, UFont* FallbackFont, float ShadowAlpha)
{
    if (!Canvas || Text.IsEmpty() || Color.A <= 0.01f)
        return;
    const int32 EffPx = FMath::Clamp(FMath::RoundToInt(static_cast<float>(PixelSize) * CachedTextScale), 8, 42);
    if (VectorFont && FSlateApplication::IsInitialized())
    {
        // Zero harsh black stroke — airy soft teal shadow + full HarfBuzz Thai shaping (Ori / ABZU / Endless Ocean!)
        FSlateFontInfo FontInfo(VectorFont.Get(), EffPx);
        if (FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer())
        {
            FShapedGlyphSequenceRef Shaped = Renderer->GetFontCache()->ShapeUnidirectionalText(
                Text, FontInfo, 1.0f, TextBiDi::ETextDirection::LeftToRight, ETextShapingMethod::FullShaping);
            FCanvasShapedTextItem Item(FVector2D(X, Y), Shaped, Color);
            Item.EnableShadow(FLinearColor(0.006f, 0.026f, 0.042f, Color.A * ShadowAlpha), FVector2D(1.3f, 2.0f));
            Canvas->DrawItem(Item);
            return;
        }
        FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Color);
        Item.EnableShadow(FLinearColor(0.006f, 0.026f, 0.042f, Color.A * ShadowAlpha), FVector2D(1.3f, 2.0f));
        Canvas->DrawItem(Item);
        return;
    }
    const float Scale = FMath::Max(0.75f, EffPx / 13.f);
    DrawText(Text, FLinearColor(0.006f, 0.026f, 0.042f, Color.A * ShadowAlpha), X + 1.4f, Y + 1.8f, FallbackFont, Scale);
    DrawText(Text, Color, X, Y, FallbackFont, Scale);
}

static bool ContainsThaiScript(const FString& Text)
{
    for (TCHAR Ch : Text)
    {
        if (Ch >= 0x0E00 && Ch <= 0x0E7F)
            return true;
    }
    return false;
}

FVector2D ANurseryHUD::MeasureAiryText(const FString& Text, int32 PixelSize, UFont* FallbackFont, int32 LetterSpacing) const
{
    const int32 EffPx = FMath::Clamp(FMath::RoundToInt(static_cast<float>(PixelSize) * CachedTextScale), 8, 48);
    UFont* UseFont = LightFont ? LightFont.Get() : VectorFont.Get();
    if (UseFont && FSlateApplication::IsInitialized())
    {
        // Apply luxury tracking to Latin only so HarfBuzz Thai combining marks stay 100% locked!
        const int32 SafeSpacing = ContainsThaiScript(Text) ? 0 : LetterSpacing;
        if (!FMath::IsNearlyEqual(CachedMeasureTextScale, CachedTextScale, 0.001f) || TextMeasureCache.Num() > 512)
        {
            TextMeasureCache.Reset();
            CachedMeasureTextScale = CachedTextScale;
        }
        const int32 StyleId = (LightFont ? 10000 : 1) + SafeSpacing;
        const FNurseryTextMeasureKey CacheKey{ Text, EffPx, StyleId };
        if (const FVector2D* Cached = TextMeasureCache.Find(CacheKey))
        {
            return *Cached;
        }
        if (FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer())
        {
            FSlateFontInfo FontInfo(UseFont, EffPx);
            FontInfo.LetterSpacing = SafeSpacing;
            const FVector2D Measured = Renderer->GetFontMeasureService()->Measure(Text, FontInfo);
            TextMeasureCache.Add(CacheKey, Measured);
            return Measured;
        }
    }
    return MeasureVecText(Text, PixelSize, FallbackFont);
}

void ANurseryHUD::DrawAiryText(const FString& Text, float X, float Y, const FLinearColor& Color,
    int32 PixelSize, UFont* FallbackFont, int32 LetterSpacing, float ShadowAlpha)
{
    if (!Canvas || Text.IsEmpty() || Color.A <= 0.01f)
        return;
    const int32 EffPx = FMath::Clamp(FMath::RoundToInt(static_cast<float>(PixelSize) * CachedTextScale), 8, 48);
    UFont* UseFont = LightFont ? LightFont.Get() : VectorFont.Get();
    if (UseFont && FSlateApplication::IsInitialized())
    {
        FSlateFontInfo FontInfo(UseFont, EffPx);
        FontInfo.LetterSpacing = ContainsThaiScript(Text) ? 0 : LetterSpacing;
        if (FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer())
        {
            FShapedGlyphSequenceRef Shaped = Renderer->GetFontCache()->ShapeUnidirectionalText(
                Text, FontInfo, 1.0f, TextBiDi::ETextDirection::LeftToRight, ETextShapingMethod::FullShaping);
            FCanvasShapedTextItem Item(FVector2D(X, Y), Shaped, Color);
            if (ShadowAlpha > 0.01f)
                Item.EnableShadow(FLinearColor(0.004f, 0.022f, 0.036f, Color.A * ShadowAlpha), FVector2D(1.2f, 1.8f));
            Canvas->DrawItem(Item);
            return;
        }
    }
    DrawSoftVecText(Text, X, Y, Color, PixelSize, FallbackFont, ShadowAlpha);
}

void ANurseryHUD::DrawSoftPill(float X, float Y, float W, float H, const FLinearColor& Fill, const FLinearColor& Border)
{
    if (!Canvas || W <= 2.f || H <= 2.f || (Fill.A <= 0.004f && Border.A <= 0.008f))
        return;
    const float R = FMath::Min(H * 0.5f, W * 0.5f);
    const FVector2D LeftC(X + R, Y + H * 0.5f);
    const FVector2D RightC(X + W - R, Y + H * 0.5f);
    const int32 ArcSegs = (R <= 10.f) ? 6 : 10;

    TArray<FVector2D, TInlineAllocator<32>> Poly;
    for (int32 i = 0; i <= ArcSegs; ++i)
    {
        const float A = UE_HALF_PI + (UE_PI * i) / ArcSegs;
        Poly.Add(LeftC + FVector2D(FMath::Cos(A) * R, FMath::Sin(A) * R));
    }
    for (int32 i = 0; i <= ArcSegs; ++i)
    {
        const float A = -UE_HALF_PI + (UE_PI * i) / ArcSegs;
        Poly.Add(RightC + FVector2D(FMath::Cos(A) * R, FMath::Sin(A) * R));
    }

    // Batch fill + rim into a single DrawItem (per-vertex colors preserved without SetColor!)
    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(Poly.Num() * (Border.A > 0.008f ? 3 : 1));
    const FVector2D Center(X + W * 0.5f, Y + H * 0.5f);
    if (Fill.A > 0.004f)
    {
        for (int32 i = 0; i < Poly.Num(); ++i)
        {
            FCanvasUVTri Tri;
            Tri.V0_Pos = Center;
            Tri.V1_Pos = Poly[i];
            Tri.V2_Pos = Poly[(i + 1) % Poly.Num()];
            Tri.V0_UV = Tri.V1_UV = Tri.V2_UV = FVector2D::ZeroVector;
            Tri.V0_Color = Tri.V1_Color = Tri.V2_Color = Fill;
            Tris.Add(Tri);
        }
    }
    if (Border.A > 0.008f)
    {
        // Batched translucent border strip (respects Border.A cleanly — K2_DrawLine is opaque in UE5!)
        const float HalfT = 0.72f;
        for (int32 i = 0; i < Poly.Num(); ++i)
        {
            const FVector2D A = Poly[i];
            const FVector2D B = Poly[(i + 1) % Poly.Num()];
            const FVector2D Dir = B - A;
            const float Len = Dir.Size();
            if (Len <= 0.01f)
                continue;
            const FVector2D N(-Dir.Y / Len * HalfT, Dir.X / Len * HalfT);
            FCanvasUVTri T1, T2;
            T1.V0_Pos = A + N; T1.V1_Pos = B + N; T1.V2_Pos = B - N;
            T2.V0_Pos = A + N; T2.V1_Pos = B - N; T2.V2_Pos = A - N;
            T1.V0_UV = T1.V1_UV = T1.V2_UV = T2.V0_UV = T2.V1_UV = T2.V2_UV = FVector2D::ZeroVector;
            T1.V0_Color = T1.V1_Color = T1.V2_Color = T2.V0_Color = T2.V1_Color = T2.V2_Color = Border;
            Tris.Add(T1);
            Tris.Add(T2);
        }
    }
    if (Tris.Num() > 0)
    {
        FCanvasTriangleItem Batch(Tris, GWhiteTexture);
        Batch.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Batch);
    }
}

void ANurseryHUD::DrawSoftRoundPanel(float X, float Y, float W, float H, float Radius,
    const FLinearColor& Fill, const FLinearColor& Border, float TopSheenAlpha)
{
    if (!Canvas || W <= 2.f || H <= 2.f || (Fill.A <= 0.004f && Border.A <= 0.008f))
        return;

    const float R = FMath::Clamp(Radius, 2.f, FMath::Min(W, H) * 0.48f);
    const int32 CornerSegs = (R <= 16.f) ? 6 : 8;
    const FVector2D Centres[4] = {
        FVector2D(X + W - R, Y + R),         // Top-Right (-90 -> 0)
        FVector2D(X + W - R, Y + H - R),     // Bottom-Right (0 -> 90)
        FVector2D(X + R,     Y + H - R),     // Bottom-Left (90 -> 180)
        FVector2D(X + R,     Y + R)          // Top-Left (180 -> 270)
    };
    const float StartAngles[4] = { -UE_HALF_PI, 0.f, UE_HALF_PI, UE_PI };

    TArray<FVector2D, TInlineAllocator<40>> Poly;
    for (int32 c = 0; c < 4; ++c)
    {
        for (int32 s = 0; s <= CornerSegs; ++s)
        {
            const float A = StartAngles[c] + (UE_HALF_PI * s) / CornerSegs;
            Poly.Add(Centres[c] + FVector2D(FMath::Cos(A) * R, FMath::Sin(A) * R));
        }
    }

    // Combine fill + optional top moonlight sheen + rim halo + crisp rim into 1 single DrawItem batch!
    const bool bDrawHalo = Border.A > 0.30f && W >= 180.f && H >= 48.f;
    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(Poly.Num() * (Border.A > 0.008f ? (bDrawHalo ? 5 : 3) : 1) + 4);

    const FVector2D Center(X + W * 0.5f, Y + H * 0.5f);
    if (Fill.A > 0.004f)
    {
        for (int32 i = 0; i < Poly.Num(); ++i)
        {
            FCanvasUVTri Tri;
            Tri.V0_Pos = Center;
            Tri.V1_Pos = Poly[i];
            Tri.V2_Pos = Poly[(i + 1) % Poly.Num()];
            Tri.V0_UV = Tri.V1_UV = Tri.V2_UV = FVector2D::ZeroVector;
            Tri.V0_Color = Tri.V1_Color = Tri.V2_Color = Fill;
            Tris.Add(Tri);
        }
    }

    if (TopSheenAlpha > 0.004f && H > 14.f && W > R * 2.f + 4.f)
    {
        const float SheenX = X + R * 0.65f;
        const float SheenW = W - R * 1.3f;
        const float SheenY0 = Y + 1.f;
        const float SheenY1 = SheenY0 + FMath::Clamp(H * 0.24f, 6.f, 40.f);
        const FLinearColor SheenTop(0.86f, 0.99f, 0.96f, TopSheenAlpha);
        const FLinearColor SheenBot(0.86f, 0.99f, 0.96f, 0.f);
        FCanvasUVTri S1, S2;
        S1.V0_Pos = FVector2D(SheenX, SheenY0);          S1.V0_Color = SheenTop;
        S1.V1_Pos = FVector2D(SheenX + SheenW, SheenY0); S1.V1_Color = SheenTop;
        S1.V2_Pos = FVector2D(SheenX + SheenW, SheenY1); S1.V2_Color = SheenBot;
        S2.V0_Pos = FVector2D(SheenX, SheenY0);          S2.V0_Color = SheenTop;
        S2.V1_Pos = FVector2D(SheenX + SheenW, SheenY1); S2.V1_Color = SheenBot;
        S2.V2_Pos = FVector2D(SheenX, SheenY1);          S2.V2_Color = SheenBot;
        S1.V0_UV = S1.V1_UV = S1.V2_UV = S2.V0_UV = S2.V1_UV = S2.V2_UV = FVector2D::ZeroVector;
        Tris.Add(S1);
        Tris.Add(S2);
    }

    if (Border.A > 0.008f)
    {
        auto AppendRimStrip = [&](float HalfT, const FLinearColor& RimCol)
        {
            for (int32 i = 0; i < Poly.Num(); ++i)
            {
                const FVector2D A = Poly[i];
                const FVector2D B = Poly[(i + 1) % Poly.Num()];
                const FVector2D Dir = B - A;
                const float Len = Dir.Size();
                if (Len <= 0.01f)
                    continue;
                const FVector2D N(-Dir.Y / Len * HalfT, Dir.X / Len * HalfT);
                FCanvasUVTri T1, T2;
                T1.V0_Pos = A + N; T1.V1_Pos = B + N; T1.V2_Pos = B - N;
                T2.V0_Pos = A + N; T2.V1_Pos = B - N; T2.V2_Pos = A - N;
                T1.V0_UV = T1.V1_UV = T1.V2_UV = T2.V0_UV = T2.V1_UV = T2.V2_UV = FVector2D::ZeroVector;
                T1.V0_Color = T1.V1_Color = T1.V2_Color = T2.V0_Color = T2.V1_Color = T2.V2_Color = RimCol;
                Tris.Add(T1);
                Tris.Add(T2);
            }
        };

        // Delicate luminous PearlGold / OpalFoam rim halo on main panels behind crisp sea-glass edge
        if (bDrawHalo)
        {
            AppendRimStrip(1.9f, FLinearColor(Border.R, Border.G, Border.B, Border.A * 0.16f));
        }
        AppendRimStrip(0.75f, Border);
    }

    if (Tris.Num() > 0)
    {
        FCanvasTriangleItem Batch(Tris, GWhiteTexture);
        Batch.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Batch);
    }
}

void ANurseryHUD::DrawFantasyStar(const FVector2D& Centre, float Radius, const FLinearColor& Color)
{
    if (!Canvas || Radius <= 0.5f || Color.A <= 0.01f)
        return;
    const float Thin = Radius * 0.22f;
    const FVector2D N(Centre.X, Centre.Y - Radius);
    const FVector2D S(Centre.X, Centre.Y + Radius);
    const FVector2D E(Centre.X + Radius, Centre.Y);
    const FVector2D Wp(Centre.X - Radius, Centre.Y);
    const FVector2D NE(Centre.X + Thin, Centre.Y - Thin);
    const FVector2D NW(Centre.X - Thin, Centre.Y - Thin);
    const FVector2D SE(Centre.X + Thin, Centre.Y + Thin);
    const FVector2D SW(Centre.X - Thin, Centre.Y + Thin);

    // 1 single batched DrawItem (8 triangles instead of 8 separate DrawItem calls!)
    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(8);
    auto AddStarTri = [&](const FVector2D& A, const FVector2D& B, const FVector2D& C)
    {
        FCanvasUVTri Tri;
        Tri.V0_Pos = A; Tri.V1_Pos = B; Tri.V2_Pos = C;
        Tri.V0_UV = Tri.V1_UV = Tri.V2_UV = FVector2D::ZeroVector;
        Tri.V0_Color = Tri.V1_Color = Tri.V2_Color = Color;
        Tris.Add(Tri);
    };
    AddStarTri(Centre, NW, N);  AddStarTri(Centre, N, NE);
    AddStarTri(Centre, NE, E);  AddStarTri(Centre, E, SE);
    AddStarTri(Centre, SE, S);  AddStarTri(Centre, S, SW);
    AddStarTri(Centre, SW, Wp); AddStarTri(Centre, Wp, NW);

    FCanvasTriangleItem Batch(Tris, GWhiteTexture);
    Batch.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(Batch);
}

void ANurseryHUD::DrawSoftGlowOrb(const FVector2D& Centre, float Radius, const FLinearColor& Color)
{
    if (!Canvas || Radius <= 0.5f || Color.A <= 0.004f)
        return;
    // Phase 7 (#93): 8-ring concentric Gaussian mesh in 1 single DrawItem with 1.0x pixel overdraw (was 8 stacked disks = 8.0x overdraw!)
    // GPU interpolates exact Gaussian falloff smoothly to 0.000 at outer radius — ZERO ring banding, 8x faster at 1080p!
    static const float RingFracs[7] = { 0.14f, 0.28f, 0.44f, 0.60f, 0.75f, 0.88f, 1.00f };
    static const float RingAlpha[8] = { 0.620f, 0.562f, 0.424f, 0.240f, 0.102f, 0.032f, 0.008f, 0.000f };

    const bool bCompact = Radius <= 14.f;
    const int32 Segs = bCompact ? 12 : 18;
    const int32 NumRings = bCompact ? 5 : 7;
    static const float RingFracsSmall[5] = { 0.22f, 0.44f, 0.66f, 0.84f, 1.00f };
    static const float RingAlphaSmall[6] = { 0.620f, 0.490f, 0.240f, 0.068f, 0.014f, 0.000f };
    const float* Fracs = bCompact ? RingFracsSmall : RingFracs;
    const float* Alphas = bCompact ? RingAlphaSmall : RingAlpha;

    // Precompute unit circle directions once (zero per-frame trig overhead!)
    static FVector2D UnitDir12[12];
    static FVector2D UnitDir18[18];
    static bool bUnitDirsInit = false;
    if (!bUnitDirsInit)
    {
        for (int32 s = 0; s < 12; ++s)
        {
            const float A = (s * UE_TWO_PI) / 12.f;
            UnitDir12[s] = FVector2D(FMath::Cos(A), FMath::Sin(A));
        }
        for (int32 s = 0; s < 18; ++s)
        {
            const float A = (s * UE_TWO_PI) / 18.f;
            UnitDir18[s] = FVector2D(FMath::Cos(A), FMath::Sin(A));
        }
        bUnitDirsInit = true;
    }
    const FVector2D* Dirs = bCompact ? UnitDir12 : UnitDir18;

    TArray<FCanvasUVTri> Tris;
    Tris.Reserve(Segs * (1 + (NumRings - 1) * 2));

    // Inner core fan (center -> ring 0)
    const FLinearColor CenterCol(Color.R, Color.G, Color.B, Color.A * Alphas[0]);
    const FLinearColor Ring0Col(Color.R, Color.G, Color.B, Color.A * Alphas[1]);
    const float R0 = Radius * Fracs[0];
    for (int32 s = 0; s < Segs; ++s)
    {
        const int32 Next = (s + 1) % Segs;
        FCanvasUVTri Tri;
        Tri.V0_Pos = Centre;
        Tri.V1_Pos = Centre + Dirs[s] * R0;
        Tri.V2_Pos = Centre + Dirs[Next] * R0;
        Tri.V0_UV = Tri.V1_UV = Tri.V2_UV = FVector2D::ZeroVector;
        Tri.V0_Color = CenterCol;
        Tri.V1_Color = Ring0Col;
        Tri.V2_Color = Ring0Col;
        Tris.Add(Tri);
    }

    // Concentric Gaussian bands (ring r-1 -> ring r)
    for (int32 r = 1; r < NumRings; ++r)
    {
        const float Rin = Radius * Fracs[r - 1];
        const float Rout = Radius * Fracs[r];
        const FLinearColor Cin(Color.R, Color.G, Color.B, Color.A * Alphas[r]);
        const FLinearColor Cout(Color.R, Color.G, Color.B, Color.A * Alphas[r + 1]);
        if (Cin.A <= 0.001f && Cout.A <= 0.001f)
            continue;
        for (int32 s = 0; s < Segs; ++s)
        {
            const int32 Next = (s + 1) % Segs;
            const FVector2D In0 = Centre + Dirs[s] * Rin;
            const FVector2D Out0 = Centre + Dirs[s] * Rout;
            const FVector2D Out1 = Centre + Dirs[Next] * Rout;
            const FVector2D In1 = Centre + Dirs[Next] * Rin;

            FCanvasUVTri T1, T2;
            T1.V0_Pos = In0;  T1.V0_Color = Cin;
            T1.V1_Pos = Out0; T1.V1_Color = Cout;
            T1.V2_Pos = Out1; T1.V2_Color = Cout;
            T2.V0_Pos = In0;  T2.V0_Color = Cin;
            T2.V1_Pos = Out1; T2.V1_Color = Cout;
            T2.V2_Pos = In1;  T2.V2_Color = Cin;
            T1.V0_UV = T1.V1_UV = T1.V2_UV = T2.V0_UV = T2.V1_UV = T2.V2_UV = FVector2D::ZeroVector;
            Tris.Add(T1);
            Tris.Add(T2);
        }
    }

    if (Tris.Num() > 0)
    {
        FCanvasTriangleItem Batch(Tris, GWhiteTexture);
        Batch.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(Batch);
    }
}

void ANurseryHUD::DrawGlassCard(float X, float Y, float W, float H, float Radius,
    const FLinearColor& AccentColor, float Alpha, bool bHighlighted)
{
    if (!Canvas || Alpha <= 0.01f)
        return;
    // Fantasy Soft Ocean Lagoon Glass (DESIGN.md) — silky SeaMist translucency, circular corners, PearlGold/OpalFoam rim!
    const float CornerR = FMath::Clamp(Radius * 1.40f, 12.f, 20.f);
    const FLinearColor Fill = bHighlighted
        ? FLinearColor(0.010f, 0.056f, 0.080f, 0.90f * Alpha)
        : FLinearColor(0.006f, 0.044f, 0.066f, 0.86f * Alpha);
    const FLinearColor Border = bHighlighted
        ? FgPalette::WithAlpha(AccentColor, 0.66f * Alpha)
        : FLinearColor(0.68f, 0.97f, 0.91f, 0.28f * Alpha);
    DrawSoftRoundPanel(X, Y, W, H, CornerR, Fill, Border, (bHighlighted ? 0.065f : 0.038f) * Alpha);

    // Soft feathered moonlight top shimmer filament + airy tint wash
    if (W > CornerR * 2.f + 16.f)
    {
        const float HalfSpan = (W - CornerR * 2.f) * 0.5f;
        const float PeakA = (bHighlighted ? 0.78f : 0.56f) * Alpha;
        DrawHGrad(X + CornerR, Y + 1.f, HalfSpan, 2.f, AccentColor, 0.f, PeakA);
        DrawHGrad(X + CornerR + HalfSpan, Y + 1.f, HalfSpan, 2.f, AccentColor, PeakA, 0.f);
        DrawVGrad(X + CornerR * 0.6f, Y + 4.f, W - CornerR * 1.2f, FMath::Min(54.f, H * 0.34f), AccentColor,
            (bHighlighted ? 0.11f : 0.055f) * Alpha, 0.f);
    }
}

void ANurseryHUD::DrawPrestigeStarBadge(float RightX, float TopY, int32 PrestigeLevel, bool bThai, UFont* FallbackFont, float Alpha)
{
    if (!Canvas || PrestigeLevel <= 0 || Alpha <= 0.01f)
        return;
    const FString Label = bThai
        ? FString::Printf(TEXT("เกียรติยศ %d"), PrestigeLevel)
        : FString::Printf(TEXT("Prestige %d"), PrestigeLevel);
    const int32 Px = bThai ? 12 : 11;
    const FVector2D Lsz = MeasureVecText(Label, Px, FallbackFont);
    const float BadgeH = 24.f;
    const float BadgeW = Lsz.X + 34.f;
    const float Bx = RightX - BadgeW;
    DrawSoftPill(Bx, TopY, BadgeW, BadgeH,
        FgPalette::WithAlpha(FgPalette::SeaMist, 0.72f * Alpha),
        FgPalette::WithAlpha(FgPalette::PearlGold, 0.56f * Alpha));
    DrawSoftGlowOrb(FVector2D(Bx + 14.f, TopY + BadgeH * 0.5f), 9.f,
        FgPalette::WithAlpha(FgPalette::PearlGold, 0.55f * Alpha));
    DrawFantasyStar(FVector2D(Bx + 14.f, TopY + BadgeH * 0.5f), 5.2f,
        FgPalette::WithAlpha(FgPalette::PearlGold, 0.98f * Alpha));
    DrawSoftVecText(Label, Bx + 24.f, TopY + (BadgeH - Lsz.Y) * 0.5f - 0.5f,
        FgPalette::WithAlpha(FgPalette::PearlGold, 0.96f * Alpha), Px, FallbackFont, 0.60f);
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
    const float Breath = bReducedMotion ? 0.5f : (0.5f + 0.5f * FMath::Sin(TimeSec * 2.1f));

    // Gently harmonize electric cyan/saturated inputs into Fantasy Soft Ocean PearlGold / OpalFoam (DESIGN.md)!
    auto SoftenFantasyCol = [](const FLinearColor& C) -> FLinearColor
    {
        return FLinearColor(
            FMath::Lerp(C.R, 0.98f, 0.24f),
            FMath::Lerp(C.G, 0.96f, 0.18f),
            FMath::Lerp(C.B, 0.88f, 0.18f),
            FMath::Clamp(C.A, 0.94f, 0.98f));
    };
    const FLinearColor Fill = FMath::Lerp(SoftenFantasyCol(BaseCol), SoftenFantasyCol(HoverCol), L);

    // 5-layer velvety rounded moonlight aura (zero sharp 45-deg corners, zero concentric step!)
    constexpr int32 AuraSteps = 5;
    for (int32 Layer = 0; Layer < AuraSteps; ++Layer)
    {
        const float T = static_cast<float>(Layer) / static_cast<float>(AuraSteps - 1);
        const float PadX = FMath::Lerp(13.f, 2.f, T);
        const float PadY = FMath::Lerp(9.f, 1.5f, T);
        const float LayerA = (0.014f + 0.046f * T * T) * (0.82f + 0.30f * Breath + 0.48f * L) * Alpha;
        DrawSoftPill(X - PadX, Y - PadY, W + PadX * 2.f, H + PadY * 2.f,
            FgPalette::WithAlpha(Fill, LayerA), FLinearColor::Transparent);
    }

    // Velvety organic rounded pill body + pearlescent moonlight upper cushion highlight
    DrawSoftPill(X, Y, W, H, FgPalette::WithAlpha(Fill, Fill.A * Alpha),
        FLinearColor(1.f, 0.99f, 0.94f, (0.72f + 0.22f * L) * Alpha));
    DrawSoftPill(X + 5.f, Y + 3.f, W - 10.f, H * 0.44f,
        FLinearColor(1.f, 0.99f, 0.95f, (0.30f + 0.10f * L) * Alpha), FLinearColor::Transparent);

    const FLinearColor Ink(0.016f, 0.062f, 0.086f, Alpha);
    const int32 MainPx = H >= 58.f ? 21 : (H >= 44.f ? 16 : 14);
    if (SubLabel.IsEmpty())
    {
        const FVector2D Lsz = MeasureVecText(Label, MainPx, FallbackFont);
        const float IconOffset = bShowPlayTri ? 14.f : 0.f;
        const float Tx = X + (W - Lsz.X) * 0.5f + IconOffset * 0.5f + 2.f * L;
        const float Ty = Y + (H - Lsz.Y) * 0.5f - 1.f;
        if (bShowPlayTri)
        {
            DrawFantasyStar(FVector2D(Tx - 17.f, Y + H * 0.5f), 6.f + 1.2f * L, FgPalette::WithAlpha(Ink, 0.82f * Alpha));
            DrawFantasyStar(FVector2D(Tx + Lsz.X + 16.f, Y + H * 0.5f), 5.f + 1.0f * L, FgPalette::WithAlpha(Ink, 0.72f * Alpha));
        }
        DrawFlatVecText(Label, Tx, Ty, Ink, MainPx, FallbackFont);
    }
    else
    {
        float TextStartX = X + (bShowPlayTri ? 46.f : 22.f) + 4.f * L;
        if (bShowPlayTri)
        {
            DrawFantasyStar(FVector2D(X + 26.f, Y + H * 0.5f), 7.f + 1.2f * L, FgPalette::WithAlpha(Ink, 0.85f * Alpha));
        }
        const float MaxSubW = (X + W - 36.f) - TextStartX;
        int32 SubPx = H >= 58.f ? 12 : 10;
        while (SubPx > 9 && MeasureVecText(SubLabel, SubPx, FallbackFont).X > MaxSubW)
            --SubPx;
        const int32 EffMainPx = H >= 58.f ? 21 : (H >= 44.f ? 15 : 13);
        const FVector2D Lsz = MeasureVecText(Label, EffMainPx, FallbackFont);
        const FVector2D Ssz = MeasureVecText(SubLabel, SubPx, FallbackFont);
        const float GapY = H >= 58.f ? 3.f : 1.f;
        const float TopY = Y + (H - (Lsz.Y + Ssz.Y + GapY)) * 0.5f - 1.f;
        DrawFlatVecText(Label, TextStartX, TopY, Ink, EffMainPx, FallbackFont);
        DrawFlatVecText(SubLabel, TextStartX + 1.f, TopY + Lsz.Y + GapY,
            FLinearColor(0.02f, 0.09f, 0.14f, 0.86f * Alpha), SubPx, FallbackFont);

        const float Cx = X + W - 24.f + 3.f * L;
        const float Cy = Y + H * 0.5f;
        Canvas->K2_DrawLine(FVector2D(Cx - 4.f, Cy - 6.f), FVector2D(Cx + 2.5f, Cy), 2.2f, Ink);
        Canvas->K2_DrawLine(FVector2D(Cx + 2.5f, Cy), FVector2D(Cx - 4.f, Cy + 6.f), 2.2f, Ink);
    }

    return bHover;
}

bool ANurseryHUD::DrawClickButton(float X, float Y, float W, float H, const FString& Label, const FString& SubLabel,
    FName Action, int32 Payload, bool bSelected, const FLinearColor& AccentColor, UFont* FallbackFont,
    int32 FontSize, float Alpha)
{
    bool bHovered = false;
    const float HoverLerp = RegisterUiItem(X, Y, W, H, Action, Payload, bHovered);

    // Subtle organic hover glide (+3px) & Fantasy Soft Ocean SeaMist lagoon glass
    const float DrawX = X + HoverLerp * 3.f;
    const float Mix = bSelected ? 1.f : HoverLerp;
    const FLinearColor Fill(
        FMath::Lerp(FgPalette::SeaMist.R, AccentColor.R * 0.16f, Mix * (bSelected ? 0.9f : 0.65f)),
        FMath::Lerp(FgPalette::SeaMist.G, AccentColor.G * 0.18f, Mix * (bSelected ? 0.9f : 0.65f)),
        FMath::Lerp(FgPalette::SeaMist.B, AccentColor.B * 0.18f, Mix * (bSelected ? 0.9f : 0.65f)),
        (bSelected ? 0.88f : (0.68f + 0.22f * HoverLerp)) * Alpha);

    const FLinearColor BaseBorder = bSelected
        ? FgPalette::WithAlpha(AccentColor, 0.84f)
        : FLinearColor(0.68f, 0.97f, 0.91f, 0.30f);
    const FLinearColor Border = FgPalette::WithAlpha(FMath::Lerp(BaseBorder, AccentColor, HoverLerp * 0.85f), Alpha);

    if (SubLabel.IsEmpty() && H <= 44.f)
    {
        DrawSoftPill(DrawX, Y, W, H, Fill, Border);
        if (bSelected || HoverLerp > 0.05f)
        {
            DrawSoftPill(DrawX + 5.f, Y + 2.5f, W - 10.f, H * 0.40f,
                FLinearColor(0.92f, 0.99f, 0.97f, (0.05f + 0.06f * Mix) * Alpha), FLinearColor::Transparent);
        }
    }
    else
    {
        const float CornerR = FMath::Clamp(H * 0.32f, 10.f, 16.f);
        DrawSoftRoundPanel(DrawX, Y, W, H, CornerR, Fill, Border, (0.04f + 0.05f * Mix) * Alpha);
    }

    const FLinearColor LabelCol = FgPalette::WithAlpha(
        bSelected ? AccentColor : FMath::Lerp(FgPalette::Ivory, FgPalette::TextWhite, HoverLerp), Alpha);

    if (SubLabel.IsEmpty())
    {
        int32 FitPx = FontSize;
        while (FitPx > 9 && MeasureVecText(Label, FitPx, FallbackFont).X > (W - 22.f))
            --FitPx;
        const FVector2D Lsz = MeasureVecText(Label, FitPx, FallbackFont);
        const float TextX = DrawX + (W - Lsz.X) * 0.5f;
        const float TextY = Y + (H - Lsz.Y) * 0.5f - 1.f;
        if ((bSelected || HoverLerp > 0.25f) && (TextX - DrawX) > 16.f)
        {
            DrawFantasyStar(FVector2D(TextX - 10.f, Y + H * 0.5f), 4.0f + 0.8f * HoverLerp,
                FgPalette::WithAlpha(AccentColor, (bSelected ? 0.92f : 0.78f * HoverLerp) * Alpha));
        }
        DrawSoftVecText(Label, TextX, TextY, LabelCol, FitPx, FallbackFont, 0.60f);
    }
    else
    {
        const int32 SubSize = FMath::Clamp(FontSize - 4, 10, 12);
        const FVector2D Lsz = MeasureVecText(Label, FontSize, FallbackFont);
        const FVector2D Ssz = MeasureVecText(SubLabel, SubSize, FallbackFont);
        const float TotalH = Lsz.Y + Ssz.Y + 2.f;
        const float TopY = Y + (H - TotalH) * 0.5f;
        if (bSelected || HoverLerp > 0.04f)
        {
            DrawSoftGlowOrb(FVector2D(DrawX + 12.f, Y + H * 0.5f), 8.f,
                FgPalette::WithAlpha(AccentColor, (bSelected ? 0.55f : 0.42f * HoverLerp) * Alpha));
            DrawFantasyStar(FVector2D(DrawX + 12.f, Y + H * 0.5f), 4.5f,
                FgPalette::WithAlpha(AccentColor, (bSelected ? 0.95f : HoverLerp) * Alpha));
        }
        DrawSoftVecText(Label, DrawX + 24.f, TopY, LabelCol, FontSize, FallbackFont, 0.62f);
        DrawSoftVecText(SubLabel, DrawX + 24.f, TopY + Lsz.Y + 2.f,
            FgPalette::WithAlpha(FMath::Lerp(FgPalette::SoftMint, FgPalette::Ivory, HoverLerp * 0.65f), 0.86f * Alpha),
            SubSize, FallbackFont, 0.48f);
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

    DrawSoftVecText(Name, X, Y, FgPalette::WithAlpha(FgPalette::SoftMint, 0.86f * Alpha), 11, FallbackFont, 0.50f);
    const FVector2D Vsz = MeasureVecText(ValueText, 13, FallbackFont);
    DrawSoftVecText(ValueText, X + W - Vsz.X, Y - 1.f, FgPalette::WithAlpha(FgPalette::Ivory, Alpha), 13, FallbackFont, 0.60f);

    const float BarY = Y + 20.f;
    const float BarH = 8.f;
    DrawSoftPill(X, BarY, W, BarH,
        FgPalette::WithAlpha(FgPalette::SeaMist, 0.84f * Alpha),
        FgPalette::WithAlpha(FgPalette::OpalFoam, 0.24f * Alpha));

    const float FillW = (W - 2.f) * FMath::Clamp(Displayed, 0.f, 1.f);
    if (FillW > 3.f)
    {
        DrawSoftPill(X + 1.f, BarY + 1.f, FillW, BarH - 2.f, FgPalette::WithAlpha(BarColor, Alpha), FLinearColor::Transparent);
        if (FillW > 8.f)
        {
            DrawSoftPill(X + 3.f, BarY + 1.5f, FillW - 4.f, (BarH - 2.f) * 0.42f,
                FgPalette::WithAlpha(FLinearColor(1.f, 0.99f, 0.96f, 0.34f), Alpha), FLinearColor::Transparent);
        }
        DrawSoftGlowOrb(FVector2D(X + 1.f + FillW - 2.f, BarY + BarH * 0.5f), 8.f,
            FgPalette::WithAlpha(BarColor, 0.56f * Alpha));
    }
}

void ANurseryHUD::DrawSettingSlider(float X, float Y, float W, const FString& Label, const FString& ValueText,
    FName SettingName, float CurrentVal, float MinVal, float MaxVal, const FLinearColor& AccentColor, UFont* FallbackFont)
{
    const float RowH = 54.f;
    const float TrackX = X + 18.f;
    const float TrackW = W - 36.f;
    const float TrackY = Y + 35.f;
    const float TrackH = 8.f;

    const bool bHovered = MousePos.X >= X && MousePos.X <= (X + W)
        && MousePos.Y >= Y && MousePos.Y <= (Y + RowH);
    const bool bDragging = ActiveDragSlider == SettingName;

    Sliders.Add({TrackX - 6.f, TrackY - 12.f, TrackW + 12.f, 34.f, SettingName, MinVal, MaxVal});
    if (bHovered)
        ActiveHoveredKeyId = FString::Printf(TEXT("Slider_%s"), *SettingName.ToString());

    DrawSoftRoundPanel(X, Y, W, RowH, 13.f,
        (bHovered || bDragging) ? FgPalette::ButtonHover : FgPalette::ButtonIdle,
        (bHovered || bDragging) ? FgPalette::WithAlpha(AccentColor, 0.78f) : FLinearColor(0.68f, 0.97f, 0.91f, 0.24f), 0.045f);

    DrawSoftVecText(Label, X + 18.f, Y + 8.f, FgPalette::Ivory, 14, FallbackFont, 0.58f);
    const FVector2D Vsz = MeasureVecText(ValueText, 14, FallbackFont);
    DrawSoftVecText(ValueText, X + W - 18.f - Vsz.X, Y + 8.f, AccentColor, 14, FallbackFont, 0.62f);

    const float Frac = FMath::Clamp((CurrentVal - MinVal) / FMath::Max(0.001f, MaxVal - MinVal), 0.f, 1.f);
    DrawSoftPill(TrackX, TrackY, TrackW, TrackH,
        FgPalette::WithAlpha(FgPalette::SeaMist, 0.90f),
        FgPalette::WithAlpha(FgPalette::OpalFoam, 0.24f));
    const float FillW = (TrackW - 2.f) * Frac;
    if (FillW > 3.f)
    {
        DrawSoftPill(TrackX + 1.f, TrackY + 1.f, FillW, TrackH - 2.f, AccentColor, FLinearColor::Transparent);
        if (FillW > 8.f)
        {
            DrawSoftPill(TrackX + 3.f, TrackY + 1.5f, FillW - 4.f, (TrackH - 2.f) * 0.42f,
                FLinearColor(1.f, 0.99f, 0.96f, 0.34f), FLinearColor::Transparent);
        }
    }

    // Luminous pearl orb slider handle
    const float KnobX = TrackX + TrackW * Frac;
    const float KnobY = TrackY + TrackH * 0.5f;
    const float KnobR = (bHovered || bDragging) ? 8.5f : 7.f;
    DrawSoftGlowOrb(FVector2D(KnobX, KnobY), KnobR * 1.9f, FgPalette::WithAlpha(AccentColor, (bHovered || bDragging) ? 0.56f : 0.34f));
    DrawArcSegment(FVector2D(KnobX, KnobY), 0.f, KnobR, 0.f, 360.f, FgPalette::Ivory, AccentColor);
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
    {
        Mode->ApplyCursorModeForSession();
        if (Mode->IsOvergrowthFinaleActive() && !PC->bShowMouseCursor)
        {
            PC->bShowMouseCursor = true;
            PC->bEnableClickEvents = true;
            PC->bEnableMouseOverEvents = true;
            PC->CurrentMouseCursor = EMouseCursor::None;
            FInputModeGameAndUI FinaleInputMode;
            FinaleInputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
            FinaleInputMode.SetHideCursorDuringCapture(false);
            PC->SetInputMode(FinaleInputMode);
        }
    }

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

    // 2. Active Slider Dragging (Audio / Sensitivity — flush SaveGame ONCE on release instead of every frame!)
    const bool bLmbDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
    const bool bLmbPressed = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
    if (!bLmbDown)
    {
        if (!ActiveDragSlider.IsNone())
            Mode->FlushPendingSave();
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
            if (S.SettingName == FName("MasterVolume")) Mode->SetMasterVolume(NewVal, false);
            else if (S.SettingName == FName("AmbienceVolume")) Mode->SetAmbienceVolume(NewVal, false);
            else if (S.SettingName == FName("SfxVolume")) Mode->SetSfxVolume(NewVal, false);
            else if (S.SettingName == FName("MouseSensitivity")) Mode->SetMouseSensitivity(NewVal, false);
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
        Mode->CyclePhotoTimeOfDay(Player);
    }
    else if (Btn.Action == FName("PhotoFovDec"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->AdjustPhotoFov(-6.f);
    }
    else if (Btn.Action == FName("PhotoFovInc"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->AdjustPhotoFov(6.f);
    }
    else if (Btn.Action == FName("ApexRebirth"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetKeybindsModalOpen(false);
        Mode->TriggerApexRebirth(Player);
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
    else if (Btn.Action == FName("RespawnDive"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetKeybindsModalOpen(false);
        Mode->RespawnAfterDeath(Player);
    }
    else if (Btn.Action == FName("OpenDeathReport"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetKeybindsModalOpen(false);
        Mode->EndDiveToReport(Player, false, true);
    }
    else if (Btn.Action == FName("ReturnHub"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        Mode->SetKeybindsModalOpen(false);
        Mode->ReturnToTitle(Player);
    }
    else if (Btn.Action == FName("ExportBugReport"))
    {
        NurseryAudio::PlayUiClick(GetWorld());
        FString SavedReportPath;
        Mode->ExportBugReportBundle(SavedReportPath);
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
        if (Mode->IsPlayerDead() || Mode->IsOvergrowthFinaleActive())
            return;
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

    // Draw Luminous Pearl-Gold Soft Rounded Focus Ring (skipped on Hub Home where rows render native focus) + Soft Pill Hint!
    if (bGamepadNavActive && Buttons.IsValidIndex(GamepadFocusIndex) && Canvas)
    {
        const bool bReducedMotion = Mode->IsReducedMotionEnabled();
        if (!bHubStyledFocus)
        {
            const FUiButton& F = Buttons[GamepadFocusIndex];
            const float Pulse = bReducedMotion ? 0.85f : (0.65f + 0.35f * FMath::Sin((GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f) * 6.5f));
            const FLinearColor FocusCol(0.99f, 0.88f, 0.58f, 0.78f + 0.20f * Pulse);
            DrawSoftRoundPanel(F.X - 3.f, F.Y - 3.f, F.W + 6.f, F.H + 6.f, 14.f,
                FLinearColor(0.99f, 0.88f, 0.58f, 0.08f * Pulse), FocusCol, 0.f);
        }

        UFont* FallbackFont = GEngine ? GEngine->GetSmallFont() : nullptr;
        const FString PadHint = Mode->IsThai()
            ? TEXT("[D-PAD] เลือก  ·  [A] ยืนยัน  ·  [B] ย้อนกลับ  ·  [LB/RB] เปลี่ยนแท็บ")
            : TEXT("[D-PAD] Navigate  ·  [A] Select  ·  [B] Back  ·  [LB/RB] Switch Tab");
        const FVector2D Hsz = MeasureVecText(PadHint, 11, FallbackFont);
        const float PillW = Hsz.X + 36.f;
        const float PillX = (Canvas->SizeX - PillW) * 0.5f;
        const float PillY = Canvas->SizeY - 34.f;
        DrawSoftPill(PillX, PillY, PillW, 24.f,
            FgPalette::WithAlpha(FgPalette::SeaMist, 0.86f),
            FgPalette::WithAlpha(FgPalette::PearlGold, 0.62f));
        DrawSoftVecText(PadHint, (Canvas->SizeX - Hsz.X) * 0.5f, PillY + 5.f, FgPalette::PearlGold, 11, FallbackFont, 0.56f);
    }
}

void ANurseryHUD::DrawTitleSanctuary(const ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont, float UiAlpha)
{
    // AAA Hub v5 — Enchanted Soft Fantasy Sanctuary (ABZU x Ori x Endless Ocean):
    // 80%+ pure luminous living ocean, zero boxy frames, zero 45-degree sci-fi chamfers,
    // zero 4-corner stat spreadsheets! Soft pastel sea-teal mist, drifting bioluminescent
    // golden sea-fireflies, one velvety rounded pearl-gold pill CTA, weightless moonlight-ivory
    // menu words with blooming watercolor hover mist & 4-point fantasy stars, and a poetic
    // 2-line species signature.
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const bool bThai = Mode->IsThai();
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();

    if (Mode->GetHubView() == ENurseryHubView::Home && !Mode->IsKeybindsModalOpen())
        bHubStyledFocus = true;

    // Warm Enchanted Fantasy Palette (Champagne Pearl, Moonlight Ivory, Opal Seafoam, Deep Lagoon Mist)
    const FLinearColor SeaMist(0.006f, 0.048f, 0.072f, 1.f);
    const FLinearColor Ivory(0.99f, 0.98f, 0.94f, 1.f);
    const FLinearColor PearlGold(0.99f, 0.88f, 0.58f, 1.f);
    const FLinearColor OpalFoam(0.68f, 0.97f, 0.91f, 1.f);
    const FLinearColor SoftMint(0.88f, 0.97f, 0.95f, 1.f);
    const FLinearColor CoralPeach(1.00f, 0.76f, 0.66f, 1.f);
    const FLinearColor SunbeamCol(0.86f, 1.00f, 0.96f, 1.f);

    auto Stagger = [this, UiAlpha](int32 Index) -> float
    {
        return UiAlpha * FMath::SmoothStep(0.f, 1.f, FMath::Clamp((ColdBootTime - 0.14f - Index * 0.036f) / 0.28f, 0.f, 1.f));
    };

    // ---- 1. Airy Pastel Lagoon Watercolor Veil (keeps 80%+ ocean luminous & open!) ---------
    DrawHGrad(0.f, 0.f, W * 0.44f, H, SeaMist, 0.64f * UiAlpha, 0.f);
    DrawVGrad(0.f, H - 150.f, W, 150.f, SeaMist, 0.f, 0.48f * UiAlpha);
    // Seamless radial corner mist (zero rectangular seam!) so species signature reads smoothly over bright rocks
    DrawSoftGlowOrb(FVector2D(W - 115.f, H - 48.f), 225.f, FgPalette::WithAlpha(SeaMist, 0.56f * UiAlpha));

    // ---- 1b. Dreamy Diagonal Underwater Sunbeams Streaming from Surface (ABZU / Endless Ocean!) -
    if (UiAlpha > 0.05f)
    {
        struct FSunRay { float TopXFrac; float Width; float Slant; float Speed; float Phase; float PeakA; };
        const FSunRay Rays[4] = {
            { 0.42f, 120.f, -155.f, 0.34f, 0.0f, 0.022f },
            { 0.58f, 165.f, -185.f, 0.27f, 1.7f, 0.028f },
            { 0.75f, 140.f, -165.f, 0.31f, 3.1f, 0.024f },
            { 0.90f, 110.f, -140.f, 0.24f, 4.4f, 0.018f }
        };
        TArray<FCanvasUVTri> RayTris;
        RayTris.Reserve(4 * 5 * 2);
        for (const FSunRay& Ray : Rays)
        {
            const float Sway = bReducedMotion ? 0.f : FMath::Sin(TimeSec * Ray.Speed + Ray.Phase) * 24.f;
            const float Pulse = bReducedMotion ? 0.85f : (0.68f + 0.32f * FMath::Sin(TimeSec * (Ray.Speed * 1.4f) + Ray.Phase));
            const float TopX = W * Ray.TopXFrac + Sway;
            const float BotY = H * 0.84f;
            // 5 nested feathered translucent ribbons batched into 1 single DrawItem!
            for (int32 Layer = 0; Layer < 5; ++Layer)
            {
                const float Frac = 1.f - Layer * 0.17f;
                const float HalfTop = Ray.Width * 0.34f * Frac;
                const float HalfBot = Ray.Width * 0.72f * Frac;
                const float A = Ray.PeakA * Pulse * UiAlpha * (0.34f + 0.16f * Layer);
                const FLinearColor Col(SunbeamCol.R, SunbeamCol.G, SunbeamCol.B, A);
                const FVector2D TL(TopX - HalfTop, -8.f);
                const FVector2D TR(TopX + HalfTop, -8.f);
                const FVector2D BR(TopX + Ray.Slant + HalfBot, BotY);
                const FVector2D BL(TopX + Ray.Slant - HalfBot, BotY);
                FCanvasUVTri T1, T2;
                T1.V0_Pos = TL; T1.V1_Pos = TR; T1.V2_Pos = BR;
                T2.V0_Pos = TL; T2.V1_Pos = BR; T2.V2_Pos = BL;
                T1.V0_UV = T1.V1_UV = T1.V2_UV = T2.V0_UV = T2.V1_UV = T2.V2_UV = FVector2D::ZeroVector;
                T1.V0_Color = T1.V1_Color = T1.V2_Color = T2.V0_Color = T2.V1_Color = T2.V2_Color = Col;
                RayTris.Add(T1);
                RayTris.Add(T2);
            }
        }
        if (RayTris.Num() > 0)
        {
            FCanvasTriangleItem RayBatch(RayTris, GWhiteTexture);
            RayBatch.BlendMode = SE_BLEND_Translucent;
            Canvas->DrawItem(RayBatch);
        }
    }

    // ---- 2. Drifting Enchanted Sea-Fireflies & Golden Plankton Motes -----------------------
    if (!bReducedMotion && UiAlpha > 0.05f)
    {
        constexpr int32 MoteCount = 24;
        for (int32 i = 0; i < MoteCount; ++i)
        {
            const float SeedA = FMath::Fmod(i * 0.6180339f + 0.13f, 1.f);
            const float SeedB = FMath::Fmod(i * 0.3819660f + 0.27f, 1.f);
            const float Speed = 0.013f + 0.017f * SeedB;
            const float YFrac = 1.04f - FMath::Fmod(SeedB + TimeSec * Speed, 1.08f);
            const float Sway = FMath::Sin(TimeSec * (0.55f + SeedA * 0.8f) + i * 1.9f) * (18.f + 16.f * SeedA);
            const float Mx = SeedA * W + Sway;
            const float My = YFrac * H;
            const float Twinkle = 0.32f + 0.68f * FMath::Pow(0.5f + 0.5f * FMath::Sin(TimeSec * (1.15f + SeedB * 1.5f) + i * 2.7f), 2.f);
            const float Radius = 5.5f + 9.5f * SeedA;
            const FLinearColor MoteCol = (i % 3 == 0) ? PearlGold : OpalFoam;
            const float Alpha = (0.18f + 0.26f * Twinkle) * UiAlpha;
            DrawSoftGlowOrb(FVector2D(Mx, My), Radius, FgPalette::WithAlpha(MoteCol, Alpha));
            if (i % 4 == 0 && Twinkle > 0.64f)
            {
                DrawFantasyStar(FVector2D(Mx, My), Radius * 0.56f, FgPalette::WithAlpha(Ivory, Alpha * 1.15f));
            }
        }
    }

    const float Slide = (1.f - FMath::SmoothStep(0.f, 1.f, ColdBootTime / 0.72f)) * -18.f;
    const float LeftX = 68.f + Slide;
    const float ColW = 310.f;

    // ---- 3. Frameless Subnautica 2 x ABZU Luminous Wordmark (ZERO chunky cartoon badge!) ----
    float CurY = 58.f;
    {
        const float A = Stagger(0);
        const FString Wordmark = TEXT("FISH UR FOOD");
        const FVector2D Wmsz = MeasureAiryText(Wordmark, 32, FallbackFont, 240);
        DrawSoftGlowOrb(FVector2D(LeftX + Wmsz.X * 0.42f, CurY + 20.f), 115.f,
            FgPalette::WithAlpha(OpalFoam, 0.14f * A));
        DrawAiryText(Wordmark, LeftX, CurY, FgPalette::WithAlpha(Ivory, 0.98f * A), 32, FallbackFont, 240, 0.65f);

        // Tapered horizon light filament + quiet ocean subtitle
        const float LineY = CurY + Wmsz.Y + 8.f;
        DrawFantasyStar(FVector2D(LeftX + 4.f, LineY + 0.5f), 4.5f, FgPalette::WithAlpha(PearlGold, 0.92f * A));
        DrawHGrad(LeftX + 12.f, LineY, FMath::Max(195.f, Wmsz.X - 10.f), 1.3f, PearlGold, 0.78f * A, 0.f);

        const FString SubTag = FgPalette::Loc(bThai, TEXT("ANDAMAN OCEAN SANCTUARY"), TEXT("ห้วงสมุทรอันดามัน"));
        DrawAiryText(SubTag, LeftX + 2.f, LineY + 9.f,
            FgPalette::WithAlpha(SoftMint, 0.86f * A), bThai ? 13 : 11, FallbackFont, 190, 0.56f);

        CurY = LineY + 74.f;
    }

    // ---- 4. Frameless Primary Action: Luminous Pearl-Gold Typography (NO opaque pill box!) --
    {
        const float A = Stagger(1);
        const float CtaH = 52.f;
        bool bHover = false;
        const float L = RegisterUiItem(LeftX - 8.f, CurY - 4.f, ColW, CtaH + 22.f, FName("PlayDive"), 0, bHover);
        const float Breath = bReducedMotion ? 0.5f : (0.5f + 0.5f * FMath::Sin(TimeSec * 2.0f));

        // Subtle warm moonlight aura behind the primary action (expands smoothly on hover, ZERO box!)
        DrawSoftGlowOrb(FVector2D(LeftX + 76.f, CurY + 22.f), 78.f + 22.f * L,
            FgPalette::WithAlpha(FMath::Lerp(PearlGold, OpalFoam, L * 0.6f), (0.14f + 0.06f * Breath + 0.14f * L) * A));
        if (L > 0.02f)
        {
            DrawHGrad(LeftX - 16.f, CurY - 2.f, ColW * 0.92f, 44.f, OpalFoam, 0.16f * L * A, 0.f);
        }

        const float StarR = 6.5f + 1.2f * Breath + 1.8f * L;
        const FLinearColor StarCol = FMath::Lerp(PearlGold, Ivory, L * 0.5f);
        DrawFantasyStar(FVector2D(LeftX + 7.f, CurY + 21.f), StarR, FgPalette::WithAlpha(StarCol, 0.96f * A));

        const FString PlayLbl = FgPalette::Loc(bThai, TEXT("Dive In"), TEXT("เริ่มดำน้ำ"));
        const int32 PlayPx = bThai ? 27 : 26;
        const FVector2D PlSz = MeasureAiryText(PlayLbl, PlayPx, FallbackFont, 110);
        const FLinearColor PlayCol = FMath::Lerp(PearlGold, Ivory, L * 0.72f);
        DrawAiryText(PlayLbl, LeftX + 24.f + 10.f * L, CurY + 2.f,
            FgPalette::WithAlpha(PlayCol, 0.98f * A), PlayPx, FallbackFont, 110, 0.68f);

        // Slender tapered shimmer filament beneath Dive In
        const float FilW = FMath::Lerp(FMath::Max(164.f, PlSz.X + 42.f), ColW - 24.f, L);
        DrawHGrad(LeftX + 24.f, CurY + PlSz.Y + 6.f, FilW, 1.5f,
            FMath::Lerp(PearlGold, OpalFoam, L * 0.65f), (0.68f + 0.28f * L) * A, 0.f);

        // Quiet single-line active dive preview beneath the filament
        const TCHAR* SpecShort = Player->IsClownfish()
            ? FgPalette::Loc(bThai, TEXT("Clownfish"), TEXT("ปลาการ์ตูน"))
            : (Player->IsMoray()
                ? FgPalette::Loc(bThai, TEXT("Giant Moray"), TEXT("มอเรย์ยักษ์"))
                : FgPalette::Loc(bThai, TEXT("Coral Hind"), TEXT("ปลากะรังจุดฟ้า")));
        const FString MapShort = ANurseryPreviewMode::GetMapDisplayName(Mode->GetActiveMap(), bThai);
        const FString JourneyWhisper = FString::Printf(TEXT("%s  ·  %s"), SpecShort, *MapShort);
        DrawAiryText(JourneyWhisper, LeftX + 24.f, CurY + PlSz.Y + 14.f,
            FgPalette::WithAlpha(SoftMint, 0.86f * A), bThai ? 12 : 11, FallbackFont, 55, 0.56f);

        CurY += PlSz.Y + 66.f;
    }

    // ---- 5. Frameless Airy Navigation Words (Regular weight, wide 48px vertical rhythm, ZERO boxes!) -
    struct FFantasyItem
    {
        FString Label;
        FName Action;
        FLinearColor BloomCol;
    };
    TArray<FFantasyItem> Items;
    Items.Add({ FgPalette::Loc(bThai, TEXT("Fish & Reef"), TEXT("เลือกปลา & แผนที่")), FName("OpenLoadout"), OpalFoam });
    Items.Add({ FgPalette::Loc(bThai, TEXT("Evolution"), TEXT("วิวัฒนาการ")), FName("OpenEvolution"), PearlGold });
    Items.Add({ FgPalette::Loc(bThai, TEXT("Ocean Codex"), TEXT("สารานุกรมทะเล")), FName("OpenCodex"), OpalFoam });
    Items.Add({ FgPalette::Loc(bThai, TEXT("Trophies"), TEXT("ถ้วยรางวัล")), FName("OpenTrophies"), PearlGold });
    Items.Add({ FgPalette::Loc(bThai, TEXT("Settings"), TEXT("ตั้งค่า")), FName("OpenKeybinds"), SoftMint });

    const float RowW = ColW;
    const float RowH = 48.f;
    const int32 MenuPx = bThai ? 19 : 17;
    for (int32 i = 0; i < Items.Num(); ++i)
    {
        const FFantasyItem& It = Items[i];
        const float A = Stagger(i + 2);
        const float Y = CurY + i * RowH;
        bool bHover = false;
        const float L = RegisterUiItem(LeftX - 8.f, Y, RowW, RowH, It.Action, 0, bHover);

        // Pure frameless hover feather: whisper-soft horizontal mist & blooming star (NO pill box or border!)
        if (L > 0.01f)
        {
            DrawHGrad(LeftX - 12.f, Y + 5.f, RowW * 0.84f, RowH - 10.f, It.BloomCol, 0.14f * L * A, 0.f);
            DrawHGrad(LeftX + 24.f, Y + RowH - 7.f, 124.f * L, 1.2f, It.BloomCol, 0.65f * L * A, 0.f);
            DrawFantasyStar(FVector2D(LeftX + 7.f, Y + RowH * 0.5f), 5.5f * L,
                FgPalette::WithAlpha(It.BloomCol, 0.96f * L * A));
        }

        const FLinearColor TxtCol = FMath::Lerp(FgPalette::WithAlpha(Ivory, 0.88f), It.BloomCol, L * 0.85f);
        const FVector2D Lsz = MeasureAiryText(It.Label, MenuPx, FallbackFont, 85);
        DrawAiryText(It.Label, LeftX + 24.f + 10.f * L, Y + (RowH - Lsz.Y) * 0.5f - 1.f,
            FgPalette::WithAlpha(TxtCol, TxtCol.A * A), MenuPx, FallbackFont, 85, 0.62f);
    }

    // ---- 6. Whisper-Quiet Bare Text Footer (ZERO boxed buttons!) ---------------------------
    {
        const float A = Stagger(Items.Num() + 2);
        const float FootY = H - 46.f;
        float Fx = LeftX + 24.f;

        auto DrawBareWhisper = [&](const FString& Label, FName Action, const FLinearColor& HoverCol)
        {
            const int32 Fpx = bThai ? 13 : 12;
            const FVector2D Sz = MeasureAiryText(Label, Fpx, FallbackFont, 65);
            bool bHover = false;
            const float L = RegisterUiItem(Fx - 6.f, FootY - 5.f, Sz.X + 12.f, Sz.Y + 10.f, Action, 0, bHover);
            const FLinearColor Col = FMath::Lerp(FLinearColor(0.88f, 0.96f, 0.94f, 0.82f), HoverCol, L);
            DrawAiryText(Label, Fx, FootY, FgPalette::WithAlpha(Col, Col.A * A), Fpx, FallbackFont, 65, 0.58f);
            if (L > 0.05f)
                DrawHGrad(Fx, FootY + Sz.Y + 3.f, Sz.X, 1.1f, HoverCol, 0.75f * L * A, 0.15f * L * A);
            Fx += Sz.X;
        };

        DrawBareWhisper(FgPalette::Loc(bThai, TEXT("English / ไทย"), TEXT("ภาษาไทย / EN")), FName("ToggleLang"), OpalFoam);
        Fx += 16.f;
        DrawFantasyStar(FVector2D(Fx, FootY + 8.f), 3.6f, FgPalette::WithAlpha(PearlGold, 0.72f * A));
        Fx += 16.f;
        DrawBareWhisper(FgPalette::Loc(bThai, TEXT("Quit"), TEXT("ออกจากเกม")), FName("QuitGame"), CoralPeach);
    }

    // ---- 7. Top-Right: Frameless Floating Pearl Tally (ZERO capsule border!) ---------------
    {
        const FString PearlVal = FString::FromInt(Mode->GetPearls());
        const FString PearlLab = FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก"));
        const FVector2D Vsz = MeasureAiryText(PearlVal, 17, FallbackFont, 65);
        const FVector2D Lsz = MeasureAiryText(PearlLab, 10, FallbackFont, 110);
        const float Rx = W - 40.f;
        const float Cy = 28.f;
        DrawSoftGlowOrb(FVector2D(Rx - Vsz.X - 14.f, Cy + Vsz.Y * 0.5f), 11.f, FgPalette::WithAlpha(PearlGold, 0.50f * UiAlpha));
        DrawFantasyStar(FVector2D(Rx - Vsz.X - 14.f, Cy + Vsz.Y * 0.5f), 5.5f, FgPalette::WithAlpha(PearlGold, 0.96f * UiAlpha));
        DrawAiryText(PearlVal, Rx - Vsz.X, Cy, FgPalette::WithAlpha(PearlGold, 0.96f * UiAlpha), 17, FallbackFont, 65, 0.56f);
        DrawAiryText(PearlLab, Rx - Lsz.X, Cy + Vsz.Y + 1.f, FgPalette::WithAlpha(SoftMint, 0.68f * UiAlpha), 10, FallbackFont, 110, 0.48f);
        if (Mode->GetApexPrestigeLevel() > 0)
        {
            DrawPrestigeStarBadge(Rx, Cy + Vsz.Y + 21.f, Mode->GetApexPrestigeLevel(), bThai, FallbackFont, UiAlpha);
        }
    }

    // ---- 8. Bottom-Right: Airy National-Geographic Species Signature (Regular weight!) -----
    {
        const bool bClown = Player->IsClownfish();
        const bool bMoray = Player->IsMoray();
        const FString HeroName = bClown
            ? FgPalette::Loc(bThai, TEXT("Ocellaris Clownfish"), TEXT("ปลาการ์ตูนส้มขาว"))
            : (bMoray
                ? FgPalette::Loc(bThai, TEXT("Giant Moray Eel"), TEXT("ปลาไหลมอเรย์ยักษ์"))
                : FgPalette::Loc(bThai, TEXT("Coral Hind"), TEXT("ปลากะรังจุดฟ้า")));
        const FString Latin = bClown ? TEXT("Amphiprion ocellaris") : (bMoray ? TEXT("Gymnothorax javanicus") : TEXT("Cephalopholis miniata"));

        const float Rx = W - 44.f;
        const FVector2D Nsz = MeasureAiryText(HeroName, bThai ? 24 : 23, FallbackFont, 75);
        const FVector2D Lsz = MeasureAiryText(Latin, 12, FallbackFont, 70);
        const float BaseY = H - 86.f;

        DrawAiryText(HeroName, Rx - Nsz.X, BaseY, FgPalette::WithAlpha(Ivory, 0.94f * UiAlpha), bThai ? 24 : 23, FallbackFont, 75, 0.60f);
        const float FilY = BaseY + Nsz.Y + 6.f;
        const float FilW = FMath::Max(Nsz.X, Lsz.X) + 22.f;
        DrawHGrad(Rx - FilW - 10.f, FilY, FilW, 1.2f, PearlGold, 0.f, 0.78f * UiAlpha);
        DrawFantasyStar(FVector2D(Rx - 3.f, FilY + 0.6f), 4.5f, FgPalette::WithAlpha(PearlGold, 0.92f * UiAlpha));
        DrawAiryText(Latin, Rx - Lsz.X, FilY + 8.f, FgPalette::WithAlpha(SoftMint, 0.80f * UiAlpha), 12, FallbackFont, 70, 0.54f);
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
    const FLinearColor SeaVeil = FgPalette::SeaMist;
    const FLinearColor SpeciesCol = bClown ? FgPalette::OpalFoam : (bMoray ? FgPalette::MorayEmerald : FgPalette::PearlGold);

    if (!Mode->IsKeybindsModalOpen())
        bHubStyledFocus = true;

    // 0. Band-free 4-edge lagoon watercolor veils (leaves wide center ocean pure for 360° 3D turntable!)
    DrawVGrad(0.f, 0.f, W, 134.f, SeaVeil, 0.68f * UiAlpha, 0.f);
    DrawHGrad(0.f, 0.f, 355.f, H, SeaVeil, 0.74f * UiAlpha, 0.f);
    DrawHGrad(W - 360.f, 0.f, 360.f, H, SeaVeil, 0.f, 0.74f * UiAlpha);
    DrawVGrad(0.f, H - 150.f, W, 150.f, SeaVeil, 0.f, 0.70f * UiAlpha);

    // Fantasy Soft Ocean rounded glass chip helper (SeaMist glass + PearlGold/OpalFoam rim glow)
    auto DrawGlassChip = [&](float X, float Y, float Wd, float Ht, const FString& Label, const FString& Sub,
        FName Action, int32 Payload, bool bSelected, const FLinearColor& Accent, int32 Px)
    {
        bool bHover = false;
        const float L = RegisterUiItem(X, Y, Wd, Ht, Action, Payload, bHover);
        const float Mix = bSelected ? 1.f : L;
        const FLinearColor Fill(
            FMath::Lerp(0.006f, Accent.R * 0.16f, Mix * (bSelected ? 0.95f : 0.65f)),
            FMath::Lerp(0.044f, Accent.G * 0.18f, Mix * (bSelected ? 0.95f : 0.65f)),
            FMath::Lerp(0.068f, Accent.B * 0.18f, Mix * (bSelected ? 0.95f : 0.65f)),
            (bSelected ? 0.88f : (0.62f + 0.26f * L)) * UiAlpha);
        const FLinearColor Border = bSelected
            ? FgPalette::WithAlpha(Accent, 0.84f * UiAlpha)
            : FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.68f, 0.97f, 0.91f, 0.28f), Accent, L * 0.85f), UiAlpha);

        if (Sub.IsEmpty())
        {
            DrawSoftPill(X, Y, Wd, Ht, Fill, Border);
            if (bSelected || L > 0.05f)
            {
                DrawSoftPill(X + 4.f, Y + 2.f, Wd - 8.f, Ht * 0.40f,
                    FLinearColor(0.92f, 0.99f, 0.97f, (0.06f + 0.06f * Mix) * UiAlpha), FLinearColor::Transparent);
            }
            int32 FitPx = Px;
            while (FitPx > 9 && MeasureVecText(Label, FitPx, FallbackFont).X > (Wd - 14.f))
                --FitPx;
            const FVector2D Lsz = MeasureVecText(Label, FitPx, FallbackFont);
            const FLinearColor TxtCol = bSelected ? Accent : FMath::Lerp(FgPalette::Ivory, FgPalette::TextWhite, L);
            DrawSoftVecText(Label, X + (Wd - Lsz.X) * 0.5f, Y + (Ht - Lsz.Y) * 0.5f - 1.f,
                FgPalette::WithAlpha(TxtCol, UiAlpha), FitPx, FallbackFont, 0.60f);
        }
        else
        {
            DrawSoftRoundPanel(X, Y, Wd, Ht, 12.f, Fill, Border, (bSelected ? 0.07f : 0.035f * L) * UiAlpha);
            if (bSelected || L > 0.05f)
            {
                const float HalfSpan = (Wd - 24.f) * 0.5f;
                const float PeakA = (bSelected ? 0.78f : 0.58f * L) * UiAlpha;
                if (HalfSpan > 6.f)
                {
                    DrawHGrad(X + 12.f, Y + 1.f, HalfSpan, 1.5f, Accent, 0.f, PeakA);
                    DrawHGrad(X + 12.f + HalfSpan, Y + 1.f, HalfSpan, 1.5f, Accent, PeakA, 0.f);
                }
            }
            const FLinearColor TxtCol = bSelected ? Accent : FMath::Lerp(FgPalette::Ivory, FgPalette::TextWhite, L);
            DrawSoftVecText(Label, X + 12.f, Y + 7.f, FgPalette::WithAlpha(TxtCol, UiAlpha), Px, FallbackFont, 0.62f);
            int32 SubPx = 10;
            while (SubPx > 8 && MeasureVecText(Sub, SubPx, FallbackFont).X > (Wd - 22.f))
                --SubPx;
            DrawSoftVecText(Sub, X + 12.f, Y + 26.f,
                FgPalette::WithAlpha(bSelected ? FgPalette::Ivory : FgPalette::SoftMint, 0.88f * UiAlpha), SubPx, FallbackFont, 0.50f);
        }
    };

    // 1. TOP-LEFT Back Chip & TOP-RIGHT Luminous Pearl Tally (+ Prestige Badge)
    DrawGlassChip(28.f, 18.f, 168.f, 34.f,
        FgPalette::Loc(bThai, TEXT("<  Sanctuary"), TEXT("<  กลับหน้าหลัก")), TEXT(""),
        FName("BackToHome"), 0, false, FgPalette::OpalFoam, 12);

    {
        const float Rx = W - 28.f;
        const FString PVal = FString::FromInt(Mode->GetPearls());
        const FString PLab = FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก"));
        const FVector2D Vsz = MeasureVecText(PVal, 21, FallbackFont);
        const FVector2D Lsz = MeasureVecText(PLab, 10, FallbackFont);
        DrawSoftGlowOrb(FVector2D(Rx - Vsz.X - 13.f, 14.f + Vsz.Y * 0.5f), 11.f, FgPalette::WithAlpha(FgPalette::PearlGold, 0.50f * UiAlpha));
        DrawFantasyStar(FVector2D(Rx - Vsz.X - 13.f, 14.f + Vsz.Y * 0.5f), 5.5f, FgPalette::WithAlpha(FgPalette::PearlGold, 0.96f * UiAlpha));
        DrawSoftVecText(PVal, Rx - Vsz.X, 14.f, FgPalette::WithAlpha(FgPalette::PearlGold, UiAlpha), 21, FallbackFont, 0.62f);
        DrawSoftVecText(PLab, Rx - Lsz.X, 15.f + Vsz.Y, FgPalette::WithAlpha(FgPalette::SoftMint, 0.84f * UiAlpha), 10, FallbackFont, 0.50f);
        if (Mode->GetApexPrestigeLevel() > 0)
        {
            DrawPrestigeStarBadge(Rx - FMath::Max(Vsz.X, Lsz.X) - 34.f, 20.f, Mode->GetApexPrestigeLevel(), bThai, FallbackFont, UiAlpha);
        }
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
            DrawFantasyStar(FVector2D(LeftX + 6.f, CurY + 6.f), 4.2f, FgPalette::WithAlpha(Accent, 0.92f * UiAlpha));
            DrawSoftVecText(Title, LeftX + 16.f, CurY, FgPalette::WithAlpha(Accent, UiAlpha), 11, FallbackFont, 0.56f);
            if (!RightTag.IsEmpty())
            {
                const FVector2D Rsz = MeasureVecText(RightTag, 10, FallbackFont);
                DrawSoftVecText(RightTag, LeftX + PanelW - Rsz.X, CurY + 1.f, FgPalette::WithAlpha(FgPalette::SoftMint, 0.86f * UiAlpha), 10, FallbackFont, 0.48f);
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
            FgPalette::Loc(bThai, TEXT("Free Swim"), TEXT("ว่ายอิสระ (ชิลล์)")),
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
            DrawRect(FLinearColor(0.72f, 0.94f, 0.92f, 0.08f * UiAlpha), LeftX, CurY + ModeH - 1.f, PanelW, 1.f);
            if (Glow > 0.02f)
            {
                DrawHGrad(LeftX, CurY + 2.f, PanelW, ModeH - 4.f, MR.Accent, (bActive ? 0.24f : 0.16f * L) * UiAlpha, 0.f);
                DrawFantasyStar(FVector2D(LeftX + 7.f, CurY + ModeH * 0.5f), bActive ? 4.8f : 4.0f * L,
                    FgPalette::WithAlpha(MR.Accent, (bActive ? 0.96f : 0.78f * L) * UiAlpha));
            }
            const float ShiftX = bActive ? 18.f : (14.f + 5.f * L);
            const FLinearColor TitleCol = bActive ? MR.Accent : FMath::Lerp(FgPalette::Ivory, FgPalette::TextWhite, L);
            DrawSoftVecText(MR.Name, LeftX + ShiftX, CurY + 5.f, FgPalette::WithAlpha(TitleCol, UiAlpha), 14, FallbackFont, 0.60f);
            DrawSoftVecText(MR.Sub, LeftX + ShiftX, CurY + 23.f, FgPalette::WithAlpha(bActive ? FgPalette::Ivory : FgPalette::SoftMint, 0.84f * UiAlpha), 10, FallbackFont, 0.48f);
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

        DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Biology & Combat"), TEXT("ชีววิทยา & พลังต่อสู้")),
            CardX + 18.f, CardY + 16.f, FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha), 17, FallbackFont, 0.65f);
        DrawHGrad(CardX + 18.f, CardY + 46.f, CardW - 36.f, 1.5f, SpeciesCol, 0.85f * UiAlpha, 0.f);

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

    // 5. BOTTOM-CENTER: Velvety Fantasy Pearl-Gold Dive CTA + Turntable Whisper
    {
        const float BtnW = 288.f;
        const float BtnH = 54.f;
        const float BtnX = (W - BtnW) * 0.5f;
        const float BtnY = H - 92.f;
        DrawHeroCtaButton(BtnX, BtnY, BtnW, BtnH,
            FgPalette::Loc(bThai, TEXT("Dive Now"), TEXT("เริ่มดำน้ำเลย")), TEXT(""),
            FName("PlayDive"), 0,
            FLinearColor(0.97f, 0.85f, 0.56f, 0.96f), FLinearColor(0.70f, 0.96f, 0.90f, 0.98f),
            FallbackFont, UiAlpha, true, bReducedMotion);

        const FString Hint = FgPalette::Loc(bThai,
            TEXT("Drag to orbit 360°  ·  Scroll to zoom"),
            TEXT("ลากเมาส์หมุนดู 360°  ·  ลูกกลิ้งซูม"));
        const FVector2D Hsz = MeasureVecText(Hint, 11, FallbackFont);
        DrawSoftVecText(Hint, (W - Hsz.X) * 0.5f, BtnY + BtnH + 10.f,
            FgPalette::WithAlpha(FLinearColor(0.88f, 0.97f, 0.95f, 0.88f), UiAlpha), 11, FallbackFont, 0.62f);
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
    const FLinearColor SeaBackdrop(0.004f, 0.024f, 0.038f, 1.f);
    DrawRect(FLinearColor(0.004f, 0.024f, 0.038f, 0.78f), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 110.f, SeaBackdrop, 0.45f, 0.f);
    DrawVGrad(0.f, H - 110.f, W, 110.f, SeaBackdrop, 0.f, 0.45f);

    const float ModalW = FMath::Min(912.f, W - 40.f);
    const float ModalH = 566.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawGlassCard(Mx, My, ModalW, ModalH, 12.f, FgPalette::MorayEmerald, 1.f, false);

    // Clean Fantasy Header (zero redundant eyebrow kicker, generous Thai ascender/descender pitch!)
    DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Andaman Ocean Codex"), TEXT("สารานุกรมสัตว์ทะเลอันดามัน")),
        Mx + 28.f, My + 15.f, FgPalette::TextWhite, 23, FallbackFont, 0.65f);
    DrawSoftVecText(FgPalette::Loc(bThai,
        TEXT("Swim near marine life during dives to scan & unlock (+25 Pearls each)"),
        TEXT("ว่ายเข้าใกล้สัตว์ทะเลระหว่างดำน้ำเพื่อสแกนปลดล็อก (+25 ไข่มุกต่อชนิด)")),
        Mx + 28.f, My + 53.f, FLinearColor(0.84f, 0.96f, 0.93f, 0.88f), 11, FallbackFont, 0.55f);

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
          TEXT("Chromis, Reef Fish & Fresh Carcasses"), TEXT("ปลาฝูงเดมเซลและเนื้อเหยื่อ"),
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

        // Luminous discovery star pip on right edge (zero chamfer boxes!)
        const FVector2D PipC(ListX + ListW - 14.f, Ry + RowH * 0.5f);
        if (bDisc)
        {
            DrawSoftGlowOrb(PipC, 8.f, FgPalette::WithAlpha(RowAccent, 0.45f));
            DrawFantasyStar(PipC, 4.8f, RowAccent);
        }
        else
        {
            DrawRing(PipC, 3.6f, 1.2f, FLinearColor(0.68f, 0.95f, 0.90f, 0.32f));
        }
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

        // Soft rounded Lagoon Glass Survival & Ecology Note
        const float NoteH = 98.f;
        DrawSoftRoundPanel(DetX + 24.f, Dy, DetW - 48.f, NoteH, 12.f,
            FLinearColor(0.008f, 0.048f, 0.070f, 0.56f), FgPalette::WithAlpha(E.Accent, 0.36f), 0.03f);
        DrawFantasyStar(FVector2D(DetX + 38.f, Dy + 17.f), 4.2f, E.Accent);
        DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Survival & Ecology Note"), TEXT("เคล็ดลับการเอาตัวรอด")),
            DetX + 48.f, Dy + 10.f, E.Accent, 11, FallbackFont, 0.56f);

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

    // Bottom Fantasy Soft Ocean Back Pill
    {
        const float Bw = 224.f, Bh = 38.f;
        const float Bx = Mx + ModalW - Bw - 26.f;
        const float By = My + ModalH - 54.f;
        bool bHover = false;
        const float L = RegisterUiItem(Bx, By, Bw, Bh, FName("BackToHome"), 0, bHover);
        DrawSoftPill(Bx, By, Bw, Bh,
            FLinearColor(FMath::Lerp(0.006f, 0.032f, L), FMath::Lerp(0.044f, 0.145f, L), FMath::Lerp(0.068f, 0.125f, L), 0.74f + 0.20f * L),
            FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.68f, 0.97f, 0.91f, 0.42f), FgPalette::MorayEmerald, L), 0.92f));
        const FString BackLbl = FgPalette::Loc(bThai, TEXT("<  Back to Sanctuary"), TEXT("<  กลับหน้าหลัก"));
        const FVector2D Bsz = MeasureVecText(BackLbl, 13, FallbackFont);
        DrawSoftVecText(BackLbl, Bx + (Bw - Bsz.X) * 0.5f, By + (Bh - Bsz.Y) * 0.5f - 1.f,
            FMath::Lerp(FgPalette::SoftMint, FgPalette::Ivory, L), 13, FallbackFont, 0.60f);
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
    const FLinearColor SeaBackdrop(0.004f, 0.024f, 0.038f, 1.f);
    DrawRect(FLinearColor(0.004f, 0.024f, 0.038f, 0.78f), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 96.f, SeaBackdrop, 0.45f, 0.f);
    DrawVGrad(0.f, H - 96.f, W, 96.f, SeaBackdrop, 0.f, 0.45f);

    const float ModalW = FMath::Min(918.f, W - 36.f);
    const float ModalH = 656.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawGlassCard(Mx, My, ModalW, ModalH, 12.f, FgPalette::GoldAccent, 1.f, false);

    // Clean Fantasy Header (zero eyebrow clutter, generous Thai spacing!) + Pearl Vault
    DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Evolution Lab & Mutations"), TEXT("ศูนย์วิวัฒนาการ & ชุดกลายพันธุ์")),
        Mx + 28.f, My + 14.f, FgPalette::TextWhite, 22, FallbackFont, 0.65f);
    const FString Sub = Mode->GetDefeatedBossCount() > 0
        ? FgPalette::Loc(bThai,
            TEXT("Apex Hunter Discount (-25% Mutations) Active  ·  4 Upgrade Trees + 3 Live Shader Sets"),
            TEXT("ส่วนลดนักล่าบอส (-25% ชุดกลายพันธุ์) เปิดใช้แล้ว  ·  4 สายพลัง + ชุดกลายพันธุ์ 3 แบบ"))
        : FgPalette::Loc(bThai,
            TEXT("Evolve 4 biology trees & unlock live GPU Mutation Sets (Slay any Apex Boss for -25%)"),
            TEXT("อัปเกรด 4 สายพลังและปลดล็อกชุดกลายพันธุ์เปลี่ยนสีสด (พิชิตบอสลดราคา 25%)"));
    DrawSoftVecText(Sub, Mx + 28.f, My + 50.f,
        Mode->GetDefeatedBossCount() > 0 ? FgPalette::MorayEmerald : FLinearColor(0.84f, 0.96f, 0.93f, 0.88f), 11, FallbackFont, 0.55f);

    {
        const float Rx = Mx + ModalW - 28.f;
        const FString PVal = FString::FromInt(Mode->GetPearls());
        const FString PLab = FgPalette::Loc(bThai, TEXT("PEARLS"), TEXT("ไข่มุก"));
        const FVector2D Vsz = MeasureVecText(PVal, 24, FallbackFont);
        const FVector2D Lsz = MeasureVecText(PLab, 10, FallbackFont);
        DrawSoftGlowOrb(FVector2D(Rx - Vsz.X - 13.f, My + 12.f + Vsz.Y * 0.5f), 11.f, FgPalette::WithAlpha(FgPalette::PearlGold, 0.52f));
        DrawFantasyStar(FVector2D(Rx - Vsz.X - 13.f, My + 12.f + Vsz.Y * 0.5f), 5.5f, FgPalette::PearlGold);
        DrawSoftVecText(PVal, Rx - Vsz.X, My + 12.f, FgPalette::PearlGold, 24, FallbackFont, 0.65f);
        DrawSoftVecText(PLab, Rx - Lsz.X, My + 46.f, FgPalette::SoftMint, 10, FallbackFont, 0.50f);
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

        // Center: 5 Luminous Soft-Pill Pearl Energy Capsules
        const float PipStartX = RowX + 398.f;
        const float PipY = RowY + 17.f;
        for (int32 p = 0; p < NurseryRules::MaxEvolutionTier; ++p)
        {
            const bool bFilled = p < CurLvl;
            const float PxPos = PipStartX + p * 36.f;
            DrawSoftPill(PxPos, PipY, 28.f, 12.f,
                bFilled ? Def.Accent : FgPalette::WithAlpha(FgPalette::SeaMist, 0.84f),
                bFilled ? FLinearColor(1.f, 0.99f, 0.95f, 0.72f) : FgPalette::WithAlpha(Def.Accent, 0.34f));
            if (bFilled)
            {
                DrawSoftGlowOrb(FVector2D(PxPos + 14.f, PipY + 6.f), 11.f, FgPalette::WithAlpha(Def.Accent, 0.30f));
            }
        }
        DrawSoftVecText(FString::Printf(TEXT("%s %d / %d"),
            FgPalette::Loc(bThai, TEXT("Tier"), TEXT("ขั้น")), CurLvl, NurseryRules::MaxEvolutionTier),
            PipStartX, RowY + 37.f, FLinearColor(0.84f, 0.96f, 0.93f, 0.88f), 10, FallbackFont, 0.50f);

        // Right: Luminous Upgrade CTA or Max Badge
        const float BuyW = 212.f;
        const float BuyX = RowX + RowW - BuyW - 6.f;
        if (bMax)
        {
            DrawSoftPill(BuyX, RowY + 10.f, BuyW, 40.f,
                FLinearColor(0.02f, 0.16f, 0.12f, 0.88f), FgPalette::WithAlpha(FgPalette::MorayEmerald, 0.80f));
            const FString MaxStr = FgPalette::Loc(bThai, TEXT("Max Evolved"), TEXT("อัปเกรดสูงสุดแล้ว"));
            const FVector2D Msz = MeasureVecText(MaxStr, 13, FallbackFont);
            DrawFantasyStar(FVector2D(BuyX + (BuyW - Msz.X) * 0.5f - 12.f, RowY + 30.f), 4.5f, FgPalette::MorayEmerald);
            DrawSoftVecText(MaxStr, BuyX + (BuyW - Msz.X) * 0.5f + 4.f, RowY + 21.f, FgPalette::MorayEmerald, 13, FallbackFont, 0.62f);
        }
        else if (bCanBuy)
        {
            const FString BuyTitle = FgPalette::Loc(bThai, TEXT("Evolve"), TEXT("อัปเกรด"));
            const FString BuySub = FString::Printf(TEXT("%d %s"), Cost, FgPalette::Loc(bThai, TEXT("Pearls"), TEXT("ไข่มุก")));
            DrawHeroCtaButton(BuyX, RowY + 10.f, BuyW, 40.f, BuyTitle, BuySub,
                FName("BuyEvolution"), r,
                FLinearColor(0.97f, 0.85f, 0.56f, 0.96f), FLinearColor(0.68f, 0.96f, 0.90f, 0.98f),
                FallbackFont, 1.f, false, bReducedMotion);
        }
        else
        {
            bool bHover = false;
            const float L = RegisterUiItem(BuyX, RowY + 10.f, BuyW, 40.f, FName("BuyEvolution"), r, bHover);
            DrawSoftPill(BuyX, RowY + 10.f, BuyW, 40.f,
                FLinearColor(0.006f, 0.036f, 0.056f, 0.68f + 0.14f * L), FLinearColor(0.68f, 0.95f, 0.90f, 0.26f));
            const FString NeedStr = FString::Printf(TEXT("%s · %d"), FgPalette::Loc(bThai, TEXT("Need"), TEXT("ต้องใช้")), Cost);
            const FVector2D Nsz = MeasureVecText(NeedStr, 12, FallbackFont);
            DrawSoftVecText(NeedStr, BuyX + (BuyW - Nsz.X) * 0.5f, RowY + 22.f, FgPalette::SoftMint, 12, FallbackFont, 0.52f);
        }

        RowY += RowH + 4.f;
    }

    // #148 EVOLUTION MUTATION SETS (3 Showcase Translucent Glass Cards!)
    RowY += 10.f;
    DrawFantasyStar(FVector2D(RowX + 6.f, RowY + 6.f), 4.5f, FgPalette::OpalFoam);
    DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Evolution Mutation Sets  ·  Live Cosmetic Shader + Perk"),
        TEXT("ชุดกลายพันธุ์วิวัฒนาการ  ·  เปลี่ยนเฉดเดอร์สีสด + โบนัสพิเศษ")),
        RowX + 18.f, RowY, FgPalette::OpalFoam, 11, FallbackFont, 0.58f);

    const EEvolutionMutation EquippedMut = Mode->GetEquippedMutation(SelectedSp);
    if (EquippedMut != EEvolutionMutation::None)
    {
        const float Rx = RowX + RowW - 172.f;
        bool bHover = false;
        const float L = RegisterUiItem(Rx, RowY - 5.f, 172.f, 24.f, FName("UnequipMutation"), 0, bHover);
        DrawSoftPill(Rx, RowY - 5.f, 172.f, 24.f,
            FLinearColor(0.008f, 0.048f, 0.072f, 0.72f + 0.20f * L),
            FgPalette::WithAlpha(FMath::Lerp(FgPalette::OpalFoam, FgPalette::PearlGold, L), 0.58f + 0.28f * L));
        const FString RstLbl = FgPalette::Loc(bThai, TEXT("Reset Natural"), TEXT("กลับเป็นสีธรรมชาติ"));
        const FVector2D Rsz = MeasureVecText(RstLbl, 10, FallbackFont);
        DrawSoftVecText(RstLbl, Rx + (172.f - Rsz.X) * 0.5f, RowY + 1.f, FgPalette::Ivory, 10, FallbackFont, 0.55f);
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
            DrawSoftPill(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f,
                FLinearColor(0.02f, 0.18f, 0.12f, 0.90f), FgPalette::WithAlpha(FgPalette::MorayEmerald, 0.82f));
            const FString EqStr = FgPalette::Loc(bThai, TEXT("Equipped  ·  Active"), TEXT("สวมใส่อยู่  ·  ใช้งาน"));
            const FVector2D Esz = MeasureVecText(EqStr, 12, FallbackFont);
            DrawFantasyStar(FVector2D(Cx + (MutCardW - Esz.X) * 0.5f - 11.f, BtnY + 18.f), 4.2f, FgPalette::MorayEmerald);
            DrawSoftVecText(EqStr, Cx + (MutCardW - Esz.X) * 0.5f + 4.f, BtnY + 10.f, FgPalette::MorayEmerald, 12, FallbackFont, 0.60f);
        }
        else if (bUnlocked)
        {
            DrawHeroCtaButton(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f,
                FgPalette::Loc(bThai, TEXT("Equip Mutation"), TEXT("สวมใส่ชุดนี้")), TEXT(""),
                FName("SelectMutation"), static_cast<int32>(MD.Mut),
                MD.Accent, FgPalette::Ivory, FallbackFont, 1.f, false, bReducedMotion);
        }
        else if (bCanAfford)
        {
            const FString UnlTitle = FgPalette::Loc(bThai, TEXT("Unlock"), TEXT("ปลดล็อก"));
            const FString UnlSub = FString::Printf(TEXT("%d %s"), Cost, FgPalette::Loc(bThai, TEXT("Pearls"), TEXT("ไข่มุก")));
            DrawHeroCtaButton(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f, UnlTitle, UnlSub,
                FName("SelectMutation"), static_cast<int32>(MD.Mut),
                MD.Accent, FgPalette::PearlGold, FallbackFont, 1.f, false, bReducedMotion);
        }
        else
        {
            bool bHover = false;
            const float L = RegisterUiItem(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f, FName("SelectMutation"), static_cast<int32>(MD.Mut), bHover);
            DrawSoftPill(Cx + 12.f, BtnY, MutCardW - 24.f, 36.f,
                FLinearColor(0.006f, 0.036f, 0.056f, 0.70f + 0.14f * L), FLinearColor(0.68f, 0.95f, 0.90f, 0.28f));
            const FString NeedStr = FString::Printf(TEXT("%s · %d %s"),
                FgPalette::Loc(bThai, TEXT("Unlock"), TEXT("ปลดล็อก")), Cost, FgPalette::Loc(bThai, TEXT("Pearls"), TEXT("ไข่มุก")));
            const FVector2D Nsz = MeasureVecText(NeedStr, 11, FallbackFont);
            DrawSoftVecText(NeedStr, Cx + (MutCardW - Nsz.X) * 0.5f, BtnY + 10.f, FgPalette::SoftMint, 11, FallbackFont, 0.52f);
        }
    }

    // Bottom Navigation: Quiet Soft-Pill Back + Luminous Prep CTA
    const float FootY = My + ModalH - 54.f;
    {
        const float Bw = 224.f, Bh = 38.f;
        bool bHover = false;
        const float L = RegisterUiItem(RowX, FootY, Bw, Bh, FName("BackToHome"), 0, bHover);
        DrawSoftPill(RowX, FootY, Bw, Bh,
            FLinearColor(FMath::Lerp(0.006f, 0.026f, L), FMath::Lerp(0.044f, 0.125f, L), FMath::Lerp(0.068f, 0.155f, L), 0.74f + 0.20f * L),
            FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.68f, 0.97f, 0.91f, 0.36f), FgPalette::OpalFoam, L), 0.92f));
        const FString BackLbl = FgPalette::Loc(bThai, TEXT("<  Back to Sanctuary"), TEXT("<  กลับหน้าหลัก"));
        const FVector2D Bsz = MeasureVecText(BackLbl, 13, FallbackFont);
        DrawSoftVecText(BackLbl, RowX + (Bw - Bsz.X) * 0.5f, FootY + (Bh - Bsz.Y) * 0.5f - 1.f,
            FMath::Lerp(FgPalette::SoftMint, FgPalette::Ivory, L), 13, FallbackFont, 0.60f);
    }
    DrawHeroCtaButton(RowX + RowW - 236.f, FootY, 236.f, 38.f,
        FgPalette::Loc(bThai, TEXT("Fish & Reef Prep  >"), TEXT("ไปเตรียมตัวลงน้ำ  >")), TEXT(""),
        FName("OpenLoadout"), 0,
        FLinearColor(0.97f, 0.85f, 0.56f, 0.96f), FLinearColor(0.70f, 0.96f, 0.90f, 0.98f),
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
    const FLinearColor SeaBackdrop(0.004f, 0.024f, 0.038f, 1.f);
    DrawRect(FLinearColor(0.004f, 0.024f, 0.038f, 0.80f), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 110.f, SeaBackdrop, 0.45f, 0.f);
    DrawVGrad(0.f, H - 110.f, W, 110.f, SeaBackdrop, 0.f, 0.45f);

    const float ModalW = FMath::Min(844.f, W - 40.f);
    const float ModalH = 544.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    const FLinearColor HeadAccent = R.bVictory ? FLinearColor(0.99f, 0.88f, 0.58f, 1.f) : (R.bDied ? FgPalette::HealthRed : FLinearColor(0.68f, 0.97f, 0.91f, 1.f));
    DrawGlassCard(Mx, My, ModalW, ModalH, 12.f, HeadAccent, 1.f, true);

    // Clean Fantasy Header (zero eyebrow kicker, airy Thai spacing!)
    const FString Header = R.bVictory
        ? FgPalette::Loc(bThai, TEXT("Apex Victory!"), TEXT("พิชิตน่านน้ำสำเร็จ!"))
        : (R.bDied
            ? FgPalette::Loc(bThai, TEXT("Devoured in the Reef"), TEXT("สิ้นชีพในแนวปะการัง"))
            : FgPalette::Loc(bThai, TEXT("Returned to Sanctuary"), TEXT("กลับสู่หน้าหลักอย่างปลอดภัย")));
    const FVector2D Hsz = MeasureVecText(Header, 26, FallbackFont);
    DrawSoftVecText(Header, Mx + (ModalW - Hsz.X) * 0.5f, My + 16.f, FgPalette::TextWhite, 26, FallbackFont, 0.68f);

    const TCHAR* SpStr = R.Species == EPlayerSpecies::Clownfish ? FgPalette::Loc(bThai, TEXT("Clownfish"), TEXT("ปลาการ์ตูน"))
        : (R.Species == EPlayerSpecies::MorayEel ? FgPalette::Loc(bThai, TEXT("Giant Moray"), TEXT("มอเรย์ยักษ์"))
                                                 : FgPalette::Loc(bThai, TEXT("Coral Hind"), TEXT("ปลากะรัง")));
    const FString MapStr = ANurseryPreviewMode::GetMapDisplayName(R.Map, bThai);
    const FString SubStr = FString::Printf(TEXT("%s  ·  %s  ·  %s %d"),
        SpStr, *MapStr, FgPalette::Loc(bThai, TEXT("Total Dives:"), TEXT("ดำน้ำสะสม:")), Mode->GetTotalDivesCompleted());
    const FVector2D Ssz = MeasureVecText(SubStr, 12, FallbackFont);
    DrawSoftVecText(SubStr, Mx + (ModalW - Ssz.X) * 0.5f, My + 56.f, FLinearColor(0.84f, 0.96f, 0.93f, 0.88f), 12, FallbackFont, 0.55f);
    DrawRect(FLinearColor(0.76f, 0.95f, 0.92f, 0.16f), Mx + 28.f, My + 84.f, ModalW - 56.f, 1.f);

    // Left Column: De-Boxed 2x3 Airy Fantasy Metric Grid (zero nested cards inside cards!)
    const float ColGap = 24.f;
    const float LeftX = Mx + 28.f;
    const float LeftW = 376.f;
    const float TopY = My + 98.f;
    const float TileW = (LeftW - 14.f) * 0.5f;
    const float TileH = 108.f;

    const int32 DurSec = FMath::FloorToInt(R.DurationSeconds);
    static const TCHAR* MetricLabelsEn[6] = { TEXT("Dive Time"), TEXT("Prey Hunted"), TEXT("Peak Stage"), TEXT("Max Combo"), TEXT("Frenzies"), TEXT("Discoveries") };
    static const TCHAR* MetricLabelsTh[6] = { TEXT("เวลาดำน้ำ"), TEXT("ล่าเหยื่อ"), TEXT("ขั้นสูงสุด"), TEXT("คอมโบสูงสุด"), TEXT("โหมดคลั่ง"), TEXT("ค้นพบใหม่") };
    const FString MetricVals[6] = {
        FString::Printf(TEXT("%02d:%02d"), DurSec / 60, DurSec % 60),
        FString::FromInt(R.Kills),
        bThai ? FString::Printf(TEXT("ขั้น %d"), R.MaxStage) : FString::Printf(TEXT("Stage %d"), R.MaxStage),
        FString::Printf(TEXT("x%d"), R.MaxCombo),
        FString::FromInt(R.FrenzyCount),
        FString::Printf(TEXT("+%d"), R.NewDiscoveries)
    };
    const FLinearColor MetricCols[6] = {
        FLinearColor(0.68f, 0.97f, 0.91f, 1.f), FgPalette::FoodGreen, FLinearColor(0.99f, 0.88f, 0.58f, 1.f),
        FgPalette::AmberWarn, FLinearColor(1.00f, 0.64f, 0.58f, 1.f), FgPalette::MorayEmerald
    };

    for (int32 m = 0; m < 6; ++m)
    {
        const float Tx = LeftX + (m % 2) * (TileW + 14.f);
        const float Ty = TopY + (m / 2) * (TileH + 10.f);
        DrawSoftRoundPanel(Tx, Ty, TileW, TileH, 12.f,
            FLinearColor(0.010f, 0.052f, 0.076f, 0.52f), FLinearColor(0.76f, 0.95f, 0.92f, 0.12f), 0.025f);
        DrawSoftGlowOrb(FVector2D(Tx + 18.f, Ty + 22.f), 8.f, FgPalette::WithAlpha(MetricCols[m], 0.72f));
        DrawSoftVecText(bThai ? MetricLabelsTh[m] : MetricLabelsEn[m], Tx + 30.f, Ty + 15.f,
            FLinearColor(0.84f, 0.96f, 0.93f, 0.88f), 11, FallbackFont, 0.55f);
        DrawSoftVecText(MetricVals[m], Tx + 16.f, Ty + 46.f, MetricCols[m], 27, FallbackFont, 0.65f);
    }

    // Right Column: Airy Pearl Earnings Ledger (separated by delicate seafoam divider — zero nested heavy card!)
    const float RightX = LeftX + LeftW + ColGap;
    const float RightW = ModalW - (RightX - Mx) - 28.f;
    const float LedgerH = 344.f;
    DrawRect(FLinearColor(0.76f, 0.95f, 0.92f, 0.14f), RightX - 12.f, TopY + 6.f, 1.f, LedgerH - 12.f);
    DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Pearls Earned This Dive"), TEXT("ไข่มุกที่ได้รับจากรอบนี้")),
        RightX + 12.f, TopY + 10.f, FLinearColor(0.99f, 0.88f, 0.58f, 1.f), 16, FallbackFont, 0.65f);
    DrawHGrad(RightX + 12.f, TopY + 42.f, RightW - 24.f, 1.5f, FLinearColor(0.99f, 0.88f, 0.58f, 1.f), 0.65f, 0.f);

    auto DrawLedgerRow = [&](float Y, const FString& Label, int32 Val, const FLinearColor& ValCol)
    {
        DrawSoftVecText(Label, RightX + 12.f, Y, FgPalette::TextWhite, 12, FallbackFont, 0.50f);
        const FString VStr = FString::Printf(TEXT("+%d"), Val);
        const FVector2D Vsz = MeasureVecText(VStr, 13, FallbackFont);
        DrawSoftVecText(VStr, RightX + RightW - 12.f - Vsz.X, Y, ValCol, 13, FallbackFont, 0.60f);
    };

    float Ly = TopY + 52.f;
    DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Hunting & Kills"), TEXT("การล่าเหยื่อ")), R.HuntPearls, FgPalette::FoodGreen); Ly += 23.f;
    DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Growth & Stage Bonus"), TEXT("การเติบโต & ชัยชนะ")), R.GrowthPearls, FLinearColor(0.68f, 0.97f, 0.91f, 1.f)); Ly += 23.f;
    DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Combo & Frenzy Bonus"), TEXT("โบนัสคอมโบ & คลั่ง")), R.ComboPearls, FgPalette::AmberWarn); Ly += 23.f;
    DrawLedgerRow(Ly, bThai ? FString::Printf(TEXT("ภารกิจ (%d/3)"), R.ContractsCompleted) : FString::Printf(TEXT("Contracts (%d/3)"), R.ContractsCompleted), R.ContractPearls, FLinearColor(0.99f, 0.88f, 0.58f, 1.f)); Ly += 23.f;
    DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Codex Discoveries"), TEXT("สแกนสัตว์ทะเลใหม่")), R.DiscoveryPearls, FgPalette::MorayEmerald); Ly += 23.f;
    if (R.BountyPearls > 0)
    {
        DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Apex Bounty Boss Slain!"), TEXT("สังหารบอสค่าหัว!")), R.BountyPearls, FLinearColor(1.00f, 0.64f, 0.58f, 1.f)); Ly += 23.f;
    }
    if (R.NightBonusPearls > 0)
    {
        DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("Biolum Night Bonus (+25%)"), TEXT("โบนัสดำกลางคืน (+25%)")), R.NightBonusPearls, FLinearColor(0.68f, 0.97f, 0.91f, 1.f)); Ly += 23.f;
    }
    if (R.TutorialPearls > 0)
    {
        DrawLedgerRow(Ly, FgPalette::Loc(bThai, TEXT("First-Dive Training"), TEXT("โบนัสฝึกดำน้ำครั้งแรก")), R.TutorialPearls, FLinearColor(0.99f, 0.88f, 0.58f, 1.f));
    }

    // Highlighted Soft Pill Total Payout Strip
    const float TotY = TopY + 246.f;
    DrawSoftRoundPanel(RightX + 8.f, TotY, RightW - 16.f, 50.f, 12.f,
        FLinearColor(0.99f, 0.88f, 0.58f, 0.14f), FLinearColor(0.99f, 0.88f, 0.58f, 0.42f), 0.03f);
    DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Total Earned"), TEXT("ได้รับทั้งหมด")), RightX + 22.f, TotY + 15.f, FgPalette::TextWhite, 15, FallbackFont, 0.65f);
    const FString TotStr = FString::Printf(TEXT("+%d"), R.TotalPearls);
    const FVector2D Totsz = MeasureVecText(TotStr, 24, FallbackFont);
    DrawSoftVecText(TotStr, RightX + RightW - 22.f - Totsz.X, TotY + 9.f, FLinearColor(0.99f, 0.88f, 0.58f, 1.f), 24, FallbackFont, 0.65f);
    DrawSoftGlowOrb(FVector2D(RightX + RightW - 36.f - Totsz.X, TotY + 25.f), 9.f, FLinearColor(0.99f, 0.88f, 0.58f, 0.95f));

    const FString VaultStr = FString::Printf(TEXT("%s: %d %s"),
        FgPalette::Loc(bThai, TEXT("Pearl Vault"), TEXT("ไข่มุกสะสมในคลัง")),
        Mode->GetPearls(), FgPalette::Loc(bThai, TEXT("Pearls"), TEXT("ไข่มุก")));
    DrawSoftVecText(VaultStr, RightX + 14.f, TopY + 310.f, FLinearColor(0.68f, 0.97f, 0.91f, 0.94f), 13, FallbackFont, 0.60f);

    // Bottom Actions: Soft-Pill Sanctuary Button + Luminous Champagne Pearl Evolution CTA
    const float FootY = My + ModalH - 64.f;
    {
        const float Bw = 264.f, Bh = 44.f;
        bool bHover = false;
        const float L = RegisterUiItem(Mx + 26.f, FootY, Bw, Bh, FName("BackToHome"), 0, bHover);
        DrawSoftPill(Mx + 26.f, FootY, Bw, Bh,
            FLinearColor(FMath::Lerp(0.006f, 0.026f, L), FMath::Lerp(0.044f, 0.125f, L), FMath::Lerp(0.068f, 0.155f, L), 0.74f + 0.20f * L),
            FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.68f, 0.97f, 0.91f, 0.36f), FgPalette::OpalFoam, L), 0.92f));
        const FString ContLbl = FgPalette::Loc(bThai, TEXT("Continue to Sanctuary"), TEXT("กลับหน้าเมนูหลัก"));
        const FVector2D Csz = MeasureVecText(ContLbl, 14, FallbackFont);
        DrawSoftVecText(ContLbl, Mx + 26.f + (Bw - Csz.X) * 0.5f, FootY + (Bh - Csz.Y) * 0.5f - 1.f,
            FMath::Lerp(FgPalette::SoftMint, FgPalette::Ivory, L), 14, FallbackFont, 0.60f);
    }
    DrawHeroCtaButton(Mx + ModalW - 26.f - 292.f, FootY, 292.f, 44.f,
        FgPalette::Loc(bThai, TEXT("Visit Evolution Lab  >"), TEXT("อัปเกรดที่ศูนย์วิวัฒนาการ  >")), TEXT(""),
        FName("OpenEvolution"), 0,
        FLinearColor(0.97f, 0.85f, 0.56f, 0.96f), FLinearColor(0.68f, 0.96f, 0.90f, 0.98f),
        FallbackFont, 1.f, false, bReducedMotion);
}

void ANurseryHUD::DrawTrophyRoomModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;
    Buttons.Reset();
    Sliders.Reset();
    bHubStyledFocus = true;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();
    const int32 Tab = Mode->GetTrophyTab();
    const int32 Page = Mode->GetTrophyPage();
    const int32 TotalAch = FMath::Max(1, static_cast<int32>(EAchievementId::Count));
    const int32 Unlocked = Mode->GetUnlockedAchievementCount();
    const int32 Pct = FMath::RoundToInt((static_cast<float>(Unlocked) / static_cast<float>(TotalAch)) * 100.f);
    const FLinearColor SeaBackdrop(0.004f, 0.024f, 0.038f, 1.f);
    DrawRect(FLinearColor(0.004f, 0.024f, 0.038f, 0.78f), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 96.f, SeaBackdrop, 0.45f, 0.f);
    DrawVGrad(0.f, H - 96.f, W, 96.f, SeaBackdrop, 0.f, 0.45f);

    const float ModalW = FMath::Min(912.f, W - 36.f);
    const float ModalH = 626.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawGlassCard(Mx, My, ModalW, ModalH, 12.f, FgPalette::PearlGold, 1.f, false);

    // Clean Fantasy Header (zero redundant eyebrow kicker, generous Thai ascender/descender pitch!)
    DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Trophy Room & Career Stats"), TEXT("ห้องถ้วยรางวัล & สถิติตลอดชีวิต")),
        Mx + 28.f, My + 14.f, FgPalette::Ivory, 22, FallbackFont, 0.65f);
    DrawSoftVecText(FgPalette::Loc(bThai,
        TEXT("Every unlocked trophy awards +20 Bonus Pearls for Evolution Lab"),
        TEXT("ทุกถ้วยรางวัลที่ปลดล็อกมอบโบนัส +20 ไข่มุกสำหรับศูนย์วิวัฒนาการ")),
        Mx + 28.f, My + 50.f, FLinearColor(0.84f, 0.96f, 0.93f, 0.88f), 11, FallbackFont, 0.55f);

    {
        const float Rx = Mx + ModalW - 28.f;
        const FString CVal = FString::Printf(TEXT("%d / %d"), Unlocked, TotalAch);
        const FString CLab = bThai ? FString::Printf(TEXT("ปลดล็อก %d%%"), Pct)
                                   : FString::Printf(TEXT("%d%% COMPLETE"), Pct);
        const FVector2D Vsz = MeasureVecText(CVal, 24, FallbackFont);
        const FVector2D Lsz = MeasureVecText(CLab, 10, FallbackFont);
        DrawSoftVecText(CVal, Rx - Vsz.X, My + 12.f, FgPalette::PearlGold, 24, FallbackFont, 0.65f);
        DrawSoftVecText(CLab, Rx - Lsz.X, My + 46.f, FgPalette::SoftMint, 10, FallbackFont, 0.50f);
        const float BarW = 120.f;
        DrawSoftPill(Rx - BarW, My + 63.f, BarW, 5.f,
            FgPalette::WithAlpha(FgPalette::SeaMist, 0.88f), FgPalette::WithAlpha(FgPalette::PearlGold, 0.28f));
        const float FillBarW = BarW * FMath::Clamp(static_cast<float>(Unlocked) / static_cast<float>(TotalAch), 0.f, 1.f);
        if (FillBarW > 2.f)
            DrawSoftPill(Rx - BarW, My + 63.f, FillBarW, 5.f, FgPalette::PearlGold, FLinearColor::Transparent);
        if (Mode->GetApexPrestigeLevel() > 0)
        {
            DrawPrestigeStarBadge(Rx - FMath::Max(Vsz.X, BarW) - 18.f, My + 20.f, Mode->GetApexPrestigeLevel(), bThai, FallbackFont, 1.f);
        }
    }

    // Underlined 2-Tab Switcher
    const float TabY = My + 74.f;
    const float TabH = 34.f;
    const float TabW = (ModalW - 56.f) * 0.5f;
    DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.14f), Mx + 28.f, TabY + TabH, ModalW - 56.f, 1.f);
    const FString TabLbls[2] = {
        bThai ? FString::Printf(TEXT("ถ้วยรางวัล (%d / %d)"), Unlocked, TotalAch) : FString::Printf(TEXT("Achievements (%d / %d)"), Unlocked, TotalAch),
        FgPalette::Loc(bThai, TEXT("Career Stats"), TEXT("สถิติตลอดชีวิต"))
    };
    const FString TabLblEn1 = TEXT("Career Stats");
    const FLinearColor TabCols[2] = { FgPalette::PearlGold, FgPalette::OpalFoam };
    for (int32 t = 0; t < 2; ++t)
    {
        const float Tx = Mx + 28.f + t * TabW;
        const bool bAct = (Tab == t);
        bool bHover = false;
        const float L = RegisterUiItem(Tx, TabY, TabW, TabH, FName("SetTrophyTab"), t, bHover);
        if (bAct || L > 0.02f)
        {
            DrawVGrad(Tx, TabY + 2.f, TabW, TabH - 2.f, TabCols[t], 0.f, bAct ? 0.22f : 0.12f * L);
            DrawRect(FgPalette::WithAlpha(TabCols[t], bAct ? 0.96f : 0.72f * L), Tx + 10.f, TabY + TabH - 2.f, TabW - 20.f, bAct ? 2.5f : 2.f);
        }
        const FString Lbl = (t == 1 && !bThai) ? TabLblEn1 : TabLbls[t];
        const FVector2D Nsz = MeasureVecText(Lbl, 14, FallbackFont);
        DrawSoftVecText(Lbl, Tx + (TabW - Nsz.X) * 0.5f, TabY + (TabH - Nsz.Y) * 0.5f - 1.f,
            bAct ? FgPalette::Ivory : FMath::Lerp(FgPalette::SoftMint, FgPalette::Ivory, L), 14, FallbackFont, 0.60f);
    }

    if (Tab == 0)
    {
        // Fantasy Soft-Pill Page Filter Chips (scales cleanly from 30 to 33+ achievements across 3 pages!)
        const int32 PerPage = FMath::Max(10, (TotalAch + 2) / 3);
        const float PageY = TabY + TabH + 12.f;
        const float PageW = (ModalW - 80.f) / 3.f;
        const FString PageLabels[3] = {
            bThai ? FString::Printf(TEXT("หน้า 1 · ล่า & คลั่ง (1-%d)"), FMath::Min(PerPage, TotalAch))
                  : FString::Printf(TEXT("1 · Hunt & Frenzy (1-%d)"), FMath::Min(PerPage, TotalAch)),
            bThai ? FString::Printf(TEXT("หน้า 2 · สำรวจ & สายพันธุ์ (%d-%d)"), PerPage + 1, FMath::Min(PerPage * 2, TotalAch))
                  : FString::Printf(TEXT("2 · Explore & Mastery (%d-%d)"), PerPage + 1, FMath::Min(PerPage * 2, TotalAch)),
            bThai ? FString::Printf(TEXT("หน้า 3 · บอส & ตำนาน (%d-%d)"), PerPage * 2 + 1, TotalAch)
                  : FString::Printf(TEXT("3 · Bosses & Legends (%d-%d)"), PerPage * 2 + 1, TotalAch)
        };
        for (int32 p = 0; p < 3; ++p)
        {
            const float Px = Mx + 28.f + p * (PageW + 12.f);
            const bool bSel = (Page == p);
            bool bHover = false;
            const float L = RegisterUiItem(Px, PageY, PageW, 28.f, FName("SetTrophyPage"), p, bHover);
            const float Mix = bSel ? 1.f : L;
            DrawSoftPill(Px, PageY, PageW, 28.f,
                FLinearColor(FMath::Lerp(0.006f, 0.032f, Mix), FMath::Lerp(0.044f, 0.135f, Mix), FMath::Lerp(0.068f, 0.165f, Mix), bSel ? 0.88f : 0.56f + 0.28f * L),
                bSel ? FgPalette::WithAlpha(FgPalette::OpalFoam, 0.86f) : FLinearColor(0.68f, 0.97f, 0.91f, 0.24f + 0.46f * L));
            const FString& Plbl = PageLabels[p];
            int32 PfitPx = 11;
            while (PfitPx > 9 && MeasureVecText(Plbl, PfitPx, FallbackFont).X > (PageW - 18.f))
                --PfitPx;
            const FVector2D Psz = MeasureVecText(Plbl, PfitPx, FallbackFont);
            DrawSoftVecText(Plbl, Px + (PageW - Psz.X) * 0.5f, PageY + (28.f - Psz.Y) * 0.5f - 1.f,
                bSel ? FgPalette::OpalFoam : FgPalette::Ivory, PfitPx, FallbackFont, 0.58f);
        }

        const float GridY = PageY + 38.f;
        const float ColGap = 16.f;
        const float CardW = (ModalW - 56.f - ColGap) * 0.5f;
        const int32 RowsPerCol = (PerPage + 1) / 2;
        const float RowGap = RowsPerCol > 5 ? 6.f : 8.f;
        const float CardH = RowsPerCol > 5 ? 62.f : 74.f;
        const int32 StartIdx = Page * PerPage;

        for (int32 i = 0; i < PerPage; ++i)
        {
            const int32 AchIdx = StartIdx + i;
            if (AchIdx >= TotalAch) break;
            const EAchievementId Id = static_cast<EAchievementId>(AchIdx);
            const bool bDone = Mode->IsAchievementUnlocked(Id);
            const int32 Col = i / RowsPerCol;
            const int32 Row = i % RowsPerCol;
            const float Cx = Mx + 28.f + Col * (CardW + ColGap);
            const float Cy = GridY + Row * (CardH + RowGap);

            const FLinearColor Accent = bDone ? FgPalette::PearlGold : FLinearColor(0.56f, 0.78f, 0.84f, 1.f);
            DrawSoftRoundPanel(Cx, Cy, CardW, CardH, 12.f,
                bDone ? FLinearColor(0.012f, 0.062f, 0.084f, 0.66f) : FLinearColor(0.006f, 0.038f, 0.056f, 0.46f),
                FgPalette::WithAlpha(Accent, bDone ? 0.52f : 0.16f), bDone ? 0.04f : 0.015f);

            // Luminous Circular Trophy Medallion Emblem (zero sharp diamonds!)
            const FVector2D MedC(Cx + 28.f, Cy + CardH * 0.5f);
            const float MedR = RowsPerCol > 5 ? 14.f : 16.f;
            if (bDone)
            {
                DrawSoftGlowOrb(MedC, MedR * 1.45f, FgPalette::WithAlpha(FgPalette::PearlGold, 0.44f));
            }
            DrawArcSegment(MedC, 0.f, MedR, 0.f, 360.f,
                bDone ? FgPalette::PearlGold : FgPalette::WithAlpha(FgPalette::SeaMist, 0.90f),
                bDone ? FgPalette::Ivory : FLinearColor(0.68f, 0.95f, 0.90f, 0.34f));
            const FString NumBadge = FString::Printf(TEXT("%02d"), AchIdx + 1);
            const FVector2D Nsz = MeasureVecText(NumBadge, 11, FallbackFont);
            DrawFlatVecText(NumBadge, MedC.X - Nsz.X * 0.5f, MedC.Y - Nsz.Y * 0.5f - 0.5f,
                bDone ? FgPalette::DeepInk : FgPalette::SoftMint, 11, FallbackFont);

            const FString Tag = bDone
                ? FgPalette::Loc(bThai, TEXT("Unlocked"), TEXT("ปลดล็อกแล้ว"))
                : FgPalette::Loc(bThai, TEXT("Locked"), TEXT("ยังไม่ปลดล็อก"));
            const FVector2D Tgsz = MeasureVecText(Tag, 10, FallbackFont);
            DrawSoftVecText(Tag, Cx + CardW - Tgsz.X - 12.f, Cy + (RowsPerCol > 5 ? 9.f : 13.f),
                bDone ? FgPalette::MorayEmerald : FLinearColor(0.66f, 0.82f, 0.86f, 0.72f), 10, FallbackFont, 0.50f);

            const FString AchName = ANurseryPreviewMode::GetAchievementName(Id, bThai);
            const float MaxNameW = CardW - 64.f - Tgsz.X - 14.f;
            int32 NamePx = 13;
            while (NamePx > 10 && MeasureVecText(AchName, NamePx, FallbackFont).X > MaxNameW)
                --NamePx;
            DrawSoftVecText(AchName, Cx + 52.f, Cy + (RowsPerCol > 5 ? 9.f : 13.f),
                bDone ? FgPalette::PearlGold : FgPalette::Ivory, NamePx, FallbackFont, 0.60f);

            const FString AchDesc = ANurseryPreviewMode::GetAchievementDesc(Id, bThai);
            int32 DescPx = 10;
            while (DescPx > 8 && MeasureVecText(AchDesc, DescPx, FallbackFont).X > (CardW - 66.f))
                --DescPx;
            DrawSoftVecText(AchDesc, Cx + 52.f, Cy + (RowsPerCol > 5 ? 31.f : 36.f),
                bDone ? FgPalette::Ivory : FgPalette::SoftMint, DescPx, FallbackFont, 0.46f);
        }
    }
    else
    {
        // Tab 1: Executive 12-Tile Soft Rounded Lagoon-Glass Lifetime Career Stats Dashboard (3 rows x 4 cols)
        const int32 TotalSec = FMath::FloorToInt(Mode->GetLifetimeDiveSeconds());
        const int32 BestSurv = FMath::FloorToInt(Mode->GetBestSurvivalSeconds());
        const int32 DiscPct = FMath::RoundToInt((static_cast<float>(Mode->GetDiscoveredSpeciesCount()) / 7.f) * 100.f);

        static const TCHAR* LabelsEn[12] = {
            TEXT("Total Dive Time"), TEXT("Prey Hunted"), TEXT("Apex Bosses"), TEXT("Achievements"),
            TEXT("Best Bite Combo"), TEXT("Total Frenzies"), TEXT("Contracts Done"), TEXT("Lifetime Pearls"),
            TEXT("Codex Scanned"), TEXT("Mutations Owned"), TEXT("Best Leviathan"), TEXT("Best Survival")
        };
        static const TCHAR* LabelsTh[12] = {
            TEXT("เวลาดำน้ำสะสม"), TEXT("ล่าเหยื่อรวม"), TEXT("บอสที่สังหาร"), TEXT("ถ้วยรางวัล"),
            TEXT("คอมโบสูงสุด"), TEXT("โหมดคลั่งรวม"), TEXT("ภารกิจสำเร็จ"), TEXT("ไข่มุกสะสมรวม"),
            TEXT("สแกนสารานุกรม"), TEXT("ชุดกลายพันธุ์"), TEXT("สัตว์ยักษ์ยาวสุด"), TEXT("เอาตัวรอดนานสุด")
        };
        const float BestKaijuM = Mode->GetBestKaijuLengthMeters();
        const FString KaijuVal = BestKaijuM > 0.05f
            ? (bThai ? FString::Printf(TEXT("%.1f ม."), BestKaijuM) : FString::Printf(TEXT("%.1f m"), BestKaijuM))
            : FString::FromInt(Mode->GetBestTimedScore());
        const FString Vals[12] = {
            FString::Printf(TEXT("%dh %02dm"), TotalSec / 3600, (TotalSec % 3600) / 60),
            FString::FromInt(Mode->GetSavedTotalKills()),
            FString::Printf(TEXT("%d / 4"), Mode->GetDefeatedBossCount()),
            FString::Printf(TEXT("%d / %d"), Unlocked, TotalAch),
            FString::Printf(TEXT("x%d"), Mode->GetBestComboEver()),
            FString::FromInt(Mode->GetLifetimeFrenzies()),
            FString::FromInt(Mode->GetLifetimeContractsDone()),
            FString::FromInt(FMath::Max(Mode->GetLifetimePearlsEarned(), Mode->GetPearls())),
            FString::Printf(TEXT("%d%%"), DiscPct),
            FString::Printf(TEXT("%d / 9"), Mode->GetUnlockedMutationTotalCount()),
            KaijuVal,
            FString::Printf(TEXT("%02d:%02d"), BestSurv / 60, BestSurv % 60)
        };
        const FLinearColor Cols[12] = {
            FgPalette::OpalFoam, FgPalette::FoodGreen, FgPalette::CoralPeach, FgPalette::PearlGold,
            FgPalette::AmberWarn, FgPalette::CoralPeach, FgPalette::MorayEmerald, FgPalette::PearlGold,
            FgPalette::MorayEmerald, FLinearColor(0.84f, 0.56f, 1.0f, 1.f), FgPalette::PearlGold, FgPalette::AmberWarn
        };

        const float GridY = TabY + TabH + 22.f;
        const float Gap = 14.f;
        const float TileW = (ModalW - 56.f - Gap * 3.f) / 4.f;
        const float TileH = 122.f;
        for (int32 m = 0; m < 12; ++m)
        {
            const float Tx = Mx + 28.f + (m % 4) * (TileW + Gap);
            const float Ty = GridY + (m / 4) * (TileH + 14.f);
            DrawSoftRoundPanel(Tx, Ty, TileW, TileH, 14.f,
                FLinearColor(0.010f, 0.052f, 0.076f, 0.56f), FgPalette::WithAlpha(Cols[m], 0.30f), 0.03f);
            DrawSoftGlowOrb(FVector2D(Tx + 18.f, Ty + 22.f), 8.f, FgPalette::WithAlpha(Cols[m], 0.65f));
            const FString TileLbl = (m == 10 && BestKaijuM <= 0.05f)
                ? FgPalette::Loc(bThai, TEXT("Best Timed Score"), TEXT("คะแนนจับเวลา"))
                : (bThai ? LabelsTh[m] : LabelsEn[m]);
            DrawSoftVecText(TileLbl, Tx + 30.f, Ty + 15.f, FgPalette::SoftMint, 11, FallbackFont, 0.52f);
            DrawSoftVecText(Vals[m], Tx + 16.f, Ty + 50.f, Cols[m], 26, FallbackFont, 0.64f);
        }
    }

    // Fantasy Soft-Pill Back Button
    {
        const float Bw = 224.f, Bh = 38.f;
        const float Bx = Mx + 28.f;
        const float By = My + ModalH - 54.f;
        bool bHover = false;
        const float L = RegisterUiItem(Bx, By, Bw, Bh, FName("BackToHome"), 0, bHover);
        DrawSoftPill(Bx, By, Bw, Bh,
            FLinearColor(FMath::Lerp(0.006f, 0.026f, L), FMath::Lerp(0.044f, 0.125f, L), FMath::Lerp(0.068f, 0.155f, L), 0.74f + 0.20f * L),
            FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.68f, 0.97f, 0.91f, 0.36f), FgPalette::OpalFoam, L), 0.92f));
        const FString BackLbl = FgPalette::Loc(bThai, TEXT("<  Back to Sanctuary"), TEXT("<  กลับหน้าหลัก"));
        const FVector2D Bsz = MeasureVecText(BackLbl, 13, FallbackFont);
        DrawSoftVecText(BackLbl, Bx + (Bw - Bsz.X) * 0.5f, By + (Bh - Bsz.Y) * 0.5f - 1.f,
            FMath::Lerp(FgPalette::SoftMint, FgPalette::Ivory, L), 13, FallbackFont, 0.60f);
    }
}

void ANurseryHUD::DrawPhotoModeOverlay(ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();
    const float CurFov = FMath::Clamp(Mode->GetPhotoFov(), 32.f, 92.f);
    const int32 FovDeg = FMath::RoundToInt(CurFov);

    // Resolve live Studio Lighting label from Mode->GetPhotoLightingPreset()
    const ETimeOfDayPreset PhotoTod = Mode->GetPhotoLightingPreset();
    FString LightShort;
    FLinearColor LightAccent = FgPalette::PearlGold;
    if (PhotoTod == ETimeOfDayPreset::BiolumNight
        || (PhotoTod == ETimeOfDayPreset::DynamicCycle && Mode->IsNightDiveActive()))
    {
        LightShort = FgPalette::Loc(bThai, TEXT("Biolum Night"), TEXT("กลางคืนเรืองแสง"));
        LightAccent = FgPalette::OpalFoam;
    }
    else if (PhotoTod == ETimeOfDayPreset::GoldenDusk
        || (PhotoTod == ETimeOfDayPreset::DynamicCycle && Mode->GetDuskFactor() >= 0.45f))
    {
        LightShort = FgPalette::Loc(bThai, TEXT("Golden Dusk"), TEXT("ยามเย็นสีทอง"));
        LightAccent = FLinearColor(1.00f, 0.78f, 0.46f, 1.f);
    }
    else
    {
        LightShort = FgPalette::Loc(bThai, TEXT("Day"), TEXT("กลางวัน"));
        LightAccent = FgPalette::PearlGold;
    }

    // Crisp shutter flash animation (suppressed cleanly if Reduced Motion is enabled)
    if (!bReducedMotion && Mode->GetPhotoFlashAlpha() > 0.01f)
        DrawRect(FLinearColor(1.f, 0.99f, 0.95f, Mode->GetPhotoFlashAlpha()), 0.f, 0.f, W, H);

    // Saved confirmation toast (organic DrawSoftPill)
    if (Mode->GetPhotoSavedToastTime() > 0.f)
    {
        const FString Saved = FgPalette::Loc(bThai, TEXT("Photo Saved to Screenshots (1920x1080)"),
            TEXT("บันทึกภาพถ่ายความละเอียดสูงแล้ว (Saved/Screenshots)"));
        const FVector2D Ssz = MeasureVecText(Saved, 13, FallbackFont);
        const float Pw = Ssz.X + 48.f;
        DrawSoftPill((W - Pw) * 0.5f, 20.f, Pw, 32.f,
            FgPalette::WithAlpha(FgPalette::SeaMist, 0.88f), FgPalette::WithAlpha(FgPalette::MorayEmerald, 0.82f));
        DrawFantasyStar(FVector2D((W - Pw) * 0.5f + 16.f, 36.f), 4.8f, FgPalette::MorayEmerald);
        DrawSoftVecText(Saved, (W - Ssz.X) * 0.5f + 6.f, 28.f, FgPalette::MorayEmerald, 13, FallbackFont, 0.60f);
    }

    if (Mode->IsPhotoToolbarHidden())
        return;

    // Top-Center Floating Studio Telemetry Pill (Altitude/Depth, Biome, Lighting, Fish Size, Live FOV)
    if (Player)
    {
        const double SurfaceZ = NurseryOcean::WaterSurfaceBaseZ;
        const double RelZ = Player->GetActorLocation().Z - SurfaceZ;
        const FString PosTag = (Player->IsAirborne() || RelZ > 15.0)
            ? FString::Printf(TEXT("%s +%.1fm"), FgPalette::Loc(bThai, TEXT("Air"), TEXT("กลางอากาศ")), FMath::Max(0.1f, static_cast<float>(RelZ * 0.01)))
            : FString::Printf(TEXT("%s %.1fm"), FgPalette::Loc(bThai, TEXT("Depth"), TEXT("ความลึก")), FMath::Max(0.f, static_cast<float>(-RelZ * 0.01)));
        const float LenM = Player->GetPlayerLengthMeters();
        const FString LenTag = (Player->IsOvergrowthActive() || LenM >= 2.0f)
            ? (bThai ? FString::Printf(TEXT("%.1f ม."), LenM) : FString::Printf(TEXT("%.1f m"), LenM))
            : FString::Printf(TEXT("%.0f cm"), LenM * 100.f);
        const FString TelLine = FString::Printf(TEXT("%s  ·  %s  ·  %s  ·  %s  ·  FOV %d°"),
            *PosTag,
            *ANurseryPreviewMode::GetMapDisplayName(Mode->GetActiveMap(), bThai),
            *LightShort, *LenTag, FovDeg);
        int32 TelPx = 12;
        while (TelPx > 9 && MeasureVecText(TelLine, TelPx, FallbackFont).X > (W - 96.f))
            --TelPx;
        const FVector2D Tsz = MeasureVecText(TelLine, TelPx, FallbackFont);
        const float Tw = Tsz.X + 44.f;
        const float Ty = Mode->GetPhotoSavedToastTime() > 0.f ? 60.f : 18.f;
        DrawSoftPill((W - Tw) * 0.5f, Ty, Tw, 28.f,
            FgPalette::WithAlpha(FgPalette::SeaMist, 0.74f), FgPalette::WithAlpha(FgPalette::OpalFoam, 0.36f));
        DrawSoftVecText(TelLine, (W - Tsz.X) * 0.5f, Ty + (28.f - Tsz.Y) * 0.5f - 0.5f,
            FgPalette::SoftMint, TelPx, FallbackFont, 0.55f);
    }

    // Feathered lagoon watercolor veil at bottom edge so controls float effortlessly
    DrawVGrad(0.f, H - 122.f, W, 122.f, FgPalette::SeaMist, 0.f, 0.38f);

    // Whisper-quiet orbit & studio instruction line above dock
    {
        const FString OrbitHint = FgPalette::Loc(bThai,
            TEXT("Studio Photo Mode  ·  Drag 360° Orbit  ·  Scroll Zoom"),
            TEXT("สตูดิโอถ่ายภาพ  ·  ลากเมาส์หมุนกล้อง 360°  ·  ลูกกลิ้งซูม"));
        const FVector2D Hsz = MeasureVecText(OrbitHint, 11, FallbackFont);
        DrawSoftVecText(OrbitHint, (W - Hsz.X) * 0.5f, H - 108.f,
            FgPalette::WithAlpha(FgPalette::SoftMint, 0.88f), 11, FallbackFont, 0.56f);
    }

    // Helper: sleek Fantasy Soft Ocean DrawSoftPill studio button
    auto DrawStudioPill = [&](float X, float Y, float Wd, float Ht, const FString& Label,
        FName Action, int32 Payload, bool bActive, const FLinearColor& Accent, bool bWithStar, bool bDimmed = false)
    {
        bool bHover = false;
        const float L = RegisterUiItem(X, Y, Wd, Ht, Action, Payload, bHover);
        const float Mix = bActive ? 1.f : L;
        const float DimMult = bDimmed ? 0.52f : 1.f;
        const FLinearColor Fill(
            FMath::Lerp(0.006f, Accent.R * 0.17f, Mix * (bActive ? 0.90f : 0.65f)),
            FMath::Lerp(0.044f, Accent.G * 0.19f, Mix * (bActive ? 0.90f : 0.65f)),
            FMath::Lerp(0.068f, Accent.B * 0.19f, Mix * (bActive ? 0.90f : 0.65f)),
            (bActive ? 0.88f : (0.64f + 0.24f * L)) * DimMult);
        const FLinearColor Border = bActive
            ? FgPalette::WithAlpha(Accent, 0.86f * DimMult)
            : FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.68f, 0.97f, 0.91f, 0.32f), Accent, L * 0.85f), DimMult);
        DrawSoftPill(X, Y, Wd, Ht, Fill, Border);
        if ((bActive || L > 0.05f) && !bDimmed)
        {
            DrawSoftPill(X + 4.f, Y + 2.f, Wd - 8.f, Ht * 0.40f,
                FLinearColor(0.94f, 0.99f, 0.97f, 0.06f + 0.06f * Mix), FLinearColor::Transparent);
        }

        const float StarPad = bWithStar ? 16.f : 0.f;
        int32 FitPx = bThai ? 12 : 12;
        while (FitPx > 9 && MeasureVecText(Label, FitPx, FallbackFont).X > (Wd - 18.f - StarPad))
            --FitPx;
        const FVector2D Lsz = MeasureVecText(Label, FitPx, FallbackFont);
        const float ContentW = Lsz.X + StarPad;
        const float StartX = X + (Wd - ContentW) * 0.5f;
        if (bWithStar)
        {
            const FVector2D StarC(StartX + 5.f, Y + Ht * 0.5f);
            DrawSoftGlowOrb(StarC, 8.f, FgPalette::WithAlpha(Accent, 0.48f * DimMult));
            DrawFantasyStar(StarC, 4.6f, FgPalette::WithAlpha(Accent, 0.96f * DimMult));
        }
        const FLinearColor TxtCol = bActive
            ? FgPalette::WithAlpha(Accent, DimMult)
            : FgPalette::WithAlpha(FMath::Lerp(FgPalette::Ivory, FgPalette::TextWhite, L), DimMult);
        DrawSoftVecText(Label, StartX + StarPad, Y + (Ht - Lsz.Y) * 0.5f - 0.5f, TxtCol, FitPx, FallbackFont, 0.60f);
    };

    // Sleek Floating Fantasy Soft Ocean Studio Toolbar Dock (100% DrawSoftPill!)
    const float BaseDockW = 1037.f;
    const float DockScale = FMath::Clamp((W - 36.f) / BaseDockW, 0.68f, 1.0f);
    const float BarW = BaseDockW * DockScale;
    const float BarH = 62.f;
    const float Bx = (W - BarW) * 0.5f;
    const float By = H - BarH - 22.f;

    DrawSoftPill(Bx, By, BarW, BarH,
        FgPalette::WithAlpha(FgPalette::SeaMist, 0.84f),
        FgPalette::WithAlpha(FgPalette::OpalFoam, 0.40f));
    DrawSoftPill(Bx + 14.f, By + 3.f, BarW - 28.f, BarH * 0.34f,
        FLinearColor(0.88f, 0.99f, 0.96f, 0.045f), FLinearColor::Transparent);

    const float BtnH = 38.f;
    const float BtnY = By + (BarH - BtnH) * 0.5f;
    const float Gap = 11.f * DockScale;
    const float TightGap = 6.f * DockScale;
    float Cx = Bx + 20.f * DockScale;

    // 1. Shutter Capture (Champagne Pearl CTA Pill)
    const float ShotW = 152.f * DockScale;
    DrawHeroCtaButton(Cx, BtnY, ShotW, BtnH,
        FgPalette::Loc(bThai, TEXT("Shutter [Space]"), TEXT("ถ่ายภาพ [Space]")), TEXT(""),
        FName("PhotoCapture"), 0,
        FLinearColor(0.99f, 0.88f, 0.58f, 0.96f), FLinearColor(0.68f, 0.97f, 0.91f, 0.98f),
        FallbackFont, 1.f, false, bReducedMotion);
    Cx += ShotW + Gap;

    // 2. Live Lighting Cycle Pill (Day / Golden Dusk / Biolum Night)
    const float LightW = 198.f * DockScale;
    const FString LightBtnLbl = FString::Printf(TEXT("%s: %s"),
        FgPalette::Loc(bThai, TEXT("Light"), TEXT("แสง")), *LightShort);
    DrawStudioPill(Cx, BtnY, LightW, BtnH, LightBtnLbl,
        FName("PhotoCycleTime"), 0, true, LightAccent, true);
    Cx += LightW + Gap;

    // 3. Live FOV Controls ("FOV -" | "56°" | "FOV +", range 32°-92°)
    const float FovBtnW = 70.f * DockScale;
    const float FovReadW = 72.f * DockScale;
    DrawStudioPill(Cx, BtnY, FovBtnW, BtnH, TEXT("FOV -"),
        FName("PhotoFovDec"), 0, false, FgPalette::OpalFoam, false, CurFov <= 32.5f);
    Cx += FovBtnW + TightGap;

    DrawSoftPill(Cx, BtnY, FovReadW, BtnH,
        FgPalette::WithAlpha(FgPalette::SeaMist, 0.92f),
        FgPalette::WithAlpha(FgPalette::PearlGold, 0.44f));
    const FString FovStr = FString::Printf(TEXT("%d°"), FovDeg);
    const FVector2D FovSz = MeasureVecText(FovStr, 14, FallbackFont);
    DrawSoftVecText(FovStr, Cx + (FovReadW - FovSz.X) * 0.5f, BtnY + (BtnH - FovSz.Y) * 0.5f - 0.5f,
        FgPalette::PearlGold, 14, FallbackFont, 0.62f);
    Cx += FovReadW + TightGap;

    DrawStudioPill(Cx, BtnY, FovBtnW, BtnH, TEXT("FOV +"),
        FName("PhotoFovInc"), 0, false, FgPalette::OpalFoam, false, CurFov >= 91.5f);
    Cx += FovBtnW + Gap;

    // 4. DOF Bokeh Toggle Pill
    const float DofW = 132.f * DockScale;
    const bool bDofOn = Mode->IsPhotoDofEnabled();
    const FString DofLbl = bThai
        ? FString::Printf(TEXT("โบเก้: %s"), bDofOn ? TEXT("เปิด") : TEXT("ปิด"))
        : FString::Printf(TEXT("Bokeh: %s"), bDofOn ? TEXT("ON") : TEXT("OFF"));
    DrawStudioPill(Cx, BtnY, DofW, BtnH, DofLbl,
        FName("PhotoToggleDof"), 0, bDofOn, FgPalette::OpalFoam, bDofOn);
    Cx += DofW + Gap;

    // 5. Hide HUD Toggle Pill
    const float HideW = 128.f * DockScale;
    DrawStudioPill(Cx, BtnY, HideW, BtnH,
        FgPalette::Loc(bThai, TEXT("Hide HUD [H]"), TEXT("ซ่อน HUD [H]")),
        FName("PhotoToggleBar"), 0, false, FgPalette::SoftMint, false);
    Cx += HideW + Gap;

    // 6. Exit Photo Mode Pill
    const float ExitW = 108.f * DockScale;
    DrawStudioPill(Cx, BtnY, ExitW, BtnH,
        FgPalette::Loc(bThai, TEXT("Exit [P]"), TEXT("ออก [P]")),
        FName("PhotoExit"), 0, false, FgPalette::CoralPeach, false);
}

void ANurseryHUD::DrawSettingsModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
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
    const int32 Tab = Mode->GetSettingsTab();
    const int32 RebindIdx = Mode->GetRebindingActionIndex();
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const FLinearColor SeaBackdrop(0.004f, 0.024f, 0.038f, 1.f);
    DrawRect(FLinearColor(0.004f, 0.024f, 0.038f, 0.78f), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 96.f, SeaBackdrop, 0.45f, 0.f);
    DrawVGrad(0.f, H - 96.f, W, 96.f, SeaBackdrop, 0.f, 0.45f);

    const float ModalW = FMath::Min(856.f, W - 40.f);
    const float ModalH = 574.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;
    const FLinearColor TabAccent = Tab == 0 ? FgPalette::AquaAccent : (Tab == 1 ? FgPalette::GoldAccent : FgPalette::MorayEmerald);

    DrawGlassCard(Mx, My, ModalW, ModalH, 12.f, TabAccent, 1.f, false);

    // Clean Fantasy Header (zero eyebrow kicker colliding with Thai 3-tier ตั้งค่า!)
    DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Settings & Accessibility"), TEXT("ตั้งค่าระบบ ปุ่มควบคุม & การเข้าถึง")),
        Mx + 28.f, My + 18.f, FgPalette::TextWhite, 22, FallbackFont, 0.65f);

    // Sleek Underlined 3-Tab Switcher
    const float TabY = My + 64.f;
    const float TabH = 34.f;
    const float TabW = (ModalW - 56.f) / 3.f;
    DrawRect(FLinearColor(0.75f, 0.90f, 1.f, 0.14f), Mx + 28.f, TabY + TabH, ModalW - 56.f, 1.f);
    const TCHAR* TabEn[3] = { TEXT("KEYBINDS (15)"), TEXT("AUDIO & DISPLAY"), TEXT("ACCESSIBILITY & SUPPORT") };
    const TCHAR* TabTh[3] = { TEXT("ปุ่มควบคุม (15)"), TEXT("เสียง & หน้าจอ"), TEXT("การเข้าถึง & ช่วยเหลือ") };
    const FLinearColor TabCols[3] = { FgPalette::AquaAccent, FgPalette::GoldAccent, FgPalette::MorayEmerald };
    for (int32 t = 0; t < 3; ++t)
    {
        const float Tx = Mx + 28.f + t * TabW;
        const bool bAct = (Tab == t);
        bool bHover = false;
        const float L = RegisterUiItem(Tx, TabY, TabW, TabH, FName("SetSettingsTab"), t, bHover);
        if (bAct || L > 0.02f)
        {
            DrawVGrad(Tx, TabY + 2.f, TabW, TabH - 2.f, TabCols[t], 0.f, bAct ? 0.22f : 0.12f * L);
            DrawRect(FgPalette::WithAlpha(TabCols[t], bAct ? 0.98f : 0.72f * L), Tx + 8.f, TabY + TabH - 2.f, TabW - 16.f, bAct ? 3.f : 2.f);
        }
        const FString Lbl = FgPalette::Loc(bThai, TabEn[t], TabTh[t]);
        const FVector2D Nsz = MeasureVecText(Lbl, 13, FallbackFont);
        DrawVecText(Lbl, Tx + (TabW - Nsz.X) * 0.5f, TabY + (TabH - Nsz.Y) * 0.5f - 1.f,
            bAct ? FgPalette::TextWhite : FMath::Lerp(FLinearColor(0.72f, 0.82f, 0.88f, 0.82f), FgPalette::TextWhite, L), 13, FallbackFont, true);
    }

    auto DrawGlassChipBtn = [&](float X, float Y, float Wd, float Ht, const FString& Lbl, FName Action, int32 Payload, bool bSel, const FLinearColor& Acc, int32 Px)
    {
        bool bHover = false;
        const float L = RegisterUiItem(X, Y, Wd, Ht, Action, Payload, bHover);
        const float Mix = bSel ? 1.f : L;
        DrawSoftPill(X, Y, Wd, Ht,
            FLinearColor(FMath::Lerp(0.006f, Acc.R * 0.18f, Mix * 0.85f), FMath::Lerp(0.044f, Acc.G * 0.18f, Mix * 0.85f), FMath::Lerp(0.068f, Acc.B * 0.18f, Mix * 0.85f), bSel ? 0.88f : 0.60f + 0.26f * L),
            bSel ? FgPalette::WithAlpha(Acc, 0.88f) : FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.68f, 0.97f, 0.91f, 0.30f), Acc, L * 0.85f), 0.92f));
        if (bSel || L > 0.05f)
        {
            DrawSoftPill(X + 4.f, Y + 2.f, Wd - 8.f, Ht * 0.40f,
                FLinearColor(0.92f, 0.99f, 0.97f, 0.06f + 0.05f * Mix), FLinearColor::Transparent);
        }
        int32 FitPx = Px;
        while (FitPx > 9 && MeasureVecText(Lbl, FitPx, FallbackFont).X > (Wd - 18.f))
            --FitPx;
        const FVector2D Lsz = MeasureVecText(Lbl, FitPx, FallbackFont);
        DrawSoftVecText(Lbl, X + (Wd - Lsz.X) * 0.5f, Y + (Ht - Lsz.Y) * 0.5f - 1.f,
            bSel ? Acc : FMath::Lerp(FgPalette::SoftMint, FgPalette::Ivory, L), FitPx, FallbackFont, 0.60f);
    };

    if (Tab == 0)
    {
        const bool bConflictBanner = Mode->GetConflictNoticeTime() > 0.f && !Mode->GetLastConflictNotice().IsEmpty();
        const FString Sub = RebindIdx != INDEX_NONE
            ? FgPalette::Loc(bThai, TEXT("PRESS ANY KEY OR MOUSE BUTTON TO BIND  (ESC CANCELS)"),
                TEXT("กดปุ่มคีย์บอร์ดหรือปุ่มเมาส์ใหม่ที่ต้องการ  (ESC เพื่อยกเลิก)"))
            : (bConflictBanner
                ? Mode->GetLastConflictNotice()
                : FgPalette::Loc(bThai, TEXT("Click any action to rebind · Amber badge marks duplicate keys"),
                    TEXT("คลิกที่คำสั่งเพื่อเปลี่ยนปุ่ม · ป้ายสีส้มแสดงว่าตั้งซ้ำกัน")));
        const FVector2D Ssz = MeasureVecText(Sub, 11, FallbackFont);
        DrawVecText(Sub, Mx + (ModalW - Ssz.X) * 0.5f, TabY + TabH + 10.f,
            (RebindIdx != INDEX_NONE || bConflictBanner) ? FgPalette::AmberWarn : FgPalette::TextMuted, 11, FallbackFont, true);

        const int32 TotalActions = static_cast<int32>(ENurseryKeyAction::Count);
        const int32 RowsPerCol = (TotalActions + 1) / 2;
        const float PadX = 28.f;
        const float ColGap = 22.f;
        const float ColW = (ModalW - PadX * 2.f - ColGap) * 0.5f;
        const float RowH = 44.f;
        const float GridY = TabY + TabH + 30.f;

        for (int32 i = 0; i < TotalActions; ++i)
        {
            const int32 Col = i / RowsPerCol;
            const int32 Row = i % RowsPerCol;
            const float Rx = Mx + PadX + Col * (ColW + ColGap);
            const float Ry = GridY + Row * RowH;

            const ENurseryKeyAction Action = static_cast<ENurseryKeyAction>(i);
            const bool bListening = (RebindIdx == i);
            const bool bConflict = Mode->HasKeybindConflict(Action);
            bool bHover = false;
            const float L = RegisterUiItem(Rx, Ry, ColW, RowH - 2.f, FName("StartRebind"), i, bHover);

            const float Pulse = bReducedMotion ? 0.75f : (0.5f + 0.5f * FMath::Sin(TimeSec * 8.f));
            const FLinearColor RowAccent = bListening ? FgPalette::GoldAccent : (bConflict ? FgPalette::AmberWarn : FgPalette::AquaAccent);
            DrawRect(FLinearColor(0.74f, 0.90f, 1.f, 0.08f), Rx, Ry + RowH - 2.f, ColW, 1.f);
            if (bListening || bConflict || L > 0.02f)
            {
                DrawHGrad(Rx, Ry + 2.f, ColW, RowH - 5.f, RowAccent, bListening ? (0.28f * Pulse) : (bConflict ? 0.18f : 0.22f * L), 0.f);
                DrawRect(FgPalette::WithAlpha(RowAccent, bListening ? 1.f : (bConflict ? 0.9f : L)), Rx, Ry + 6.f, 3.f, RowH - 13.f);
            }

            const FString ActionName = ANurseryPreviewMode::GetActionDisplayName(Action, bThai);
            const FVector2D Asz = MeasureVecText(ActionName, 13, FallbackFont);
            DrawVecText(ActionName, Rx + 14.f + 4.f * L, Ry + (RowH - 2.f - Asz.Y) * 0.5f,
                bListening ? FgPalette::GoldAccent : FgPalette::TextWhite, 13, FallbackFont, true);

            const FString BadgeStr = bListening
                ? FgPalette::Loc(bThai, TEXT("PRESS KEY..."), TEXT("กดปุ่มใหม่..."))
                : (bConflict ? FString::Printf(TEXT("! %s"), *Mode->GetKeybindLabel(Action)) : Mode->GetKeybindLabel(Action));
            const FVector2D Bsz = MeasureVecText(BadgeStr, 12, FallbackFont);
            const float BadgeW = FMath::Max(94.f, Bsz.X + 24.f);
            const float BadgeH = 26.f;
            const float Bx = Rx + ColW - BadgeW - 6.f;
            const float By = Ry + (RowH - 2.f - BadgeH) * 0.5f;
            DrawSoftPill(Bx, By, BadgeW, BadgeH,
                bListening ? FLinearColor(0.28f, 0.20f, 0.04f, 0.92f) : FgPalette::WithAlpha(FgPalette::SeaMist, 0.90f),
                (bListening || bConflict) ? FgPalette::AmberWarn : (bHover ? FgPalette::OpalFoam : FLinearColor(0.68f, 0.97f, 0.91f, 0.34f)));
            DrawSoftVecText(BadgeStr, Bx + (BadgeW - Bsz.X) * 0.5f, By + (BadgeH - Bsz.Y) * 0.5f - 1.f,
                (bListening || bConflict) ? FgPalette::PearlGold : FgPalette::OpalFoam, 12, FallbackFont, 0.58f);
        }

        const float FootY = My + ModalH - 56.f;
        DrawGlassChipBtn(Mx + 28.f, FootY, 212.f, 40.f,
            FgPalette::Loc(bThai, TEXT("RESET DEFAULTS"), TEXT("รีเซ็ตปุ่มเริ่มต้น")),
            FName("ResetKeybinds"), 0, false, FgPalette::GoldAccent, 13);
        DrawHeroCtaButton(Mx + ModalW - 28.f - 216.f, FootY, 216.f, 40.f,
            FgPalette::Loc(bThai, TEXT("Done / Close"), TEXT("เสร็จสิ้น / ปิด")), TEXT(""),
            FName("CloseKeybinds"), 0,
            FLinearColor(0.97f, 0.85f, 0.56f, 0.96f), FLinearColor(0.70f, 0.96f, 0.90f, 0.98f),
            FallbackFont, 1.f, false, bReducedMotion);
    }
    else if (Tab == 1)
    {
        const float PadX = 36.f;
        const float ContentW = ModalW - PadX * 2.f;
        float Sy = TabY + TabH + 22.f;

        DrawSettingSlider(Mx + PadX, Sy, ContentW,
            FgPalette::Loc(bThai, TEXT("Master Volume"), TEXT("ระดับเสียงรวมทั้งหมด (Master)")),
            FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Mode->GetMasterVolume() * 100.f)),
            FName("MasterVolume"), Mode->GetMasterVolume(), 0.f, 1.f, FgPalette::AquaAccent, FallbackFont);
        Sy += 62.f;

        DrawSettingSlider(Mx + PadX, Sy, ContentW,
            FgPalette::Loc(bThai, TEXT("Chill Hub Music & Ocean Ambience"), TEXT("เสียงเพลงชิลล์ & บรรยากาศใต้ทะเล")),
            FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Mode->GetAmbienceVolume() * 100.f)),
            FName("AmbienceVolume"), Mode->GetAmbienceVolume(), 0.f, 1.f, FgPalette::MorayEmerald, FallbackFont);
        Sy += 62.f;

        DrawSettingSlider(Mx + PadX, Sy, ContentW,
            FgPalette::Loc(bThai, TEXT("Sound Effects & UI Feedback"), TEXT("เสียงเอฟเฟกต์การกัด & เสียงคลิก")),
            FString::Printf(TEXT("%d%%"), FMath::RoundToInt(Mode->GetSfxVolume() * 100.f)),
            FName("SfxVolume"), Mode->GetSfxVolume(), 0.f, 1.f, FgPalette::GoldAccent, FallbackFont);
        Sy += 62.f;

        DrawSettingSlider(Mx + PadX, Sy, ContentW,
            FgPalette::Loc(bThai, TEXT("Mouse Look Sensitivity"), TEXT("ความไวการหันกล้องเมาส์")),
            FString::Printf(TEXT("%.2fx"), Mode->GetMouseSensitivity()),
            FName("MouseSensitivity"), Mode->GetMouseSensitivity(), 0.25f, 2.5f, FgPalette::AbyssBlue, FallbackFont);
        Sy += 70.f;

        const float TogW = (ContentW - 24.f) / 3.f;
        DrawGlassChipBtn(Mx + PadX, Sy, TogW, 38.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("INVERT Y"), TEXT("กลับแกน Y")), Mode->IsInvertLookY() ? TEXT("ON") : TEXT("OFF")),
            FName("ToggleInvertY"), 0, Mode->IsInvertLookY(), FgPalette::AquaAccent, 12);

        const int32 WinIdx = Mode->GetWindowModeIndex();
        const TCHAR* WinLabel = WinIdx == 2 ? FgPalette::Loc(bThai, TEXT("FULLSCREEN"), TEXT("เต็มจอ"))
            : (WinIdx == 1 ? FgPalette::Loc(bThai, TEXT("BORDERLESS"), TEXT("ไร้ขอบ"))
                           : FgPalette::Loc(bThai, TEXT("WINDOWED"), TEXT("หน้าต่าง")));
        DrawGlassChipBtn(Mx + PadX + TogW + 12.f, Sy, TogW, 38.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("DISPLAY"), TEXT("จอ")), WinLabel),
            FName("CycleWindowMode"), 0, WinIdx != 0, FgPalette::GoldAccent, 12);

        const int32 QualIdx = Mode->GetGraphicsQuality();
        const TCHAR* QualLabel = QualIdx == 0 ? FgPalette::Loc(bThai, TEXT("LOW"), TEXT("ต่ำ"))
            : (QualIdx == 1 ? FgPalette::Loc(bThai, TEXT("MEDIUM"), TEXT("กลาง"))
                            : FgPalette::Loc(bThai, TEXT("HIGH"), TEXT("สูง")));
        DrawGlassChipBtn(Mx + PadX + (TogW + 12.f) * 2.f, Sy, TogW, 38.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("QUALITY"), TEXT("กราฟิก")), QualLabel),
            FName("CycleQuality"), 0, QualIdx == 2, FgPalette::AbyssBlue, 12);

        Sy += 46.f;
        DrawGlassChipBtn(Mx + PadX, Sy, TogW, 38.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("SHAKE"), TEXT("จอสั่น")), Mode->IsScreenShakeEnabled() ? TEXT("ON") : TEXT("OFF")),
            FName("ToggleScreenShake"), 0, Mode->IsScreenShakeEnabled(), FgPalette::AquaAccent, 12);
        DrawGlassChipBtn(Mx + PadX + TogW + 12.f, Sy, TogW, 38.f,
            FString::Printf(TEXT("%s : %s"), FgPalette::Loc(bThai, TEXT("HIT STOP"), TEXT("จังหวะกระแทก")), Mode->IsHitStopEnabled() ? TEXT("ON") : TEXT("OFF")),
            FName("ToggleHitStop"), 0, Mode->IsHitStopEnabled(), FgPalette::GoldAccent, 12);
        DrawGlassChipBtn(Mx + PadX + (TogW + 12.f) * 2.f, Sy, TogW, 38.f,
            FgPalette::Loc(bThai, TEXT("LANG : ENGLISH"), TEXT("ภาษา : ไทย")),
            FName("ToggleLang"), 0, bThai, FgPalette::MorayEmerald, 12);

        const float FootY = My + ModalH - 56.f;
        DrawGlassChipBtn(Mx + 28.f, FootY, 224.f, 40.f,
            FgPalette::Loc(bThai, TEXT("REPLAY TUTORIAL"), TEXT("เล่นบทสอนอีกครั้ง")),
            FName("ResetTutorial"), 0, !Mode->IsTutorialCompleted(), FgPalette::MorayEmerald, 13);
        DrawHeroCtaButton(Mx + ModalW - 28.f - 216.f, FootY, 216.f, 40.f,
            FgPalette::Loc(bThai, TEXT("Done / Close"), TEXT("เสร็จสิ้น / ปิด")), TEXT(""),
            FName("CloseKeybinds"), 0,
            FLinearColor(0.97f, 0.85f, 0.56f, 0.96f), FLinearColor(0.70f, 0.96f, 0.90f, 0.98f),
            FallbackFont, 1.f, false, bReducedMotion);
    }
    else
    {
        // Tab 2 (#150 Gamepad + #151 Accessibility + #87 Bug Report & Log Support): Soft Ocean Glass Rows!
        const float PadX = 28.f;
        const float RowW = ModalW - PadX * 2.f;
        float Ry = TabY + TabH + 12.f;
        const float RowH = 55.f;
        const float BtnW = 256.f;

        auto DrawAccessRow = [&](const FString& Label, const FString& Desc, const FString& ValText,
            FName Action, bool bActive, const FLinearColor& Accent)
        {
            DrawSoftRoundPanel(Mx + PadX, Ry + 2.f, RowW, RowH - 5.f, 12.f,
                bActive ? FLinearColor(0.010f, 0.056f, 0.078f, 0.62f) : FLinearColor(0.006f, 0.038f, 0.058f, 0.42f),
                FgPalette::WithAlpha(Accent, bActive ? 0.42f : 0.16f), 0.025f);
            DrawFantasyStar(FVector2D(Mx + PadX + 14.f, Ry + RowH * 0.5f - 1.f), bActive ? 4.8f : 3.5f,
                FgPalette::WithAlpha(Accent, bActive ? 0.94f : 0.42f));

            DrawSoftVecText(Label, Mx + PadX + 28.f, Ry + 7.f, FgPalette::Ivory, 13, FallbackFont, 0.58f);
            int32 DescPx = 11;
            const float MaxDescW = RowW - BtnW - 48.f;
            while (DescPx > 9 && MeasureVecText(Desc, DescPx, FallbackFont).X > MaxDescW)
                --DescPx;
            DrawSoftVecText(Desc, Mx + PadX + 28.f, Ry + 28.f, FgPalette::SoftMint, DescPx, FallbackFont, 0.46f);
            DrawGlassChipBtn(Mx + PadX + RowW - BtnW - 8.f, Ry + 9.f, BtnW, 36.f, ValText, Action, 0, bActive, Accent, 12);
            Ry += RowH + 3.f;
        };

        const EColorblindMode Cb = Mode->GetColorblindMode();
        const TCHAR* CbName = Cb == EColorblindMode::Protanopia ? FgPalette::Loc(bThai, TEXT("PROTANOPIA (RED)"), TEXT("PROTANOPIA (ตาบอดแดง)"))
            : (Cb == EColorblindMode::Deuteranopia ? FgPalette::Loc(bThai, TEXT("DEUTERANOPIA (GREEN)"), TEXT("DEUTERANOPIA (ตาบอดเขียว)"))
            : (Cb == EColorblindMode::Tritanopia ? FgPalette::Loc(bThai, TEXT("TRITANOPIA (BLUE)"), TEXT("TRITANOPIA (ตาบอดน้ำเงิน)"))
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
            FgPalette::Loc(bThai, TEXT("Gamepad Haptics & Rumble"), TEXT("ระบบสั่นจอยเกม")),
            FgPalette::Loc(bThai, TEXT("Controller vibration on bites, kills, Frenzy & Apex Boss hits"),
                TEXT("สั่นจอยตอนกัด ฆ่าเหยื่อ โหมดคลั่ง และปะทะบอส")),
            Mode->IsGamepadHapticsEnabled() ? FgPalette::Loc(bThai, TEXT("ON (ACTIVE)"), TEXT("เปิดใช้งาน"))
                                            : FgPalette::Loc(bThai, TEXT("OFF"), TEXT("ปิด")),
            FName("ToggleHaptics"), Mode->IsGamepadHapticsEnabled(), FgPalette::AbyssBlue);

        // #87 (R33) One-Click Diagnostic & Crash Log Bundle Export (DrawSoftPill via DrawGlassChipBtn!)
        DrawAccessRow(
            FgPalette::Loc(bThai, TEXT("Bug Report & Diagnostics"), TEXT("รายงานบั๊ก & ส่งออก Log ระบบ")),
            FgPalette::Loc(bThai, TEXT("Saves specs, memory, session telemetry & recent log to Saved/BugReports"),
                TEXT("บันทึกสเปกเครื่อง แรม สถานะเกม และ Log ล่าสุดลง Saved/BugReports")),
            FgPalette::Loc(bThai, TEXT("Export Bug Report & Log"), TEXT("ส่งออก Log รายงานบั๊ก")),
            FName("ExportBugReport"), true, FgPalette::PearlGold);

        const float FootY = My + ModalH - 56.f;
        DrawVecText(FgPalette::Loc(bThai,
            TEXT("Gamepad UI: [D-Pad/Stick] Move · [A] Select · [B] Back · [LB/RB] Switch Tabs"),
            TEXT("คุมเมนูด้วยจอย: [D-Pad/แกนซ้าย] เลื่อน · [A] ตกลง · [B] ย้อนกลับ · [LB/RB] เปลี่ยนแท็บ")),
            Mx + 28.f, FootY + 13.f, FgPalette::GoldAccent, 11, FallbackFont, true);
        DrawHeroCtaButton(Mx + ModalW - 28.f - 216.f, FootY, 216.f, 40.f,
            FgPalette::Loc(bThai, TEXT("Done / Close"), TEXT("เสร็จสิ้น / ปิด")), TEXT(""),
            FName("CloseKeybinds"), 0,
            FLinearColor(0.97f, 0.85f, 0.56f, 0.96f), FLinearColor(0.70f, 0.96f, 0.90f, 0.98f),
            FallbackFont, 1.f, false, bReducedMotion);
    }
}

void ANurseryHUD::DrawArcSegment(const FVector2D& Centre, float InnerR, float OuterR,
    float StartAngleDeg, float EndAngleDeg, const FLinearColor& Fill, const FLinearColor& Border)
{
    if (!Canvas || (Fill.A <= 0.004f && Border.A <= 0.008f))
        return;

    // Combine all arc fill & rim quads into 1 single batched DrawItem (was 11 separate DrawItem calls!)
    const bool bFullCircle = FMath::Abs(EndAngleDeg - StartAngleDeg) >= 359.f;
    const int32 SubSteps = bFullCircle ? 16 : 5;
    TArray<FCanvasUVTri> ArcTris;
    ArcTris.Reserve(SubSteps * (Border.A > 0.008f ? 6 : 2));

    for (int32 s = 0; s < SubSteps; ++s)
    {
        const float A0 = FMath::DegreesToRadians(FMath::Lerp(StartAngleDeg, EndAngleDeg, static_cast<float>(s) / SubSteps));
        const float A1 = FMath::DegreesToRadians(FMath::Lerp(StartAngleDeg, EndAngleDeg, static_cast<float>(s + 1) / SubSteps));
        const float C0 = FMath::Cos(A0), S0 = FMath::Sin(A0);
        const float C1 = FMath::Cos(A1), S1 = FMath::Sin(A1);

        if (Fill.A > 0.004f)
        {
            const FVector2D In0(Centre.X + C0 * InnerR, Centre.Y - S0 * InnerR);
            const FVector2D Out0(Centre.X + C0 * OuterR, Centre.Y - S0 * OuterR);
            const FVector2D In1(Centre.X + C1 * InnerR, Centre.Y - S1 * InnerR);
            const FVector2D Out1(Centre.X + C1 * OuterR, Centre.Y - S1 * OuterR);
            FCanvasUVTri TriA, TriB;
            TriA.V0_Pos = In0; TriA.V1_Pos = Out0; TriA.V2_Pos = Out1;
            TriB.V0_Pos = In0; TriB.V1_Pos = Out1; TriB.V2_Pos = In1;
            TriA.V0_UV = TriA.V1_UV = TriA.V2_UV = TriB.V0_UV = TriB.V1_UV = TriB.V2_UV = FVector2D::ZeroVector;
            TriA.V0_Color = TriA.V1_Color = TriA.V2_Color = TriB.V0_Color = TriB.V1_Color = TriB.V2_Color = Fill;
            ArcTris.Add(TriA);
            ArcTris.Add(TriB);
        }

        if (Border.A > 0.008f)
        {
            const float HalfT = 0.65f;
            auto AppendArcEdge = [&](float RadR)
            {
                if (RadR <= 0.5f)
                    return;
                const FVector2D P0(Centre.X + C0 * (RadR - HalfT), Centre.Y - S0 * (RadR - HalfT));
                const FVector2D P1(Centre.X + C0 * (RadR + HalfT), Centre.Y - S0 * (RadR + HalfT));
                const FVector2D P2(Centre.X + C1 * (RadR + HalfT), Centre.Y - S1 * (RadR + HalfT));
                const FVector2D P3(Centre.X + C1 * (RadR - HalfT), Centre.Y - S1 * (RadR - HalfT));
                FCanvasUVTri T1, T2;
                T1.V0_Pos = P0; T1.V1_Pos = P1; T1.V2_Pos = P2;
                T2.V0_Pos = P0; T2.V1_Pos = P2; T2.V2_Pos = P3;
                T1.V0_UV = T1.V1_UV = T1.V2_UV = T2.V0_UV = T2.V1_UV = T2.V2_UV = FVector2D::ZeroVector;
                T1.V0_Color = T1.V1_Color = T1.V2_Color = T2.V0_Color = T2.V1_Color = T2.V2_Color = Border;
                ArcTris.Add(T1);
                ArcTris.Add(T2);
            };
            AppendArcEdge(OuterR);
            if (InnerR > 0.5f)
                AppendArcEdge(InnerR);
        }
    }

    if (ArcTris.Num() > 0)
    {
        FCanvasTriangleItem ArcBatch(ArcTris, GWhiteTexture);
        ArcBatch.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(ArcBatch);
    }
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
        ? FLinearColor(0.18f, 0.14f, 0.04f, 0.90f)
        : FgPalette::WithAlpha(FgPalette::SeaMist, 0.88f);
    DrawSoftRoundPanel(X, Y, Size, Size, 12.f, BoxFill,
        bActive ? FgPalette::PearlGold : FgPalette::WithAlpha(BorderColor, 0.76f), 0.055f);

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
    if (!Canvas || Color.A <= 0.008f || Radius <= 1.f)
        return;

    // Silky 36-segment batched translucent ring (properly respects Color.A!)
    constexpr int32 Segments = 36;
    const float InnerR = FMath::Max(0.5f, Radius - Thickness * 0.5f);
    const float OuterR = Radius + Thickness * 0.5f;
    TArray<FCanvasUVTri> RingTris;
    RingTris.Reserve(Segments * 2);
    for (int32 i = 0; i < Segments; ++i)
    {
        const float A0 = (i * UE_TWO_PI) / Segments;
        const float A1 = ((i + 1) * UE_TWO_PI) / Segments;
        const FVector2D In0(Centre.X + FMath::Cos(A0) * InnerR, Centre.Y + FMath::Sin(A0) * InnerR);
        const FVector2D Out0(Centre.X + FMath::Cos(A0) * OuterR, Centre.Y + FMath::Sin(A0) * OuterR);
        const FVector2D Out1(Centre.X + FMath::Cos(A1) * OuterR, Centre.Y + FMath::Sin(A1) * OuterR);
        const FVector2D In1(Centre.X + FMath::Cos(A1) * InnerR, Centre.Y + FMath::Sin(A1) * InnerR);
        FCanvasUVTri T1, T2;
        T1.V0_Pos = In0; T1.V1_Pos = Out0; T1.V2_Pos = Out1;
        T2.V0_Pos = In0; T2.V1_Pos = Out1; T2.V2_Pos = In1;
        T1.V0_UV = T1.V1_UV = T1.V2_UV = T2.V0_UV = T2.V1_UV = T2.V2_UV = FVector2D::ZeroVector;
        T1.V0_Color = T1.V1_Color = T1.V2_Color = T2.V0_Color = T2.V1_Color = T2.V2_Color = Color;
        RingTris.Add(T1);
        RingTris.Add(T2);
    }
    FCanvasTriangleItem Batch(RingTris, GWhiteTexture);
    Batch.SetColor(Color);
    Batch.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(Batch);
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

    TArray<FCanvasUVTri> TeethTris;
    TeethTris.Reserve(12);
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

            FCanvasUVTri Tri;
            Tri.V0_Pos = A; Tri.V1_Pos = B; Tri.V2_Pos = C;
            Tri.V0_UV = Tri.V1_UV = Tri.V2_UV = FVector2D::ZeroVector;
            Tri.V0_Color = Tri.V1_Color = Tri.V2_Color = Color;
            TeethTris.Add(Tri);

            Canvas->K2_DrawLine(A, C, 1.3f, OutlineColor);
            Canvas->K2_DrawLine(B, C, 1.3f, OutlineColor);
        }
    }
    if (TeethTris.Num() > 0)
    {
        FCanvasTriangleItem TeethBatch(TeethTris, GWhiteTexture);
        TeethBatch.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(TeethBatch);
    }

    if (Impact > 0.05f)
    {
        const float RingRadius = FMath::Lerp(30.f, 58.f, 1.f - Impact);
        DrawRing(Origin, RingRadius, 2.4f, FLinearColor(1.f, 0.86f, 0.42f, Impact * 0.85f));
    }
}

void ANurseryHUD::DrawDiamondMarker(const FVector2D& Centre, float Radius, const FLinearColor& Fill, const FLinearColor& Border)
{
    if (!Canvas || Radius <= 1.f)
        return;
    const FVector2D Top(Centre.X, Centre.Y - Radius);
    const FVector2D Right(Centre.X + Radius, Centre.Y);
    const FVector2D Bottom(Centre.X, Centre.Y + Radius);
    const FVector2D Left(Centre.X - Radius, Centre.Y);
    if (Fill.A > 0.01f)
    {
        FCanvasTriangleItem T1(Top, Right, Bottom, GWhiteTexture);
        T1.SetColor(Fill);
        T1.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(T1);
        FCanvasTriangleItem T2(Top, Bottom, Left, GWhiteTexture);
        T2.SetColor(Fill);
        T2.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(T2);
    }
    if (Border.A > 0.01f)
    {
        Canvas->K2_DrawLine(Top, Right, 1.5f, Border);
        Canvas->K2_DrawLine(Right, Bottom, 1.5f, Border);
        Canvas->K2_DrawLine(Bottom, Left, 1.5f, Border);
        Canvas->K2_DrawLine(Left, Top, 1.5f, Border);
    }
}

void ANurseryHUD::DrawPeripheralThreatArc(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode)
{
    if (!Canvas || !Player || !Mode)
        return;

    FVector ThreatLoc = FVector::ZeroVector;
    float Urgency = 0.f;
    bool bIsBoss = false;
    if (!Mode->TryGetNearestThreatDirection(Player, ThreatLoc, Urgency, bIsBoss))
        return;

    APlayerController* PC = GetOwningPlayerController();
    FVector CamLoc = Player->GetActorLocation();
    FRotator CamRot = Player->GetActorRotation();
    if (PC && PC->PlayerCameraManager)
    {
        CamLoc = PC->PlayerCameraManager->GetCameraLocation();
        CamRot = PC->PlayerCameraManager->GetCameraRotation();
    }
    FVector ToThreat = ThreatLoc - CamLoc;
    ToThreat.Z = 0.0;
    if (ToThreat.IsNearlyZero())
        return;
    ToThreat.Normalize();

    const FVector Fwd = FVector(CamRot.Vector().X, CamRot.Vector().Y, 0.0).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
    const FVector Right = FVector(-Fwd.Y, Fwd.X, 0.0);
    const float FwdDot = static_cast<float>(FVector::DotProduct(Fwd, ToThreat));
    const float RightDot = static_cast<float>(FVector::DotProduct(Right, ToThreat));
    // Screen angle in degrees where 90 = top (ahead), 0 = right, 180 = left, 270 = bottom (behind).
    const float ScreenDeg = FMath::RadiansToDegrees(FMath::Atan2(FwdDot, RightDot));

    // Only display peripheral threat radar when predator is off-axis (side/behind) OR winding up close!
    if (FwdDot > 0.80f && Urgency < 0.85f)
        return;

    const float OffCenterWeight = FMath::Clamp((1.f - FMath::Max(0.f, FwdDot)) * 2.2f + (Urgency > 0.85f ? 0.55f : 0.f), 0.35f, 1.f);
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const float Pulse = Mode->IsReducedMotionEnabled() ? 0.88f : (0.68f + 0.32f * FMath::Sin(TimeSec * (Urgency > 0.78f ? 11.f : 5.5f)));
    const float Alpha = FMath::Clamp((0.42f + 0.52f * Urgency) * OffCenterWeight * Pulse, 0.f, 0.94f);
    if (Alpha <= 0.05f)
        return;

    const FLinearColor ArcCol = (Urgency > 0.72f || bIsBoss)
        ? FLinearColor(0.98f, 0.16f, 0.18f, Alpha)
        : FLinearColor(1.00f, 0.58f, 0.14f, Alpha);
    const FVector2D ScreenC(Canvas->SizeX * 0.5f, Canvas->SizeY * 0.5f);
    const float RingR = 128.f;
    const float HalfSpan = 16.f + 10.f * Urgency;
    DrawArcSegment(ScreenC, RingR - 4.5f, RingR + 1.5f, ScreenDeg - HalfSpan, ScreenDeg + HalfSpan,
        ArcCol, FLinearColor(ArcCol.R, ArcCol.G, ArcCol.B, Alpha * 0.65f));

    // Outward-pointing predator direction chevron
    const float Rad = FMath::DegreesToRadians(ScreenDeg);
    const FVector2D Dir(FMath::Cos(Rad), -FMath::Sin(Rad));
    const FVector2D Perp(-Dir.Y, Dir.X);
    const FVector2D Tip = ScreenC + Dir * (RingR + 13.f);
    const FVector2D BaseA = ScreenC + Dir * (RingR + 4.f) + Perp * 6.5f;
    const FVector2D BaseB = ScreenC + Dir * (RingR + 4.f) - Perp * 6.5f;
    FCanvasTriangleItem Chev(Tip, BaseA, BaseB, GWhiteTexture);
    Chev.SetColor(ArcCol);
    Chev.BlendMode = SE_BLEND_Translucent;
    Canvas->DrawItem(Chev);
}

void ANurseryHUD::DrawBottomCenterCluster(const ANurserySwimmer* Player, const ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    // Bioluminescent Organic Contextual HUD (DESIGN.md: ABZU x Ori x Endless Ocean Luminous)
    // Pure circular/capsule language (DrawSoftPill + DrawSoftGlowOrb + DrawRing + DrawFantasyStar),
    // zero sci-fi chamfers, zero static RPG text clutter, contextual auto-fade for 80%+ breathing ocean.
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float Cx = W * 0.5f;
    const float BaseY = H - 52.f;
    const float Dt = GetWorld() ? FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.001f, 0.05f) : 0.016f;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const bool bThai = Mode && Mode->IsThai();
    const bool bReducedMotion = Mode && Mode->IsReducedMotionEnabled();
    const bool bHelpOpen = Mode && Mode->IsHelpVisible();
    const bool bDead = Mode && Mode->IsPlayerDead();
    const int32 Stage = Player->GetStage();
    const EPlayerSpecies Species = Player->GetPlayerSpecies();

    // Canonical DESIGN.md Fantasy Soft Ocean palette tokens
    const FLinearColor SeaMist(0.006f, 0.048f, 0.072f, 1.f);
    const FLinearColor Ivory(0.99f, 0.98f, 0.94f, 1.f);
    const FLinearColor PearlGold(0.99f, 0.88f, 0.58f, 1.f);
    const FLinearColor OpalFoam(0.68f, 0.97f, 0.91f, 1.f);
    const FLinearColor SoftMint(0.88f, 0.97f, 0.95f, 1.f);
    const FLinearColor CoralPeach(1.00f, 0.76f, 0.66f, 1.f);

    // Smoothly interpolate vitals & delayed HP damage ghost trail
    const float HealthFrac = FMath::Clamp(Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth()), 0.f, 1.f);
    if (HealthFrac > HealthTrailFrac)
        HealthTrailFrac = HealthFrac;
    else
        HealthTrailFrac = FMath::FInterpConstantTo(HealthTrailFrac, HealthFrac, Dt, 0.34f);

    const float RawStam = FMath::Clamp(Player->GetStamina() / 100.f, 0.f, 1.f);
    SmoothedStaminaFrac = FMath::FInterpTo(SmoothedStaminaFrac, RawStam, Dt, 12.f);

    const float RawGut = FMath::Clamp(Player->GetGut() / NurseryRules::StomachCapacity, 0.f, 1.f);
    SmoothedGutFrac = FMath::FInterpTo(SmoothedGutFrac, RawGut, Dt, 10.f);

    const bool bOvergrowth = Player->IsOvergrowthActive();
    const float PrevThreshold = NurseryRules::StageNutritionThreshold(Stage, Species);
    const float NextThreshold = NurseryRules::StageNutritionThreshold(Stage + 1, Species);
    const float RawExp = bOvergrowth
        ? FMath::Clamp(Player->GetOvergrowthProgress(), 0.f, 1.f)
        : (NextThreshold > PrevThreshold
            ? FMath::Clamp((Player->GetDigested() - PrevThreshold) / (NextThreshold - PrevThreshold), 0.f, 1.f)
            : 1.f);
    SmoothedExpFrac = FMath::FInterpTo(SmoothedExpFrac, RawExp, Dt, 8.f);

    // Contextual auto-fade & instant combat-snap state updates
    const bool bPredatorAlert = Mode && !Mode->IsRoundWon() && !bDead
        && (Mode->IsPlayerThreatened() || Mode->IsRivalContesting() || (Player->IsClownfish() && Mode->IsNestUnderThreat()));
    const bool bHurtNow = Player->GetOuchTime() > 0.01f;
    const bool bHealthUrgent = HealthFrac < 0.99f || bPredatorAlert || bHurtNow || bHelpOpen || bDead;
    if (bHealthUrgent)
        HealthAlpha = FMath::FInterpTo(HealthAlpha, 1.0f, Dt, 24.f);
    else
        HealthAlpha = FMath::FInterpTo(HealthAlpha, 0.28f, Dt, 2.6f);

    const bool bStaminaActive = SmoothedStaminaFrac < 0.99f || Player->IsSprinting()
        || Player->IsBiteActive() || Player->IsAbilityActive();
    if (bStaminaActive && !bDead)
    {
        StaminaFullHoldTime = 0.f;
        StaminaAlpha = FMath::FInterpTo(StaminaAlpha, 1.0f, Dt, 24.f);
    }
    else
    {
        StaminaFullHoldTime += Dt;
        if (StaminaFullHoldTime >= 1.5f || bDead)
            StaminaAlpha = FMath::FInterpTo(StaminaAlpha, 0.f, Dt, 2.8f);
    }

    const bool bStomachActive = SmoothedGutFrac > 0.02f || (Mode && Mode->IsHoldingPrey())
        || ExpRevealTimer > 0.f || bHelpOpen;
    StomachAlpha = FMath::FInterpTo(StomachAlpha, bStomachActive ? 1.0f : 0.26f, Dt, bStomachActive ? 12.f : 2.6f);

    const float CooldownFrac = Player->GetAbilityCooldownRemaining() / FMath::Max(0.1f, Player->GetAbilityCooldownDuration());
    const bool bAbilityActive = Player->IsAbilityActive();
    const bool bAbilityCooling = CooldownFrac > 0.01f;
    const bool bAbilityEngaged = bAbilityActive || bAbilityCooling || bHealthUrgent || bStaminaActive || bHelpOpen;
    AbilityAlpha = FMath::FInterpTo(AbilityAlpha, bAbilityEngaged ? 1.0f : 0.56f, Dt, bAbilityEngaged ? 14.f : 2.6f);

    // 1. Adaptive feathered SeaMist bottom veil (whisper-light during calm exploration, rich during combat!)
    const float ActivityWeight = FMath::Clamp(FMath::Max(FMath::Max((HealthAlpha - 0.28f) / 0.72f, StaminaAlpha), ExpAlpha), 0.f, 1.f);
    DrawVGrad(0.f, H - 118.f, W, 118.f, SeaMist, 0.f, FMath::Lerp(0.22f, 0.52f, ActivityWeight));

    // Shared wing geometry
    const float WingW = 196.f;
    const float WingH = 11.f;
    const float WingY = BaseY - 6.f;
    const float HpX = Cx - 58.f - WingW;
    const float GutX = Cx + 58.f;
    const float Inset = 1.5f;
    const float InnerH = WingH - Inset * 2.f;

    // 2. LEFT WING — Organic Bioluminescent Health Capsule (fills right-to-left toward center medallion)
    {
        const bool bLowHp = HealthFrac < 0.35f && !bDead;
        const float LowPulse = (bLowHp && !bReducedMotion) ? (0.65f + 0.35f * FMath::Sin(TimeSec * 7.5f)) : 1.f;
        const FLinearColor HpCol = bLowHp
            ? FLinearColor(0.98f, 0.18f + 0.14f * LowPulse, 0.20f, 0.96f * HealthAlpha)
            : FLinearColor(0.90f, 0.22f, 0.25f, 0.94f * HealthAlpha);

        // Numeric HP appears ONLY when damaged, threatened, or Help open (zero static RPG clutter during calm swim!)
        if (bHealthUrgent && !bDead)
        {
            const FString HpVal = FString::Printf(TEXT("%d / %d"), FMath::CeilToInt(Player->GetHealth()), FMath::RoundToInt(Player->GetMaxHealth()));
            const FVector2D Hsz = MeasureVecText(HpVal, 12, FallbackFont);
            const FLinearColor NumCol = bLowHp ? FgPalette::WithAlpha(CoralPeach, HealthAlpha) : FgPalette::WithAlpha(Ivory, 0.95f * HealthAlpha);
            DrawVecText(HpVal, HpX + WingW - Hsz.X - 4.f, WingY - 19.f, NumCol, 12, FallbackFont, true);
        }

        // Organic rounded lagoon-glass trough
        DrawSoftPill(HpX, WingY, WingW, WingH,
            FgPalette::WithAlpha(SeaMist, 0.72f * HealthAlpha),
            FgPalette::WithAlpha(bLowHp ? CoralPeach : OpalFoam, (bLowHp ? 0.48f : 0.26f) * HealthAlpha));

        // Delayed Damage Ghost Trail (warm PearlGold capsule receding smoothly right-to-left)
        if (HealthTrailFrac > HealthFrac + 0.005f)
        {
            const float TrailW = (WingW - Inset * 2.f) * HealthTrailFrac;
            if (TrailW > 2.f)
            {
                DrawSoftPill(HpX + WingW - Inset - TrailW, WingY + Inset, TrailW, InnerH,
                    FgPalette::WithAlpha(PearlGold, 0.86f * HealthAlpha), FLinearColor::Transparent);
            }
        }

        // Active Health Capsule Fill + pearlescent upper highlight + subtle bioluminescent tip orb
        const float FillW = (WingW - Inset * 2.f) * HealthFrac;
        if (FillW > 2.f)
        {
            const float Fx = HpX + WingW - Inset - FillW;
            DrawSoftPill(Fx, WingY + Inset, FillW, InnerH, HpCol, FLinearColor::Transparent);
            if (FillW > 8.f)
            {
                DrawSoftPill(Fx + 2.f, WingY + Inset + 0.8f, FillW - 4.f, InnerH * 0.42f,
                    FLinearColor(1.f, 0.92f, 0.90f, 0.28f * HealthAlpha), FLinearColor::Transparent);
            }
            if (HealthAlpha > 0.35f)
            {
                const float OrbGlow = (bLowHp && !bReducedMotion) ? (0.42f + 0.20f * LowPulse) : 0.46f;
                DrawSoftGlowOrb(FVector2D(Fx + 3.f, WingY + WingH * 0.5f), 11.f,
                    FgPalette::WithAlpha(bLowHp ? CoralPeach : FLinearColor(1.f, 0.54f, 0.52f, 1.f), OrbGlow * HealthAlpha));
            }
        }
    }

    // 3. RIGHT WING — Organic Bioluminescent Stomach Capsule (fills left-to-right from center medallion)
    {
        // Compact percentage appears ONLY when holding nourishment or Help open (zero static 0% clutter!)
        if ((SmoothedGutFrac > 0.02f || bHelpOpen) && !bDead)
        {
            const FString GutVal = FString::Printf(TEXT("%d%%"), FMath::RoundToInt(SmoothedGutFrac * 100.f));
            DrawVecText(GutVal, GutX + 4.f, WingY - 19.f,
                FgPalette::WithAlpha(OpalFoam, 0.95f * StomachAlpha), 12, FallbackFont, true);
        }

        DrawSoftPill(GutX, WingY, WingW, WingH,
            FgPalette::WithAlpha(SeaMist, 0.72f * StomachAlpha),
            FgPalette::WithAlpha(OpalFoam, 0.26f * StomachAlpha));

        const float FillW = (WingW - Inset * 2.f) * SmoothedGutFrac;
        if (FillW > 2.f)
        {
            const FLinearColor GutCol(0.32f, 0.91f, 0.58f, 0.94f * StomachAlpha);
            DrawSoftPill(GutX + Inset, WingY + Inset, FillW, InnerH, GutCol, FLinearColor::Transparent);
            if (FillW > 8.f)
            {
                DrawSoftPill(GutX + Inset + 2.f, WingY + Inset + 0.8f, FillW - 4.f, InnerH * 0.42f,
                    FLinearColor(0.88f, 1.f, 0.95f, 0.28f * StomachAlpha), FLinearColor::Transparent);
            }
            if (StomachAlpha > 0.35f)
            {
                DrawSoftGlowOrb(FVector2D(GutX + Inset + FillW - 3.f, WingY + WingH * 0.5f), 11.f,
                    FgPalette::WithAlpha(OpalFoam, 0.48f * StomachAlpha));
            }
        }
    }

    // 4. CENTER MEDALLION — Serene Circular Pearl-Glass Core + Auto-Fading Curved Stamina Arc + Pure Stage Numeral
    {
        const FVector2D MedC(Cx, BaseY - 1.f);
        const float CoreR = 35.f;
        const float MedAlpha = FMath::Lerp(0.56f, 0.94f, FMath::Max(HealthAlpha, FMath::Max(StaminaAlpha, ExpAlpha)));

        // Subtle Stage-4+ celestial sanctuary aura behind the medallion (expanded radiant halo in Stage 5+ Overgrowth!)
        if (Stage >= 4)
        {
            const float AuraBreath = bReducedMotion ? 0.5f : (0.5f + 0.5f * FMath::Sin(TimeSec * 2.2f));
            DrawSoftGlowOrb(MedC, bOvergrowth ? 62.f : 54.f,
                FgPalette::WithAlpha(PearlGold, (bOvergrowth ? 0.28f : 0.20f) * (0.85f + 0.30f * AuraBreath) * MedAlpha));
            if (bOvergrowth)
            {
                DrawSoftGlowOrb(MedC, 46.f, FgPalette::WithAlpha(OpalFoam, (0.14f + 0.08f * AuraBreath) * MedAlpha));
            }
        }

        // Batched 32-segment silky circular lagoon-glass core (single draw call!)
        constexpr int32 CircleSegs = 32;
        const FLinearColor CoreFill = FgPalette::WithAlpha(SeaMist, 0.86f * MedAlpha);
        TArray<FCanvasUVTri> CoreTris;
        CoreTris.Reserve(CircleSegs);
        for (int32 c = 0; c < CircleSegs; ++c)
        {
            const float A0 = (c * UE_TWO_PI) / CircleSegs;
            const float A1 = ((c + 1) * UE_TWO_PI) / CircleSegs;
            FCanvasUVTri Tri;
            Tri.V0_Pos = MedC;
            Tri.V1_Pos = MedC + FVector2D(FMath::Cos(A0) * CoreR, FMath::Sin(A0) * CoreR);
            Tri.V2_Pos = MedC + FVector2D(FMath::Cos(A1) * CoreR, FMath::Sin(A1) * CoreR);
            Tri.V0_UV = Tri.V1_UV = Tri.V2_UV = FVector2D::ZeroVector;
            Tri.V0_Color = Tri.V1_Color = Tri.V2_Color = CoreFill;
            CoreTris.Add(Tri);
        }
        FCanvasTriangleItem CoreBatch(CoreTris, GWhiteTexture);
        CoreBatch.SetColor(CoreFill);
        CoreBatch.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(CoreBatch);

        // Soft upper moonlight cushion highlight inside circular glass
        DrawSoftGlowOrb(MedC + FVector2D(0.f, -12.f), 20.f, FgPalette::WithAlpha(OpalFoam, 0.14f * MedAlpha));
        DrawRing(MedC, CoreR, 1.5f, Stage >= 4
            ? FgPalette::WithAlpha(PearlGold, 0.85f * MedAlpha)
            : FgPalette::WithAlpha(OpalFoam, 0.48f * MedAlpha));

        // Contextual Auto-Fading Curved Stamina Arc (fades to 0.0 when full for 1.5s, snaps to 1.0 immediately on use!)
        if (StaminaAlpha > 0.02f)
        {
            constexpr int32 ArcSegs = 18;
            const float SweepStart = 198.f;
            const float SweepSpan = 216.f;
            const float StepDeg = SweepSpan / ArcSegs;
            const bool bLowStam = SmoothedStaminaFrac < 0.22f;
            const FLinearColor StamActiveCol = bLowStam
                ? FgPalette::WithAlpha(FLinearColor(1.00f, 0.62f, 0.24f, 1.f), 0.96f * StaminaAlpha)
                : FgPalette::WithAlpha(FMath::Lerp(OpalFoam, PearlGold, FMath::Clamp(SmoothedStaminaFrac, 0.f, 1.f)), 0.95f * StaminaAlpha);
            const FLinearColor StamEmptyCol = FgPalette::WithAlpha(SeaMist, 0.62f * StaminaAlpha);
            const FLinearColor StamRimCol = FgPalette::WithAlpha(OpalFoam, 0.18f * StaminaAlpha);

            for (int32 i = 0; i < ArcSegs; ++i)
            {
                const float A0 = SweepStart - i * StepDeg;
                const float A1 = SweepStart - (i + 1) * StepDeg + 0.9f;
                const float SegFrac = FMath::Clamp(SmoothedStaminaFrac * ArcSegs - i, 0.f, 1.f);
                DrawArcSegment(MedC, CoreR + 4.f, CoreR + 10.5f, A1, A0,
                    SegFrac > 0.25f ? StamActiveCol : StamEmptyCol, StamRimCol);
            }

            // Soft leading-tip bioluminescent spark along the stamina curve
            if (SmoothedStaminaFrac > 0.03f && SmoothedStaminaFrac < 0.99f)
            {
                const float TipDeg = SweepStart - SweepSpan * SmoothedStaminaFrac;
                const float TipRad = FMath::DegreesToRadians(TipDeg);
                const FVector2D TipPos = MedC + FVector2D(FMath::Cos(TipRad) * (CoreR + 7.2f), -FMath::Sin(TipRad) * (CoreR + 7.2f));
                DrawSoftGlowOrb(TipPos, 11.f, FgPalette::WithAlpha(bLowStam ? CoralPeach : PearlGold, 0.58f * StaminaAlpha));
            }
        }

        // Pure Stage numeral ONLY (zero STG eyebrow / zero ATK stat clutter!) + delicate celestial crown at Stage 4+
        if (Stage >= 4)
        {
            DrawFantasyStar(FVector2D(Cx, MedC.Y - 21.f), bOvergrowth ? 6.0f : 5.5f, FgPalette::WithAlpha(PearlGold, 0.96f * MedAlpha));
            if (bOvergrowth)
            {
                DrawFantasyStar(FVector2D(Cx - 11.f, MedC.Y - 17.f), 3.4f, FgPalette::WithAlpha(OpalFoam, 0.88f * MedAlpha));
                DrawFantasyStar(FVector2D(Cx + 11.f, MedC.Y - 17.f), 3.4f, FgPalette::WithAlpha(OpalFoam, 0.88f * MedAlpha));
            }
        }
        const FString StageStr = FString::FromInt(Stage);
        const FVector2D StgSz = MeasureVecText(StageStr, 26, FallbackFont);
        const float StageNumY = Stage >= 4 ? (MedC.Y - StgSz.Y * 0.5f + 4.f) : (MedC.Y - StgSz.Y * 0.5f - 1.f);
        DrawVecText(StageStr, Cx - StgSz.X * 0.5f, StageNumY,
            FgPalette::WithAlpha(Stage >= 4 ? PearlGold : Ivory, FMath::Clamp(MedAlpha + 0.18f, 0.f, 1.f)),
            26, FallbackFont, true);

        // Stage 5+ Leviathan Overgrowth Giant Length & Stage Pill (clean floating capsule above medallion!)
        if (bOvergrowth && !bDead)
        {
            const float LengthM = Player->GetPlayerLengthMeters();
            const int32 OverTier = Player->GetOvergrowthTier();
            const FString KaijuLine = bThai
                ? FString::Printf(TEXT("ขั้น %d (+%d)  ·  %.1f ม."), Stage, OverTier, LengthM)
                : FString::Printf(TEXT("OVERGROWTH STG %d  ·  %.1f m"), Stage, LengthM);
            const FVector2D Ksz = MeasureVecText(KaijuLine, 12, FallbackFont);
            const float PillW = Ksz.X + 42.f;
            const float PillH = 24.f;
            const float PillX = Cx - PillW * 0.5f;
            const float PillY = BaseY - 76.f;
            DrawSoftPill(PillX, PillY, PillW, PillH,
                FgPalette::WithAlpha(SeaMist, 0.84f),
                FgPalette::WithAlpha(PearlGold, 0.72f));
            DrawSoftGlowOrb(FVector2D(PillX + 14.f, PillY + PillH * 0.5f), 8.5f, FgPalette::WithAlpha(PearlGold, 0.55f));
            DrawFantasyStar(FVector2D(PillX + 14.f, PillY + PillH * 0.5f), 4.8f, PearlGold);
            DrawSoftVecText(KaijuLine, PillX + 26.f, PillY + (PillH - Ksz.Y) * 0.5f - 0.5f,
                PearlGold, 12, FallbackFont, 0.62f);
        }
    }

    // 5. ORGANIC CIRCULAR SIGNATURE ABILITY MEDALLION + SOFT PILL KEYCAP BADGE (Zero sharp chamfers!)
    {
        UTexture2D* SkillIcon = Player->IsClownfish() ? DartIconTexture.Get()
            : (Player->IsMoray() ? CoilStrikeIconTexture.Get() : LungeIconTexture.Get());
        const FLinearColor SkillRim = Player->IsClownfish() ? OpalFoam
            : (Player->IsMoray() ? FLinearColor(0.36f, 0.94f, 0.66f, 1.f) : PearlGold);
        const bool bReady = !bAbilityCooling;
        const FString AbilityKey = Mode ? Mode->GetKeybindLabel(ENurseryKeyAction::Ability) : TEXT("E");

        const float MedR = 23.f;
        const FVector2D AbilC(GutX + WingW + 38.f, BaseY - 4.f);

        // Gentle bioluminescent ready / active aura (breathing gated by !bReducedMotion)
        if (bReady || bAbilityActive)
        {
            const float Breath = bReducedMotion ? 0.5f : (0.5f + 0.5f * FMath::Sin(TimeSec * 2.4f));
            const float AuraR = bAbilityActive ? 36.f : (29.f + 2.5f * Breath);
            const float AuraA = (bAbilityActive ? 0.44f : (0.16f + 0.08f * Breath)) * AbilityAlpha;
            DrawSoftGlowOrb(AbilC, AuraR, FgPalette::WithAlpha(SkillRim, AuraA));
        }

        // Batched circular Lagoon Glass backing disk
        constexpr int32 AbilSegs = 28;
        const FLinearColor DiskFill = bAbilityActive
            ? FLinearColor(0.14f, 0.12f, 0.04f, 0.90f * AbilityAlpha)
            : FgPalette::WithAlpha(SeaMist, 0.86f * AbilityAlpha);
        TArray<FCanvasUVTri> AbilTris;
        AbilTris.Reserve(AbilSegs);
        for (int32 c = 0; c < AbilSegs; ++c)
        {
            const float A0 = (c * UE_TWO_PI) / AbilSegs;
            const float A1 = ((c + 1) * UE_TWO_PI) / AbilSegs;
            FCanvasUVTri Tri;
            Tri.V0_Pos = AbilC;
            Tri.V1_Pos = AbilC + FVector2D(FMath::Cos(A0) * MedR, FMath::Sin(A0) * MedR);
            Tri.V2_Pos = AbilC + FVector2D(FMath::Cos(A1) * MedR, FMath::Sin(A1) * MedR);
            Tri.V0_UV = Tri.V1_UV = Tri.V2_UV = FVector2D::ZeroVector;
            Tri.V0_Color = Tri.V1_Color = Tri.V2_Color = DiskFill;
            AbilTris.Add(Tri);
        }
        FCanvasTriangleItem DiskBatch(AbilTris, GWhiteTexture);
        DiskBatch.SetColor(DiskFill);
        DiskBatch.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(DiskBatch);

        if (SkillIcon)
        {
            const float IconDrawSz = 30.f;
            const float IconAlpha = (bAbilityCooling ? 0.36f : 0.96f) * AbilityAlpha;
            Canvas->K2_DrawTexture(SkillIcon,
                FVector2D(AbilC.X - IconDrawSz * 0.5f, AbilC.Y - IconDrawSz * 0.5f),
                FVector2D(IconDrawSz, IconDrawSz),
                FVector2D::ZeroVector, FVector2D::UnitVector,
                FLinearColor(1.f, 1.f, 1.f, IconAlpha), BLEND_Translucent);
        }

        // Circular pearl ring + smooth radial cooldown sweep arc
        DrawRing(AbilC, MedR, 1.7f, bReady
            ? FgPalette::WithAlpha(SkillRim, 0.88f * AbilityAlpha)
            : FgPalette::WithAlpha(OpalFoam, 0.32f * AbilityAlpha));
        if (bAbilityCooling && !bAbilityActive)
        {
            const float ReadySweep = 360.f * FMath::Clamp(1.f - CooldownFrac, 0.f, 1.f);
            if (ReadySweep > 4.f)
            {
                DrawArcSegment(AbilC, MedR + 1.f, MedR + 4.f, 90.f - ReadySweep, 90.f,
                    FgPalette::WithAlpha(SkillRim, 0.82f * AbilityAlpha), FLinearColor::Transparent);
            }
            const FString CdStr = FString::Printf(TEXT("%.1f"), Player->GetAbilityCooldownRemaining());
            const FVector2D CdSz = MeasureVecText(CdStr, 14, FallbackFont);
            DrawVecText(CdStr, AbilC.X - CdSz.X * 0.5f, AbilC.Y - CdSz.Y * 0.5f - 1.f,
                FgPalette::WithAlpha(Ivory, AbilityAlpha), 14, FallbackFont, true);
        }

        // Organic Soft-Pill Keycap Badge anchored at bottom-right of circular medallion
        const FVector2D Ksz = MeasureVecText(AbilityKey, 10, FallbackFont);
        const float CapH = 18.f;
        const float CapW = FMath::Max(22.f, Ksz.X + 12.f);
        const float CapX = AbilC.X + MedR - CapW * 0.65f;
        const float CapY = AbilC.Y + MedR - CapH * 0.72f;
        DrawSoftPill(CapX, CapY, CapW, CapH,
            FgPalette::WithAlpha(SeaMist, 0.94f * AbilityAlpha),
            bReady ? FgPalette::WithAlpha(SkillRim, 0.86f * AbilityAlpha) : FgPalette::WithAlpha(OpalFoam, 0.36f * AbilityAlpha));
        DrawSoftVecText(AbilityKey, CapX + (CapW - Ksz.X) * 0.5f, CapY + (CapH - Ksz.Y) * 0.5f - 1.f,
            FgPalette::WithAlpha(bReady ? Ivory : SoftMint, AbilityAlpha), 10, FallbackFont, 0.60f);
    }

    // 6. CONTEXTUAL HAIRLINE GROWTH EXP CAPSULE (Fades/slides in cleanly below medallion for 3.2s ONLY on digestion or Stage evolution!)
    if (ExpAlpha > 0.02f && !bDead)
    {
        const float SlideY = (1.f - ExpAlpha) * 6.f;
        const float ExpX = HpX;
        const float ExpW = (GutX + WingW) - HpX;
        const float ExpY = BaseY + 38.f + SlideY;
        const float ExpH = 5.5f;

        // Organic rounded hairline capsule trough
        DrawSoftPill(ExpX, ExpY, ExpW, ExpH,
            FgPalette::WithAlpha(SeaMist, 0.76f * ExpAlpha),
            FgPalette::WithAlpha(OpalFoam, 0.24f * ExpAlpha));

        // Pearl-gold bioluminescent fill + subtle traveling shimmer (gated by !bReducedMotion)
        const float FillW = (ExpW - 2.f) * FMath::Clamp(SmoothedExpFrac, 0.f, 1.f);
        if (FillW > 2.f)
        {
            const FLinearColor ExpFill = Stage >= 4
                ? FgPalette::WithAlpha(PearlGold, 0.96f * ExpAlpha)
                : FgPalette::WithAlpha(FMath::Lerp(OpalFoam, PearlGold, 0.78f), 0.94f * ExpAlpha);
            DrawSoftPill(ExpX + 1.f, ExpY + 0.8f, FillW, ExpH - 1.6f, ExpFill, FLinearColor::Transparent);

            if (!bReducedMotion && FillW > 24.f)
            {
                const float ShimmerT = FMath::Fmod(TimeSec * 0.85f, 1.f);
                const float ShimmerX = ExpX + 1.f + FillW * ShimmerT;
                const float ShimmerW = FMath::Min(32.f, (ExpX + 1.f + FillW) - ShimmerX);
                if (ShimmerW > 4.f)
                {
                    DrawSoftPill(ShimmerX, ExpY + 0.8f, ShimmerW, ExpH - 1.6f,
                        FgPalette::WithAlpha(Ivory, 0.42f * ExpAlpha), FLinearColor::Transparent);
                }
            }
            DrawSoftGlowOrb(FVector2D(ExpX + 1.f + FillW - 2.f, ExpY + ExpH * 0.5f), 10.f,
                FgPalette::WithAlpha(PearlGold, 0.58f * ExpAlpha));
        }

        // Concise floating growth whisper above right end of hairline (zero static GROWTH EXP clutter!)
        const FString ExpTag = bOvergrowth
            ? (bThai
                ? FString::Printf(TEXT("สัตว์ยักษ์ ขั้น %d · %.1f ม. · %d%%"), Stage, Player->GetPlayerLengthMeters(), FMath::RoundToInt(SmoothedExpFrac * 100.f))
                : FString::Printf(TEXT("Leviathan Stg %d · %.1fm · %d%%"), Stage, Player->GetPlayerLengthMeters(), FMath::RoundToInt(SmoothedExpFrac * 100.f)))
            : (Stage >= 4
                ? FgPalette::Loc(bThai, TEXT("Apex Max"), TEXT("ขั้นสูงสุด"))
                : (bThai
                    ? FString::Printf(TEXT("ขั้น %d · %d%%"), Stage, FMath::RoundToInt(SmoothedExpFrac * 100.f))
                    : FString::Printf(TEXT("Stage %d · %d%%"), Stage, FMath::RoundToInt(SmoothedExpFrac * 100.f))));
        const FVector2D Etsz = MeasureVecText(ExpTag, 10, FallbackFont);
        DrawSoftVecText(ExpTag, ExpX + ExpW - Etsz.X, ExpY - 15.f,
            FgPalette::WithAlpha(PearlGold, 0.94f * ExpAlpha), 10, FallbackFont, 0.65f);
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

    Buttons.Reset();
    Sliders.Reset();
    bHubStyledFocus = true;

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();
    const FLinearColor SeaBackdrop(0.004f, 0.024f, 0.038f, 1.f);
    DrawRect(FLinearColor(0.004f, 0.024f, 0.038f, 0.74f), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 120.f, SeaBackdrop, 0.45f, 0.f);
    DrawVGrad(0.f, H - 120.f, W, 120.f, SeaBackdrop, 0.f, 0.45f);

    const float ModalW = 468.f;
    const float ModalH = 492.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawGlassCard(Mx, My, ModalW, ModalH, 12.f, FLinearColor(0.68f, 0.97f, 0.91f, 1.f), 1.f, false);

    // Clean Fantasy Pause Header (zero eyebrow clutter, airy Thai spacing!)
    const FString Title = FgPalette::Loc(bThai, TEXT("Paused"), TEXT("พักเกมชั่วคราว"));
    const FVector2D Tsz = MeasureVecText(Title, 26, FallbackFont);
    DrawSoftVecText(Title, (W - Tsz.X) * 0.5f, My + 18.f, FgPalette::TextWhite, 26, FallbackFont, 0.68f);

    // Full Depth / Biome / Time of Day / Size telemetry accessible on Pause (since live HUD stays uncluttered!)
    if (const APlayerController* PC = GetOwningPlayerController())
    {
        if (const ANurserySwimmer* Swimmer = Cast<ANurserySwimmer>(PC->GetPawn()))
        {
            const float DepthM = FMath::Max(0.f, (100.f - Swimmer->GetActorLocation().Z) * 0.01f);
            const ENurserySpecies SpecKind = Swimmer->IsClownfish() ? ENurserySpecies::Clownfish
                : (Swimmer->IsMoray() ? ENurserySpecies::Moray : ENurserySpecies::CoralHind);
            const float BaseCm = Swimmer->IsMoray() ? 150.f : NurseryRules::GetProfile(SpecKind).BodyLengthCm;
            const float SizeCm = BaseCm * (Swimmer->GetCurrentScale() / NurseryRules::StageScale(1, Swimmer->GetPlayerSpecies()));
            const FString SizeStr = Swimmer->IsOvergrowthActive()
                ? (bThai ? FString::Printf(TEXT("%.1f ม."), Swimmer->GetPlayerLengthMeters()) : FString::Printf(TEXT("%.1f m"), Swimmer->GetPlayerLengthMeters()))
                : FString::Printf(TEXT("%.0f cm"), SizeCm);
            const FString TelStr = FString::Printf(TEXT("%.1fm  ·  %s  ·  %s  ·  %s"),
                DepthM,
                *ANurseryPreviewMode::GetMapDisplayName(Mode->GetActiveMap(), bThai),
                *Mode->GetTimeOfDayLabel(bThai), *SizeStr);
            int32 TelPx = 11;
            while (TelPx > 9 && MeasureVecText(TelStr, TelPx, FallbackFont).X > (ModalW - 44.f))
                --TelPx;
            const FVector2D Telsz = MeasureVecText(TelStr, TelPx, FallbackFont);
            DrawSoftVecText(TelStr, (W - Telsz.X) * 0.5f, My + 56.f,
                FLinearColor(0.88f, 0.97f, 0.95f, 0.90f), TelPx, FallbackFont, 0.52f);
        }
    }

    const FString LockNote = FgPalette::Loc(bThai,
        TEXT("Return to Sanctuary to switch Fish, Map, or Mode"),
        TEXT("กลับหน้าหลักก่อนจึงจะเปลี่ยนปลา แผนที่ หรือโหมดได้"));
    const FVector2D Nsz = MeasureVecText(LockNote, 11, FallbackFont);
    DrawSoftVecText(LockNote, (W - Nsz.X) * 0.5f, My + 80.f, FLinearColor(0.99f, 0.88f, 0.58f, 0.90f), 11, FallbackFont, 0.55f);

    const float BtnX = Mx + 32.f;
    const float BtnW = ModalW - 64.f;
    float By = My + 110.f;

    // 1. Sole Velvety Pearl-Gold Hero CTA: Resume Dive
    DrawHeroCtaButton(BtnX, By, BtnW, 56.f,
        FgPalette::Loc(bThai, TEXT("Resume Dive"), TEXT("เล่นต่อทันที")),
        FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Press"), TEXT("กดปุ่ม")), *Mode->GetKeybindLabel(ENurseryKeyAction::Pause)),
        FName("ResumeDive"), 0,
        FLinearColor(0.97f, 0.85f, 0.56f, 0.96f), FLinearColor(0.70f, 0.96f, 0.90f, 0.98f),
        FallbackFont, 1.f, true, bReducedMotion);
    By += 70.f;

    // 2. Borderless Hub-v4 Style Pause Action List
    struct FPauseItem { FString Label; FString Sub; FName Action; FLinearColor Accent; };
    TArray<FPauseItem> Items;
    Items.Add({ FgPalette::Loc(bThai, TEXT("RESTART CURRENT DIVE"), TEXT("เริ่มดำน้ำรอบนี้ใหม่")),
        FgPalette::Loc(bThai, TEXT("Fresh dive with current Fish, Map & Mode"), TEXT("เริ่มใหม่ทันทีด้วยปลา แผนที่ และโหมดเดิม")),
        FName("RestartDive"), FgPalette::AbyssBlue });
    Items.Add({ FgPalette::Loc(bThai, TEXT("SETTINGS & ACCESSIBILITY"), TEXT("ตั้งค่าปุ่ม เสียง & การเข้าถึง")),
        FgPalette::Loc(bThai, TEXT("15 Keybinds · Audio · Display · Colorblind"), TEXT("15 ปุ่ม · เสียง · หน้าจอ · โหมดตาบอดสี")),
        FName("OpenKeybinds"), FgPalette::GoldAccent });
    Items.Add({ FgPalette::Loc(bThai, TEXT("RETURN TO SANCTUARY"), TEXT("กลับหน้าเมนูหลัก")),
        FgPalette::Loc(bThai, TEXT("Bank Dive Report Pearls & Switch Fish/Map"), TEXT("รับไข่มุกสรุปผล & ออกไปเปลี่ยนปลา/แผนที่")),
        FName("ReturnHub"), FgPalette::MorayEmerald });
    Items.Add({ FgPalette::Loc(bThai, TEXT("QUIT TO DESKTOP"), TEXT("ออกจากเกม")),
        FgPalette::Loc(bThai, TEXT("Progress & Pearls are auto-saved"), TEXT("ความคืบหน้าและไข่มุกถูกบันทึกอัตโนมัติ")),
        FName("QuitGame"), FgPalette::HealthRed });

    const float RowH = 58.f;
    for (int32 i = 0; i < Items.Num(); ++i)
    {
        const FPauseItem& It = Items[i];
        bool bHover = false;
        const float L = RegisterUiItem(BtnX, By, BtnW, RowH - 2.f, It.Action, 0, bHover);

        DrawRect(FLinearColor(0.76f, 0.95f, 0.92f, 0.08f), BtnX, By + RowH - 2.f, BtnW, 1.f);
        if (L > 0.01f)
        {
            DrawHGrad(BtnX, By + 2.f, BtnW, RowH - 5.f, It.Accent, 0.22f * L, 0.f);
            DrawFantasyStar(FVector2D(BtnX + 8.f, By + RowH * 0.5f - 1.f), 5.0f * L, FgPalette::WithAlpha(It.Accent, L));
        }
        const float Shift = 16.f + 6.f * L;
        const FLinearColor LblCol = FMath::Lerp(FgPalette::Ivory, It.Accent, L * 0.85f);
        DrawSoftVecText(It.Label, BtnX + Shift, By + 9.f, LblCol, 15, FallbackFont, 0.62f);
        DrawSoftVecText(It.Sub, BtnX + Shift, By + 31.f, FMath::Lerp(FgPalette::SoftMint, FgPalette::Ivory, L * 0.60f), 11, FallbackFont, 0.48f);
        By += RowH;
    }

    // 3. #87 (R33) Sleek Fantasy Soft Ocean DrawSoftPill: Export Bug Report & Log
    {
        const float PillY = By + 14.f;
        const float PillH = 38.f;
        bool bHover = false;
        const float L = RegisterUiItem(BtnX, PillY, BtnW, PillH, FName("ExportBugReport"), 0, bHover);
        const FLinearColor Fill(
            FMath::Lerp(0.008f, 0.024f, L),
            FMath::Lerp(0.052f, 0.132f, L),
            FMath::Lerp(0.076f, 0.156f, L),
            0.78f + 0.16f * L);
        const FLinearColor Rim = FMath::Lerp(
            FgPalette::WithAlpha(FgPalette::OpalFoam, 0.52f),
            FgPalette::WithAlpha(FgPalette::PearlGold, 0.92f),
            L);
        DrawSoftPill(BtnX, PillY, BtnW, PillH, Fill, Rim);
        if (L > 0.04f)
        {
            DrawSoftPill(BtnX + 6.f, PillY + 2.5f, BtnW - 12.f, PillH * 0.40f,
                FLinearColor(0.94f, 0.99f, 0.97f, 0.08f * L), FLinearColor::Transparent);
        }

        const FString ExportLbl = FgPalette::Loc(bThai, TEXT("Export Bug Report & Log"), TEXT("ส่งออก Log รายงานบั๊ก"));
        int32 ExpPx = bThai ? 13 : 13;
        while (ExpPx > 10 && MeasureVecText(ExportLbl, ExpPx, FallbackFont).X > (BtnW - 44.f))
            --ExpPx;
        const FVector2D Esz = MeasureVecText(ExportLbl, ExpPx, FallbackFont);
        const float StartX = BtnX + (BtnW - (Esz.X + 18.f)) * 0.5f;
        const FVector2D StarPos(StartX + 5.f, PillY + PillH * 0.5f);
        DrawSoftGlowOrb(StarPos, 9.f, FgPalette::WithAlpha(FMath::Lerp(FgPalette::OpalFoam, FgPalette::PearlGold, L), 0.48f + 0.24f * L));
        DrawFantasyStar(StarPos, 4.8f + 0.8f * L, FMath::Lerp(FgPalette::OpalFoam, FgPalette::PearlGold, L));
        DrawSoftVecText(ExportLbl, StartX + 18.f, PillY + (PillH - Esz.Y) * 0.5f - 0.5f,
            FMath::Lerp(FgPalette::SoftMint, FgPalette::PearlGold, L), ExpPx, FallbackFont, 0.60f);
    }
}

void ANurseryHUD::DrawBugReportToast(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Canvas || !Mode || Mode->GetBugReportToastTime() <= 0.f)
        return;

    const FString Msg = Mode->GetBugReportToastText();
    if (Msg.IsEmpty())
        return;

    const float W = Canvas->SizeX;
    const float Alpha = FMath::Clamp(Mode->GetBugReportToastTime() / 0.65f, 0.f, 1.f);
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();
    const float DriftY = bReducedMotion ? 0.f : (1.f - Alpha) * -6.f;

    int32 ToastPx = 13;
    while (ToastPx > 10 && MeasureVecText(Msg, ToastPx, FallbackFont).X > (W - 110.f))
        --ToastPx;
    const FVector2D Msz = MeasureVecText(Msg, ToastPx, FallbackFont);
    const float PillW = FMath::Min(W - 44.f, Msz.X + 56.f);
    const float PillH = 34.f;
    const float PillX = (W - PillW) * 0.5f;
    const float PillY = 18.f + DriftY;

    DrawSoftPill(PillX, PillY, PillW, PillH,
        FgPalette::WithAlpha(FgPalette::SeaMist, 0.90f * Alpha),
        FgPalette::WithAlpha(FgPalette::OpalFoam, 0.78f * Alpha));
    DrawSoftPill(PillX + 8.f, PillY + 2.5f, PillW - 16.f, PillH * 0.38f,
        FLinearColor(0.92f, 0.99f, 0.97f, 0.08f * Alpha), FLinearColor::Transparent);
    const FVector2D StarC(PillX + 18.f, PillY + PillH * 0.5f);
    DrawSoftGlowOrb(StarC, 9.5f, FgPalette::WithAlpha(FgPalette::PearlGold, 0.56f * Alpha));
    DrawFantasyStar(StarC, 5.0f, FgPalette::WithAlpha(FgPalette::PearlGold, 0.98f * Alpha));
    DrawSoftVecText(Msg, PillX + 32.f, PillY + (PillH - Msz.Y) * 0.5f - 0.5f,
        FgPalette::WithAlpha(FgPalette::Ivory, 0.98f * Alpha), ToastPx, FallbackFont, 0.62f);
}

void ANurseryHUD::DrawDeathModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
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
    const float Fade = bReducedMotion
        ? 1.f
        : FMath::SmoothStep(0.f, 1.f, FMath::Clamp(Mode->GetDeathElapsedSeconds() / 0.42f, 0.f, 1.f));

    const FLinearColor CoralCrimson(0.95f, 0.34f, 0.36f, 1.f);
    const FLinearColor CoralPeach(1.00f, 0.76f, 0.66f, 1.f);
    const FLinearColor PearlGold(0.99f, 0.88f, 0.58f, 1.f);
    const FLinearColor OpalFoam(0.68f, 0.97f, 0.91f, 1.f);
    const FLinearColor SoftMint(0.88f, 0.97f, 0.95f, 1.f);
    const FLinearColor TwilightVeil(0.030f, 0.008f, 0.014f, 0.72f * Fade);

    // Soft twilight ocean veil + feathered crimson 4-edge vignette (no harsh arcade boxes!)
    DrawRect(TwilightVeil, 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 118.f, CoralCrimson, 0.32f * Fade, 0.f);
    DrawVGrad(0.f, H - 118.f, W, 118.f, CoralCrimson, 0.f, 0.32f * Fade);
    DrawHGrad(0.f, 0.f, 84.f, H, CoralCrimson, 0.24f * Fade, 0.f);
    DrawHGrad(W - 84.f, 0.f, 84.f, H, CoralCrimson, 0.f, 0.24f * Fade);

    const float ModalW = FMath::Min(532.f, W - 40.f);
    const float ModalH = 442.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    // Luminous coral aura behind the crest
    DrawSoftGlowOrb(FVector2D(W * 0.5f, My + 50.f), 96.f, FgPalette::WithAlpha(CoralCrimson, 0.26f * Fade));
    DrawGlassCard(Mx, My, ModalW, ModalH, 16.f, CoralCrimson, Fade, true);

    // Delicate 4-point crest star + dramatic Title (generous vertical clearance for Thai tone marks!)
    DrawSoftGlowOrb(FVector2D(W * 0.5f, My + 23.f), 14.f, FgPalette::WithAlpha(CoralPeach, 0.45f * Fade));
    DrawFantasyStar(FVector2D(W * 0.5f, My + 23.f), 8.f, FgPalette::WithAlpha(CoralPeach, 0.96f * Fade));

    const bool bSurvival = Mode->GetDiveMode() == ENurseryDiveMode::Survival;
    const bool bTimed = Mode->GetDiveMode() == ENurseryDiveMode::Timed;
    const FString Headline = bSurvival
        ? FgPalette::Loc(bThai, TEXT("Taken by the Deep"), TEXT("ถูกกลืนกินสู่ห้วงลึก"))
        : FgPalette::Loc(bThai, TEXT("Devoured in the Reef"), TEXT("สิ้นชีพในแนวปะการัง"));
    const FVector2D Hsz = MeasureVecText(Headline, 28, FallbackFont);
    DrawSoftVecText(Headline, (W - Hsz.X) * 0.5f, My + 38.f,
        FgPalette::WithAlpha(FgPalette::TextWhite, Fade), 28, FallbackFont, 0.72f);

    const FString KillerLine = FString::Printf(TEXT("%s %s"),
        FgPalette::Loc(bThai, TEXT("Slain by"), TEXT("ถูกสังหารโดย")),
        *Mode->GetDeathKillerName(bThai));
    const FVector2D Ksz = MeasureVecText(KillerLine, 14, FallbackFont);
    DrawSoftVecText(KillerLine, (W - Ksz.X) * 0.5f, My + 78.f,
        FgPalette::WithAlpha(CoralPeach, 0.96f * Fade), 14, FallbackFont, 0.62f);

    // 3-Column Editorial Value-Over-Label Run Summary Strip
    const float StripX = Mx + 28.f;
    const float StripY = My + 112.f;
    const float StripW = ModalW - 56.f;
    const float StripH = 68.f;
    DrawSoftRoundPanel(StripX, StripY, StripW, StripH, 12.f,
        FLinearColor(0.004f, 0.018f, 0.028f, 0.68f * Fade),
        FgPalette::WithAlpha(CoralCrimson, 0.24f * Fade), 0.03f);

    const int32 DurSec = FMath::Max(0, FMath::FloorToInt(Mode->GetDeathDiveDuration()));
    const FString ColVals[3] = {
        FString::Printf(TEXT("%s %d"), FgPalette::Loc(bThai, TEXT("Stage"), TEXT("ขั้น")), Mode->GetDeathStageReached()),
        FString::FromInt(Mode->GetDeathKills()),
        FString::Printf(TEXT("%02d:%02d"), DurSec / 60, DurSec % 60)
    };
    const FString ColLabs[3] = {
        FgPalette::Loc(bThai, TEXT("GROWTH REACHED"), TEXT("ขั้นการเติบโต")),
        FgPalette::Loc(bThai, TEXT("PREY HUNTED"), TEXT("เหยื่อที่ล่าได้")),
        FgPalette::Loc(bThai, TEXT("DIVE TIME"), TEXT("เวลาที่ดำน้ำ"))
    };
    const FLinearColor ColCols[3] = { PearlGold, FgPalette::TextWhite, OpalFoam };
    const float ColW = StripW / 3.f;
    for (int32 c = 0; c < 3; ++c)
    {
        const float Cx = StripX + c * ColW;
        if (c > 0)
            DrawRect(FLinearColor(0.84f, 0.95f, 0.98f, 0.11f * Fade), Cx, StripY + 12.f, 1.f, StripH - 24.f);
        const FVector2D Vsz = MeasureVecText(ColVals[c], 18, FallbackFont);
        DrawSoftVecText(ColVals[c], Cx + (ColW - Vsz.X) * 0.5f, StripY + 11.f,
            FgPalette::WithAlpha(ColCols[c], Fade), 18, FallbackFont, 0.66f);
        const FVector2D Lsz = MeasureVecText(ColLabs[c], 10, FallbackFont);
        DrawSoftVecText(ColLabs[c], Cx + (ColW - Lsz.X) * 0.5f, StripY + 41.f,
            FgPalette::WithAlpha(SoftMint, 0.80f * Fade), 10, FallbackFont, 0.50f);
    }

    // Concise Mode Context Whisper
    const FString ModeHint = bSurvival
        ? FgPalette::Loc(bThai,
            TEXT("Survival run ended · Earned Pearls are banked automatically"),
            TEXT("จบรอบเอาชีวิตรอดแล้ว · เก็บสะสมไข่มุกเข้าคลังเรียบร้อย"))
        : (bTimed
            ? FgPalette::Loc(bThai,
                TEXT("Timed challenge interrupted · Retry for a fresh 10:00 run"),
                TEXT("ภารกิจจับเวลาหยุดชะงัก · ลองใหม่เพื่อเริ่มจับเวลา 10:00 ใหม่"))
            : FgPalette::Loc(bThai,
                TEXT("Respawning starts a fresh Stage 1 life · Or bank Pearls in Dive Report"),
                TEXT("การเกิดใหม่จะเริ่มชีวิตใหม่ที่ขั้น 1 · หรือดูสรุปผลเพื่อรับไข่มุกอัปเกรด")));
    int32 HintPx = 11;
    while (HintPx > 9 && MeasureVecText(ModeHint, HintPx, FallbackFont).X > (ModalW - 44.f))
        --HintPx;
    const FVector2D Msz = MeasureVecText(ModeHint, HintPx, FallbackFont);
    DrawSoftVecText(ModeHint, (W - Msz.X) * 0.5f, My + 192.f,
        FgPalette::WithAlpha(SoftMint, 0.88f * Fade), HintPx, FallbackFont, 0.55f);

    // Action Buttons: Primary Velvety Pearl-Gold Pill CTA + 2 Borderless Sanctuary Rows
    const float BtnX = Mx + 32.f;
    const float BtnW = ModalW - 64.f;
    float By = My + 222.f;

    const FString PrimaryLabel = (bSurvival || bTimed)
        ? FgPalette::Loc(bThai, TEXT("Retry Dive"), TEXT("เริ่มดำน้ำใหม่อีกครั้ง"))
        : FgPalette::Loc(bThai, TEXT("Respawn & Swim Again"), TEXT("เกิดใหม่และว่ายต่อ"));
    DrawHeroCtaButton(BtnX, By, BtnW, 56.f,
        PrimaryLabel,
        FgPalette::Loc(bThai, TEXT("Press [R]"), TEXT("กดปุ่ม [R]")),
        FName("RespawnDive"), 0,
        FLinearColor(0.97f, 0.85f, 0.56f, 0.96f), FLinearColor(0.70f, 0.96f, 0.90f, 0.98f),
        FallbackFont, Fade, true, bReducedMotion);
    By += 70.f;

    struct FDeathItem { FString Label; FString Sub; FName Action; FLinearColor Accent; };
    TArray<FDeathItem> Items;
    Items.Add({
        FgPalette::Loc(bThai, TEXT("VIEW DIVE REPORT & PEARLS"), TEXT("ดูสรุปผลการดำน้ำ & รับไข่มุก")),
        FgPalette::Loc(bThai, TEXT("Collect dive rewards and upgrade in Evolution Lab"), TEXT("รับไข่มุกจากการล่าและเข้าไปอัปเกรดที่ศูนย์วิวัฒนาการ")),
        FName("OpenDeathReport"), PearlGold
    });
    Items.Add({
        FgPalette::Loc(bThai, TEXT("RETURN TO SANCTUARY"), TEXT("กลับหน้าเมนูหลัก")),
        FgPalette::Loc(bThai, TEXT("Switch Fish, Ocean Biome, Difficulty, or Mutations"), TEXT("กลับไปเปลี่ยนสายพันธุ์ปลา แผนที่ ความยาก หรือกลายพันธุ์")),
        FName("ReturnHub"), OpalFoam
    });

    const float RowH = 62.f;
    for (int32 i = 0; i < Items.Num(); ++i)
    {
        const FDeathItem& It = Items[i];
        bool bHover = false;
        const float L = RegisterUiItem(BtnX, By, BtnW, RowH - 2.f, It.Action, 0, bHover);
        DrawRect(FLinearColor(0.74f, 0.90f, 1.f, 0.09f * Fade), BtnX, By + RowH - 2.f, BtnW, 1.f);
        if (L > 0.01f)
        {
            DrawHGrad(BtnX, By + 2.f, BtnW, RowH - 5.f, It.Accent, 0.26f * L * Fade, 0.f);
            DrawRect(FgPalette::WithAlpha(It.Accent, L * Fade), BtnX, By + 7.f, 3.5f, RowH - 14.f);
        }
        const float Shift = 14.f + 6.f * L;
        const FLinearColor LblCol = FMath::Lerp(FLinearColor(0.92f, 0.96f, 0.99f, 0.94f), It.Accent, L * 0.85f);
        DrawSoftVecText(It.Label, BtnX + Shift, By + 10.f, FgPalette::WithAlpha(LblCol, Fade), 15, FallbackFont, 0.65f);
        DrawSoftVecText(It.Sub, BtnX + Shift, By + 33.f,
            FgPalette::WithAlpha(FMath::Lerp(SoftMint, FgPalette::TextWhite, L * 0.55f), 0.82f * Fade), 11, FallbackFont, 0.50f);
        By += RowH;
    }
}

void ANurseryHUD::DrawOvergrowthFinaleModal(ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont)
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
    const float Fade = bReducedMotion
        ? 1.f
        : FMath::SmoothStep(0.f, 1.f, FMath::Clamp(OvergrowthFinaleElapsed / 0.45f, 0.f, 1.f));

    const FLinearColor SeaMist = FgPalette::SeaMist;
    const FLinearColor Ivory = FgPalette::Ivory;
    const FLinearColor PearlGold = FgPalette::PearlGold;
    const FLinearColor OpalFoam = FgPalette::OpalFoam;
    const FLinearColor SoftMint = FgPalette::SoftMint;

    // Celebratory luminous deep-lagoon watercolor veil + warm champagne-pearl 4-edge glow
    DrawRect(FLinearColor(0.004f, 0.026f, 0.042f, 0.76f * Fade), 0.f, 0.f, W, H);
    DrawVGrad(0.f, 0.f, W, 126.f, PearlGold, 0.22f * Fade, 0.f);
    DrawVGrad(0.f, H - 126.f, W, 126.f, OpalFoam, 0.f, 0.22f * Fade);
    DrawHGrad(0.f, 0.f, 96.f, H, OpalFoam, 0.14f * Fade, 0.f);
    DrawHGrad(W - 96.f, 0.f, 96.f, H, PearlGold, 0.f, 0.14f * Fade);

    // Gentle celebratory floating pearl fireflies around the modal (gated by !bReducedMotion)
    if (!bReducedMotion && Fade > 0.10f)
    {
        constexpr int32 SparkleCount = 16;
        for (int32 i = 0; i < SparkleCount; ++i)
        {
            const float SeedA = FMath::Fmod(i * 0.6180339f + 0.19f, 1.f);
            const float SeedB = FMath::Fmod(i * 0.3819660f + 0.31f, 1.f);
            const float YFrac = 1.04f - FMath::Fmod(SeedB + TimeSec * (0.022f + 0.018f * SeedA), 1.08f);
            const float MxPos = SeedA * W + FMath::Sin(TimeSec * 0.9f + i * 2.1f) * 20.f;
            const float MyPos = YFrac * H;
            const float Twinkle = 0.35f + 0.65f * FMath::Pow(0.5f + 0.5f * FMath::Sin(TimeSec * 1.8f + i * 2.5f), 2.f);
            const FLinearColor Col = (i % 2 == 0) ? PearlGold : OpalFoam;
            DrawSoftGlowOrb(FVector2D(MxPos, MyPos), 8.f + 7.f * SeedA, FgPalette::WithAlpha(Col, 0.26f * Twinkle * Fade));
            if (Twinkle > 0.68f)
                DrawFantasyStar(FVector2D(MxPos, MyPos), 5.0f, FgPalette::WithAlpha(Ivory, 0.72f * Twinkle * Fade));
        }
    }

    const int32 CurPrestige = Mode->GetApexPrestigeLevel();
    const int32 NextPrestige = CurPrestige + 1;
    const float ModalW = FMath::Min(620.f, W - 40.f);
    const float ModalH = CurPrestige > 0 ? 476.f : 452.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    // Radiant champagne-pearl celestial aura behind modal crown
    DrawSoftGlowOrb(FVector2D(W * 0.5f, My + 56.f), 124.f, FgPalette::WithAlpha(PearlGold, 0.24f * Fade));
    DrawGlassCard(Mx, My, ModalW, ModalH, 16.f, PearlGold, Fade, true);

    // 3-Star Celestial Leviathan Crown
    const FVector2D CrownC(W * 0.5f, My + 26.f);
    DrawSoftGlowOrb(CrownC, 18.f, FgPalette::WithAlpha(PearlGold, 0.58f * Fade));
    DrawFantasyStar(CrownC, 10.f, FgPalette::WithAlpha(PearlGold, 0.98f * Fade));
    DrawFantasyStar(CrownC + FVector2D(-22.f, 4.f), 5.5f, FgPalette::WithAlpha(OpalFoam, 0.92f * Fade));
    DrawFantasyStar(CrownC + FVector2D(22.f, 4.f), 5.5f, FgPalette::WithAlpha(OpalFoam, 0.92f * Fade));

    // Hilarious Leviathan Headline
    const FString Headline = FgPalette::Loc(bThai,
        TEXT("TOO BIG FOR THE ANDAMAN SEA!"),
        TEXT("ใหญ่คับทะเลอันดามัน!"));
    int32 HeadPx = bThai ? 28 : 26;
    while (HeadPx > 18 && MeasureVecText(Headline, HeadPx, FallbackFont).X > (ModalW - 44.f))
        --HeadPx;
    const FVector2D Hsz = MeasureVecText(Headline, HeadPx, FallbackFont);
    DrawSoftVecText(Headline, (W - Hsz.X) * 0.5f, My + 44.f,
        FgPalette::WithAlpha(PearlGold, Fade), HeadPx, FallbackFont, 0.74f);

    // Charming Subtitle
    const FString SubWhisper = FgPalette::Loc(bThai,
        TEXT("Your leviathan outgrew every coral reef and island in the bay!"),
        TEXT("สัตว์ยักษ์ของคุณโตคับอ่าวจนแนวปะการังและเกาะน้อยใหญ่ต้องหลีกทางให้!"));
    int32 SubPx = 12;
    while (SubPx > 9 && MeasureVecText(SubWhisper, SubPx, FallbackFont).X > (ModalW - 48.f))
        --SubPx;
    const FVector2D Ssz = MeasureVecText(SubWhisper, SubPx, FallbackFont);
    DrawSoftVecText(SubWhisper, (W - Ssz.X) * 0.5f, My + 84.f,
        FgPalette::WithAlpha(SoftMint, 0.94f * Fade), SubPx, FallbackFont, 0.56f);

    // 3-Column Editorial Giant Record & Pearl Bonus Strip
    const float StripX = Mx + 28.f;
    const float StripY = My + 118.f;
    const float StripW = ModalW - 56.f;
    const float StripH = 74.f;
    DrawSoftRoundPanel(StripX, StripY, StripW, StripH, 14.f,
        FLinearColor(0.004f, 0.028f, 0.044f, 0.74f * Fade),
        FgPalette::WithAlpha(PearlGold, 0.36f * Fade), 0.04f);

    const float FinaleLenM = FMath::Max(Mode->GetOvergrowthFinaleLengthMeters(), Player ? Player->GetPlayerLengthMeters() : 0.f);
    const float BestLenM = FMath::Max(Mode->GetBestKaijuLengthMeters(), FinaleLenM);
    const int32 BonusPearls = Mode->GetOvergrowthFinalePearls();

    const FString ColVals[3] = {
        bThai ? FString::Printf(TEXT("%.1f ม."), FinaleLenM) : FString::Printf(TEXT("%.1f m"), FinaleLenM),
        bThai ? FString::Printf(TEXT("%.1f ม."), BestLenM) : FString::Printf(TEXT("%.1f m"), BestLenM),
        FString::Printf(TEXT("+%d"), BonusPearls)
    };
    const FString ColLabs[3] = {
        FgPalette::Loc(bThai, TEXT("GIANT LENGTH"), TEXT("ความยาวมหึมา")),
        FgPalette::Loc(bThai, TEXT("BEST KAIJU RECORD"), TEXT("สถิติสูงสุดตลอดกาล")),
        FgPalette::Loc(bThai, TEXT("PEARL BONUS"), TEXT("โบนัสไข่มุก"))
    };
    const FLinearColor ColCols[3] = { PearlGold, OpalFoam, PearlGold };
    const float ColW = StripW / 3.f;
    for (int32 c = 0; c < 3; ++c)
    {
        const float Cx = StripX + c * ColW;
        if (c > 0)
            DrawRect(FLinearColor(0.76f, 0.95f, 0.92f, 0.14f * Fade), Cx, StripY + 12.f, 1.f, StripH - 24.f);
        const FVector2D Vsz = MeasureVecText(ColVals[c], 22, FallbackFont);
        const float ValX = Cx + (ColW - Vsz.X) * 0.5f + (c == 2 ? 7.f : 0.f);
        if (c == 2)
        {
            DrawSoftGlowOrb(FVector2D(ValX - 11.f, StripY + 23.f), 8.f, FgPalette::WithAlpha(PearlGold, 0.55f * Fade));
            DrawFantasyStar(FVector2D(ValX - 11.f, StripY + 23.f), 5.f, FgPalette::WithAlpha(PearlGold, Fade));
        }
        DrawSoftVecText(ColVals[c], ValX, StripY + 10.f,
            FgPalette::WithAlpha(ColCols[c], Fade), 22, FallbackFont, 0.66f);
        const FVector2D Lsz = MeasureVecText(ColLabs[c], 10, FallbackFont);
        DrawSoftVecText(ColLabs[c], Cx + (ColW - Lsz.X) * 0.5f, StripY + 46.f,
            FgPalette::WithAlpha(SoftMint, 0.84f * Fade), 10, FallbackFont, 0.50f);
    }

    // Secret Trophy Unlocked Pill Notice
    {
        const FString TrophyNotice = FgPalette::Loc(bThai,
            TEXT("Secret Trophy Unlocked  ·  Too Big For The Sea"),
            TEXT("ปลดล็อกถ้วยรางวัลลับแล้ว  ·  ใหญ่คับทะเลอันดามัน"));
        int32 TrPx = 12;
        while (TrPx > 9 && MeasureVecText(TrophyNotice, TrPx, FallbackFont).X > (StripW - 56.f))
            --TrPx;
        const FVector2D Tsz = MeasureVecText(TrophyNotice, TrPx, FallbackFont);
        const float PillW = FMath::Min(StripW, Tsz.X + 54.f);
        const float PillH = 30.f;
        const float PillX = (W - PillW) * 0.5f;
        const float PillY = StripY + StripH + 16.f;
        DrawSoftPill(PillX, PillY, PillW, PillH,
            FLinearColor(0.99f, 0.88f, 0.58f, 0.14f * Fade),
            FgPalette::WithAlpha(PearlGold, 0.58f * Fade));
        DrawSoftGlowOrb(FVector2D(PillX + 18.f, PillY + PillH * 0.5f), 9.f, FgPalette::WithAlpha(PearlGold, 0.58f * Fade));
        DrawFantasyStar(FVector2D(PillX + 18.f, PillY + PillH * 0.5f), 5.2f, FgPalette::WithAlpha(PearlGold, Fade));
        DrawSoftVecText(TrophyNotice, PillX + 32.f, PillY + (PillH - Tsz.Y) * 0.5f - 0.5f,
            FgPalette::WithAlpha(PearlGold, Fade), TrPx, FallbackFont, 0.60f);
    }

    // Next Prestige Preview Whisper
    const FString PrestigePreview = bThai
        ? FString::Printf(TEXT("จุติกลับขั้น 1  ·  เลื่อนสู่เกียรติยศ %d  ·  ปลุกบอสระดับ %d (เก็บไข่มุกครบ)"), NextPrestige, 1 + NextPrestige)
        : FString::Printf(TEXT("Rebirth at Stage 1  ·  Ascend to Prestige %d  ·  Tier %d Apex Bosses"), NextPrestige, 1 + NextPrestige);
    {
        int32 PvPx = 11;
        while (PvPx > 9 && MeasureVecText(PrestigePreview, PvPx, FallbackFont).X > (ModalW - 56.f))
            --PvPx;
        const FVector2D PvSz = MeasureVecText(PrestigePreview, PvPx, FallbackFont);
        DrawSoftVecText(PrestigePreview, (W - PvSz.X) * 0.5f, My + 250.f,
            FgPalette::WithAlpha(OpalFoam, 0.92f * Fade), PvPx, FallbackFont, 0.54f);
    }

    // Prominent Champagne Pearl CTA: Apex Rebirth Prestige
    const float BtnX = Mx + 32.f;
    const float BtnW = ModalW - 64.f;
    const float CtaY = My + 284.f;
    const FString RebirthTitle = FgPalette::Loc(bThai,
        TEXT("Apex Rebirth Prestige"),
        TEXT("จุติราชาทะเล (Prestige)"));
    const FString RebirthSub = bThai
        ? FString::Printf(TEXT("เลื่อนสู่เกียรติยศ %d  ·  รับความท้าทายบอสระดับ %d"), NextPrestige, 1 + NextPrestige)
        : FString::Printf(TEXT("Ascend to Prestige %d  ·  Keep Pearls, Trophies & Evolutions"), NextPrestige);
    DrawHeroCtaButton(BtnX, CtaY, BtnW, 64.f,
        RebirthTitle, RebirthSub,
        FName("ApexRebirth"), 0,
        FLinearColor(0.99f, 0.88f, 0.58f, 0.96f), FLinearColor(0.68f, 0.97f, 0.91f, 0.98f),
        FallbackFont, Fade, true, bReducedMotion);

    // Secondary Fantasy Soft-Pill Action: Return to Sanctuary
    {
        const float SecY = CtaY + 84.f;
        const float SecH = 54.f;
        bool bHover = false;
        const float L = RegisterUiItem(BtnX, SecY, BtnW, SecH, FName("ReturnHub"), 0, bHover);
        DrawSoftPill(BtnX, SecY, BtnW, SecH,
            FLinearColor(FMath::Lerp(0.006f, 0.026f, L), FMath::Lerp(0.044f, 0.125f, L), FMath::Lerp(0.068f, 0.155f, L), (0.76f + 0.18f * L) * Fade),
            FgPalette::WithAlpha(FMath::Lerp(FLinearColor(0.68f, 0.97f, 0.91f, 0.40f), OpalFoam, L), Fade));
        const FString RetLbl = FgPalette::Loc(bThai, TEXT("Return to Sanctuary"), TEXT("กลับสู่หน้าหลัก (Sanctuary)"));
        const FString RetSub = FgPalette::Loc(bThai,
            TEXT("Bank Pearls, Secret Trophy & Best Leviathan Record"),
            TEXT("เก็บไข่มุก ถ้วยรางวัลลับ และสถิติสัตว์ยักษ์เข้าคลังเรียบร้อย"));
        const FVector2D Rsz = MeasureVecText(RetLbl, 15, FallbackFont);
        const FVector2D RsubSz = MeasureVecText(RetSub, 11, FallbackFont);
        DrawSoftVecText(RetLbl, BtnX + (BtnW - Rsz.X) * 0.5f, SecY + 8.f,
            FgPalette::WithAlpha(FMath::Lerp(Ivory, OpalFoam, L), Fade), 15, FallbackFont, 0.62f);
        DrawSoftVecText(RetSub, BtnX + (BtnW - RsubSz.X) * 0.5f, SecY + 30.f,
            FgPalette::WithAlpha(SoftMint, 0.84f * Fade), 11, FallbackFont, 0.48f);
    }

    // Current Prestige badge whisper at bottom if already prestiged
    if (CurPrestige > 0)
    {
        const FString CurTag = bThai
            ? FString::Printf(TEXT("เกียรติยศปัจจุบัน: %d"), CurPrestige)
            : FString::Printf(TEXT("Current Prestige: %d"), CurPrestige);
        const FVector2D Ctsz = MeasureVecText(CurTag, 11, FallbackFont);
        DrawFantasyStar(FVector2D((W - Ctsz.X) * 0.5f - 10.f, My + ModalH - 22.f), 4.2f, FgPalette::WithAlpha(PearlGold, 0.90f * Fade));
        DrawSoftVecText(CurTag, (W - Ctsz.X) * 0.5f, My + ModalH - 29.f,
            FgPalette::WithAlpha(PearlGold, 0.90f * Fade), 11, FallbackFont, 0.54f);
    }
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
    const bool bFinaleOpen = Mode->IsOvergrowthFinaleActive() && !Mode->IsPlayerDead();
    if (bFinaleOpen)
        OvergrowthFinaleElapsed = FMath::Min(10.f, OvergrowthFinaleElapsed + Dt);
    else
        OvergrowthFinaleElapsed = 0.f;

    const bool bInMenu = Session != ENurserySessionState::Playing || Mode->IsPhotoModeActive() || Mode->IsPlayerDead() || bFinaleOpen;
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
    const bool bMusicThreatened = !Mode->IsRoundWon() && !Mode->IsPlayerDead()
        && (Mode->IsPlayerThreatened() || Mode->IsRivalContesting() || HealthFracAudio < 0.35f
            || (Player->IsClownfish() && Mode->IsNestUnderThreat()));
    NurseryAudio::UpdateUnderwaterAmbience(GetWorld(), DepthM,
        Session == ENurserySessionState::Paused || Mode->IsPhotoModeActive() || Mode->IsPlayerDead() || bFinaleOpen,
        Session == ENurserySessionState::Title,
        bMusicThreatened,
        Player->IsFrenzyActive() && !Mode->IsPlayerDead() && !bFinaleOpen,
        Player->IsCameraAboveWater(),
        Player->GetCurrentScaleRatio());

    // 1. Two-Layer AAA Chill Sanctuary Hub + Aquarium Prep + Evolution Lab + Dive Report + Reef Codex + Tabbed Settings
    if (Session == ENurserySessionState::Title)
    {
        bHudDiveInitialized = false;
        const float UiAlpha = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((ColdBootTime - 0.15f) / 0.55f, 0.f, 1.f));
        const ENurseryHubView CurHubView = Mode->GetHubView();
        const bool bSettingsOpen = Mode->IsKeybindsModalOpen();
        const bool bFullModalOpen = bSettingsOpen
            || CurHubView == ENurseryHubView::Codex
            || CurHubView == ENurseryHubView::Evolution
            || CurHubView == ENurseryHubView::DiveReport
            || CurHubView == ENurseryHubView::Trophies;

        // Skip drawing fully occluded Title Sanctuary / Loadout behind full-screen modals (huge 1080p perf win for Trophy Room & Dive Report!)
        if (!bFullModalOpen)
        {
            if (CurHubView == ENurseryHubView::Loadout)
                DrawLoadoutPrep(Player, Mode, FallbackFont, UiAlpha);
            else
                DrawTitleSanctuary(Player, Mode, FallbackFont, UiAlpha);
        }

        if (bSettingsOpen)
            DrawSettingsModal(Mode, FallbackFont);
        else if (CurHubView == ENurseryHubView::Codex)
            DrawCodexModal(Mode, FallbackFont);
        else if (CurHubView == ENurseryHubView::Evolution)
            DrawEvolutionModal(Player, Mode, FallbackFont);
        else if (CurHubView == ENurseryHubView::DiveReport)
            DrawDiveReportModal(Mode, FallbackFont);
        else if (CurHubView == ENurseryHubView::Trophies)
            DrawTrophyRoomModal(Mode, FallbackFont);

        DrawBugReportToast(Mode, FallbackFont);

        // #152 Fantasy Soft Ocean Achievement Unlocked Toast (visible even in Hub/Evolution Lab!)
        if (Mode->GetAchievementToastTime() > 0.f && !Mode->IsPlayerDead())
        {
            const float Alpha = FMath::Clamp(Mode->GetAchievementToastTime() / 0.7f, 0.f, 1.f);
            const float Tw = 352.f, Th = 64.f;
            const float Tx = Canvas->SizeX - Tw - 22.f;
            const float Ty = Canvas->SizeY - Th - 22.f;
            DrawGlassCard(Tx, Ty, Tw, Th, 11.f, FgPalette::PearlGold, Alpha, true);
            DrawSoftGlowOrb(FVector2D(Tx + 28.f, Ty + 32.f), 15.f, FgPalette::WithAlpha(FgPalette::PearlGold, 0.55f * Alpha));
            DrawFantasyStar(FVector2D(Tx + 28.f, Ty + 32.f), 10.5f, FgPalette::WithAlpha(FgPalette::PearlGold, Alpha));
            DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Trophy Unlocked  ·  +20 Pearls"), TEXT("ปลดล็อกถ้วยรางวัล  ·  +20 ไข่มุก")),
                Tx + 50.f, Ty + 8.f, FgPalette::WithAlpha(FgPalette::PearlGold, Alpha), 10, FallbackFont, 0.62f);
            DrawSoftVecText(Mode->GetAchievementToastTitle(), Tx + 50.f, Ty + 24.f,
                FgPalette::WithAlpha(FgPalette::Ivory, Alpha), 14, FallbackFont, 0.66f);
            DrawSoftVecText(Mode->GetAchievementToastDesc(), Tx + 50.f, Ty + 43.f,
                FgPalette::WithAlpha(FgPalette::SoftMint, 0.90f * Alpha), 10, FallbackFont, 0.52f);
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

    // Full-screen Gameplay Modals (Death / Overgrowth Finale / Pause): skip occluded Gameplay HUD behind the modal veil for crisp 1080p headroom!
    if (Mode->IsPlayerDead())
    {
        DrawDeathModal(Mode, FallbackFont);
        DrawBugReportToast(Mode, FallbackFont);
        ProcessMenuMouseAndRebind(PC, Player, Mode);
        ProcessGamepadUiNavigation(PC, Player, Mode);
        if (!bGamepadNavActive)
            DrawCustomCursor(!ActiveHoveredKeyId.IsEmpty(), false);
        LastMousePos = MousePos;
        return;
    }

    if (bFinaleOpen)
    {
        DrawOvergrowthFinaleModal(Player, Mode, FallbackFont);
        DrawBugReportToast(Mode, FallbackFont);
        ProcessMenuMouseAndRebind(PC, Player, Mode);
        ProcessGamepadUiNavigation(PC, Player, Mode);
        if (!bGamepadNavActive)
            DrawCustomCursor(!ActiveHoveredKeyId.IsEmpty(), false);
        LastMousePos = MousePos;
        return;
    }

    if (Session == ENurserySessionState::Paused)
    {
        DrawPauseModal(Mode, FallbackFont);
        DrawBugReportToast(Mode, FallbackFont);
        ProcessMenuMouseAndRebind(PC, Player, Mode);
        ProcessGamepadUiNavigation(PC, Player, Mode);
        if (!bGamepadNavActive)
            DrawCustomCursor(!ActiveHoveredKeyId.IsEmpty(), false);
        LastMousePos = MousePos;
        return;
    }

    // Seamless Dive Plunge Transition: gently skip gameplay clutter during first moments of camera plunge!
    if (Session == ENurserySessionState::Playing && Player->GetShowcaseBlend() > 0.65f)
    {
        LastMousePos = MousePos;
        return;
    }

    // 2. Bioluminescent Organic Contextual HUD — State Updates + Feathered Danger Vignette + Adaptive Top Veil
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const FLinearColor SeaMist(0.006f, 0.048f, 0.072f, 1.f);
    const FLinearColor Ivory(0.99f, 0.98f, 0.94f, 1.f);
    const FLinearColor PearlGold(0.99f, 0.88f, 0.58f, 1.f);
    const FLinearColor OpalFoam(0.68f, 0.97f, 0.91f, 1.f);
    const FLinearColor SoftMint(0.88f, 0.97f, 0.95f, 1.f);
    const FLinearColor CoralPeach(1.00f, 0.76f, 0.66f, 1.f);
    const FLinearColor Navy(0.002f, 0.010f, 0.022f, 1.f);
    const bool bReducedMotion = Mode->IsReducedMotionEnabled();
    const bool bHelpOpen = Mode->IsHelpVisible();
    const float HealthFrac = Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth());
    const bool bLowHealth = HealthFrac < 0.35f && !Mode->IsRoundWon() && !Mode->IsPlayerDead();
    const bool bPredatorAlert = !Mode->IsRoundWon() && !Mode->IsPlayerDead()
        && (Mode->IsPlayerThreatened() || Mode->IsRivalContesting() || (Player->IsClownfish() && Mode->IsNestUnderThreat()));
    const float HurtAlpha = Player->GetOuchTime() > 0.f
        ? FMath::Clamp(Player->GetOuchTime() / 0.48f, 0.f, 1.f) * (bReducedMotion ? 0.22f : 0.48f)
        : 0.f;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const float PulseWave = bReducedMotion ? 0.55f : (0.5f + 0.5f * FMath::Sin(TimeSec * (bLowHealth ? 5.2f : 3.4f)));
    const float DangerAlpha = bLowHealth ? (0.14f + 0.16f * PulseWave)
        : (bPredatorAlert ? (0.06f + 0.10f * PulseWave) : 0.f);
    const float EdgeAlpha = FMath::Max(HurtAlpha, DangerAlpha);
    if (EdgeAlpha > 0.01f)
    {
        const FLinearColor EdgeCol = (bLowHealth || HurtAlpha > 0.01f)
            ? FLinearColor(0.86f, 0.08f, 0.12f, 1.f)
            : FLinearColor(0.96f, 0.46f, 0.10f, 1.f);
        const float Band = (bLowHealth || HurtAlpha > 0.01f) ? 74.f : 48.f;
        DrawVGrad(0.f, 0.f, W, Band, EdgeCol, EdgeAlpha, 0.f);
        DrawVGrad(0.f, H - Band, W, Band, EdgeCol, 0.f, EdgeAlpha);
        DrawHGrad(0.f, 0.f, Band, H, EdgeCol, EdgeAlpha * 0.85f, 0.f);
        DrawHGrad(W - Band, 0.f, Band, H, EdgeCol, 0.f, EdgeAlpha * 0.85f);
    }
    if (bLowHealth && Session == ENurserySessionState::Playing)
    {
        NurseryAudio::PlayDangerPulse(GetWorld());
    }

    const int32 Stage = Player->GetStage();
    const bool bOvergrowth = Player->IsOvergrowthActive();
    const EPlayerSpecies PlayerSpecies = Player->GetPlayerSpecies();
    const ENurserySpecies SpecKind = Player->IsClownfish() ? ENurserySpecies::Clownfish
        : (Player->IsMoray() ? ENurserySpecies::Moray : ENurserySpecies::CoralHind);
    const float BaseCm = Player->IsMoray() ? 150.f : NurseryRules::GetProfile(SpecKind).BodyLengthCm;
    const float SizeCm = BaseCm * (Player->GetCurrentScale() / NurseryRules::StageScale(1, PlayerSpecies));
    const FString CurSizeTag = bOvergrowth
        ? (bThai ? FString::Printf(TEXT("%.1f ม."), Player->GetPlayerLengthMeters()) : FString::Printf(TEXT("%.1f m"), Player->GetPlayerLengthMeters()))
        : FString::Printf(TEXT("%.0f cm"), SizeCm);

    // Helper: aggregate Dive Contract progress so Top-Right reveals cleanly whenever any contract advances
    int32 CurContractSum = 0;
    for (const FDiveContract& C : Mode->GetActiveContracts())
        CurContractSum += C.Progress + (C.bCompleted ? 100 : 0);

    // Initialize or reset contextual auto-fade timers cleanly at dive start (or after restart/respawn!)
    const float ModeDiveSec = Mode->GetDiveElapsedSeconds();
    const bool bDiveReset = !bHudDiveInitialized || (ModeDiveSec + 0.5f < PrevModeDiveElapsed);
    PrevModeDiveElapsed = ModeDiveSec;
    if (bDiveReset)
    {
        bHudDiveInitialized = true;
        HudDiveElapsed = ModeDiveSec;
        LastDigestedSnapshot = Player->GetDigested();
        LastStageSnapshot = Stage;
        LastBiomassSnapshot = Player->GetBiomassScore();
        LastContractProgressSum = CurContractSum;
        LastWhisperMap = Mode->GetActiveMap();
        bLastNightState = Mode->IsNightDiveActive();
        LastObjectiveSnapshot = Mode->GetObjectiveText(Player);

        const bool bAlreadySettled = ModeDiveSec >= 12.f;
        StaminaFullHoldTime = 1.6f;
        StaminaAlpha = 0.f;
        HealthAlpha = HealthFrac < 0.99f ? 1.0f : 0.28f;
        StomachAlpha = Player->GetGut() > 0.01f ? 1.0f : 0.26f;
        AbilityAlpha = 0.56f;
        ExpRevealTimer = 0.f;
        ExpAlpha = 0.f;
        TopRightRevealTimer = 0.f;
        TopRightRevealAlpha = 0.f;

        if (bAlreadySettled)
        {
            ZoneWhisperTimer = 0.f;
            ZoneWhisperAlpha = 0.f;
            ObjectiveIdleTimer = 8.f;
            ObjectiveAlpha = 0.55f;
        }
        else
        {
            // Airy 2.8s Dive-Entry Zone Whisper (clean Title Case time-of-day, zero bonus noise)
            ZoneWhisperTimer = 2.8f;
            ZoneWhisperAlpha = 0.f;
            ZoneWhisperPrimary = ANurseryPreviewMode::GetMapDisplayName(Mode->GetActiveMap(), bThai);
            const FString ConciseTod = Mode->IsNightDiveActive()
                ? FgPalette::Loc(bThai, TEXT("Biolum Night"), TEXT("กลางคืนเรืองแสง"))
                : (Mode->GetDuskFactor() >= 0.45f
                    ? FgPalette::Loc(bThai, TEXT("Golden Dusk"), TEXT("ยามเย็นสีทอง"))
                    : FgPalette::Loc(bThai, TEXT("Sunlit Day"), TEXT("กลางวันแดดใส")));
            ZoneWhisperSecondary = FString::Printf(TEXT("%s  ·  %.1fm  ·  %s"),
                *ConciseTod, DepthM, *CurSizeTag);
            ObjectiveIdleTimer = 0.f;
            ObjectiveAlpha = 1.0f;
        }
    }
    else if (Session == ENurserySessionState::Playing && !Mode->IsPlayerDead() && !bFinaleOpen)
    {
        HudDiveElapsed = FMath::Max(HudDiveElapsed + Dt, ModeDiveSec);

        // Trigger Growth EXP hairline reveal (3.2s) on digestion or Stage evolution!
        const float CurDigested = Player->GetDigested();
        if (CurDigested > LastDigestedSnapshot + 0.0005f || Stage != LastStageSnapshot)
        {
            ExpRevealTimer = 3.2f;
            LastDigestedSnapshot = CurDigested;
            if (Stage > LastStageSnapshot)
            {
                ZoneWhisperTimer = 2.8f;
                ZoneWhisperPrimary = bOvergrowth
                    ? (bThai ? FString::Printf(TEXT("โตไร้ขีดจำกัด ขั้นที่ %d"), Stage) : FString::Printf(TEXT("Overgrowth Stage %d"), Stage))
                    : (bThai ? FString::Printf(TEXT("วิวัฒนาการสู่ขั้นที่ %d"), Stage) : FString::Printf(TEXT("Stage %d Evolved"), Stage));
                ZoneWhisperSecondary = FString::Printf(TEXT("%s  ·  %s"),
                    *ANurseryPreviewMode::GetMapDisplayName(Mode->GetActiveMap(), bThai), *CurSizeTag);
            }
            LastStageSnapshot = Stage;
        }
        else if (CurDigested < LastDigestedSnapshot - 0.05f)
        {
            LastDigestedSnapshot = CurDigested;
        }

        // Trigger Zone Whisper (2.8s) on biome change or Day<->Night transition
        const bool bCurNight = Mode->IsNightDiveActive();
        if (Mode->GetActiveMap() != LastWhisperMap || bCurNight != bLastNightState)
        {
            LastWhisperMap = Mode->GetActiveMap();
            bLastNightState = bCurNight;
            ZoneWhisperTimer = 2.8f;
            ZoneWhisperPrimary = bCurNight
                ? FgPalette::Loc(bThai, TEXT("Bioluminescent Night"), TEXT("ค่ำคืนเรืองแสง"))
                : ANurseryPreviewMode::GetMapDisplayName(Mode->GetActiveMap(), bThai);
            ZoneWhisperSecondary = FString::Printf(TEXT("%s  ·  %.1fm  ·  %s"),
                bCurNight ? *ANurseryPreviewMode::GetMapDisplayName(Mode->GetActiveMap(), bThai) : *Mode->GetTimeOfDayLabel(bThai),
                DepthM, *CurSizeTag);
        }

        // Trigger Top-Right Biomass / Contracts brief reveal (3.0s) when biomass grows or any contract progresses
        const int32 CurBiomass = Player->GetBiomassScore();
        if (CurBiomass > LastBiomassSnapshot || CurContractSum > LastContractProgressSum)
        {
            TopRightRevealTimer = 3.0f;
            LastBiomassSnapshot = CurBiomass;
            LastContractProgressSum = CurContractSum;
        }
        else if (CurBiomass < LastBiomassSnapshot)
        {
            LastBiomassSnapshot = CurBiomass;
        }

        if (ExpRevealTimer > 0.f)
            ExpRevealTimer = FMath::Max(0.f, ExpRevealTimer - Dt);
        if (ZoneWhisperTimer > 0.f)
            ZoneWhisperTimer = FMath::Max(0.f, ZoneWhisperTimer - Dt);
        if (TopRightRevealTimer > 0.f)
            TopRightRevealTimer = FMath::Max(0.f, TopRightRevealTimer - Dt);
    }

    const float TargetExpA = (ExpRevealTimer > 0.f || bHelpOpen || bOvergrowth)
        ? (ExpRevealTimer > 0.f ? FMath::Clamp(ExpRevealTimer / 0.55f, 0.f, 1.f) : (bHelpOpen ? 1.f : 0.86f))
        : 0.f;
    ExpAlpha = FMath::FInterpTo(ExpAlpha, TargetExpA, Dt, TargetExpA > ExpAlpha ? 12.f : 4.f);

    const float TargetWhisperA = (ZoneWhisperTimer > 0.f && !Mode->IsPlayerDead() && !bFinaleOpen)
        ? FMath::Clamp(ZoneWhisperTimer / 0.65f, 0.f, 1.f)
        : 0.f;
    ZoneWhisperAlpha = FMath::FInterpTo(ZoneWhisperAlpha, TargetWhisperA, Dt, TargetWhisperA > ZoneWhisperAlpha ? 9.f : 4.f);

    const float TargetTopRightA = (TopRightRevealTimer > 0.f || bHelpOpen)
        ? (TopRightRevealTimer > 0.f ? FMath::Clamp(TopRightRevealTimer / 0.60f, 0.f, 1.f) : 1.f)
        : 0.f;
    TopRightRevealAlpha = FMath::FInterpTo(TopRightRevealAlpha, TargetTopRightA, Dt, TargetTopRightA > TopRightRevealAlpha ? 11.f : 3.5f);

    const bool bTimedOrSurv = Mode->GetDiveMode() == ENurseryDiveMode::Timed || Mode->GetDiveMode() == ENurseryDiveMode::Survival;
    const float TopScrimWeight = FMath::Clamp(FMath::Max(ZoneWhisperAlpha, bTimedOrSurv ? 0.72f : TopRightRevealAlpha), 0.22f, 1.f);
    DrawVGrad(0.f, 0.f, W, 86.f, SeaMist, 0.36f * TopScrimWeight, 0.f);

    const FString BiteKey = Mode->GetKeybindLabel(ENurseryKeyAction::Bite);
    const FString SwallowKey = Mode->GetKeybindLabel(ENurseryKeyAction::Swallow);
    const FString AbilKey = Mode->GetKeybindLabel(ENurseryKeyAction::Ability);
    const FString InteractKey = Mode->GetKeybindLabel(ENurseryKeyAction::Interact);
    const FString PauseKey = Mode->GetKeybindLabel(ENurseryKeyAction::Pause);
    const FString HelpKey = Mode->GetKeybindLabel(ENurseryKeyAction::Help);

    // 3A. AIRY CONTEXTUAL ZONE / GROWTH WHISPER (Replaces permanent Top-Center Telemetry Strip — 80%+ open water!)
    FString TmpBossN, TmpBossT;
    int32 TmpBossHp = 0, TmpBossMax = 1;
    bool bTmpBossEnr = false;
    EApexBossId TmpBossId = EApexBossId::None;
    const bool bBossBarVisible = Session == ENurserySessionState::Playing && !Mode->IsPlayerDead()
        && Mode->HasActiveBossNearby(Player, TmpBossN, TmpBossT, TmpBossHp, TmpBossMax, bTmpBossEnr, TmpBossId);
    if (ZoneWhisperAlpha > 0.02f && !bBossBarVisible && !Mode->IsPlayerDead() && !Mode->IsRoundWon() && !Mode->IsRoundLost())
    {
        const FVector2D Psz = MeasureVecText(ZoneWhisperPrimary, 17, FallbackFont);
        const FVector2D Ssz = MeasureVecText(ZoneWhisperSecondary, 11, FallbackFont);
        const float VeilW = FMath::Clamp(FMath::Max(Psz.X + 86.f, Ssz.X + 76.f), 260.f, W - 560.f);
        const float Sx = (W - VeilW) * 0.5f;
        const float Sy = 14.f + (1.f - ZoneWhisperAlpha) * -5.f;

        // Band-free feathered watercolor veil fading smoothly to 0 at both edges (ZERO sharp box!)
        DrawHGrad(Sx, Sy, VeilW * 0.5f, 44.f, SeaMist, 0.f, 0.58f * ZoneWhisperAlpha);
        DrawHGrad(Sx + VeilW * 0.5f, Sy, VeilW * 0.5f, 44.f, SeaMist, 0.58f * ZoneWhisperAlpha, 0.f);
        DrawHGrad(Sx + 26.f, Sy + 43.f, (VeilW - 52.f) * 0.5f, 1.f, OpalFoam, 0.f, 0.42f * ZoneWhisperAlpha);
        DrawHGrad(Sx + VeilW * 0.5f, Sy + 43.f, (VeilW - 52.f) * 0.5f, 1.f, OpalFoam, 0.42f * ZoneWhisperAlpha, 0.f);

        const float MidX = W * 0.5f;
        DrawFantasyStar(FVector2D(MidX - Psz.X * 0.5f - 15.f, Sy + 14.f), 4.5f, FgPalette::WithAlpha(PearlGold, 0.88f * ZoneWhisperAlpha));
        DrawFantasyStar(FVector2D(MidX + Psz.X * 0.5f + 15.f, Sy + 14.f), 4.5f, FgPalette::WithAlpha(PearlGold, 0.88f * ZoneWhisperAlpha));
        DrawSoftVecText(ZoneWhisperPrimary, MidX - Psz.X * 0.5f, Sy + 3.f,
            FgPalette::WithAlpha(Ivory, 0.96f * ZoneWhisperAlpha), 17, FallbackFont, 0.62f);
        DrawSoftVecText(ZoneWhisperSecondary, MidX - Ssz.X * 0.5f, Sy + 25.f,
            FgPalette::WithAlpha(SoftMint, 0.88f * ZoneWhisperAlpha), 11, FallbackFont, 0.52f);
    }

    // 3A-2. AIRY BREACH WHISPER (1.8s — pure feathery sea-mist + celestial stars, ZERO clutter!)
    const float BreachTimer = Player->GetBreachBannerTimer();
    const float BreachPeakM = Player->GetLastBreachPeakMeters();
    const bool bBreachWhisperVisible = Session == ENurserySessionState::Playing
        && !Mode->IsPlayerDead() && !bFinaleOpen
        && BreachTimer > 0.f && BreachPeakM >= 1.5f;
    if (bBreachWhisperVisible)
    {
        const float FadeOut = FMath::Clamp(BreachTimer / 0.45f, 0.f, 1.f);
        const float FadeIn = BreachTimer > 1.85f ? FMath::Clamp((2.15f - BreachTimer) / 0.25f, 0.35f, 1.f) : 1.f;
        const float BreachAlpha = FMath::Clamp(FadeIn * FadeOut, 0.f, 1.f);
        if (BreachAlpha > 0.02f)
        {
            const int32 Chain = Player->GetPorpoiseChain();
            FString BreachText;
            if (Chain >= 2)
            {
                BreachText = bThai
                    ? FString::Printf(TEXT("กระโดดพ้นน้ำ %.1f ม.  ·  พุ่งดำน้ำ x%d"), BreachPeakM, Chain)
                    : FString::Printf(TEXT("%.1fm BREACH  ·  PORPOISE x%d"), BreachPeakM, Chain);
            }
            else if (Chain == 1 && Player->GetSpearBoostRemaining() > 0.f)
            {
                BreachText = bThai
                    ? FString::Printf(TEXT("กระโดดพ้นน้ำ %.1f ม.  ·  พุ่งปักหัว"), BreachPeakM)
                    : FString::Printf(TEXT("%.1fm BREACH  ·  SPEAR DIVE"), BreachPeakM);
            }
            else
            {
                BreachText = bThai
                    ? FString::Printf(TEXT("กระโดดพ้นน้ำ %.1f ม."), BreachPeakM)
                    : FString::Printf(TEXT("%.1fm BREACH"), BreachPeakM);
            }

            int32 BrPx = bThai ? 17 : 16;
            while (BrPx > 12 && MeasureVecText(BreachText, BrPx, FallbackFont).X > (W - 340.f))
                --BrPx;
            const FVector2D Bsz = MeasureVecText(BreachText, BrPx, FallbackFont);
            const float VeilW = FMath::Clamp(Bsz.X + 96.f, 220.f, W - 260.f);
            const float Sx = (W - VeilW) * 0.5f;
            const float DriftY = bReducedMotion ? 0.f : ((1.f - BreachAlpha) * -6.f);
            const float BaseBreachY = bBossBarVisible ? 108.f : (ZoneWhisperAlpha > 0.05f ? 68.f : 22.f);
            const float Sy = BaseBreachY + DriftY;
            const FLinearColor AccentCol = Chain >= 2 ? PearlGold : OpalFoam;

            // Band-free feathered watercolor veil fading invisibly at both edges
            DrawHGrad(Sx, Sy, VeilW * 0.5f, 34.f, SeaMist, 0.f, 0.50f * BreachAlpha);
            DrawHGrad(Sx + VeilW * 0.5f, Sy, VeilW * 0.5f, 34.f, SeaMist, 0.50f * BreachAlpha, 0.f);
            DrawHGrad(Sx + 28.f, Sy + 33.f, (VeilW - 56.f) * 0.5f, 1.1f, AccentCol, 0.f, 0.58f * BreachAlpha);
            DrawHGrad(Sx + VeilW * 0.5f, Sy + 33.f, (VeilW - 56.f) * 0.5f, 1.1f, AccentCol, 0.58f * BreachAlpha, 0.f);

            const float MidX = W * 0.5f;
            const FVector2D LeftStar(MidX - Bsz.X * 0.5f - 16.f, Sy + 16.f);
            const FVector2D RightStar(MidX + Bsz.X * 0.5f + 16.f, Sy + 16.f);
            DrawSoftGlowOrb(LeftStar, 10.f, FgPalette::WithAlpha(AccentCol, 0.50f * BreachAlpha));
            DrawFantasyStar(LeftStar, 5.4f, FgPalette::WithAlpha(AccentCol, 0.98f * BreachAlpha));
            DrawFantasyStar(RightStar, 4.4f, FgPalette::WithAlpha(AccentCol, 0.86f * BreachAlpha));
            DrawSoftVecText(BreachText, MidX - Bsz.X * 0.5f, Sy + (32.f - Bsz.Y) * 0.5f,
                FgPalette::WithAlpha(Chain >= 2 ? PearlGold : Ivory, 0.98f * BreachAlpha), BrPx, FallbackFont, 0.64f);
        }
    }

    // 3B. TOP-LEFT BORDERLESS AUTO-DIMMING OBJECTIVE RAIL & 12s CONTROLS WHISPER
    {
        const float RailX = 24.f;
        const float RailMaxW = 304.f;
        float Ry = 16.f;

        // Contextual Environmental / Buff / Threat Pill (appears ONLY when active!)
        FString CtxLabel;
        FLinearColor CtxCol = OpalFoam;
        if (Player->IsInCreviceAmbush() && !Mode->IsRoundWon())
        {
            CtxLabel = FgPalette::Loc(bThai, TEXT("Crevice Ambush · +35% Dmg · 2× Stam"), TEXT("ซุ่มซอกหิน · กัด +35% · ฟื้นสตามินา 2×"));
            CtxCol = FgPalette::MorayEmerald;
        }
        else if (Player->IsInWhaleSlipstream())
        {
            CtxLabel = FgPalette::Loc(bThai, TEXT("Whale Slipstream · +28% Spd · Safe"), TEXT("กระแสน้ำฉลามวาฬ · ไว +28% · ปลอดภัย"));
            CtxCol = OpalFoam;
        }
        else if (Mode->IsWhaleSharkOverhead(Player))
        {
            CtxLabel = FgPalette::Loc(bThai, TEXT("Whale Shark Gliding Overhead"), TEXT("ฉลามวาฬยักษ์ว่ายผ่านด้านบน"));
            CtxCol = OpalFoam;
        }
        else if (Player->IsClownfish() && !Mode->IsRoundWon())
        {
            if (Mode->IsNestUnderThreat())
            {
                CtxLabel = FgPalette::Loc(bThai, TEXT("! Nest Under Threat — Return"), TEXT("! รังกำลังถูกคุกคาม — รีบกลับรัง"));
                CtxCol = FgPalette::HealthRed;
            }
            else if (Mode->GetNestState() == ENestState::Eggs)
            {
                CtxLabel = FString::Printf(TEXT("%s: %.1fs"), FgPalette::Loc(bThai, TEXT("Eggs Hatching"), TEXT("ไข่กำลังฟัก")), Mode->GetEggTimeRemaining());
                CtxCol = PearlGold;
            }
            else if (Mode->GetNestState() == ENestState::Fry)
            {
                CtxLabel = FString::Printf(TEXT("%s %d/3 · %s %d/3 ([%s])"),
                    FgPalette::Loc(bThai, TEXT("Fry Fed"), TEXT("ป้อนลูกปลา")), Mode->GetBroodFed(),
                    FgPalette::Loc(bThai, TEXT("Food"), TEXT("อาหาร")), Mode->GetProvisions(), *InteractKey);
                CtxCol = OpalFoam;
            }
            else if (Mode->IsPlayerInShelter(Player->GetActorLocation()))
            {
                CtxLabel = FgPalette::Loc(bThai, TEXT("Safe in Anemone Shelter"), TEXT("ปลอดภัยในที่หลบภัย"));
                CtxCol = FgPalette::FoodGreen;
            }
        }

        const FString ObjText = Mode->GetObjectiveText(Player);
        if (ObjText != LastObjectiveSnapshot || !CtxLabel.IsEmpty() || bHelpOpen)
        {
            LastObjectiveSnapshot = ObjText;
            ObjectiveIdleTimer = 0.f;
            ObjectiveAlpha = FMath::FInterpTo(ObjectiveAlpha, 1.0f, Dt, 10.f);
        }
        else
        {
            ObjectiveIdleTimer += Dt;
            const float TargetObjA = ObjectiveIdleTimer >= 6.0f ? 0.55f : 1.0f;
            ObjectiveAlpha = FMath::FInterpTo(ObjectiveAlpha, TargetObjA, Dt, 2.2f);
        }

        int32 ObjPx = 12;
        while (ObjPx > 9 && MeasureVecText(ObjText, ObjPx, FallbackFont).X > (RailMaxW - 22.f))
            --ObjPx;

        // Airy borderless wash + tapered vertical PearlGold moonlight filament (zero heavy box!)
        DrawHGrad(RailX, Ry, RailMaxW, 34.f, SeaMist, 0.34f * ObjectiveAlpha, 0.f);
        DrawVGrad(RailX, Ry + 3.f, 2.5f, 14.f, PearlGold, 0.f, 0.92f * ObjectiveAlpha);
        DrawVGrad(RailX, Ry + 17.f, 2.5f, 14.f, PearlGold, 0.92f * ObjectiveAlpha, 0.f);
        DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Objective"), TEXT("เป้าหมาย")),
            RailX + 12.f, Ry + 1.f, FgPalette::WithAlpha(PearlGold, 0.90f * ObjectiveAlpha), 9, FallbackFont, 0.58f);
        DrawSoftVecText(ObjText, RailX + 12.f, Ry + 14.f, FgPalette::WithAlpha(Ivory, 0.96f * ObjectiveAlpha), ObjPx, FallbackFont, 0.62f);
        Ry += 40.f;

        if (!CtxLabel.IsEmpty())
        {
            int32 CtxPx = 11;
            while (CtxPx > 9 && MeasureVecText(CtxLabel, CtxPx, FallbackFont).X > (RailMaxW - 26.f))
                --CtxPx;
            const FVector2D Csz = MeasureVecText(CtxLabel, CtxPx, FallbackFont);
            const float PillW = FMath::Min(RailMaxW, Csz.X + 26.f);
            DrawSoftPill(RailX, Ry, PillW, 24.f,
                FgPalette::WithAlpha(SeaMist, 0.78f), FgPalette::WithAlpha(CtxCol, 0.62f));
            DrawSoftVecText(CtxLabel, RailX + 13.f, Ry + 4.f, CtxCol, CtxPx, FallbackFont, 0.58f);
            Ry += 30.f;
        }

        // Controls whisper visible ONLY for first 12.0s of dive (fading smoothly 10.5s..12.0s) or while [H] Help is open!
        const float ControlsWhisperAlpha = bHelpOpen
            ? 1.0f
            : FMath::Clamp((12.0f - HudDiveElapsed) / 1.5f, 0.f, 1.f);
        if (ControlsWhisperAlpha > 0.02f && !bHelpOpen)
        {
            const FString HintWhisper = FString::Printf(TEXT("[%s] %s  ·  [%s] %s  ·  [%s] %s"),
                *PauseKey, FgPalette::Loc(bThai, TEXT("Menu"), TEXT("เมนู")),
                *HelpKey, FgPalette::Loc(bThai, TEXT("Keys"), TEXT("ปุ่ม")),
                *Mode->GetKeybindLabel(ENurseryKeyAction::PhotoMode), FgPalette::Loc(bThai, TEXT("Photo"), TEXT("ถ่ายภาพ")));
            DrawSoftVecText(HintWhisper, RailX + 2.f, Ry + 2.f,
                FgPalette::WithAlpha(SoftMint, 0.78f * ControlsWhisperAlpha), 10, FallbackFont, 0.56f);
        }
    }

    // 4. MODE-AWARE TOP-RIGHT CLUSTER (Crisp Timer/Score in Timed & Survival; quiet contextual reveal in FreeSwim & Nursery!)
    {
        struct FHudStat { FString Val; FString Lab; FLinearColor Col; float StatAlpha; bool bPearl; };
        TArray<FHudStat> Stats;
        if (Mode->GetDiveMode() == ENurseryDiveMode::Timed)
        {
            const int32 TotalSec = FMath::CeilToInt(FMath::Max(0.f, Mode->GetTimedRemaining()));
            Stats.Add({ FString::Printf(TEXT("%02d:%02d"), TotalSec / 60, TotalSec % 60),
                FgPalette::Loc(bThai, TEXT("TIME"), TEXT("เวลา")),
                TotalSec <= 60 ? FgPalette::HealthRed : PearlGold, 1.0f, false });
            Stats.Add({ FString::FromInt(Mode->GetTimedScore(Player)),
                FgPalette::Loc(bThai, TEXT("SCORE"), TEXT("คะแนน")), Ivory, 1.0f, false });
        }
        else if (Mode->GetDiveMode() == ENurseryDiveMode::Survival)
        {
            const int32 CurSec = FMath::FloorToInt(Mode->GetSurvivalElapsed());
            Stats.Add({ FString::Printf(TEXT("%02d:%02d"), CurSec / 60, CurSec % 60),
                FgPalette::Loc(bThai, TEXT("SURVIVAL"), TEXT("เอาตัวรอด")), CoralPeach, 1.0f, false });
        }
        // In FreeSwim & Nursery (and calm Timed), reveal Biomass only briefly on gain or while Help open!
        if (TopRightRevealAlpha > 0.02f)
        {
            Stats.Add({ FString::FromInt(Player->GetBiomassScore()),
                FgPalette::Loc(bThai, TEXT("BIOMASS"), TEXT("มวลชีวภาพ")), PearlGold, TopRightRevealAlpha, true });
        }
        if (Mode->IsPerfVisible())
        {
            const float FrameMs = FMath::Max(0.1f, Mode->GetSmoothedFrameMs());
            Stats.Add({ FString::Printf(TEXT("%.0f"), 1000.f / FrameMs), TEXT("FPS"), OpalFoam, 1.0f, false });
        }

        float Rx = W - 24.f;
        const float Ty = 14.f;
        for (int32 i = Stats.Num() - 1; i >= 0; --i)
        {
            const FHudStat& S = Stats[i];
            const FVector2D Vsz = MeasureVecText(S.Val, 20, FallbackFont);
            const FVector2D Lsz = MeasureVecText(S.Lab, 9, FallbackFont);
            const float IconW = S.bPearl ? 16.f : 0.f;
            const float Bw = FMath::Max(Vsz.X + IconW, Lsz.X);
            DrawVecText(S.Val, Rx - Vsz.X, Ty, FgPalette::WithAlpha(S.Col, S.StatAlpha), 20, FallbackFont, true);
            DrawSoftVecText(S.Lab, Rx - Lsz.X, Ty + Vsz.Y, FgPalette::WithAlpha(SoftMint, 0.86f * S.StatAlpha), 9, FallbackFont, 0.56f);
            if (S.bPearl)
            {
                DrawSoftGlowOrb(FVector2D(Rx - Vsz.X - 9.f, Ty + Vsz.Y * 0.5f + 1.f), 8.f,
                    FgPalette::WithAlpha(PearlGold, 0.52f * S.StatAlpha));
                DrawFantasyStar(FVector2D(Rx - Vsz.X - 9.f, Ty + Vsz.Y * 0.5f + 1.f), 5.f,
                    FgPalette::WithAlpha(PearlGold, 0.96f * S.StatAlpha));
            }
            Rx -= (Bw + 18.f);
            if (i > 0)
            {
                const float DivA = FMath::Min(S.StatAlpha, Stats[i - 1].StatAlpha);
                DrawRect(FLinearColor(0.84f, 0.96f, 0.94f, 0.16f * DivA), Rx + 9.f, Ty + 4.f, 1.f, 28.f);
            }
        }

        // Subtle Apex Prestige Star Badge top-right when Prestige >= 1
        if (Mode->GetApexPrestigeLevel() > 0 && !Mode->IsPlayerDead() && !bFinaleOpen)
        {
            const float PrestigeAlpha = FMath::Lerp(0.74f, 0.96f, FMath::Max(TopRightRevealAlpha, bOvergrowth ? 1.f : 0.f));
            DrawPrestigeStarBadge(Rx, Ty + 4.f, Mode->GetApexPrestigeLevel(), bThai, FallbackFont, PrestigeAlpha);
        }

        // #134 Contextual Organic Dive Contracts Rail (hidden during calm exploration; glides in for 3s on progress or Help!)
        const TArray<FDiveContract>& Contracts = Mode->GetActiveContracts();
        if (Contracts.Num() > 0 && Session == ENurserySessionState::Playing && TopRightRevealAlpha > 0.02f && !Mode->IsPlayerDead() && !bFinaleOpen)
        {
            const float Cw = 272.f;
            const float Cx = W - Cw - 24.f + (1.f - TopRightRevealAlpha) * 14.f;
            float Cy = (Stats.Num() > 0 || Mode->GetApexPrestigeLevel() > 0) ? 64.f : 18.f;
            const FString ConHead = FgPalette::Loc(bThai, TEXT("Dive Contracts"), TEXT("ภารกิจรอบนี้"));
            const FVector2D Chsz = MeasureVecText(ConHead, 10, FallbackFont);
            DrawFantasyStar(FVector2D(Cx + Cw - 8.f, Cy + 6.f), 4.5f, FgPalette::WithAlpha(PearlGold, 0.92f * TopRightRevealAlpha));
            DrawSoftVecText(ConHead, Cx + Cw - Chsz.X - 18.f, Cy, FgPalette::WithAlpha(PearlGold, 0.95f * TopRightRevealAlpha), 10, FallbackFont, 0.58f);
            Cy += 18.f;

            for (const FDiveContract& C : Contracts)
            {
                const FLinearColor Acc = C.bCompleted ? FgPalette::MorayEmerald : OpalFoam;
                DrawSoftPill(Cx, Cy, Cw, 26.f,
                    C.bCompleted ? FLinearColor(0.02f, 0.14f, 0.10f, 0.78f * TopRightRevealAlpha) : FgPalette::WithAlpha(SeaMist, 0.76f * TopRightRevealAlpha),
                    FgPalette::WithAlpha(Acc, (C.bCompleted ? 0.65f : 0.30f) * TopRightRevealAlpha));

                DrawFantasyStar(FVector2D(Cx + 14.f, Cy + 13.f), C.bCompleted ? 5.f : 4.f,
                    FgPalette::WithAlpha(C.bCompleted ? PearlGold : Acc, 0.92f * TopRightRevealAlpha));

                const FString Desc = ANurseryPreviewMode::GetContractDescription(C, bThai);
                const FString Prog = C.bCompleted
                    ? FString::Printf(TEXT("+%d"), C.RewardPearls)
                    : FString::Printf(TEXT("%d/%d"), C.Progress, C.Target);
                const FVector2D Psz = MeasureVecText(Prog, 11, FallbackFont);
                int32 DescPx = 11;
                const float MaxDescW = Cw - Psz.X - 42.f;
                while (DescPx > 9 && MeasureVecText(Desc, DescPx, FallbackFont).X > MaxDescW)
                    --DescPx;
                DrawSoftVecText(Desc, Cx + 25.f, Cy + 5.f,
                    FgPalette::WithAlpha(C.bCompleted ? FgPalette::MorayEmerald : Ivory, 0.96f * TopRightRevealAlpha), DescPx, FallbackFont, 0.56f);
                DrawSoftVecText(Prog, Cx + Cw - Psz.X - 12.f, Cy + 5.f,
                    FgPalette::WithAlpha(C.bCompleted ? PearlGold : OpalFoam, 0.96f * TopRightRevealAlpha), 11, FallbackFont, 0.58f);
                Cy += 30.f;
            }
        }
    }

    // 4B. #146 CINEMATIC BORDERLESS APEX BOSS HEALTH BAR (Monster Hunter Wilds x Elden Ring Style + Delayed Gold Damage Trail!)
    if (Session == ENurserySessionState::Playing)
    {
        FString BossName, BossTitle;
        int32 BossCurHp = 0, BossMaxHp = 1;
        bool bBossEnraged = false;
        EApexBossId BossId = EApexBossId::None;
        if (Mode->HasActiveBossNearby(Player, BossName, BossTitle, BossCurHp, BossMaxHp, bBossEnraged, BossId))
        {
            const float Frac = FMath::Clamp(static_cast<float>(BossCurHp) / static_cast<float>(FMath::Max(1, BossMaxHp)), 0.f, 1.f);
            if (static_cast<int32>(BossId) != LastBossTrailId || Frac > BossHpTrailFrac)
            {
                BossHpTrailFrac = Frac;
                LastBossTrailId = static_cast<int32>(BossId);
            }
            else
            {
                BossHpTrailFrac = FMath::FInterpConstantTo(BossHpTrailFrac, Frac, Dt, 0.28f);
            }

            const float Bw = FMath::Min(500.f, W - 660.f);
            const float Bx = (W - Bw) * 0.5f;
            const float By = 48.f;
            const float Pulse = bReducedMotion ? 0.75f : (0.65f + 0.35f * FMath::Sin(TimeSec * (bBossEnraged ? 11.f : 4.f)));
            const FLinearColor AccentCol = bBossEnraged ? FLinearColor(1.0f, 0.20f + 0.22f * Pulse, 0.16f, 1.f) : FgPalette::GoldAccent;

            // Soft centered atmospheric backdrop wash (NO clunky outer rectangle box!)
            DrawHGrad(Bx - 24.f, By - 4.f, (Bw + 48.f) * 0.5f, 54.f, bBossEnraged ? FLinearColor(0.24f, 0.02f, 0.02f, 1.f) : Navy, 0.f, 0.72f);
            DrawHGrad(Bx + Bw * 0.5f, By - 4.f, (Bw + 48.f) * 0.5f, 54.f, bBossEnraged ? FLinearColor(0.24f, 0.02f, 0.02f, 1.f) : Navy, 0.72f, 0.f);

            // Documentary Boss Nameplate (auto-fit width so EN/TH Name + Title NEVER collide with HP!)
            const FString HpStr = FString::Printf(TEXT("%d / %d"), BossCurHp, BossMaxHp);
            const FVector2D Hpsz = MeasureVecText(HpStr, 12, FallbackFont);
            DrawVecText(HpStr, Bx + Bw - Hpsz.X, By + 2.f, FgPalette::TextWhite, 12, FallbackFont, true);

            const FString NameUpper = BossName.ToUpper();
            const float MaxNameArea = Bw - Hpsz.X - 14.f;
            int32 NamePx = 15;
            while (NamePx > 12 && MeasureVecText(NameUpper, NamePx, FallbackFont).X > MaxNameArea)
                --NamePx;
            const FVector2D Nsz = MeasureVecText(NameUpper, NamePx, FallbackFont);
            DrawVecText(NameUpper, Bx, By + (15 - NamePx) * 0.5f, bBossEnraged ? FgPalette::HealthRed : FgPalette::TextWhite, NamePx, FallbackFont, true);

            const int32 BossTier = Mode->GetActiveBossTier();
            const FString TierPrefix = BossTier > 1
                ? (bThai ? FString::Printf(TEXT("ระดับ %d · "), BossTier) : FString::Printf(TEXT("TIER %d · "), BossTier))
                : TEXT("");
            const FString SubTitle = bBossEnraged
                ? FString::Printf(TEXT("  ·  %s%s"), *TierPrefix, FgPalette::Loc(bThai, TEXT("ENRAGED!"), TEXT("คลั่งดุเดือด!")))
                : FString::Printf(TEXT("  ·  %s%s"), *TierPrefix, *BossTitle);
            const float AvailSubW = MaxNameArea - Nsz.X;
            if (AvailSubW > 70.f)
            {
                int32 SubPx = 11;
                while (SubPx > 9 && MeasureVecText(SubTitle, SubPx, FallbackFont).X > AvailSubW)
                    --SubPx;
                if (MeasureVecText(SubTitle, SubPx, FallbackFont).X <= AvailSubW)
                    DrawVecText(SubTitle, Bx + Nsz.X, By + 3.f, bBossEnraged ? FgPalette::AmberWarn : FgPalette::GoldAccent, SubPx, FallbackFont, true);
            }

            // Organic Rounded Boss Bar (11px capsule) with Delayed Pearl-Gold Damage Trail + 50% Celestial Star Enrage Crest!
            const float BarY = By + 24.f;
            const float BarH = 11.f;
            DrawSoftPill(Bx, BarY, Bw, BarH,
                FLinearColor(0.012f, 0.010f, 0.018f, 0.88f),
                FgPalette::WithAlpha(AccentCol, 0.62f));

            // Delayed Golden Damage Trail
            if (BossHpTrailFrac > Frac + 0.004f)
            {
                const float TrailW = (Bw - 3.f) * BossHpTrailFrac;
                if (TrailW > 2.f)
                    DrawSoftPill(Bx + 1.5f, BarY + 1.5f, TrailW, BarH - 3.f, FgPalette::WithAlpha(PearlGold, 0.88f), FLinearColor::Transparent);
            }

            // Active Boss Crimson Capsule
            const FLinearColor FillCol = bBossEnraged ? FLinearColor(1.0f, 0.22f, 0.14f, 1.f) : FLinearColor(0.86f, 0.15f, 0.20f, 1.f);
            const float FillW = (Bw - 3.f) * Frac;
            if (FillW > 2.f)
            {
                DrawSoftPill(Bx + 1.5f, BarY + 1.5f, FillW, BarH - 3.f, FillCol, FLinearColor::Transparent);
                if (FillW > 10.f)
                    DrawSoftPill(Bx + 3.5f, BarY + 2.2f, FillW - 4.f, (BarH - 3.f) * 0.40f, FLinearColor(1.f, 0.84f, 0.72f, 0.34f), FLinearColor::Transparent);
                DrawSoftGlowOrb(FVector2D(Bx + 1.5f + FillW - 2.f, BarY + BarH * 0.5f), 11.f, FgPalette::WithAlpha(CoralPeach, 0.58f));
            }
            // Celestial 4-point star marking the 50% Enraged Threshold!
            DrawFantasyStar(FVector2D(Bx + Bw * 0.5f, BarY + BarH * 0.5f), 6.5f,
                bBossEnraged ? FgPalette::HealthRed : PearlGold);
        }

        if (Mode->GetBossBannerTime() > 0.f && !Mode->IsPlayerDead())
        {
            const float Alpha = FMath::Clamp(Mode->GetBossBannerTime() / 0.8f, 0.f, 1.f);
            const FString BText = Mode->GetBossBannerText();
            const FVector2D Bsz = MeasureVecText(BText, 17, FallbackFont);
            const float Pw = Bsz.X + 56.f;
            const float Px = (W - Pw) * 0.5f;
            const float Py = 104.f;
            DrawSoftPill(Px, Py, Pw, 40.f, FgPalette::WithAlpha(SeaMist, 0.86f * Alpha), FgPalette::WithAlpha(PearlGold, 0.78f * Alpha));
            DrawSoftVecText(BText, Px + 28.f, Py + 9.f, FgPalette::WithAlpha(PearlGold, Alpha), 17, FallbackFont, 0.65f);
        }
    }

    // 4C. 360° PERIPHERAL PREDATOR THREAT RADAR ARC (Subnautica x Maneater situational awareness!)
    if (Session == ENurserySessionState::Playing && !Mode->IsPlayerDead())
    {
        DrawPeripheralThreatArc(Player, Mode);
    }

    // 5. Bioluminescent Organic Bottom-Center Console + Dynamic Feeding Frenzy Combo Capsule
    DrawBottomCenterCluster(Player, Mode, FallbackFont);
    if (Session == ENurserySessionState::Playing && !Mode->IsPlayerDead() && !bFinaleOpen && (Player->IsFrenzyActive() || Player->GetComboStreak() > 0))
    {
        const float Cx = W * 0.5f;
        const float Fy = bOvergrowth ? (H - 162.f) : (H - 134.f);
        if (Player->IsFrenzyActive())
        {
            const float Frac = FMath::Clamp(Player->GetFrenzyTimeRemaining() / NurseryRules::FrenzyDurationSeconds, 0.f, 1.f);
            const float Pulse = bReducedMotion ? 0.82f : (0.72f + 0.28f * FMath::Sin(TimeSec * 12.f));
            const FLinearColor FrenzyCol(1.0f, 0.68f + 0.18f * Pulse, 0.22f, 1.f);
            const float Bw = 348.f;
            DrawSoftRoundPanel(Cx - Bw * 0.5f, Fy - 26.f, Bw, 42.f, 14.f,
                FgPalette::WithAlpha(SeaMist, 0.86f), FgPalette::WithAlpha(FrenzyCol, 0.76f), 0.05f);
            const FString Label = bThai
                ? FString::Printf(TEXT("โหมดคลั่ง FRENZY!  x%d  ·  %.1fวิ  ·  ดาเมจ +50%%"), Player->GetComboStreak(), Player->GetFrenzyTimeRemaining())
                : FString::Printf(TEXT("FEEDING FRENZY!  x%d  ·  %.1fs  ·  +50%% DMG"), Player->GetComboStreak(), Player->GetFrenzyTimeRemaining());
            const FVector2D Lsz = MeasureVecText(Label, 12, FallbackFont);
            DrawVecText(Label, Cx - Lsz.X * 0.5f, Fy - 19.f, FrenzyCol, 12, FallbackFont, true);
            DrawSoftPill(Cx - Bw * 0.5f + 16.f, Fy + 2.f, Bw - 32.f, 6.f,
                FLinearColor(0.04f, 0.02f, 0.01f, 0.86f), FLinearColor::Transparent);
            if ((Bw - 32.f) * Frac > 2.f)
                DrawSoftPill(Cx - Bw * 0.5f + 16.f, Fy + 2.f, (Bw - 32.f) * Frac, 6.f, FrenzyCol, FLinearColor::Transparent);
            if (!bReducedMotion)
            {
                const FLinearColor GlowCol(1.0f, 0.72f, 0.20f, 1.f);
                DrawVGrad(0.f, 0.f, W, 32.f, GlowCol, 0.14f * Pulse, 0.f);
                DrawVGrad(0.f, H - 32.f, W, 32.f, GlowCol, 0.f, 0.14f * Pulse);
            }
        }
        else
        {
            const float DecayFrac = FMath::Clamp(Player->GetComboTimer() / NurseryRules::ComboWindowSeconds, 0.f, 1.f);
            const float ChargeFrac = FMath::Clamp(static_cast<float>(Player->GetFrenzyCharge()) / static_cast<float>(NurseryRules::FrenzyChargeTarget), 0.f, 1.f);
            const float Bw = 256.f;
            DrawSoftRoundPanel(Cx - Bw * 0.5f, Fy - 22.f, Bw, 36.f, 12.f,
                FgPalette::WithAlpha(SeaMist, 0.82f), FgPalette::WithAlpha(PearlGold, 0.48f), 0.04f);
            const FString Label = FString::Printf(TEXT("COMBO x%d   ·   FRENZY %d/%d"),
                Player->GetComboStreak(), Player->GetFrenzyCharge(), NurseryRules::FrenzyChargeTarget);
            const FVector2D Lsz = MeasureVecText(Label, 11, FallbackFont);
            DrawSoftVecText(Label, Cx - Lsz.X * 0.5f, Fy - 15.f, PearlGold, 11, FallbackFont, 0.60f);
            DrawSoftPill(Cx - Bw * 0.5f + 14.f, Fy + 2.f, Bw - 28.f, 4.5f,
                FLinearColor(0.02f, 0.06f, 0.10f, 0.86f), FLinearColor::Transparent);
            if ((Bw - 28.f) * ChargeFrac > 2.f)
                DrawSoftPill(Cx - Bw * 0.5f + 14.f, Fy + 2.f, (Bw - 28.f) * ChargeFrac, 4.5f, PearlGold, FLinearColor::Transparent);
            if ((Bw - 28.f) * DecayFrac > 2.f)
                DrawSoftPill(Cx - Bw * 0.5f + 14.f, Fy + 8.f, (Bw - 28.f) * DecayFrac, 2.5f, OpalFoam, FLinearColor::Transparent);
        }
    }

    // #138 / #49 Interactive First-Dive Tutorial Card (AAA v4 Glass Card — Bottom-Left, zero center clutter!)
    if (Session == ENurserySessionState::Playing && Mode->IsTutorialActive() && !Mode->IsHelpVisible())
    {
        const int32 Step = Mode->GetTutorialStep();
        const float Tw = 336.f;
        const float Th = 88.f;
        const float Tx = 22.f;
        const float Ty = H - Th - 22.f;
        DrawGlassCard(Tx, Ty, Tw, Th, 8.f, FgPalette::AquaAccent, 1.f, false);

        const FString HeaderStr = bThai
            ? FString::Printf(TEXT("ฝึกดำน้ำครั้งแรก  ·  ขั้นที่ %d / 5"), Step + 1)
            : FString::Printf(TEXT("FIRST DIVE TRAINING  ·  STEP %d / 5"), Step + 1);
        DrawVecText(HeaderStr, Tx + 14.f, Ty + 10.f, FgPalette::AquaAccent, 11, FallbackFont, true);
        const FString SkipStr = FgPalette::Loc(bThai, TEXT("[TAB] Skip"), TEXT("[TAB] ข้าม"));
        const FVector2D Sksz = MeasureVecText(SkipStr, 10, FallbackFont);
        DrawVecText(SkipStr, Tx + Tw - Sksz.X - 14.f, Ty + 10.f, FgPalette::TextMuted, 10, FallbackFont, false);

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

        int32 SpPx = 12;
        while (SpPx > 10 && MeasureVecText(StepPrompt, SpPx, FallbackFont).X > (Tw - 28.f))
            --SpPx;
        DrawVecText(StepPrompt, Tx + 14.f, Ty + 33.f, FgPalette::TextWhite, SpPx, FallbackFont, true);
        const float StepBarFrac = Step <= 1 ? Mode->GetTutorialStepFrac() : (static_cast<float>(Step) / 5.f);
        DrawSoftPill(Tx + 14.f, Ty + 64.f, Tw - 28.f, 6.f, FgPalette::WithAlpha(SeaMist, 0.88f), FgPalette::WithAlpha(OpalFoam, 0.25f));
        DrawSoftPill(Tx + 14.f, Ty + 64.f, (Tw - 28.f) * FMath::Clamp(StepBarFrac, 0.08f, 1.f), 6.f, PearlGold, FLinearColor::Transparent);
    }

    // 6. Horizon-Style Diamond World-Projected Shelter, Den & Guide Waypoints with Distance (m)
    auto DrawWorldDiamondTag = [&](const FVector& WorldPos, const FString& Label, const FLinearColor& Col)
    {
        const FVector Screen = Project(WorldPos + FVector(0.f, 0.f, 24.f));
        if (Screen.Z <= 0.f)
            return;
        const float DistM = static_cast<float>(FVector::Dist(Player->GetActorLocation(), WorldPos)) * 0.01f;
        const float Mx = FMath::Clamp(Screen.X, 46.f, W - 170.f);
        const float My = FMath::Clamp(Screen.Y, 64.f, H - 146.f);
        DrawDiamondMarker(FVector2D(Mx, My), 6.5f, FLinearColor(0.01f, 0.03f, 0.05f, 0.85f), Col);
        DrawDiamondMarker(FVector2D(Mx, My), 2.8f, Col, FLinearColor::Transparent);
        const FString FullTag = FString::Printf(TEXT("%s  %.0fm"), *Label, DistM);
        DrawVecText(FullTag, Mx + 12.f, My - 8.f, Col, 12, FallbackFont, true);
    };

    if (Mode->IsRivalContesting())
    {
        DrawWorldDiamondTag(Mode->GetHideoutLocation(), FgPalette::Loc(bThai, TEXT("HIDE SHELTER"), TEXT("ที่หลบภัย")), FgPalette::FoodGreen);
    }

    if (Mode->GetDiveMode() == ENurseryDiveMode::Nursery && !Player->IsClownfish() && Stage == 3 && !Mode->IsRoundWon())
    {
        DrawWorldDiamondTag(Mode->GetDenLocation(),
            Mode->IsDenGuardCleared()
                ? FgPalette::Loc(bThai, TEXT("DEN · HOLD 12s"), TEXT("โพรงจ่าฝูง · ยึด 12 วิ"))
                : FgPalette::Loc(bThai, TEXT("DEN · GUARDED"), TEXT("โพรงจ่าฝูง · มีผู้เฝ้า")),
            FgPalette::GoldAccent);

        const float HoldFrac = FMath::Clamp(Mode->GetDenHoldTime() / NurseryRules::DenHoldRequiredSeconds, 0.f, 1.f);
        if (HoldFrac > 0.005f)
        {
            const float BarW = 240.f;
            const float Bx = (W - BarW) * 0.5f;
            const float By = 116.f;
            DrawGlassCard(Bx - 12.f, By - 28.f, BarW + 24.f, 46.f, 10.f, FgPalette::PearlGold, 1.f, false);
            DrawSoftVecText(FString::Printf(TEXT("%s %.1fs"), FgPalette::Loc(bThai, TEXT("Claiming Den"), TEXT("กำลังยึดโพรง")), Mode->GetDenHoldTime()),
                Bx + 44.f, By - 22.f, FgPalette::PearlGold, 12, FallbackFont, 0.62f);
            DrawSoftPill(Bx, By + 2.f, BarW, 8.f,
                FgPalette::WithAlpha(SeaMist, 0.90f), FgPalette::WithAlpha(FgPalette::PearlGold, 0.34f));
            if (BarW * HoldFrac > 3.f)
                DrawSoftPill(Bx + 1.f, By + 3.f, (BarW - 2.f) * HoldFrac, 6.f, FgPalette::PearlGold, FLinearColor::Transparent);
        }
    }

    FVector GuideWorld = FVector::ZeroVector;
    FString GuideLabel;
    FLinearColor GuideColor;
    if (Mode->TryGetGuideWaypoint(Player, GuideWorld, GuideLabel, GuideColor))
    {
        const FVector Screen = Project(GuideWorld + FVector(0.f, 0.f, 24.f));
        if (Screen.Z > 0.f && Screen.X > 40.f && Screen.X < W - 140.f
            && Screen.Y > 64.f && Screen.Y < H - 146.f)
        {
            DrawWorldDiamondTag(GuideWorld, GuideLabel, GuideColor);
        }
    }

    // 7. Contextual Eat / Hold Organic Soft-Pill Prompts (floating cleanly above Console — hidden behind Death / Finale Modal!)
    const FMealPrompt Meal = Mode->QueryPlayerMeal(Player);
    const float PromptY = bOvergrowth ? (H - 202.f) : (H - 178.f);
    if (Mode->IsHoldingPrey() && !Mode->IsRoundWon() && !Mode->IsPlayerDead() && !bFinaleOpen)
    {
        const FString HoldText = FString::Printf(TEXT("%s %s  ·  [%s] %s  ·  [%s] %s"),
            FgPalette::Loc(bThai, TEXT("HOLDING"), TEXT("กำลังคาบ")),
            *Mode->GetHeldPreyName().ToUpper(),
            *SwallowKey, FgPalette::Loc(bThai, TEXT("SWALLOW"), TEXT("กลืน")),
            *BiteKey, FgPalette::Loc(bThai, TEXT("RELEASE"), TEXT("ปล่อย")));
        const FVector2D Tsz = MeasureVecText(HoldText, 13, FallbackFont);
        const float Pw = Tsz.X + 40.f;
        DrawSoftPill((W - Pw) * 0.5f, PromptY, Pw, 30.f,
            FgPalette::WithAlpha(SeaMist, 0.84f), FgPalette::WithAlpha(PearlGold, 0.78f));
        DrawSoftVecText(HoldText, (W - Tsz.X) * 0.5f, PromptY + 7.f, PearlGold, 13, FallbackFont, 0.62f);
    }
    else if (Meal.bAvailable && !Mode->IsRoundWon() && !Mode->IsPlayerDead() && !bFinaleOpen)
    {
        const FString Prompt = FString::Printf(TEXT("[%s]  %s"), *SwallowKey, *Meal.Label.ToUpper());
        const FVector2D Tsz = MeasureVecText(Prompt, 13, FallbackFont);
        const float Pw = Tsz.X + 38.f;
        DrawSoftPill((W - Pw) * 0.5f, PromptY, Pw, 30.f,
            FgPalette::WithAlpha(SeaMist, 0.84f), FgPalette::WithAlpha(OpalFoam, 0.72f));
        DrawSoftVecText(Prompt, (W - Tsz.X) * 0.5f, PromptY + 7.f, OpalFoam, 13, FallbackFont, 0.62f);
    }

    // 8. Top-Center Victory / Event / Warning Soft-Pill Banners (hidden while Death or Overgrowth Finale Modal is open!)
    auto DrawTopBanner = [&](const FString& Text, const FLinearColor& Accent, int32 Px = 15)
    {
        int32 EffPx = Px;
        while (EffPx > 10 && MeasureVecText(Text, EffPx, FallbackFont).X > (W - 180.f))
            --EffPx;
        const FVector2D Tsz = MeasureVecText(Text, EffPx, FallbackFont);
        const float Pw = Tsz.X + 52.f;
        const float Bx = (W - Pw) * 0.5f;
        const float By = (ZoneWhisperAlpha > 0.05f || bBreachWhisperVisible) ? 78.f : 64.f;
        DrawSoftPill(Bx, By, Pw, 36.f,
            FgPalette::WithAlpha(SeaMist, 0.86f), FgPalette::WithAlpha(Accent, 0.78f));
        DrawVecText(Text, Bx + 26.f, By + (36.f - Tsz.Y) * 0.5f - 1.f, Accent, EffPx, FallbackFont, true);
    };

    if (Mode->IsPlayerDead() || bFinaleOpen)
    {
        // Keep the top-center lane clean behind the centered Death or Overgrowth Finale Modal.
    }
    else if (Mode->IsRoundWon())
    {
        const FString Banner = Mode->GetDiveMode() == ENurseryDiveMode::Timed
            ? FString::Printf(TEXT("%s %d/100  ·  [R]"), FgPalette::Loc(bThai, TEXT("VICTORY! SCORE"), TEXT("ชนะแล้ว! คะแนน")), Mode->GetTimedScore(Player))
            : FgPalette::Loc(bThai, TEXT("APEX STAGE 4!  ·  PRESS [R] TO PLAY AGAIN"), TEXT("ถึงขั้นสูงสุด STAGE 4!  ·  กด [R] เล่นอีกครั้ง"));
        DrawTopBanner(Banner, FgPalette::GoldAccent, 20);
    }
    else if (Mode->IsRoundLost() && !Mode->IsPlayerDead())
    {
        const int32 SurvSec = FMath::FloorToInt(Mode->GetSurvivalElapsed());
        const FString Banner = Mode->GetDiveMode() == ENurseryDiveMode::Survival
            ? FString::Printf(TEXT("%s %02d:%02d  ·  [R]"), FgPalette::Loc(bThai, TEXT("DEVOURED · SURVIVED"), TEXT("ถูกกินแล้ว · รอดชีวิตได้")), SurvSec / 60, SurvSec % 60)
            : FString::Printf(TEXT("%s %d/100  ·  [R]"), FgPalette::Loc(bThai, TEXT("TIME UP · SCORE"), TEXT("หมดเวลา · คะแนน")), Mode->GetTimedScore(Player));
        DrawTopBanner(Banner, FgPalette::HealthRed, 20);
    }
    else if (Mode->GetOceanEventBannerTime() > 0.f)
    {
        const FLinearColor EvAccent = Mode->GetActiveOceanEvent() == EOceanEventKind::SharkRaid
            ? FgPalette::HealthRed
            : (Mode->GetActiveOceanEvent() == EOceanEventKind::GiantCarcass ? FgPalette::GoldAccent : FgPalette::AquaAccent);
        DrawTopBanner(Mode->GetOceanEventBannerText(), EvAccent, 16);
    }
    else if (Mode->GetDiscoveryBannerTime() > 0.f)
    {
        DrawTopBanner(Mode->GetDiscoveryBannerText(), FgPalette::MorayEmerald, 15);
    }
    else if (Mode->GetContractToastTime() > 0.f)
    {
        DrawTopBanner(Mode->GetContractToastText(), FgPalette::GoldAccent, 15);
    }
    else if (Mode->GetTutorialDoneBannerTime() > 0.f)
    {
        DrawTopBanner(FgPalette::Loc(bThai,
            TEXT("FIRST DIVE TRAINING COMPLETE!  +40 PEARLS FOR EVOLUTION LAB"),
            TEXT("ผ่านการฝึกดำน้ำครั้งแรกแล้ว!  รับ +40 ไข่มุกไว้อัปเกรดที่ศูนย์วิวัฒนาการ")),
            FgPalette::GoldAccent, 14);
    }
    else if (Player->GetGrowthBannerTime() > 0.f && ZoneWhisperAlpha <= 0.05f)
    {
        DrawTopBanner(FString::Printf(TEXT("STAGE %d EVOLVED"), Stage),
            PearlGold, 18);
    }
    else if (bLowHealth)
    {
        DrawTopBanner(FgPalette::Loc(bThai, TEXT("CRITICAL VITALITY — EAT OR RETREAT"), TEXT("เลือดต่ำวิกฤต — รีบหาอาหารหรือหนี!")),
            FgPalette::HealthRed, 15);
    }
    else if (Player->GetLeviathanDeflectTime() > 0.f)
    {
        DrawTopBanner(FgPalette::Loc(bThai,
            TEXT("WHALE SHARK TOO MASSIVE TO BITE — RIDE ITS SLIPSTREAM!"),
            TEXT("ฉลามวาฬตัวใหญ่เกินกว่าจะกัด — ว่ายเกาะกระแสน้ำด้านข้างเพื่อเร่งความเร็ว!")),
            FgPalette::AquaAccent, 14);
    }
    else if (Mode->IsPlayerThreatened() && !Mode->IsRoundWon())
    {
        DrawTopBanner(FString::Printf(TEXT("%s [%s] %s"),
            FgPalette::Loc(bThai, TEXT("PREDATOR LOCKED ON — USE"), TEXT("นักล่าล็อกเป้าหมาย — กด")),
            *AbilKey, FgPalette::Loc(bThai, TEXT("OR EVADE"), TEXT("หรือหักหลบ"))),
            FgPalette::AmberWarn, 14);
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

    // 9B. #151 Directional Accessibility Audio Subtitles (Organic Soft Pill) & #152 Trophy Toast!
    if (Session == ENurserySessionState::Playing && !Mode->IsPlayerDead() && !bFinaleOpen && Mode->IsAudioSubtitlesEnabled())
    {
        const TArray<FAudioSubtitleEntry>& Subs = Mode->GetActiveSubtitles();
        float SubY = bOvergrowth ? (H - 234.f) : (H - 210.f);
        for (int32 s = Subs.Num() - 1; s >= 0; --s)
        {
            const FAudioSubtitleEntry& E = Subs[s];
            const float Alpha = FMath::Clamp(E.TimeRemaining / 0.65f, 0.f, 1.f);
            const FVector2D Ssz = MeasureVecText(E.Text, 12, FallbackFont);
            const float Pw = Ssz.X + 38.f;
            const float Px = (W - Pw) * 0.5f;
            DrawSoftPill(Px, SubY, Pw, 26.f,
                FgPalette::WithAlpha(SeaMist, 0.80f * Alpha), FgPalette::WithAlpha(E.Color, 0.45f * Alpha));
            DrawSoftGlowOrb(FVector2D(Px + 13.f, SubY + 13.f), 6.f, FgPalette::WithAlpha(E.Color, 0.72f * Alpha));
            DrawVecText(E.Text, Px + 22.f, SubY + 5.f, FgPalette::WithAlpha(E.Color, Alpha), 12, FallbackFont, true);
            SubY -= 30.f;
        }
    }

    if (Mode->GetAchievementToastTime() > 0.f && !Mode->IsPlayerDead())
    {
        const float Alpha = FMath::Clamp(Mode->GetAchievementToastTime() / 0.7f, 0.f, 1.f);
        const float Tw = 344.f, Th = 64.f;
        const float Tx = W - Tw - 22.f;
        // Elevated well above the bottom-right [E] Signature Ability medallion so toasts NEVER cover combat controls!
        const float Ty = H - Th - 118.f;
        DrawGlassCard(Tx, Ty, Tw, Th, 11.f, PearlGold, Alpha, true);
        DrawSoftGlowOrb(FVector2D(Tx + 28.f, Ty + 32.f), 16.f, FgPalette::WithAlpha(PearlGold, 0.55f * Alpha));
        DrawFantasyStar(FVector2D(Tx + 28.f, Ty + 32.f), 11.f, FgPalette::WithAlpha(PearlGold, Alpha));
        DrawSoftVecText(FgPalette::Loc(bThai, TEXT("Trophy Unlocked  ·  +20 Pearls"), TEXT("ปลดล็อกถ้วยรางวัล  ·  +20 ไข่มุก")),
            Tx + 50.f, Ty + 8.f, FgPalette::WithAlpha(PearlGold, Alpha), 10, FallbackFont, 0.65f);
        DrawSoftVecText(Mode->GetAchievementToastTitle(), Tx + 50.f, Ty + 24.f,
            FgPalette::WithAlpha(FgPalette::TextWhite, Alpha), 14, FallbackFont, 0.70f);
        DrawSoftVecText(Mode->GetAchievementToastDesc(), Tx + 50.f, Ty + 43.f,
            FgPalette::WithAlpha(FLinearColor(0.86f, 0.96f, 0.94f, 0.92f), Alpha), 10, FallbackFont, 0.55f);
    }

    DrawBugReportToast(Mode, FallbackFont);

    // 11. Toggleable Dynamic Controls Overlay ([H]) — AAA v4 Glass Card
    if (Mode->IsHelpVisible())
    {
        const float Hx = 22.f;
        const float Hy = 98.f;
        DrawGlassCard(Hx, Hy, 464.f, 238.f, 9.f, FgPalette::AquaAccent, 1.f, false);
        DrawVecText(FString::Printf(TEXT("%s  ([%s] %s)"),
            FgPalette::Loc(bThai, TEXT("CONTROLS"), TEXT("ปุ่มควบคุม")),
            *HelpKey, FgPalette::Loc(bThai, TEXT("CLOSE"), TEXT("ปิด"))),
            Hx + 18.f, Hy + 12.f, FgPalette::AquaAccent, 14, FallbackFont, true);

        const FString MoveLine = FString::Printf(TEXT("[%s/%s/%s/%s] %s  |  [%s/%s] %s"),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimForward),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimBackward),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SteerLeft),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SteerRight),
            FgPalette::Loc(bThai, TEXT("Swim & Steer"), TEXT("ว่ายและเลี้ยว")),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimUp),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimDown),
            FgPalette::Loc(bThai, TEXT("Up/Down"), TEXT("ขึ้น/ลง")));
        DrawVecText(MoveLine, Hx + 18.f, Hy + 42.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] %s"),
            *Mode->GetKeybindLabel(ENurseryKeyAction::Sprint),
            FgPalette::Loc(bThai, TEXT("Sprint"), TEXT("เร่งว่าย")),
            *BiteKey,
            FgPalette::Loc(bThai, TEXT("Bite / Hold Prey"), TEXT("กัด / คาบเหยื่อ"))),
            Hx + 18.f, Hy + 68.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] %s"),
            *SwallowKey,
            FgPalette::Loc(bThai, TEXT("Swallow / Eat"), TEXT("กลืน / กินอาหาร")),
            *InteractKey,
            FgPalette::Loc(bThai, TEXT("Tend Nest"), TEXT("วางไข่ / ป้อนลูกปลา"))),
            Hx + 18.f, Hy + 94.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s"),
            *AbilKey,
            FgPalette::Loc(bThai, TEXT("Species Ability (Lunge / Dart / Coil)"), TEXT("สกิลสายพันธุ์ (พุ่งกัด / พุ่งหนี / ฉก)"))),
            Hx + 18.f, Hy + 120.f, FgPalette::GoldAccent, 13, FallbackFont, false);

        DrawVecText(FgPalette::Loc(bThai, TEXT("Mouse Wheel : Zoom camera in / out"), TEXT("ลูกกลิ้งเมาส์ : ซูมกล้องเข้า-ออก")),
            Hx + 18.f, Hy + 146.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] %s  |  [%s] FPS"),
            *PauseKey,
            FgPalette::Loc(bThai, TEXT("Pause"), TEXT("พักเกม")),
            *Mode->GetKeybindLabel(ENurseryKeyAction::PhotoMode),
            FgPalette::Loc(bThai, TEXT("Photo Mode"), TEXT("ถ่ายภาพ")),
            *Mode->GetKeybindLabel(ENurseryKeyAction::PerfFps)),
            Hx + 18.f, Hy + 172.f, FgPalette::AquaAccent, 13, FallbackFont, false);

        DrawVecText(FgPalette::Loc(bThai,
            TEXT("Tip: Press Pause -> Main Hub to change Fish, Map, or Mode"),
            TEXT("หมายเหตุ: กดพักเกม -> กลับหน้าหลัก เพื่อเปลี่ยนปลา แผนที่ หรือโหมด")),
            Hx + 18.f, Hy + 200.f, FgPalette::MorayEmerald, 12, FallbackFont, false);
    }

    LastMousePos = MousePos;
}
