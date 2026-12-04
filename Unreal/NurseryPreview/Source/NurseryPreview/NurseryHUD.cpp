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
    const FLinearColor DarkBezel(0.018f, 0.028f, 0.042f, 0.94f);
    const FLinearColor DarkCard(0.012f, 0.022f, 0.036f, 0.86f);
    const FLinearColor ButtonIdle(0.018f, 0.036f, 0.056f, 0.86f);
    const FLinearColor ButtonHover(0.045f, 0.115f, 0.165f, 0.94f);
    const FLinearColor ButtonActive(0.032f, 0.095f, 0.135f, 0.95f);
    const FLinearColor RimLight(0.32f, 0.44f, 0.54f, 0.78f);
    const FLinearColor HealthRed(0.88f, 0.12f, 0.12f, 0.98f);
    const FLinearColor HealthEmpty(0.18f, 0.05f, 0.06f, 0.90f);
    const FLinearColor FoodGreen(0.46f, 0.88f, 0.14f, 0.98f);
    const FLinearColor FoodEmpty(0.07f, 0.15f, 0.05f, 0.90f);
    const FLinearColor StaminaGold(0.98f, 0.76f, 0.12f, 0.98f);
    const FLinearColor StaminaEmpty(0.07f, 0.09f, 0.12f, 0.92f);
    const FLinearColor ExpSilver(0.90f, 0.94f, 0.98f, 0.96f);
    const FLinearColor AquaAccent(0.24f, 0.92f, 0.96f, 0.98f);
    const FLinearColor GoldAccent(1.00f, 0.82f, 0.24f, 0.98f);
    const FLinearColor MorayEmerald(0.24f, 0.94f, 0.48f, 0.98f);
    const FLinearColor AbyssBlue(0.46f, 0.68f, 1.00f, 0.98f);
    const FLinearColor TextWhite(0.97f, 0.98f, 1.00f, 1.00f);
    const FLinearColor TextMuted(0.70f, 0.78f, 0.86f, 0.94f);

    inline const TCHAR* Loc(bool bThai, const TCHAR* En, const TCHAR* Th)
    {
        return bThai ? Th : En;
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

    // Build crisp runtime GPU Vector Composite Font: chunky Roboto-Black (EN) + Leelawadee Bold / NotoSansThai (TH).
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
    if (!Canvas || Text.IsEmpty())
        return;

    if (VectorFont && FSlateApplication::IsInitialized())
    {
        FSlateFontInfo FontInfo(VectorFont.Get(), PixelSize);
        if (bOutline)
        {
            FontInfo.OutlineSettings.OutlineSize = FMath::Clamp(FMath::RoundToInt(PixelSize * 0.085f), 1, 4);
            FontInfo.OutlineSettings.OutlineColor = FLinearColor(0.008f, 0.012f, 0.018f, Color.A * 0.96f);
        }
        FCanvasTextItem Item(FVector2D(X, Y), FText::FromString(Text), FontInfo, Color);
        Item.EnableShadow(FLinearColor(0.f, 0.f, 0.f, Color.A * 0.72f), FVector2D(1.6f, 2.0f));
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

bool ANurseryHUD::DrawClickButton(float X, float Y, float W, float H, const FString& Label, const FString& SubLabel,
    FName Action, int32 Payload, bool bSelected, const FLinearColor& AccentColor, UFont* FallbackFont, int32 FontSize)
{
    const bool bHovered = MousePos.X >= X && MousePos.X <= (X + W)
        && MousePos.Y >= Y && MousePos.Y <= (Y + H);

    Buttons.Add({X, Y, W, H, Action, Payload});

    FLinearColor Fill = bSelected ? FgPalette::ButtonActive : FgPalette::ButtonIdle;
    if (bHovered)
    {
        Fill = FLinearColor(
            FMath::Lerp(FgPalette::ButtonHover.R, AccentColor.R, 0.22f),
            FMath::Lerp(FgPalette::ButtonHover.G, AccentColor.G, 0.22f),
            FMath::Lerp(FgPalette::ButtonHover.B, AccentColor.B, 0.22f),
            0.96f);
    }
    const FLinearColor Border = bHovered
        ? AccentColor
        : (bSelected ? FLinearColor(AccentColor.R, AccentColor.G, AccentColor.B, 0.90f)
                     : FLinearColor(0.28f, 0.40f, 0.50f, 0.65f));

    DrawPill(X, Y, W, H, Fill, Border);

    // Subtle top specular glass sheen.
    DrawRect(FLinearColor(1.f, 1.f, 1.f, bHovered ? 0.14f : (bSelected ? 0.09f : 0.05f)),
        X + 1.f, Y + 1.f, W - 2.f, FMath::Max(4.f, H * 0.28f));

    // Crisp left accent indicator bar on selected or hovered buttons.
    if (bSelected || bHovered)
    {
        DrawRect(AccentColor, X + 1.f, Y + 1.f, bSelected ? 5.f : 3.5f, H - 2.f);
    }

    const FLinearColor LabelCol = (bSelected || bHovered) ? FgPalette::TextWhite : FLinearColor(0.84f, 0.90f, 0.95f, 0.98f);
    const FVector2D Lsz = MeasureVecText(Label, FontSize, FallbackFont);

    if (SubLabel.IsEmpty())
    {
        const float TextX = X + (W - Lsz.X) * 0.5f;
        const float TextY = Y + (H - Lsz.Y) * 0.5f - 1.f;
        DrawVecText(Label, TextX, TextY, bSelected ? AccentColor : LabelCol, FontSize, FallbackFont, true);
    }
    else
    {
        const int32 SubSize = FMath::Max(11, FontSize - 4);
        const FVector2D Ssz = MeasureVecText(SubLabel, SubSize, FallbackFont);
        const float TotalH = Lsz.Y + Ssz.Y + 1.f;
        const float TopY = Y + (H - TotalH) * 0.5f;
        DrawVecText(Label, X + 14.f, TopY, bSelected ? AccentColor : LabelCol, FontSize, FallbackFont, true);
        DrawVecText(SubLabel, X + 14.f, TopY + Lsz.Y + 1.f,
            bHovered ? FgPalette::TextWhite : FgPalette::TextMuted, SubSize, FallbackFont, false);
    }

    return bHovered;
}

void ANurseryHUD::ProcessMenuMouseAndRebind(APlayerController* PC, ANurserySwimmer* Player, ANurseryPreviewMode* Mode)
{
    if (!PC || !Mode)
        return;

    if (!PC->bShowMouseCursor)
        Mode->ApplyCursorModeForSession();

    // 1. Live Key Capture Mode (user clicked a keybind slot and is pressing the new key or mouse button).
    const int32 RebindIdx = Mode->GetRebindingActionIndex();
    if (RebindIdx != INDEX_NONE)
    {
        if (PC->WasInputKeyJustPressed(EKeys::Escape))
        {
            Mode->SetRebindingActionIndex(INDEX_NONE);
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
                return;
            }
        }
        return;
    }

    // 2. Left-Click Dispatch (reverse order so top-most buttons win).
    if (!PC->WasInputKeyJustPressed(EKeys::LeftMouseButton))
        return;

    for (int32 i = Buttons.Num() - 1; i >= 0; --i)
    {
        const FUiButton& Btn = Buttons[i];
        if (MousePos.X < Btn.X || MousePos.X > (Btn.X + Btn.W)
            || MousePos.Y < Btn.Y || MousePos.Y > (Btn.Y + Btn.H))
        {
            continue;
        }

        if (Btn.Action == FName("SelectSpecies"))
        {
            if (Mode->GetSessionState() == ENurserySessionState::Title)
                Mode->SwitchPlayerSpecies(Player, static_cast<EPlayerSpecies>(Btn.Payload));
        }
        else if (Btn.Action == FName("SelectMap"))
        {
            if (Mode->GetSessionState() == ENurserySessionState::Title)
                Mode->SetActiveMap(Player, static_cast<ENurseryMap>(Btn.Payload));
        }
        else if (Btn.Action == FName("SelectMode"))
        {
            if (Mode->GetSessionState() == ENurserySessionState::Title)
                Mode->SetDiveMode(Player, static_cast<ENurseryDiveMode>(Btn.Payload));
        }
        else if (Btn.Action == FName("ToggleLang"))
        {
            Mode->ToggleLanguage();
        }
        else if (Btn.Action == FName("OpenKeybinds"))
        {
            Mode->SetKeybindsModalOpen(true);
        }
        else if (Btn.Action == FName("CloseKeybinds"))
        {
            Mode->SetKeybindsModalOpen(false);
        }
        else if (Btn.Action == FName("StartRebind"))
        {
            Mode->SetRebindingActionIndex(Btn.Payload);
        }
        else if (Btn.Action == FName("ResetKeybinds"))
        {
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
            Mode->SetKeybindsModalOpen(false);
            Mode->TogglePauseState();
        }
        else if (Btn.Action == FName("ReturnHub"))
        {
            Mode->SetKeybindsModalOpen(false);
            Mode->ReturnToTitle(Player);
        }
        else if (Btn.Action == FName("QuitGame"))
        {
            Mode->QuitToDesktop();
        }
        return;
    }
}

void ANurseryHUD::DrawKeybindsModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;

    // Clear underlying Hub/Pause buttons so ONLY Keybinds modal buttons are clickable while open!
    Buttons.Reset();

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();
    const int32 RebindIdx = Mode->GetRebindingActionIndex();
    const float TimeSec = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;

    DrawRect(FLinearColor(0.004f, 0.010f, 0.020f, 0.78f), 0.f, 0.f, W, H);

    const float ModalW = FMath::Min(800.f, W - 48.f);
    const float ModalH = 532.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;

    DrawPill(Mx, My, ModalW, ModalH, FgPalette::DarkBezel, FgPalette::AquaAccent);
    DrawRect(FLinearColor(0.24f, 0.92f, 0.96f, 0.12f), Mx + 1.f, My + 1.f, ModalW - 2.f, 68.f);

    const FString Title = FgPalette::Loc(bThai, TEXT("KEYBINDS & CONTROLS"), TEXT("ตั้งค่าปุ่มควบคุมทั้งหมด"));
    const FVector2D Tsz = MeasureVecText(Title, 24, FallbackFont);
    DrawVecText(Title, Mx + (ModalW - Tsz.X) * 0.5f, My + 14.f, FgPalette::TextWhite, 24, FallbackFont, true);

    const FString Sub = RebindIdx != INDEX_NONE
        ? FgPalette::Loc(bThai, TEXT("PRESS ANY KEY OR MOUSE BUTTON TO BIND  (ESC TO CANCEL)"),
            TEXT("กดปุ่มคีย์บอร์ดหรือปุ่มเมาส์ที่ต้องการตั้งค่า  (กด ESC เพื่อยกเลิก)"))
        : FgPalette::Loc(bThai, TEXT("Click any action below to customize its keybind"),
            TEXT("คลิกที่รายการด้านล่างเพื่อเปลี่ยนปุ่มควบคุมตามต้องการ"));
    const FVector2D Ssz = MeasureVecText(Sub, 13, FallbackFont);
    DrawVecText(Sub, Mx + (ModalW - Ssz.X) * 0.5f, My + 46.f,
        RebindIdx != INDEX_NONE ? FgPalette::GoldAccent : FgPalette::TextMuted, 13, FallbackFont, false);

    // 2 columns x 7 rows = all 14 ENurseryKeyAction entries.
    const int32 TotalActions = static_cast<int32>(ENurseryKeyAction::Count);
    const int32 RowsPerCol = (TotalActions + 1) / 2;
    const float PadX = 24.f;
    const float ColGap = 18.f;
    const float ColW = (ModalW - PadX * 2.f - ColGap) * 0.5f;
    const float RowH = 44.f;
    const float RowGap = 8.f;
    const float GridY = My + 82.f;

    for (int32 i = 0; i < TotalActions; ++i)
    {
        const int32 Col = i / RowsPerCol;
        const int32 Row = i % RowsPerCol;
        const float Rx = Mx + PadX + Col * (ColW + ColGap);
        const float Ry = GridY + Row * (RowH + RowGap);

        const ENurseryKeyAction Action = static_cast<ENurseryKeyAction>(i);
        const bool bListening = (RebindIdx == i);
        const bool bHovered = MousePos.X >= Rx && MousePos.X <= (Rx + ColW)
            && MousePos.Y >= Ry && MousePos.Y <= (Ry + RowH);
        Buttons.Add({Rx, Ry, ColW, RowH, FName("StartRebind"), i});

        const float Pulse = 0.5f + 0.5f * FMath::Sin(TimeSec * 8.f);
        const FLinearColor RowFill = bListening
            ? FLinearColor(0.24f, 0.18f, 0.04f, 0.94f)
            : (bHovered ? FgPalette::ButtonHover : FgPalette::ButtonIdle);
        const FLinearColor RowBorder = bListening
            ? FLinearColor(1.f, 0.82f, 0.24f, 0.65f + 0.35f * Pulse)
            : (bHovered ? FgPalette::AquaAccent : FLinearColor(0.26f, 0.38f, 0.48f, 0.62f));

        DrawPill(Rx, Ry, ColW, RowH, RowFill, RowBorder);
        if (bListening || bHovered)
            DrawRect(bListening ? FgPalette::GoldAccent : FgPalette::AquaAccent, Rx + 1.f, Ry + 1.f, 4.f, RowH - 2.f);

        const FString ActionName = ANurseryPreviewMode::GetActionDisplayName(Action, bThai);
        const FVector2D Asz = MeasureVecText(ActionName, 14, FallbackFont);
        DrawVecText(ActionName, Rx + 14.f, Ry + (RowH - Asz.Y) * 0.5f,
            bListening ? FgPalette::GoldAccent : FgPalette::TextWhite, 14, FallbackFont, true);

        const FString BadgeStr = bListening
            ? FgPalette::Loc(bThai, TEXT("PRESS KEY..."), TEXT("กดปุ่มใหม่..."))
            : Mode->GetKeybindLabel(Action);
        const FVector2D Bsz = MeasureVecText(BadgeStr, 13, FallbackFont);
        const float BadgeW = FMath::Max(92.f, Bsz.X + 20.f);
        const float BadgeH = 28.f;
        const float Bx = Rx + ColW - BadgeW - 10.f;
        const float By = Ry + (RowH - BadgeH) * 0.5f;
        DrawPill(Bx, By, BadgeW, BadgeH,
            bListening ? FLinearColor(0.36f, 0.24f, 0.04f, 0.96f) : FLinearColor(0.01f, 0.02f, 0.032f, 0.95f),
            bListening ? FgPalette::GoldAccent : (bHovered ? FgPalette::AquaAccent : FgPalette::RimLight));
        DrawVecText(BadgeStr, Bx + (BadgeW - Bsz.X) * 0.5f, By + (BadgeH - Bsz.Y) * 0.5f - 1.f,
            bListening ? FgPalette::GoldAccent : FgPalette::AquaAccent, 13, FallbackFont, true);
    }

    // Bottom modal action bar: Reset Defaults + Done/Close.
    const float FootY = My + ModalH - 58.f;
    DrawClickButton(Mx + PadX, FootY, 210.f, 40.f,
        FgPalette::Loc(bThai, TEXT("RESET DEFAULTS"), TEXT("รีเซ็ตค่าเริ่มต้น")), TEXT(""),
        FName("ResetKeybinds"), 0, false, FgPalette::GoldAccent, FallbackFont, 14);
    DrawClickButton(Mx + ModalW - PadX - 210.f, FootY, 210.f, 40.f,
        FgPalette::Loc(bThai, TEXT("DONE / CLOSE"), TEXT("เสร็จสิ้น / ปิด")), TEXT(""),
        FName("CloseKeybinds"), 0, true, FgPalette::AquaAccent, FallbackFont, 15);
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

    // Big Bold Chunky Stage Level Number + Bite Damage right below (crisp GPU vector font!).
    const FString StageStr = FString::FromInt(Stage);
    const FVector2D StgSz = MeasureVecText(StageStr, 30, FallbackFont);
    DrawVecText(StageStr, Cx - StgSz.X * 0.5f, BaseY - 46.f,
        Stage >= 4 ? FgPalette::GoldAccent : FgPalette::TextWhite, 30, FallbackFont, true);

    const FString DmgStr = FString::FromInt(Player->GetBiteDamage());
    const FVector2D DmgSz = MeasureVecText(DmgStr, 15, FallbackFont);
    DrawVecText(DmgStr, Cx - DmgSz.X * 0.5f, BaseY - 11.f, FLinearColor(1.f, 0.34f, 0.26f, 1.f), 15, FallbackFont, true);

    // Square Ability Icon Box with live bound key tag!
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

    // Bottom Crisp Horizontal Exp / Evolution Bar spanning the entire cluster base.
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

void ANurseryHUD::DrawTitleHub(const ANurserySwimmer* Player, ANurseryPreviewMode* Mode, UFont* FallbackFont)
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

    // Subtle soft atmospheric edge vignette framing the live 3D showcase fish in center.
    for (int32 i = 0; i < 6; ++i)
    {
        const float StripW = 290.f - i * 42.f;
        DrawRect(FLinearColor(0.004f, 0.012f, 0.022f, 0.14f), 0.f, 0.f, StripW, H);
    }
    DrawRect(FLinearColor(0.004f, 0.012f, 0.022f, 0.42f), 0.f, 0.f, W, 108.f);

    // 1. TOP-LEFT: Custom FISH UR FOOD Emblem Logo!
    float LeftY = 16.f;
    const float LeftX = 24.f;
    const float PanelW = 236.f;
    if (LogoTexture)
    {
        const float LogoW = 186.f;
        const float LogoH = LogoW * (472.f / 512.f);
        Canvas->K2_DrawTexture(LogoTexture, FVector2D(LeftX + 12.f, LeftY), FVector2D(LogoW, LogoH),
            FVector2D::ZeroVector, FVector2D::UnitVector, FLinearColor::White, BLEND_Translucent);
        LeftY += LogoH + 10.f;
    }
    else
    {
        DrawVecText(TEXT("FISH UR FOOD"), LeftX + 4.f, LeftY + 8.f, FgPalette::AquaAccent, 28, FallbackFont, true);
        LeftY += 56.f;
    }

    // 2. LEFT COLUMN: 100% Mouse-Clickable Ocean Map, Game Mode, Keybinds, Language & Quit!
    DrawVecText(FgPalette::Loc(bThai, TEXT("OCEAN MAP"), TEXT("แผนที่ทะเล")),
        LeftX + 2.f, LeftY, FgPalette::TextMuted, 12, FallbackFont, true);
    LeftY += 18.f;
    DrawClickButton(LeftX, LeftY, PanelW, 34.f,
        FgPalette::Loc(bThai, TEXT("Andaman Lagoon"), TEXT("อ่าวปะการังอันดามัน")), TEXT(""),
        FName("SelectMap"), static_cast<int32>(ENurseryMap::AndamanLagoon),
        !bAbyssMap, FgPalette::AquaAccent, FallbackFont, 14);
    LeftY += 40.f;
    DrawClickButton(LeftX, LeftY, PanelW, 34.f,
        FgPalette::Loc(bThai, TEXT("Abyssal Drop-Off"), TEXT("ร่องน้ำลึกอันดามัน")), TEXT(""),
        FName("SelectMap"), static_cast<int32>(ENurseryMap::AbyssalDropOff),
        bAbyssMap, FgPalette::AbyssBlue, FallbackFont, 14);
    LeftY += 48.f;

    DrawVecText(FgPalette::Loc(bThai, TEXT("GAME MODE"), TEXT("โหมดการเล่น")),
        LeftX + 2.f, LeftY, FgPalette::TextMuted, 12, FallbackFont, true);
    LeftY += 18.f;
    DrawClickButton(LeftX, LeftY, PanelW, 32.f,
        FgPalette::Loc(bThai, TEXT("Free Swim"), TEXT("ว่ายอิสระ")), TEXT(""),
        FName("SelectMode"), static_cast<int32>(ENurseryDiveMode::FreeSwim),
        DiveMode == ENurseryDiveMode::FreeSwim, FgPalette::GoldAccent, FallbackFont, 14);
    LeftY += 38.f;
    DrawClickButton(LeftX, LeftY, PanelW, 32.f,
        FgPalette::Loc(bThai, TEXT("Nursery Campaign"), TEXT("โหมดภารกิจเติบโต")), TEXT(""),
        FName("SelectMode"), static_cast<int32>(ENurseryDiveMode::Nursery),
        DiveMode == ENurseryDiveMode::Nursery, FgPalette::GoldAccent, FallbackFont, 14);
    LeftY += 38.f;
    DrawClickButton(LeftX, LeftY, PanelW, 32.f,
        FgPalette::Loc(bThai, TEXT("Timed 10:00"), TEXT("จับเวลา 10 นาที")), TEXT(""),
        FName("SelectMode"), static_cast<int32>(ENurseryDiveMode::Timed),
        DiveMode == ENurseryDiveMode::Timed, FgPalette::GoldAccent, FallbackFont, 14);
    LeftY += 46.f;

    DrawClickButton(LeftX, LeftY, PanelW, 34.f,
        FgPalette::Loc(bThai, TEXT("KEYBINDS / CONTROLS"), TEXT("ตั้งค่าปุ่มควบคุม")), TEXT(""),
        FName("OpenKeybinds"), 0, false, FgPalette::AquaAccent, FallbackFont, 14);
    LeftY += 40.f;
    DrawClickButton(LeftX, LeftY, PanelW, 34.f,
        FgPalette::Loc(bThai, TEXT("Language: ENGLISH"), TEXT("ภาษา: ไทย")), TEXT(""),
        FName("ToggleLang"), 0, false, FgPalette::MorayEmerald, FallbackFont, 14);

    // Bottom-left Quit button.
    DrawClickButton(LeftX, H - 54.f, PanelW, 36.f,
        FgPalette::Loc(bThai, TEXT("QUIT GAME"), TEXT("ออกจากเกม")), TEXT(""),
        FName("QuitGame"), 0, false, FgPalette::HealthRed, FallbackFont, 14);

    // 3. TOP-CENTER: 3 Mouse-Clickable Species Selector Cards + Active Species Title!
    {
        const float CardW = 178.f;
        const float CardH = 42.f;
        const float Gap = 14.f;
        const float TotalW = CardW * 3.f + Gap * 2.f;
        const float StartX = (W - TotalW) * 0.5f;

        DrawClickButton(StartX, 14.f, CardW, CardH,
            FgPalette::Loc(bThai, TEXT("CORAL HIND"), TEXT("ปลากะรังจุดฟ้า")), TEXT(""),
            FName("SelectSpecies"), static_cast<int32>(EPlayerSpecies::CoralHind),
            bHind, FgPalette::GoldAccent, FallbackFont, 15);

        DrawClickButton(StartX + (CardW + Gap), 14.f, CardW, CardH,
            FgPalette::Loc(bThai, TEXT("CLOWNFISH"), TEXT("ปลาการ์ตูน")), TEXT(""),
            FName("SelectSpecies"), static_cast<int32>(EPlayerSpecies::Clownfish),
            bClown, FgPalette::AquaAccent, FallbackFont, 15);

        DrawClickButton(StartX + (CardW + Gap) * 2.f, 14.f, CardW, CardH,
            FgPalette::Loc(bThai, TEXT("GIANT MORAY"), TEXT("ปลาไหลมอเรย์ยักษ์")), TEXT(""),
            FName("SelectSpecies"), static_cast<int32>(EPlayerSpecies::MorayEel),
            bMoray, FgPalette::MorayEmerald, FallbackFont, 15);

        const FString ActiveName = bClown
            ? FgPalette::Loc(bThai, TEXT("Ocellaris Clownfish"), TEXT("ปลาการ์ตูนส้มขาว"))
            : (bMoray
                ? FgPalette::Loc(bThai, TEXT("Giant Moray Eel"), TEXT("ปลาไหลมอเรย์ยักษ์"))
                : FgPalette::Loc(bThai, TEXT("Coral Hind Grouper"), TEXT("ปลากะรังแดงจุดฟ้า")));
        const FVector2D Aw = MeasureVecText(ActiveName, 26, FallbackFont);
        DrawVecText(ActiveName, (W - Aw.X) * 0.5f, 64.f, FgPalette::TextWhite, 26, FallbackFont, true);
    }

    // 4. RIGHT COLUMN: Compact AAA "Stats" + "Abilities" Card!
    {
        const float CardW = 304.f;
        const float CardX = W - CardW - 24.f;
        const float CardY = H * 0.25f;
        const float CardH = 330.f;

        const FString StatsTitle = FgPalette::Loc(bThai, TEXT("SPECIES STATS"), TEXT("ค่าพลังสายพันธุ์"));
        const FVector2D StSz = MeasureVecText(StatsTitle, 13, FallbackFont);
        DrawPill(CardX, CardY - 32.f, FMath::Max(156.f, StSz.X + 26.f), 32.f, FgPalette::DarkBezel, FgPalette::RimLight);
        DrawVecText(StatsTitle, CardX + 13.f, CardY - 25.f, FgPalette::TextWhite, 13, FallbackFont, true);

        DrawPill(CardX, CardY, CardW, CardH, FgPalette::DarkCard, FLinearColor(0.24f, 0.36f, 0.46f, 0.70f));

        struct FStatLine { const TCHAR* Name; const TCHAR* Val; FLinearColor Col; };
        const FStatLine Rows[7] = {
            { FgPalette::Loc(bThai, TEXT("Health:"), TEXT("พลังชีวิต:")),
              bMoray ? TEXT("135") : TEXT("100"), FLinearColor(0.96f, 0.34f, 0.24f, 1.f) },
            { FgPalette::Loc(bThai, TEXT("Damage:"), TEXT("พลังกัด:")),
              bClown ? TEXT("8 - 13") : (bMoray ? TEXT("24 - 54") : TEXT("17 - 29")), FLinearColor(0.98f, 0.56f, 0.16f, 1.f) },
            { FgPalette::Loc(bThai, TEXT("Weight:"), TEXT("น้ำหนัก:")),
              bClown ? TEXT("0.18 KG") : (bMoray ? TEXT("28.0 KG") : TEXT("2.40 KG")), FLinearColor(0.96f, 0.88f, 0.68f, 1.f) },
            { FgPalette::Loc(bThai, TEXT("Bite speed:"), TEXT("ความเร็วกัด:")),
              bClown ? TEXT("2.4/s") : (bMoray ? TEXT("1.9/s") : TEXT("1.8/s")), FgPalette::AquaAccent },
            { FgPalette::Loc(bThai, TEXT("Max speed:"), TEXT("ความเร็วสูงสุด:")),
              bClown ? TEXT("8.2 m/s") : (bMoray ? TEXT("13.2 m/s") : TEXT("9.8 m/s")), FLinearColor(0.68f, 0.94f, 0.26f, 1.f) },
            { FgPalette::Loc(bThai, TEXT("Passive:"), TEXT("ติดตัว:")),
              bMoray ? FgPalette::Loc(bThai, TEXT("Crevice +35%"), TEXT("ซุ่มซอกหิน +35%"))
                     : (bClown ? FgPalette::Loc(bThai, TEXT("Tunnel Escape"), TEXT("มุดถ้ำหลบนักล่า"))
                               : FgPalette::Loc(bThai, TEXT("Reef Hunter"), TEXT("นักล่าแนวปะการัง"))),
              FgPalette::MorayEmerald },
            { FgPalette::Loc(bThai, TEXT("Playstyle:"), TEXT("สไตล์การเล่น:")),
              bClown ? FgPalette::Loc(bThai, TEXT("Shelter & Brood"), TEXT("หลบภัย & เลี้ยงลูก"))
                     : (bMoray ? FgPalette::Loc(bThai, TEXT("Apex Ambush"), TEXT("ซุ่มฉกระดับจ่าฝูง"))
                               : FgPalette::Loc(bThai, TEXT("Coral Predator"), TEXT("นักล่าปะการัง"))),
              FgPalette::TextWhite },
        };

        float Sy = CardY + 14.f;
        for (const FStatLine& R : Rows)
        {
            DrawVecText(R.Name, CardX + 14.f, Sy, R.Col, 14, FallbackFont, false);
            DrawVecText(R.Val, CardX + 136.f, Sy, R.Col, 14, FallbackFont, false);
            Sy += 25.f;
        }

        Sy += 10.f;
        const FString AbilTitle = FgPalette::Loc(bThai, TEXT("ACTIVE ABILITY"), TEXT("สกิลประจำสายพันธุ์"));
        const FVector2D AtSz = MeasureVecText(AbilTitle, 15, FallbackFont);
        DrawVecText(AbilTitle, CardX + (CardW - AtSz.X) * 0.5f, Sy, FgPalette::TextWhite, 15, FallbackFont, true);
        Sy += 28.f;

        UTexture2D* SkillIcon = bClown ? DartIconTexture.Get()
            : (bMoray ? CoilStrikeIconTexture.Get() : LungeIconTexture.Get());
        const float SlotSize = 60.f;
        const float SlotX = CardX + 16.f;
        DrawIconBox(SlotX, Sy, SlotSize, SkillIcon, TEXT(""), FgPalette::TextWhite, 0.f, false, FallbackFont);

        const FString AbilKey = Mode->GetKeybindLabel(ENurseryKeyAction::Ability);
        const FString SkillName = bClown
            ? FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Reef Dart"), TEXT("พุ่งหลบภัย")), *AbilKey)
            : (bMoray
                ? FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Coil Strike"), TEXT("ฉกสายฟ้า")), *AbilKey)
                : FString::Printf(TEXT("%s [%s]"), FgPalette::Loc(bThai, TEXT("Ambush Lunge"), TEXT("พุ่งกัดจู่โจม")), *AbilKey));
        const TCHAR* SkillDesc = bClown
            ? FgPalette::Loc(bThai, TEXT("Quick evade & break aggro"), TEXT("พุ่งหนีเร็ว + หลุดระยะล่านักล่า"))
            : (bMoray ? FgPalette::Loc(bThai, TEXT("Fang burst +35% ambush"), TEXT("พุ่งฉกแรง +35% + คืนสตามินา"))
                      : FgPalette::Loc(bThai, TEXT("Burst lunge & wide bite"), TEXT("พุ่งกัดระยะกว้าง + ดูดเหยื่อ")));

        DrawVecText(SkillName, SlotX + SlotSize + 14.f, Sy + 8.f,
            bClown ? FgPalette::AquaAccent : (bMoray ? FgPalette::MorayEmerald : FgPalette::GoldAccent),
            15, FallbackFont, true);
        DrawVecText(SkillDesc, SlotX + SlotSize + 14.f, Sy + 32.f, FgPalette::TextMuted, 12, FallbackFont, false);
    }

    // 5. BOTTOM-CENTER: Iconic Glowing Mouse-Clickable PLAY / DIVE Button!
    {
        const float BtnW = 286.f;
        const float BtnH = 66.f;
        const float BtnX = (W - BtnW) * 0.5f;
        const float BtnY = H - 102.f;
        const bool bHovered = MousePos.X >= BtnX && MousePos.X <= (BtnX + BtnW)
            && MousePos.Y >= BtnY && MousePos.Y <= (BtnY + BtnH);
        const float Pulse = 1.f + (bHovered ? 0.04f : 0.025f * FMath::Sin(TimeSec * 4.2f));

        Buttons.Add({BtnX, BtnY, BtnW, BtnH, FName("PlayDive"), 0});

        const FLinearColor PlayFill = bHovered
            ? FLinearColor(0.06f, 0.28f, 0.36f, 0.96f)
            : FLinearColor(0.024f, 0.14f, 0.20f, 0.92f);
        const FLinearColor PlayBorder = bHovered ? FgPalette::GoldAccent : FgPalette::AquaAccent;
        DrawPill(BtnX, BtnY, BtnW, BtnH, PlayFill, PlayBorder);
        DrawRect(FLinearColor(1.f, 1.f, 1.f, bHovered ? 0.16f : 0.08f), BtnX + 2.f, BtnY + 2.f, BtnW - 4.f, 18.f);

        const FString PlayText = FgPalette::Loc(bThai, TEXT("PLAY  /  DIVE"), TEXT("เริ่มดำน้ำ"));
        const int32 PlaySize = FMath::RoundToInt(26.f * Pulse);
        const FVector2D Psz = MeasureVecText(PlayText, PlaySize, FallbackFont);
        const float TextX = BtnX + (BtnW - Psz.X) * 0.5f + 16.f;
        const float TextY = BtnY + (BtnH - Psz.Y) * 0.5f - 1.f;

        const FVector2D TriCenter(TextX - 28.f, BtnY + BtnH * 0.5f);
        DrawRing(TriCenter, 16.f * Pulse, 2.6f, PlayBorder);
        FCanvasTriangleItem PlayTri(
            TriCenter + FVector2D(-4.5f, -7.5f) * Pulse,
            TriCenter + FVector2D(-4.5f, 7.5f) * Pulse,
            TriCenter + FVector2D(8.5f, 0.f) * Pulse,
            GWhiteTexture);
        PlayTri.SetColor(FgPalette::TextWhite);
        PlayTri.BlendMode = SE_BLEND_Translucent;
        Canvas->DrawItem(PlayTri);

        DrawVecText(PlayText, TextX, TextY, FgPalette::TextWhite, PlaySize, FallbackFont, true);

        const FString Hint = FgPalette::Loc(bThai,
            TEXT("Use mouse to select Fish, Map, Mode & Keybinds — Click PLAY to dive"),
            TEXT("ใช้เมาส์เลือกปลา แผนที่ โหมด และตั้งค่าปุ่ม — คลิก เริ่มดำน้ำ เพื่อเข้าเล่น"));
        const FVector2D Hsz = MeasureVecText(Hint, 12, FallbackFont);
        DrawVecText(Hint, (W - Hsz.X) * 0.5f, BtnY + BtnH + 8.f, FgPalette::GoldAccent, 12, FallbackFont, true);
    }

    // 6. Keybinds Modal on top (replaces active click targets cleanly when open!).
    if (Mode->IsKeybindsModalOpen())
    {
        DrawKeybindsModal(Mode, FallbackFont);
    }
}

void ANurseryHUD::DrawPauseModal(ANurseryPreviewMode* Mode, UFont* FallbackFont)
{
    if (!Mode)
        return;

    if (Mode->IsKeybindsModalOpen())
    {
        DrawKeybindsModal(Mode, FallbackFont);
        return;
    }

    const float W = Canvas->SizeX;
    const float H = Canvas->SizeY;
    const bool bThai = Mode->IsThai();

    DrawRect(FLinearColor(0.004f, 0.010f, 0.020f, 0.72f), 0.f, 0.f, W, H);

    const float ModalW = 432.f;
    const float ModalH = 382.f;
    const float Mx = (W - ModalW) * 0.5f;
    const float My = (H - ModalH) * 0.5f;
    DrawPill(Mx, My, ModalW, ModalH, FgPalette::DarkBezel, FgPalette::AquaAccent);
    DrawRect(FLinearColor(0.24f, 0.92f, 0.96f, 0.10f), Mx + 1.f, My + 1.f, ModalW - 2.f, 68.f);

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
    float By = My + 88.f;

    DrawClickButton(BtnX, By, BtnW, 50.f,
        FgPalette::Loc(bThai, TEXT("RESUME DIVE"), TEXT("เล่นต่อ")),
        FString::Printf(TEXT("[%s]"), *Mode->GetKeybindLabel(ENurseryKeyAction::Pause)),
        FName("ResumeDive"), 0, true, FgPalette::AquaAccent, FallbackFont, 16);
    By += 64.f;

    DrawClickButton(BtnX, By, BtnW, 50.f,
        FgPalette::Loc(bThai, TEXT("KEYBINDS & CONTROLS"), TEXT("ตั้งค่าปุ่มควบคุม")),
        FgPalette::Loc(bThai, TEXT("Customize every swim, bite & ability key"), TEXT("ตั้งค่าปุ่มว่าย กัด กลืน และสกิลทุกปุ่ม")),
        FName("OpenKeybinds"), 0, false, FgPalette::GoldAccent, FallbackFont, 16);
    By += 64.f;

    DrawClickButton(BtnX, By, BtnW, 54.f,
        FgPalette::Loc(bThai, TEXT("RETURN TO MAIN HUB"), TEXT("กลับหน้าเมนูหลัก")),
        FgPalette::Loc(bThai, TEXT("Change Fish Species, Ocean Map, or Game Mode"), TEXT("ออกไปเลือกชนิดปลา แผนที่ หรือโหมดใหม่")),
        FName("ReturnHub"), 0, false, FgPalette::MorayEmerald, FallbackFont, 16);
    By += 68.f;

    DrawClickButton(BtnX, By, BtnW, 46.f,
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

    APlayerController* PC = GetOwningPlayerController();
    ANurserySwimmer* Player = PC ? Cast<ANurserySwimmer>(PC->GetPawn()) : nullptr;
    ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Player || !Mode)
        return;

    const ENurserySessionState Session = Mode->GetSessionState();
    if (Session != ENurserySessionState::Playing && PC)
    {
        float Mx = -9999.f, My = -9999.f;
        if (PC->GetMousePosition(Mx, My))
            MousePos = FVector2D(Mx, My);
        else
            MousePos = FVector2D(-9999.f, -9999.f);
    }
    else
    {
        MousePos = FVector2D(-9999.f, -9999.f);
    }

    UFont* FallbackFont = GEngine ? GEngine->GetSmallFont() : nullptr;
    const bool bThai = Mode->IsThai();

    const float DepthM = FMath::Max(0.f, (100.f - Player->GetActorLocation().Z) * 0.01f);
    NurseryAudio::UpdateUnderwaterAmbience(GetWorld(), DepthM, Session != ENurserySessionState::Playing);

    // 1. Open-Center Mouse-Driven Title / Fish Select Hub.
    if (Session == ENurserySessionState::Title)
    {
        DrawTitleHub(Player, Mode, FallbackFont);
        ProcessMenuMouseAndRebind(PC, Player, Mode);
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

    // 3. Minimalist Top-Left Stat / Objective Whisper (crisp GPU vector font, bilingual TH/EN!).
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

    // 4. Minimalist Top-Right Pills (Gold Biomass Coin + Timed Score + Optional FPS!).
    {
        float RightX = Canvas->SizeX - 20.f;
        if (Mode->IsPerfVisible())
        {
            const float FrameMs = FMath::Max(0.1f, Mode->GetSmoothedFrameMs());
            const FString FpsStr = FString::Printf(TEXT("FPS: %.0f"), 1000.f / FrameMs);
            const FVector2D Fsz = MeasureVecText(FpsStr, 15, FallbackFont);
            RightX -= (Fsz.X + 20.f);
            DrawPill(RightX, 14.f, Fsz.X + 20.f, 28.f, FgPalette::DarkCard, FgPalette::RimLight);
            DrawVecText(FpsStr, RightX + 10.f, 18.f, FgPalette::TextWhite, 15, FallbackFont, false);
            RightX -= 10.f;
        }
        {
            const FString BioStr = FString::FromInt(Player->GetBiomassScore());
            const FVector2D Bsz = MeasureVecText(BioStr, 16, FallbackFont);
            const float PillW = Bsz.X + 38.f;
            RightX -= PillW;
            DrawPill(RightX, 14.f, PillW, 28.f, FgPalette::DarkCard, FgPalette::GoldAccent);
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
            DrawPill(RightX, 14.f, Tsz.X + 22.f, 28.f, FgPalette::DarkCard, FgPalette::GoldAccent);
            DrawVecText(TimeStr, RightX + 11.f, 18.f, FgPalette::GoldAccent, 15, FallbackFont, false);
        }
    }

    // 5. Sculpted Bottom-Center Gauge Cluster!
    DrawBottomCenterCluster(Player, Mode, FallbackFont);

    // 6. World-Projected Shelter, Den & Guide Markers.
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

    // 7. Contextual Eat / Hold Prompts using live bound keys!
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

    // 8. Top-Center Victory / Evolution / Threat Banner.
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
        const FString Banner = FString::Printf(TEXT("%s %d/100  ·  [R]"), FgPalette::Loc(bThai, TEXT("TIME UP · SCORE"), TEXT("หมดเวลา · คะแนน")), Mode->GetTimedScore(Player));
        const FVector2D Tsz = MeasureVecText(Banner, 24, FallbackFont);
        DrawVecText(Banner, (Canvas->SizeX - Tsz.X) * 0.5f, 38.f, FgPalette::HealthRed, 24, FallbackFont, true);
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
        DrawVecText(FString::FromInt(Popup.Amount), ScreenPos.X, ScreenPos.Y - (1.f - Alpha) * 36.f,
            FLinearColor(1.f, 0.86f, 0.28f, Alpha), 22, FallbackFont, true);
    }

    // 10. Pause Modal (Mouse-Clickable + Keybinds Modal!).
    if (Session == ENurserySessionState::Paused)
    {
        DrawPauseModal(Mode, FallbackFont);
        ProcessMenuMouseAndRebind(PC, Player, Mode);
        return;
    }

    // 11. Toggleable Dynamic Controls Overlay ([H]).
    if (Mode->IsHelpVisible())
    {
        const float Hx = 20.f;
        const float Hy = 94.f;
        DrawPill(Hx, Hy, 460.f, 236.f, FgPalette::DarkBezel, FgPalette::RimLight);
        DrawVecText(FString::Printf(TEXT("%s  ([%s] %s)"),
            FgPalette::Loc(bThai, TEXT("CONTROLS"), TEXT("ปุ่มควบคุม")),
            *HelpKey, FgPalette::Loc(bThai, TEXT("CLOSE"), TEXT("ปิด"))),
            Hx + 14.f, Hy + 10.f, FgPalette::GoldAccent, 15, FallbackFont, false);

        const FString MoveLine = FString::Printf(TEXT("[%s/%s/%s/%s] %s  |  [%s/%s] %s"),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimForward),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimBackward),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SteerLeft),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SteerRight),
            FgPalette::Loc(bThai, TEXT("Swim & Steer"), TEXT("ว่ายและเลี้ยว")),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimUp),
            *Mode->GetKeybindLabel(ENurseryKeyAction::SwimDown),
            FgPalette::Loc(bThai, TEXT("Up/Down"), TEXT("ขึ้น/ลง")));
        DrawVecText(MoveLine, Hx + 14.f, Hy + 40.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] %s"),
            *Mode->GetKeybindLabel(ENurseryKeyAction::Sprint),
            FgPalette::Loc(bThai, TEXT("Sprint"), TEXT("เร่งว่าย")),
            *BiteKey,
            FgPalette::Loc(bThai, TEXT("Bite / Hold Prey"), TEXT("กัด / คาบเหยื่อ"))),
            Hx + 14.f, Hy + 66.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] %s"),
            *SwallowKey,
            FgPalette::Loc(bThai, TEXT("Swallow / Eat"), TEXT("กลืน / กินอาหาร")),
            *InteractKey,
            FgPalette::Loc(bThai, TEXT("Tend Nest"), TEXT("วางไข่ / ป้อนลูกปลา"))),
            Hx + 14.f, Hy + 92.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s"),
            *AbilKey,
            FgPalette::Loc(bThai, TEXT("Species Ability (Lunge / Dart / Coil)"), TEXT("สกิลสายพันธุ์ (พุ่งกัด / พุ่งหนี / ฉก)"))),
            Hx + 14.f, Hy + 118.f, FgPalette::GoldAccent, 13, FallbackFont, false);

        DrawVecText(FgPalette::Loc(bThai, TEXT("Mouse Wheel : Zoom camera in / out"), TEXT("ลูกกลิ้งเมาส์ : ซูมกล้องเข้า-ออก")),
            Hx + 14.f, Hy + 144.f, FgPalette::TextWhite, 13, FallbackFont, false);

        DrawVecText(FString::Printf(TEXT("[%s] %s  |  [%s] FPS"),
            *PauseKey,
            FgPalette::Loc(bThai, TEXT("Pause & Keybinds Menu"), TEXT("พักเกม & ตั้งค่าปุ่ม")),
            *Mode->GetKeybindLabel(ENurseryKeyAction::PerfFps)),
            Hx + 14.f, Hy + 170.f, FgPalette::AquaAccent, 13, FallbackFont, false);

        DrawVecText(FgPalette::Loc(bThai,
            TEXT("Tip: Press Pause -> Main Hub to change Fish, Map, or Mode"),
            TEXT("หมายเหตุ: กดพักเกม -> กลับหน้าหลัก เพื่อเปลี่ยนปลา แผนที่ หรือโหมด")),
            Hx + 14.f, Hy + 198.f, FgPalette::MorayEmerald, 12, FallbackFont, false);
    }
}
