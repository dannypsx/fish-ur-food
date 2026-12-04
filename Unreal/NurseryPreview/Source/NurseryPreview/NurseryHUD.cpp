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
    if (VectorFont && FSlateApplication::IsInitialized())
    {
        if (FSlateRenderer* Renderer = FSlateApplication::Get().GetRenderer())
        {
            FSlateFontInfo FontInfo(VectorFont.Get(), PixelSize);
            return Renderer->GetFontMeasureService()->Measure(Text, FontInfo);
        }
    }
    float W = 0.f, H = 0.f;
    GetTextSize(Text, W, H, FallbackFont, FMath::Max(0.75f, PixelSize / 13.f));
    return FVector2D(W, H);
}

void ANurseryHUD::DrawVecText(const FString& Text, float X, float Y, const FLinearColor& Color,
    int32 PixelSize, UFont* FallbackFont, bool bOutline)
{
    if (!Canvas || Text.IsEmpty() || Color.A <= 0.01f)
        return;

    if (VectorFont && FSlateApplication::IsInitialized())
    {
        FSlateFontInfo FontInfo(VectorFont.Get(), PixelSize);
        if (bOutline)
        {
            FontInfo.OutlineSettings.OutlineSize = FMath::Clamp(FMath::RoundToInt(PixelSize * 0.085f), 1, 4);
            FontInfo.OutlineSettings.OutlineColor = FLinearColor(0.006f, 0.012f, 0.020f, Color.A * 0.96f);
        }
        FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Color);
        Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, Color.A * 0.68f), FVector2D(1.5f, 1.9f));
        Canvas->DrawItem(Item);
        return;
    }

    const float Scale = FMath::Max(0.75f, PixelSize / 13.f);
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
            else if (Btn.Action == FName("OpenLoadout"))
            {
                NurseryAudio::PlayUiClick(GetWorld());
                Mode->SetHubView(ENurseryHubView::Loadout);
            }
            else if (Btn.Action == FName("OpenCodex"))
            {
                NurseryAudio::PlayUiClick(GetWorld());
                Mode->SetHubView(ENurseryHubView::Codex);
            }
            else if (Btn.Action == FName("BackToHome"))
            {
                NurseryAudio::PlayUiClick(GetWorld());
                Mode->SetHubView(ENurseryHubView::Home);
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
            }
            else if (Btn.Action == FName("CloseKeybinds"))
            {
                NurseryAudio::PlayUiClick(GetWorld());
                Mode->SetKeybindsModalOpen(false);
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
            return;
        }
    }

    // 4. Interactive 360-Degree Turntable Dragging on Empty Ocean Space (Home & Loadout views!)
    const bool bCanOrbit = Mode->GetSessionState() == ENurserySessionState::Title
        && !Mode->IsKeybindsModalOpen()
        && Mode->GetHubView() != ENurseryHubView::Codex
        && Player != nullptr;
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

void ANurseryHUD::DrawTitleSanctuary(const ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont, float UiAlpha)
{
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const bool bThai = Mode->IsThai();

    // Soft left atmospheric backdrop ONLY — leaves 70% of the right/center ocean completely pure and serene!
    for (int32 i = 0; i < 7; ++i)
    {
        const float StripW = 365.f - i * 48.f;
        DrawRect(FLinearColor(0.004f, 0.014f, 0.026f, 0.13f * UiAlpha), 0.f, 0.f, StripW, H);
    }

    const float Slide = (1.f - FMath::SmoothStep(0.f, 1.f, ColdBootTime / 0.65f)) * -28.f;
    const float LeftX = 30.f + Slide;
    const float MenuW = 308.f;

    // 1. TOP-LEFT: Iconic FISH UR FOOD Emblem Logo
    float CurY = 20.f;
    if (LogoTexture)
    {
        const float LogoW = 192.f;
        const float LogoH = LogoW * (472.f / 512.f);
        Canvas->K2_DrawTexture(LogoTexture, FVector2D(LeftX + 18.f, CurY), FVector2D(LogoW, LogoH),
            FVector2D::ZeroVector, FVector2D::UnitVector, FLinearColor(1.f, 1.f, 1.f, UiAlpha), BLEND_Translucent);
        CurY += LogoH + 14.f;
    }
    else
    {
        DrawVecText(TEXT("FISH UR FOOD"), LeftX, CurY + 10.f, FgPalette::WithAlpha(FgPalette::AquaAccent, UiAlpha), 30, FallbackFont, true);
        CurY += 64.f;
    }

    // Build crisp 1-line live loadout summary for the primary DIVE button!
    const TCHAR* SpecShort = Player->IsClownfish()
        ? FgPalette::Loc(bThai, TEXT("Clownfish"), TEXT("ปลาการ์ตูน"))
        : (Player->IsMoray()
            ? FgPalette::Loc(bThai, TEXT("Giant Moray"), TEXT("มอเรย์ยักษ์"))
            : FgPalette::Loc(bThai, TEXT("Coral Hind"), TEXT("ปลากะรัง")));
    const TCHAR* MapShort = Mode->GetActiveMap() == ENurseryMap::AbyssalDropOff
        ? FgPalette::Loc(bThai, TEXT("Abyssal Drop-Off"), TEXT("ร่องน้ำลึก"))
        : FgPalette::Loc(bThai, TEXT("Andaman Lagoon"), TEXT("อ่าวปะการัง"));
    const TCHAR* ModeShort = Mode->GetDiveMode() == ENurseryDiveMode::FreeSwim
        ? FgPalette::Loc(bThai, TEXT("Free Swim"), TEXT("ว่ายอิสระ"))
        : (Mode->GetDiveMode() == ENurseryDiveMode::Timed
            ? FgPalette::Loc(bThai, TEXT("Timed"), TEXT("จับเวลา"))
            : (Mode->GetDiveMode() == ENurseryDiveMode::Survival
                ? FgPalette::Loc(bThai, TEXT("Survival"), TEXT("เอาตัวรอด"))
                : FgPalette::Loc(bThai, TEXT("Campaign"), TEXT("ภารกิจ"))));
    const FString LoadoutLine = FString::Printf(TEXT("%s  ·  %s  ·  %s"), SpecShort, MapShort, ModeShort);

    // 2. CLEAN SANCTUARY VERTICAL MENU (5 crisp items — zero clutter!)
    {
        // Primary pulsing DIVE NOW Hero CTA
        const float BtnH = 64.f;
        const bool bHoverDive = MousePos.X >= LeftX && MousePos.X <= (LeftX + MenuW)
            && MousePos.Y >= CurY && MousePos.Y <= (CurY + BtnH);
        const float Pulse = 1.f + (bHoverDive ? 0.03f : 0.018f * FMath::Sin(TimeSec * 3.6f));
        const FLinearColor DiveAccent = bHoverDive ? FgPalette::GoldAccent : FgPalette::AquaAccent;
        DrawClickButton(LeftX, CurY, MenuW, BtnH,
            FgPalette::Loc(bThai, TEXT("   DIVE NOW"), TEXT("   เริ่มดำน้ำเลย")),
            LoadoutLine, FName("PlayDive"), 0, true, DiveAccent, FallbackFont, FMath::RoundToInt(20.f * Pulse), UiAlpha);

        // Crisp Play Triangle inside DIVE button
        const FVector2D TriC(LeftX + 20.f, CurY + 21.f);
        FCanvasTriangleItem PlayTri(
            TriC + FVector2D(-4.f, -6.5f),
            TriC + FVector2D(-4.f, 6.5f),
            TriC + FVector2D(7.f, 0.f), GWhiteTexture);
        PlayTri.SetColor(FgPalette::WithAlpha(DiveAccent, UiAlpha));
        PlayTri.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(PlayTri);
        CurY += BtnH + 12.f;
    }

    DrawClickButton(LeftX, CurY, MenuW, 52.f,
        FgPalette::Loc(bThai, TEXT("FISH & REEF PREP"), TEXT("เลือกปลา & แผนที่ทะเล")),
        FgPalette::Loc(bThai, TEXT("3 Species · 2 Biomes · 4 Modes"), TEXT("เปลี่ยนชนิดปลา แผนที่ โหมด & ความยาก")),
        FName("OpenLoadout"), 0, false, FgPalette::GoldAccent, FallbackFont, 15, UiAlpha);
    CurY += 62.f;

    DrawClickButton(LeftX, CurY, MenuW, 48.f,
        FgPalette::Loc(bThai, TEXT("REEF CODEX"), TEXT("สารานุกรมสัตว์ทะเล")),
        FgPalette::Loc(bThai, TEXT("7 Andaman Marine Species"), TEXT("ข้อมูลปลา ฉลาม และฉลามวาฬ 7 สายพันธุ์")),
        FName("OpenCodex"), 0, false, FgPalette::MorayEmerald, FallbackFont, 15, UiAlpha);
    CurY += 58.f;

    DrawClickButton(LeftX, CurY, MenuW, 48.f,
        FgPalette::Loc(bThai, TEXT("SETTINGS & KEYBINDS"), TEXT("ตั้งค่าปุ่ม เสียง & หน้าจอ")),
        FgPalette::Loc(bThai, TEXT("14 Keys · Audio · Mouse · Display"), TEXT("ตั้งค่า 14 ปุ่ม · เสียง · เมาส์ · โหมดจอ")),
        FName("OpenKeybinds"), 0, false, FgPalette::AquaAccent, FallbackFont, 15, UiAlpha);
    CurY += 58.f;

    DrawClickButton(LeftX, CurY, MenuW, 40.f,
        FgPalette::Loc(bThai, TEXT("LANGUAGE : ENGLISH"), TEXT("ภาษา : ไทย (THAI)")), TEXT(""),
        FName("ToggleLang"), 0, false, FgPalette::AbyssBlue, FallbackFont, 14, UiAlpha);

    // Bottom-left Quit button with generous sanctuary spacing
    DrawClickButton(LeftX, H - 58.f, MenuW, 40.f,
        FgPalette::Loc(bThai, TEXT("QUIT GAME"), TEXT("ออกจากเกม")), TEXT(""),
        FName("QuitGame"), 0, false, FgPalette::HealthRed, FallbackFont, 14, UiAlpha);

    // 3. TOP-RIGHT: Progression Trophy Strip with crisp drawn gold trophy emblem!
    {
        const FString TrophyText = FString::Printf(TEXT("%s %d/3   ·   %s %d   ·   %s %d"),
            FgPalette::Loc(bThai, TEXT("APEX"), TEXT("พิชิต")), Mode->GetApexClearedCount(),
            FgPalette::Loc(bThai, TEXT("BEST"), TEXT("สถิติ")), Mode->GetBestTimedScore(),
            FgPalette::Loc(bThai, TEXT("HUNTED"), TEXT("ล่าแล้ว")), Mode->GetSavedTotalKills());
        const FVector2D Tsz = MeasureVecText(TrophyText, 13, FallbackFont);
        const float PillW = Tsz.X + 46.f;
        const float PillX = W - PillW - 24.f;
        DrawChamferPanel(PillX, 20.f, PillW, 38.f, 8.f,
            FgPalette::WithAlpha(FgPalette::DarkCard, UiAlpha),
            FgPalette::WithAlpha(FgPalette::GoldAccent, 0.72f * UiAlpha), 0.06f * UiAlpha);
        DrawArcSegment(FVector2D(PillX + 19.f, 39.f), 0.f, 6.f, 0.f, 360.f,
            FgPalette::WithAlpha(FgPalette::GoldAccent, UiAlpha),
            FgPalette::WithAlpha(FLinearColor(0.95f, 0.45f, 0.08f, 1.f), UiAlpha));
        DrawVecText(TrophyText, PillX + 32.f, 30.f, FgPalette::WithAlpha(FgPalette::GoldAccent, UiAlpha), 13, FallbackFont, true);
    }

    // 4. BOTTOM-RIGHT: Serene Species Portrait Tag + Interactive 360 Turntable Whisper
    {
        const FString HeroTitle = Player->IsClownfish()
            ? FgPalette::Loc(bThai, TEXT("OCELLARIS CLOWNFISH"), TEXT("ปลาการ์ตูนส้มขาว"))
            : (Player->IsMoray()
                ? FgPalette::Loc(bThai, TEXT("GIANT MORAY EEL"), TEXT("ปลาไหลมอเรย์ยักษ์"))
                : FgPalette::Loc(bThai, TEXT("CORAL HIND GROUPER"), TEXT("ปลากะรังแดงจุดฟ้า")));
        const FString OrbitHint = FgPalette::Loc(bThai,
            TEXT("Drag ocean to rotate 360°  ·  Scroll to zoom"),
            TEXT("คลิกลากกลางจอเพื่อหมุนดูปลา 360°  ·  ลูกกลิ้งเมาส์ซูมเข้า-ออก"));
        const FVector2D Hsz = MeasureVecText(HeroTitle, 24, FallbackFont);
        const FVector2D Osz = MeasureVecText(OrbitHint, 12, FallbackFont);
        DrawVecText(HeroTitle, W - Hsz.X - 28.f, H - 68.f, FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha), 24, FallbackFont, true);
        DrawVecText(OrbitHint, W - Osz.X - 28.f, H - 36.f, FgPalette::WithAlpha(FgPalette::AquaAccent, 0.88f * UiAlpha), 12, FallbackFont, true);
    }
}

void ANurseryHUD::DrawLoadoutPrep(const ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont, float UiAlpha)
{
    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const bool bThai = Mode->IsThai();
    const bool bClown = Player->IsClownfish();
    const bool bMoray = Player->IsMoray();
    const bool bHind = !bClown && !bMoray;
    const bool bAbyssMap = Mode->GetActiveMap() == ENurseryMap::AbyssalDropOff;
    const ENurseryDiveMode DiveMode = Mode->GetDiveMode();

    // Subtle top header wash only so center aquarium stage stays crystal clear!
    DrawRect(FLinearColor(0.004f, 0.012f, 0.024f, 0.42f * UiAlpha), 0.f, 0.f, W, 112.f);

    // 1. TOP-CENTER: 3 Species Cards with ★ APEX Cleared Badges!
    {
        const float CardW = 196.f;
        const float CardH = 50.f;
        const float Gap = 14.f;
        const float TotalW = CardW * 3.f + Gap * 2.f;
        const float StartX = (W - TotalW) * 0.5f;

        const FString HindSub = Mode->IsCoralHindCleared()
            ? FgPalette::Loc(bThai, TEXT("[APEX CLEARED]"), TEXT("[พิชิต Stage 4 แล้ว]"))
            : FgPalette::Loc(bThai, TEXT("Coral Predator"), TEXT("นักล่าแนวปะการัง"));
        const FString ClownSub = Mode->IsClownfishCleared()
            ? FgPalette::Loc(bThai, TEXT("[APEX CLEARED]"), TEXT("[พิชิต Stage 4 แล้ว]"))
            : FgPalette::Loc(bThai, TEXT("Shelter & Brood"), TEXT("หลบภัย & เลี้ยงลูก"));
        const FString MoraySub = Mode->IsMorayCleared()
            ? FgPalette::Loc(bThai, TEXT("[APEX CLEARED]"), TEXT("[พิชิต Stage 4 แล้ว]"))
            : FgPalette::Loc(bThai, TEXT("Apex Ambush"), TEXT("ซุ่มฉกระดับจ่าฝูง"));

        DrawClickButton(StartX, 14.f, CardW, CardH,
            FgPalette::Loc(bThai, TEXT("CORAL HIND"), TEXT("ปลากะรังจุดฟ้า")), HindSub,
            FName("SelectSpecies"), static_cast<int32>(EPlayerSpecies::CoralHind),
            bHind, FgPalette::GoldAccent, FallbackFont, 15, UiAlpha);

        DrawClickButton(StartX + (CardW + Gap), 14.f, CardW, CardH,
            FgPalette::Loc(bThai, TEXT("CLOWNFISH"), TEXT("ปลาการ์ตูน")), ClownSub,
            FName("SelectSpecies"), static_cast<int32>(EPlayerSpecies::Clownfish),
            bClown, FgPalette::AquaAccent, FallbackFont, 15, UiAlpha);

        DrawClickButton(StartX + (CardW + Gap) * 2.f, 14.f, CardW, CardH,
            FgPalette::Loc(bThai, TEXT("GIANT MORAY"), TEXT("ปลาไหลมอเรย์ยักษ์")), MoraySub,
            FName("SelectSpecies"), static_cast<int32>(EPlayerSpecies::MorayEel),
            bMoray, FgPalette::MorayEmerald, FallbackFont, 15, UiAlpha);

        const FString Scientific = bClown
            ? FgPalette::Loc(bThai, TEXT("Ocellaris Clownfish  ·  Amphiprion ocellaris"), TEXT("ปลาการ์ตูนส้มขาว  ·  Amphiprion ocellaris"))
            : (bMoray
                ? FgPalette::Loc(bThai, TEXT("Giant Moray Eel  ·  Gymnothorax javanicus"), TEXT("ปลาไหลมอเรย์ยักษ์  ·  Gymnothorax javanicus"))
                : FgPalette::Loc(bThai, TEXT("Coral Hind Grouper  ·  Cephalopholis miniata"), TEXT("ปลากะรังแดงจุดฟ้า  ·  Cephalopholis miniata")));
        const FVector2D Ssz = MeasureVecText(Scientific, 18, FallbackFont);
        DrawVecText(Scientific, (W - Ssz.X) * 0.5f, 74.f, FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha), 18, FallbackFont, true);
    }

    // 2. LEFT COLUMN: Rich Biome Cards, 4 Mode Cards (incl. Survival!) & 3-Difficulty Selector!
    {
        const float LeftX = 24.f;
        const float PanelW = 262.f;
        float CurY = 120.f;

        DrawVecText(FgPalette::Loc(bThai, TEXT("OCEAN BIOME"), TEXT("แผนที่มหาสมุทร")),
            LeftX + 4.f, CurY, FgPalette::WithAlpha(FgPalette::AquaAccent, UiAlpha), 12, FallbackFont, true);
        CurY += 18.f;

        DrawClickButton(LeftX, CurY, PanelW, 48.f,
            FgPalette::Loc(bThai, TEXT("Andaman Lagoon"), TEXT("อ่าวปะการังอันดามัน")),
            FgPalette::Loc(bThai, TEXT("Sunlit Reef · 1 Reef Shark"), TEXT("แนวปะการังน้ำใส · ฉลาม 1 ตัว")),
            FName("SelectMap"), static_cast<int32>(ENurseryMap::AndamanLagoon),
            !bAbyssMap, FgPalette::AquaAccent, FallbackFont, 14, UiAlpha);
        CurY += 54.f;

        DrawClickButton(LeftX, CurY, PanelW, 48.f,
            FgPalette::Loc(bThai, TEXT("Abyssal Drop-Off"), TEXT("ร่องน้ำลึกอันดามัน")),
            FgPalette::Loc(bThai, TEXT("Deep Trench · 2 Sharks · 3 Cudas"), TEXT("หุบเหวลึก · ฉลาม 2 · บาราคูดา 3")),
            FName("SelectMap"), static_cast<int32>(ENurseryMap::AbyssalDropOff),
            bAbyssMap, FgPalette::AbyssBlue, FallbackFont, 14, UiAlpha);
        CurY += 60.f;

        DrawVecText(FgPalette::Loc(bThai, TEXT("GAME MODE"), TEXT("โหมดการเล่น")),
            LeftX + 4.f, CurY, FgPalette::WithAlpha(FgPalette::GoldAccent, UiAlpha), 12, FallbackFont, true);
        CurY += 18.f;

        DrawClickButton(LeftX, CurY, PanelW, 44.f,
            FgPalette::Loc(bThai, TEXT("Free Swim"), TEXT("ว่ายอิสระ (Chill)")),
            FgPalette::Loc(bThai, TEXT("Endless open-reef exploration"), TEXT("สำรวจล่าเหยื่อเติบโตอิสระไร้เวลาจำกัด")),
            FName("SelectMode"), static_cast<int32>(ENurseryDiveMode::FreeSwim),
            DiveMode == ENurseryDiveMode::FreeSwim, FgPalette::GoldAccent, FallbackFont, 13, UiAlpha);
        CurY += 50.f;

        DrawClickButton(LeftX, CurY, PanelW, 44.f,
            FgPalette::Loc(bThai, TEXT("Nursery Campaign"), TEXT("โหมดภารกิจเติบโต")),
            FgPalette::Loc(bThai, TEXT("Grow Stage 1-4 · Claim Den/Nest"), TEXT("เติบโต Stage 1-4 · ยึดโพรง/เลี้ยงลูก")),
            FName("SelectMode"), static_cast<int32>(ENurseryDiveMode::Nursery),
            DiveMode == ENurseryDiveMode::Nursery, FgPalette::GoldAccent, FallbackFont, 13, UiAlpha);
        CurY += 50.f;

        DrawClickButton(LeftX, CurY, PanelW, 44.f,
            FgPalette::Loc(bThai, TEXT("Timed 10:00"), TEXT("จับเวลา 10 นาที")),
            FgPalette::Loc(bThai, TEXT("Race to Apex Stage 4 High Score"), TEXT("ทำเวลาพิชิต Stage 4 สะสมคะแนนสูงสุด")),
            FName("SelectMode"), static_cast<int32>(ENurseryDiveMode::Timed),
            DiveMode == ENurseryDiveMode::Timed, FgPalette::GoldAccent, FallbackFont, 13, UiAlpha);
        CurY += 50.f;

        DrawClickButton(LeftX, CurY, PanelW, 44.f,
            FgPalette::Loc(bThai, TEXT("Survival (1 Life)"), TEXT("เอาตัวรอด (1 ชีวิต)")),
            FgPalette::Loc(bThai, TEXT("No respawn · Escalating threats"), TEXT("ห้ามตาย · นักล่าดุร้ายขึ้นตามเวลา")),
            FName("SelectMode"), static_cast<int32>(ENurseryDiveMode::Survival),
            DiveMode == ENurseryDiveMode::Survival, FgPalette::HealthRed, FallbackFont, 13, UiAlpha);
        CurY += 56.f;

        // 3 Difficulty Tiers (#80): Chill / Normal / Apex!
        DrawVecText(FgPalette::Loc(bThai, TEXT("DIFFICULTY"), TEXT("ระดับความยาก")),
            LeftX + 4.f, CurY, FgPalette::WithAlpha(FgPalette::MorayEmerald, UiAlpha), 12, FallbackFont, true);
        CurY += 18.f;
        const float DiffW = (PanelW - 12.f) / 3.f;
        const ENurseryDifficulty Diff = Mode->GetDifficulty();
        DrawClickButton(LeftX, CurY, DiffW, 34.f,
            FgPalette::Loc(bThai, TEXT("CHILL"), TEXT("ชิลล์")), TEXT(""),
            FName("SelectDifficulty"), static_cast<int32>(ENurseryDifficulty::Chill),
            Diff == ENurseryDifficulty::Chill, FgPalette::MorayEmerald, FallbackFont, 12, UiAlpha);
        DrawClickButton(LeftX + DiffW + 6.f, CurY, DiffW, 34.f,
            FgPalette::Loc(bThai, TEXT("NORMAL"), TEXT("ปกติ")), TEXT(""),
            FName("SelectDifficulty"), static_cast<int32>(ENurseryDifficulty::Normal),
            Diff == ENurseryDifficulty::Normal, FgPalette::AquaAccent, FallbackFont, 12, UiAlpha);
        DrawClickButton(LeftX + (DiffW + 6.f) * 2.f, CurY, DiffW, 34.f,
            FgPalette::Loc(bThai, TEXT("APEX"), TEXT("โหด")), TEXT(""),
            FName("SelectDifficulty"), static_cast<int32>(ENurseryDifficulty::Apex),
            Diff == ENurseryDifficulty::Apex, FgPalette::HealthRed, FallbackFont, 12, UiAlpha);

        DrawClickButton(LeftX, H - 56.f, PanelW, 40.f,
            FgPalette::Loc(bThai, TEXT("<  BACK TO SANCTUARY"), TEXT("<  กลับหน้าหลัก")), TEXT(""),
            FName("BackToHome"), 0, false, FgPalette::RimLight, FallbackFont, 14, UiAlpha);
    }

    // 3. RIGHT COLUMN: Chamfered Biology & Animated Visual Comparative Stat Bars Card!
    {
        const float CardW = 276.f;
        const float CardX = W - CardW - 24.f;
        const float CardY = 128.f;
        const float CardH = 442.f;

        DrawChamferPanel(CardX, CardY, CardW, CardH, 10.f,
            FgPalette::WithAlpha(FgPalette::DarkCard, UiAlpha),
            FgPalette::WithAlpha(bClown ? FgPalette::AquaAccent : (bMoray ? FgPalette::MorayEmerald : FgPalette::GoldAccent), 0.78f * UiAlpha),
            0.06f * UiAlpha);

        DrawVecText(FgPalette::Loc(bThai, TEXT("BIOLOGY & COMBAT STATS"), TEXT("ข้อมูลชีววิทยา & พลังต่อสู้")),
            CardX + 16.f, CardY + 14.f, FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha), 13, FallbackFont, true);
        Canvas->K2_DrawLine(FVector2D(CardX + 16.f, CardY + 36.f), FVector2D(CardX + CardW - 16.f, CardY + 36.f), 1.f,
            FgPalette::WithAlpha(FgPalette::RimLight, 0.45f * UiAlpha));

        float Sy = CardY + 46.f;
        const float BarW = CardW - 32.f;
        DrawVisualStatBar(CardX + 16.f, Sy, BarW,
            FgPalette::Loc(bThai, TEXT("VITALITY"), TEXT("พลังชีวิต")),
            bMoray ? TEXT("135 HP") : TEXT("100 HP"),
            bMoray ? 0.94f : 0.70f, 0, FgPalette::HealthRed, FallbackFont, UiAlpha);
        Sy += 42.f;

        DrawVisualStatBar(CardX + 16.f, Sy, BarW,
            FgPalette::Loc(bThai, TEXT("BITE POWER"), TEXT("พลังกัด")),
            bClown ? TEXT("8 - 13") : (bMoray ? TEXT("24 - 54") : TEXT("17 - 29")),
            bClown ? 0.28f : (bMoray ? 0.96f : 0.62f), 1, FgPalette::AmberWarn, FallbackFont, UiAlpha);
        Sy += 42.f;

        DrawVisualStatBar(CardX + 16.f, Sy, BarW,
            FgPalette::Loc(bThai, TEXT("TOP SPEED"), TEXT("ความเร็วสูงสุด")),
            bClown ? TEXT("8.2 m/s") : (bMoray ? TEXT("13.2 m/s") : TEXT("9.8 m/s")),
            bClown ? 0.62f : (bMoray ? 0.95f : 0.76f), 2, FgPalette::FoodGreen, FallbackFont, UiAlpha);
        Sy += 42.f;

        DrawVisualStatBar(CardX + 16.f, Sy, BarW,
            FgPalette::Loc(bThai, TEXT("AGILITY & BITE RATE"), TEXT("ความคล่องตัว")),
            bClown ? TEXT("2.4 / s") : (bMoray ? TEXT("1.9 / s") : TEXT("1.8 / s")),
            bClown ? 0.96f : (bMoray ? 0.80f : 0.74f), 3, FgPalette::AquaAccent, FallbackFont, UiAlpha);
        Sy += 46.f;

        // Compact Weight + Passive Trait box
        DrawChamferPanel(CardX + 14.f, Sy, CardW - 28.f, 54.f, 6.f,
            FgPalette::WithAlpha(FLinearColor(0.018f, 0.045f, 0.068f, 0.92f), UiAlpha),
            FgPalette::WithAlpha(FgPalette::RimLight, 0.45f * UiAlpha), 0.03f * UiAlpha);
        DrawVecText(FString::Printf(TEXT("%s %s"),
            FgPalette::Loc(bThai, TEXT("WEIGHT:"), TEXT("น้ำหนัก:")),
            bClown ? TEXT("0.18 KG") : (bMoray ? TEXT("28.0 KG") : TEXT("2.40 KG"))),
            CardX + 24.f, Sy + 8.f, FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha), 12, FallbackFont, false);
        DrawVecText(FString::Printf(TEXT("%s %s"),
            FgPalette::Loc(bThai, TEXT("PASSIVE:"), TEXT("ติดตัว:")),
            bMoray ? FgPalette::Loc(bThai, TEXT("Crevice Ambush +35%"), TEXT("ซุ่มซอกหิน +35%"))
                   : (bClown ? FgPalette::Loc(bThai, TEXT("Tunnel Escape"), TEXT("มุดถ้ำหลบนักล่า"))
                             : FgPalette::Loc(bThai, TEXT("Reef Hunter"), TEXT("นักล่าแนวปะการัง")))),
            CardX + 24.f, Sy + 28.f, FgPalette::WithAlpha(FgPalette::MorayEmerald, UiAlpha), 12, FallbackFont, true);
        Sy += 68.f;

        // Active Ability Showcase
        DrawVecText(FgPalette::Loc(bThai, TEXT("SIGNATURE ABILITY"), TEXT("สกิลประจำสายพันธุ์")),
            CardX + 16.f, Sy, FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha), 13, FallbackFont, true);
        Sy += 24.f;

        UTexture2D* SkillIcon = bClown ? DartIconTexture.Get()
            : (bMoray ? CoilStrikeIconTexture.Get() : LungeIconTexture.Get());
        DrawIconBox(CardX + 16.f, Sy, 56.f, SkillIcon, TEXT(""),
            bClown ? FgPalette::AquaAccent : (bMoray ? FgPalette::MorayEmerald : FgPalette::GoldAccent),
            0.f, false, FallbackFont);

        const FString AbilKey = Mode->GetKeybindLabel(ENurseryKeyAction::Ability);
        const FString SkillName = bClown
            ? FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Reef Dart"), TEXT("พุ่งหลบภัย")), *AbilKey)
            : (bMoray
                ? FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Coil Strike"), TEXT("ฉกสายฟ้า")), *AbilKey)
                : FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Ambush Lunge"), TEXT("พุ่งกัดจู่โจม")), *AbilKey));
        const TCHAR* SkillDesc = bClown
            ? FgPalette::Loc(bThai, TEXT("Quick evade & drop aggro"), TEXT("พุ่งหนีเร็ว + หลุดระยะล่านักล่า"))
            : (bMoray ? FgPalette::Loc(bThai, TEXT("Fang burst +35% ambush"), TEXT("พุ่งฉกแรง +35% + คืนสตามินา"))
                      : FgPalette::Loc(bThai, TEXT("Burst lunge & wide bite"), TEXT("พุ่งกัดระยะกว้าง + ดูดเหยื่อ")));
        DrawVecText(SkillName, CardX + 82.f, Sy + 6.f,
            FgPalette::WithAlpha(bClown ? FgPalette::AquaAccent : (bMoray ? FgPalette::MorayEmerald : FgPalette::GoldAccent), UiAlpha),
            14, FallbackFont, true);
        DrawVecText(SkillDesc, CardX + 82.f, Sy + 28.f, FgPalette::WithAlpha(FgPalette::TextMuted, UiAlpha), 11, FallbackFont, false);
    }

    // 4. BOTTOM-CENTER: Glowing DIVE NOW CTA with crisp Vector Play Emblem + 360 Turntable Prompt
    {
        const float BtnW = 286.f;
        const float BtnH = 60.f;
        const float BtnX = (W - BtnW) * 0.5f;
        const float BtnY = H - 96.f;
        const bool bHovered = MousePos.X >= BtnX && MousePos.X <= (BtnX + BtnW)
            && MousePos.Y >= BtnY && MousePos.Y <= (BtnY + BtnH);
        const float Pulse = 1.f + (bHovered ? 0.03f : 0.02f * FMath::Sin(TimeSec * 4.0f));
        const FLinearColor DiveCol = bHovered ? FgPalette::GoldAccent : FgPalette::AquaAccent;

        DrawClickButton(BtnX, BtnY, BtnW, BtnH,
            FgPalette::Loc(bThai, TEXT("    DIVE NOW"), TEXT("    เริ่มดำน้ำ")), TEXT(""),
            FName("PlayDive"), 0, true, DiveCol,
            FallbackFont, FMath::RoundToInt(22.f * Pulse), UiAlpha);

        const FVector2D TriC(BtnX + 58.f, BtnY + BtnH * 0.5f);
        DrawRing(TriC, 14.f * Pulse, 2.2f, FgPalette::WithAlpha(DiveCol, UiAlpha));
        FCanvasTriangleItem PlayTri(
            TriC + FVector2D(-4.f, -6.5f) * Pulse,
            TriC + FVector2D(-4.f, 6.5f) * Pulse,
            TriC + FVector2D(7.5f, 0.f) * Pulse, GWhiteTexture);
        PlayTri.SetColor(FgPalette::WithAlpha(FgPalette::TextWhite, UiAlpha));
        PlayTri.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(PlayTri);

        const FString Hint = FgPalette::Loc(bThai,
            TEXT("Drag center ocean to rotate fish 360°  ·  Scroll wheel to zoom"),
            TEXT("คลิกลากกลางจอเพื่อหมุนดูปลา 360°  ·  เลื่อนลูกกลิ้งเพื่อซูมเข้า-ออก"));
        const FVector2D Hsz = MeasureVecText(Hint, 12, FallbackFont);
        DrawVecText(Hint, (W - Hsz.X) * 0.5f, BtnY + BtnH + 8.f, FgPalette::WithAlpha(FgPalette::GoldAccent, UiAlpha), 12, FallbackFont, true);
    }
}

void ANurseryHUD::DrawCodexModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;
    Buttons.Reset();
    Sliders.Reset();

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();

    DrawRect(FLinearColor(0.003f, 0.010f, 0.020f, 0.78f), 0.f, 0.f, W, H);

    const float ModalW = FMath::Min(860.f, W - 44.f);
    const float ModalH = 534.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawChamferPanel(Mx, My, ModalW, ModalH, 12.f, FgPalette::DarkBezel, FgPalette::MorayEmerald, 0.05f);
    DrawRect(FLinearColor(0.22f, 0.94f, 0.52f, 0.10f), Mx + 12.f, My + 2.f, ModalW - 24.f, 64.f);

    const FString Title = FgPalette::Loc(bThai, TEXT("ANDAMAN REEF CODEX"), TEXT("สารานุกรมสัตว์ทะเลอันดามัน"));
    const FVector2D Tsz = MeasureVecText(Title, 24, FallbackFont);
    DrawVecText(Title, Mx + (ModalW - Tsz.X) * 0.5f, My + 14.f, FgPalette::TextWhite, 24, FallbackFont, true);

    const FString Sub = FgPalette::Loc(bThai,
        TEXT("Field Guide to 7 Living Ocean Species — Anatomy, Ecology & Survival Tips"),
        TEXT("คู่มือระบบนิเวศสัตว์ทะเลทั้ง 7 สายพันธุ์ — นิสัย ถิ่นอาศัย และวิธีรับมือ"));
    const FVector2D Ssz = MeasureVecText(Sub, 12, FallbackFont);
    DrawVecText(Sub, Mx + (ModalW - Ssz.X) * 0.5f, My + 45.f, FgPalette::TextMuted, 12, FallbackFont, false);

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

    const int32 ActiveIdx = FMath::Clamp(Mode->GetCodexIndex(), 0, 6);
    const float ListX = Mx + 22.f;
    const float ListW = 264.f;
    float Ry = My + 82.f;

    for (int32 i = 0; i < 7; ++i)
    {
        DrawClickButton(ListX, Ry, ListW, 48.f,
            FgPalette::Loc(bThai, Entries[i].NameEn, Entries[i].NameTh),
            Entries[i].SizeStr, FName("SelectCodex"), i, i == ActiveIdx, Entries[i].Accent, FallbackFont, 14);
        Ry += 54.f;
    }

    // Detailed Field Guide Panel on the Right
    const FCodexEntry& E = Entries[ActiveIdx];
    const float DetX = ListX + ListW + 20.f;
    const float DetW = ModalW - (DetX - Mx) - 22.f;
    const float DetY = My + 82.f;
    const float DetH = 374.f;

    DrawChamferPanel(DetX, DetY, DetW, DetH, 10.f, FgPalette::DarkCard, E.Accent, 0.05f);
    DrawVecText(FgPalette::Loc(bThai, E.RoleEn, E.RoleTh), DetX + 20.f, DetY + 14.f, E.Accent, 12, FallbackFont, true);
    DrawVecText(FgPalette::Loc(bThai, E.NameEn, E.NameTh), DetX + 20.f, DetY + 34.f, FgPalette::TextWhite, 24, FallbackFont, true);
    DrawVecText(E.Latin, DetX + 20.f, DetY + 66.f, FgPalette::TextMuted, 13, FallbackFont, false);

    Canvas->K2_DrawLine(FVector2D(DetX + 20.f, DetY + 90.f), FVector2D(DetX + DetW - 20.f, DetY + 90.f), 1.f,
        FgPalette::WithAlpha(FgPalette::RimLight, 0.5f));

    float Dy = DetY + 102.f;
    const float HalfBarW = (DetW - 56.f) * 0.5f;
    DrawVisualStatBar(DetX + 20.f, Dy, HalfBarW,
        FgPalette::Loc(bThai, TEXT("THREAT LEVEL"), TEXT("ระดับความอันตราย")),
        FString::Printf(TEXT("%d%%"), FMath::RoundToInt(E.DangerFrac * 100.f)),
        E.DangerFrac, -1, FgPalette::HealthRed, FallbackFont);
    DrawVisualStatBar(DetX + 36.f + HalfBarW, Dy, HalfBarW,
        FgPalette::Loc(bThai, TEXT("CRUISE SPEED"), TEXT("ความเร็วในการว่าย")),
        FString::Printf(TEXT("%d%%"), FMath::RoundToInt(E.SpeedFrac * 100.f)),
        E.SpeedFrac, -1, FgPalette::AquaAccent, FallbackFont);
    Dy += 48.f;

    DrawVecText(FString::Printf(TEXT("%s  %s"), FgPalette::Loc(bThai, TEXT("LENGTH:"), TEXT("ขนาดลำตัว:")), E.SizeStr),
        DetX + 20.f, Dy, FgPalette::GoldAccent, 13, FallbackFont, true);
    Dy += 26.f;
    DrawVecText(FString::Printf(TEXT("%s  %s"), FgPalette::Loc(bThai, TEXT("HABITAT:"), TEXT("ถิ่นอาศัย:")),
        FgPalette::Loc(bThai, E.HabitatEn, E.HabitatTh)),
        DetX + 20.f, Dy, FgPalette::TextWhite, 13, FallbackFont, false);
    Dy += 26.f;
    DrawVecText(FString::Printf(TEXT("%s  %s"), FgPalette::Loc(bThai, TEXT("DIET:"), TEXT("อาหารหลัก:")),
        FgPalette::Loc(bThai, E.DietEn, E.DietTh)),
        DetX + 20.f, Dy, FgPalette::TextWhite, 13, FallbackFont, false);
    Dy += 36.f;

    DrawChamferPanel(DetX + 16.f, Dy, DetW - 32.f, 92.f, 8.f,
        FLinearColor(0.016f, 0.048f, 0.068f, 0.92f), FgPalette::WithAlpha(E.Accent, 0.72f), 0.04f);
    DrawVecText(FgPalette::Loc(bThai, TEXT("SURVIVAL & ECOLOGY NOTE"), TEXT("เคล็ดลับการเอาตัวรอด")),
        DetX + 28.f, Dy + 10.f, E.Accent, 12, FallbackFont, true);
    // Clean word wrap into 2 lines inside the tip box if long
    const FString TipFull = FgPalette::Loc(bThai, E.TipEn, E.TipTh);
    const int32 SplitAt = TipFull.Len() > 54 ? TipFull.Find(TEXT(" "), ESearchCase::IgnoreCase, ESearchDir::FromStart, 46) : INDEX_NONE;
    if (SplitAt != INDEX_NONE)
    {
        DrawVecText(TipFull.Left(SplitAt), DetX + 28.f, Dy + 32.f, FgPalette::TextWhite, 13, FallbackFont, false);
        DrawVecText(TipFull.Mid(SplitAt + 1), DetX + 28.f, Dy + 54.f, FgPalette::TextWhite, 13, FallbackFont, false);
    }
    else
    {
        DrawVecText(TipFull, DetX + 28.f, Dy + 36.f, FgPalette::TextWhite, 13, FallbackFont, false);
    }

    // Bottom Done / Back button
    DrawClickButton(Mx + ModalW - 234.f, My + ModalH - 58.f, 212.f, 40.f,
        FgPalette::Loc(bThai, TEXT("<  BACK TO SANCTUARY"), TEXT("<  กลับหน้าหลัก")), TEXT(""),
        FName("BackToHome"), 0, true, FgPalette::MorayEmerald, FallbackFont, 14);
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

    // Top Tab Switcher: [KEYBINDS (14)] | [AUDIO, MOUSE & DISPLAY]
    const float TabY = My + 64.f;
    const float TabW = (ModalW - 60.f) * 0.5f;
    DrawClickButton(Mx + 24.f, TabY, TabW, 38.f,
        FgPalette::Loc(bThai, TEXT("KEYBINDS  (14 ACTIONS)"), TEXT("ตั้งค่าปุ่มควบคุม  (14 คำสั่ง)")), TEXT(""),
        FName("SetSettingsTab"), 0, Tab == 0, FgPalette::AquaAccent, FallbackFont, 14);
    DrawClickButton(Mx + 36.f + TabW, TabY, TabW, 38.f,
        FgPalette::Loc(bThai, TEXT("AUDIO, MOUSE & DISPLAY"), TEXT("เสียง · เมาส์ · โหมดหน้าจอ")), TEXT(""),
        FName("SetSettingsTab"), 1, Tab == 1, FgPalette::GoldAccent, FallbackFont, 14);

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
        const float RowH = 44.f;
        const float RowGap = 7.f;
        const float GridY = TabY + 68.f;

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
    else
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
        FgPalette::Loc(bThai, TEXT("14 Keybinds · Audio · Sensitivity · Display"), TEXT("ปรับ 14 ปุ่ม · เสียง · ความไวเมาส์ · หน้าจอ")),
        FName("OpenKeybinds"), 0, false, FgPalette::GoldAccent, FallbackFont, 15);
    By += 62.f;

    DrawClickButton(BtnX, By, BtnW, 54.f,
        FgPalette::Loc(bThai, TEXT("RETURN TO MAIN HUB"), TEXT("กลับหน้าเมนูหลัก")),
        FgPalette::Loc(bThai, TEXT("Change Fish Species, Ocean Map, or Game Mode"), TEXT("ออกไปเลือกชนิดปลา แผนที่ หรือโหมดใหม่")),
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

    const float Dt = FMath::Clamp(GetWorld()->GetDeltaSeconds(), 0.001f, 0.05f);
    ColdBootTime = FMath::Min(2.0f, ColdBootTime + Dt);

    APlayerController* PC = GetOwningPlayerController();
    ANurserySwimmer* Player = PC ? Cast<ANurserySwimmer>(PC->GetPawn()) : nullptr;
    ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Player || !Mode)
        return;

    const ENurserySessionState Session = Mode->GetSessionState();
    const bool bInMenu = Session != ENurserySessionState::Playing;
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
    NurseryAudio::UpdateUnderwaterAmbience(GetWorld(), DepthM, Session == ENurserySessionState::Paused, Session == ENurserySessionState::Title);

    // 1. Two-Layer AAA Chill Sanctuary Hub + Aquarium Prep + Reef Codex + Tabbed Settings
    if (Session == ENurserySessionState::Title)
    {
        const float UiAlpha = FMath::SmoothStep(0.f, 1.f, FMath::Clamp((ColdBootTime - 0.15f) / 0.55f, 0.f, 1.f));
        if (Mode->GetHubView() == ENurseryHubView::Loadout)
            DrawLoadoutPrep(Player, Mode, FallbackFont, UiAlpha);
        else
            DrawTitleSanctuary(Player, Mode, FallbackFont, UiAlpha);

        if (Mode->GetHubView() == ENurseryHubView::Codex)
            DrawCodexModal(Mode, FallbackFont);

        if (Mode->IsKeybindsModalOpen())
            DrawSettingsModal(Mode, FallbackFont);

        // Smooth Cold-Boot Deep Ocean Fade-In Curtain (first 0.75s)
        if (ColdBootTime < 0.75f)
        {
            const float CurtainAlpha = 1.f - FMath::SmoothStep(0.f, 1.f, ColdBootTime / 0.75f);
            DrawRect(FLinearColor(0.004f, 0.016f, 0.032f, CurtainAlpha), 0.f, 0.f, Canvas->SizeX, Canvas->SizeY);
        }

        ProcessMenuMouseAndRebind(PC, Player, Mode);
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
        const TCHAR* MapTag = Mode->GetActiveMap() == ENurseryMap::AbyssalDropOff
            ? FgPalette::Loc(bThai, TEXT("Abyssal Drop-Off"), TEXT("ร่องน้ำลึก"))
            : FgPalette::Loc(bThai, TEXT("Andaman Lagoon"), TEXT("อ่าวปะการัง"));
        DrawVecText(FString::Printf(TEXT("%s: %.0f cm   ·   %s: %.1fm   ·   %s   ·   [%s] %s"),
            FgPalette::Loc(bThai, TEXT("Size"), TEXT("ขนาด")), SizeCm,
            FgPalette::Loc(bThai, TEXT("Depth"), TEXT("ลึก")), DepthM, MapTag,
            *PauseKey, FgPalette::Loc(bThai, TEXT("Menu"), TEXT("เมนู"))),
            20.f, 14.f, FgPalette::TextWhite, 15, FallbackFont, true);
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
    }

    // 5. Sculpted Bottom-Center Gauge Cluster
    DrawBottomCenterCluster(Player, Mode, FallbackFont);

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

    // 10. Pause Modal (Mouse-Clickable + Tabbed Settings + Custom Aquatic Cursor!)
    if (Session == ENurserySessionState::Paused)
    {
        DrawPauseModal(Mode, FallbackFont);
        ProcessMenuMouseAndRebind(PC, Player, Mode);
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

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] FPS"),
            *PauseKey,
            FgPalette::Loc(bThai, TEXT("Pause & Settings Menu"), TEXT("พักเกม & ตั้งค่า")),
            *Mode->GetKeybindLabel(ENurseryKeyAction::PerfFps)),
            Hx + 16.f, Hy + 170.f, FgPalette::AquaAccent, 13, FallbackFont, false);

        DrawVecText(FgPalette::Loc(bThai,
            TEXT("Tip: Press Pause -> Main Hub to change Fish, Map, or Mode"),
            TEXT("หมายเหตุ: กดพักเกม -> กลับหน้าหลัก เพื่อเปลี่ยนปลา แผนที่ หรือโหมด")),
            Hx + 16.f, Hy + 198.f, FgPalette::MorayEmerald, 12, FallbackFont, false);
    }

    LastMousePos = MousePos;
}
