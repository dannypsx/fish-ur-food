#include "NurseryHUD.h"

#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "GameFramework/PlayerController.h"
#include "NurseryPreviewMode.h"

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

    // Micro-shake on bite impact for tactile Feed and Grow crunch!
    const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
    const FVector2D Shake = Impact > 0.15f
        ? FVector2D(FMath::Sin(Time * 95.f) * Impact * 4.5f, FMath::Cos(Time * 112.f) * Impact * 3.8f)
        : FVector2D::ZeroVector;
    const FVector2D Origin = Centre + Shake;

    const FLinearColor OutlineColor(0.014f, 0.055f, 0.070f, Color.A * 0.90f);
    const float ScaleBoost = 1.f + Impact * 0.22f;

    // Curved predator jaw arc: 6 sharp teeth per row with prominent outer canines.
    for (int32 Side = -1; Side <= 1; Side += 2)
    {
        for (int32 Slot = 0; Slot < 6; ++Slot)
        {
            const float T = (Slot - 2.5f); // -2.5 .. +2.5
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

    // Expanding shockwave ring + corner bite sparks on contact!
    if (Impact > 0.05f)
    {
        const float Expand = 1.f - Impact;
        const float RingRadius = FMath::Lerp(16.f, 52.f, Expand);
        DrawRing(Origin, RingRadius, 2.4f * Impact + 0.8f,
            FLinearColor(1.f, 0.78f, 0.36f, Impact * 0.85f));
    }
}

void ANurseryHUD::DrawBar(float X, float Y, float Width, float Height, float Fraction,
    const FLinearColor& FillColor, const FString& Label)
{
    const float Clamped = FMath::Clamp(Fraction, 0.f, 1.f);
    DrawRect(FLinearColor(0.02f, 0.06f, 0.09f, 0.72f), X, Y, Width, Height);
    if (Clamped > 0.f)
    {
        DrawRect(FillColor, X + 2.f, Y + 2.f, (Width - 4.f) * Clamped, Height - 4.f);
    }
    DrawText(Label, FLinearColor(0.92f, 0.97f, 1.f, 0.95f), X + Width + 10.f, Y - 1.f,
        GEngine ? GEngine->GetSmallFont() : nullptr, 1.0f);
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

    // Title / Species & Mode Selection Screen (matches Unity Dive.Presentation left glass panel).
    if (Mode->GetSessionState() == ENurserySessionState::Title)
    {
        const float PanelW = FMath::Clamp(Canvas->SizeX * 0.34f, 360.f, 460.f);
        DrawRect(FLinearColor(0.012f, 0.031f, 0.048f, 0.90f), 0.f, 0.f, PanelW, Canvas->SizeY);
        DrawRect(FLinearColor(0.012f, 0.031f, 0.048f, 0.35f), PanelW, 0.f, 80.f, Canvas->SizeY);

        const float X = 32.f;
        float Y = 42.f;
        DrawText(TEXT("FISH UR FOOD"), FLinearColor(0.93f, 0.97f, 0.98f, 1.f), X, Y, LargeFont, 1.35f);
        Y += 38.f;
        DrawText(TEXT("ANDAMAN NURSERY REEF  (UNREAL PREVIEW)"), FLinearColor(0.47f, 0.95f, 0.83f, 0.92f), X, Y, SmallFont, 1.0f);
        Y += 42.f;

        // Mode selector
        DrawText(TEXT("MODE  ([M] Cycle)"), FLinearColor(0.63f, 0.77f, 0.80f, 0.95f), X, Y, SmallFont, 1.0f);
        Y += 22.f;
        const TCHAR* Modes[] = { TEXT("Nursery"), TEXT("Free Swim"), TEXT("Timed 10:00") };
        const int32 ActiveModeIdx = static_cast<int32>(Mode->GetDiveMode());
        for (int32 i = 0; i < 3; ++i)
        {
            const float TabW = (PanelW - 76.f) / 3.f;
            const float TabX = X + i * (TabW + 6.f);
            const bool bSel = (i == ActiveModeIdx);
            DrawRect(bSel ? FLinearColor(0.14f, 0.44f, 0.46f, 0.95f) : FLinearColor(0.04f, 0.09f, 0.12f, 0.88f),
                TabX, Y, TabW, 30.f);
            DrawText(Modes[i], bSel ? FLinearColor(0.95f, 1.f, 0.98f, 1.f) : FLinearColor(0.68f, 0.80f, 0.84f, 0.9f),
                TabX + 10.f, Y + 7.f, SmallFont, 1.0f);
        }
        Y += 50.f;

        // Species selector
        DrawText(TEXT("SPECIES  ([Tab] Switch)"), FLinearColor(0.63f, 0.77f, 0.80f, 0.95f), X, Y, SmallFont, 1.0f);
        Y += 24.f;
        const bool bHind = !Player->IsClownfish();
        DrawRect(bHind ? FLinearColor(0.24f, 0.14f, 0.08f, 0.92f) : FLinearColor(0.04f, 0.08f, 0.11f, 0.85f),
            X, Y, PanelW - 64.f, 72.f);
        const FString HindTitle = Mode->IsCoralHindCleared()
            ? TEXT("Coral hind  (Predator)  [CLEARED]")
            : TEXT("Coral hind  (Predator)");
        DrawText(HindTitle, bHind ? FLinearColor(1.f, 0.78f, 0.50f, 1.f) : FLinearColor(0.68f, 0.78f, 0.82f, 0.85f),
            X + 14.f, Y + 10.f, MediumFont, 1.0f);
        DrawText(TEXT("Hunt juvenile chromis, tear carcasses, claim the deep den."),
            FLinearColor(0.76f, 0.86f, 0.90f, 0.9f), X + 14.f, Y + 36.f, SmallFont, 0.95f);
        Y += 84.f;

        DrawRect(!bHind ? FLinearColor(0.10f, 0.24f, 0.22f, 0.92f) : FLinearColor(0.04f, 0.08f, 0.11f, 0.85f),
            X, Y, PanelW - 64.f, 72.f);
        const FString ClownTitle = Mode->IsClownfishCleared()
            ? TEXT("Ocellaris clownfish  (Forager)  [CLEARED]")
            : TEXT("Ocellaris clownfish  (Forager)");
        DrawText(ClownTitle, !bHind ? FLinearColor(0.55f, 1.f, 0.82f, 1.f) : FLinearColor(0.68f, 0.78f, 0.82f, 0.85f),
            X + 14.f, Y + 10.f, MediumFont, 1.0f);
        DrawText(TEXT("Forage zooplankton, shelter from predators, raise 3 fry."),
            FLinearColor(0.76f, 0.86f, 0.90f, 0.9f), X + 14.f, Y + 36.f, SmallFont, 0.95f);
        Y += 86.f;

        if (Mode->GetBestTimedScore() > 0)
        {
            DrawText(FString::Printf(TEXT("BEST TIMED SCORE: %d / 100"), Mode->GetBestTimedScore()),
                FLinearColor(0.95f, 0.84f, 0.44f, 0.96f), X, Y, SmallFont, 1.0f);
            Y += 24.f;
        }
        else
        {
            Y += 12.f;
        }

        // Dive call-to-action
        DrawRect(FLinearColor(0.47f, 0.95f, 0.83f, 0.96f), X, Y, PanelW - 64.f, 44.f);
        DrawText(TEXT("DIVE   [Enter / Space / Click]"), FLinearColor(0.02f, 0.06f, 0.08f, 1.f),
            X + 20.f, Y + 12.f, MediumFont, 1.1f);
        return;
    }

    // Subtle crimson edge vignette when bitten by a rival predator or den guard.
    if (Player->GetOuchTime() > 0.f)
    {
        const float Alpha = FMath::Clamp(Player->GetOuchTime() / 0.48f, 0.f, 1.f) * 0.34f;
        const FLinearColor HurtColor(0.85f, 0.10f, 0.12f, Alpha);
        const float Edge = 26.f;
        DrawRect(HurtColor, 0.f, 0.f, Canvas->SizeX, Edge);
        DrawRect(HurtColor, 0.f, Canvas->SizeY - Edge, Canvas->SizeX, Edge);
        DrawRect(HurtColor, 0.f, Edge, Edge, Canvas->SizeY - Edge * 2.f);
        DrawRect(HurtColor, Canvas->SizeX - Edge, Edge, Edge, Canvas->SizeY - Edge * 2.f);
    }

    // Top-left status bars (center of screen stays clear while swimming).
    const float MarginX = 24.f;
    float Y = 22.f;
    const float BarW = 168.f;
    const float BarH = 14.f;

    DrawBar(MarginX, Y, BarW, BarH, Player->GetHealth() / FMath::Max(1.f, Player->GetMaxHealth()),
        FLinearColor(0.84f, 0.23f, 0.20f, 0.95f),
        FString::Printf(TEXT("HP  %.0f / %.0f"), Player->GetHealth(), Player->GetMaxHealth()));
    Y += 22.f;

    DrawBar(MarginX, Y, BarW, BarH, Player->GetStamina() / 100.f,
        FLinearColor(0.92f, 0.74f, 0.22f, 0.95f),
        FString::Printf(TEXT("STA %.0f%%"), Player->GetStamina()));
    Y += 22.f;

    DrawBar(MarginX, Y, BarW, BarH, Player->GetGut() / NurseryRules::StomachCapacity,
        FLinearColor(0.90f, 0.46f, 0.16f, 0.95f),
        FString::Printf(TEXT("GUT %.0f%%"), (Player->GetGut() / NurseryRules::StomachCapacity) * 100.f));
    Y += 22.f;

    const int32 Stage = Player->GetStage();
    const EPlayerSpecies PlayerSpecies = Player->GetPlayerSpecies();
    const float PrevThreshold = NurseryRules::StageNutritionThreshold(Stage, PlayerSpecies);
    const float NextThreshold = NurseryRules::StageNutritionThreshold(Stage + 1, PlayerSpecies);
    const float GrowthFrac = NextThreshold > PrevThreshold
        ? (Player->GetDigested() - PrevThreshold) / (NextThreshold - PrevThreshold)
        : 1.f;
    DrawBar(MarginX, Y, BarW, BarH, GrowthFrac,
        FLinearColor(0.16f, 0.78f, 0.68f, 0.95f),
        FString::Printf(TEXT("STAGE %d  (DMG %d)"), Stage, Player->GetBiteDamage()));

    // Top-right concise objective / species / mode header.
    const TCHAR* SpeciesLabel = Player->IsClownfish() ? TEXT("Ocellaris clownfish") : TEXT("Coral hind");
    const TCHAR* ModeLabel = Mode->GetDiveMode() == ENurseryDiveMode::FreeSwim ? TEXT("Free Swim")
        : Mode->GetDiveMode() == ENurseryDiveMode::Timed ? TEXT("Timed") : TEXT("Nursery");
    const FString Header = FString::Printf(TEXT("%s  |  %s  |  Stage %d  |  [Tab] Fish  [M] Mode  [H] Help"),
        SpeciesLabel, ModeLabel, Stage);
    const FString Objective = Mode->GetObjectiveText(Player);
    const float RightX = FMath::Max(320.f, Canvas->SizeX - 500.f);
    DrawRect(FLinearColor(0.02f, 0.06f, 0.09f, 0.62f), RightX - 12.f, 18.f, 488.f, 52.f);
    DrawText(Header, FLinearColor(0.96f, 0.84f, 0.62f, 0.98f), RightX, 24.f, SmallFont, 1.0f);
    DrawText(Objective, FLinearColor(0.84f, 0.95f, 1.f, 0.95f), RightX, 44.f, SmallFont, 1.0f);

    // Timed mode countdown & score badge.
    if (Mode->GetDiveMode() == ENurseryDiveMode::Timed)
    {
        const int32 TotalSec = FMath::CeilToInt(FMath::Max(0.f, Mode->GetTimedRemaining()));
        const int32 Min = TotalSec / 60;
        const int32 Sec = TotalSec % 60;
        DrawRect(FLinearColor(0.04f, 0.14f, 0.22f, 0.80f), RightX - 12.f, 76.f, 230.f, 24.f);
        DrawText(FString::Printf(TEXT("TIME %02d:%02d  |  SCORE %d / 100"), Min, Sec, Mode->GetTimedScore(Player)),
            FLinearColor(0.76f, 0.94f, 1.f, 1.f), RightX, 80.f, SmallFont, 1.0f);
    }

    // Clownfish shelter / nest status badges.
    if (Player->IsClownfish() && !Mode->IsRoundWon())
    {
        if (Mode->IsPlayerInShelter(Player->GetActorLocation()))
        {
            DrawRect(FLinearColor(0.05f, 0.30f, 0.22f, 0.75f), MarginX, Y + 24.f, 168.f, 20.f);
            DrawText(TEXT("SAFE IN SHELTER"), FLinearColor(0.55f, 1.f, 0.76f, 1.f), MarginX + 8.f, Y + 26.f, SmallFont, 1.0f);
        }
        if (Mode->IsNestUnderThreat())
        {
            DrawRect(FLinearColor(0.45f, 0.08f, 0.08f, 0.85f), RightX - 12.f, 76.f, 240.f, 24.f);
            DrawText(TEXT("NEST UNDER THREAT! RETURN"), FLinearColor(1.f, 0.65f, 0.55f, 1.f), RightX, 80.f, SmallFont, 1.0f);
        }
        else if (Mode->GetNestState() == ENestState::Eggs)
        {
            DrawRect(FLinearColor(0.18f, 0.14f, 0.04f, 0.75f), RightX - 12.f, 76.f, 210.f, 24.f);
            DrawText(FString::Printf(TEXT("EGGS HATCHING: %.1fs"), Mode->GetEggTimeRemaining()),
                FLinearColor(1.f, 0.86f, 0.45f, 1.f), RightX, 80.f, SmallFont, 1.0f);
        }
        else if (Mode->GetNestState() == ENestState::Fry)
        {
            DrawRect(FLinearColor(0.04f, 0.22f, 0.18f, 0.78f), RightX - 12.f, 76.f, 260.f, 24.f);
            DrawText(FString::Printf(TEXT("FRY FED %d/3  |  FOOD %d/3 ([F] FEED)"),
                Mode->GetBroodFed(), Mode->GetProvisions()),
                FLinearColor(0.65f, 1.f, 0.82f, 1.f), RightX, 80.f, SmallFont, 1.0f);
        }
    }

    // Rival warning & hideout screen indicator when contesting carcass.
    if (Mode->IsRivalContesting())
    {
        const FVector ScreenPos = Project(Mode->GetHideoutLocation());
        if (ScreenPos.Z > 0.f)
        {
            const float MarkerX = FMath::Clamp(ScreenPos.X, 60.f, Canvas->SizeX - 180.f);
            const float MarkerY = FMath::Clamp(ScreenPos.Y, 80.f, Canvas->SizeY - 60.f);
            DrawRect(FLinearColor(0.06f, 0.34f, 0.22f, 0.78f), MarkerX - 6.f, MarkerY - 6.f, 148.f, 24.f);
            DrawText(TEXT("SHELTER (HIDE)"), FLinearColor(0.45f, 1.f, 0.68f, 1.f), MarkerX, MarkerY - 2.f, SmallFont, 1.0f);
        }
    }

    // Stage 3 Den marker & right-edge vertical Den Hold bar (0 -> 12s) for Coral hind in Nursery mode.
    if (Mode->GetDiveMode() == ENurseryDiveMode::Nursery && !Player->IsClownfish() && Stage == 3 && !Mode->IsRoundWon())
    {
        const FVector DenScreen = Project(Mode->GetDenLocation());
        if (DenScreen.Z > 0.f)
        {
            const float MarkerX = FMath::Clamp(DenScreen.X, 60.f, Canvas->SizeX - 170.f);
            const float MarkerY = FMath::Clamp(DenScreen.Y, 80.f, Canvas->SizeY - 60.f);
            const FString DenLabel = Mode->IsDenGuardCleared() ? TEXT("DEN (HOLD 12s)") : TEXT("DEN (GUARDED)");
            DrawRect(FLinearColor(0.32f, 0.22f, 0.04f, 0.80f), MarkerX - 6.f, MarkerY - 6.f, 144.f, 24.f);
            DrawText(DenLabel, FLinearColor(1.f, 0.84f, 0.36f, 1.f), MarkerX, MarkerY - 2.f, SmallFont, 1.0f);
        }

        const float HoldFrac = FMath::Clamp(Mode->GetDenHoldTime() / NurseryRules::DenHoldRequiredSeconds, 0.f, 1.f);
        const float BarRightX = Canvas->SizeX - 42.f;
        const float BarTopY = Canvas->SizeY * 0.30f;
        const float BarHeight = Canvas->SizeY * 0.40f;
        DrawRect(FLinearColor(0.02f, 0.06f, 0.09f, 0.78f), BarRightX, BarTopY, 18.f, BarHeight);
        if (HoldFrac > 0.f)
        {
            const float FillH = (BarHeight - 4.f) * HoldFrac;
            DrawRect(FLinearColor(0.95f, 0.74f, 0.20f, 0.96f),
                BarRightX + 2.f, BarTopY + BarHeight - 2.f - FillH, 14.f, FillH);
        }
        DrawText(FString::Printf(TEXT("DEN %.1fs"), Mode->GetDenHoldTime()),
            FLinearColor(1.f, 0.88f, 0.45f, 0.95f), BarRightX - 62.f, BarTopY + BarHeight + 6.f, SmallFont, 1.0f);
    }

    // Bottom-center swallow prompt only when an edible target is within mouth reach.
    const FMealPrompt Meal = Mode->QueryPlayerMeal(Player);
    if (Meal.bAvailable && !Mode->IsRoundWon())
    {
        const FString Prompt = FString::Printf(TEXT("[RMB] %s"), *Meal.Label);
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(Prompt, TextW, TextH, MediumFont, 1.0f);
        const float PromptX = (Canvas->SizeX - TextW) * 0.5f;
        const float PromptY = Canvas->SizeY - 72.f;
        DrawRect(FLinearColor(0.02f, 0.08f, 0.11f, 0.76f), PromptX - 14.f, PromptY - 6.f, TextW + 28.f, TextH + 12.f);
        DrawText(Prompt, FLinearColor(0.68f, 1.f, 0.80f, 1.f), PromptX, PromptY, MediumFont, 1.0f);
    }

    // Victory / Time-Up banner.
    if (Mode->IsRoundWon())
    {
        const FString Banner = Mode->GetDiveMode() == ENurseryDiveMode::Timed
            ? FString::Printf(TEXT("TIMED VICTORY!  SCORE %d / 100  -  Press [R] to play again"), Mode->GetTimedScore(Player))
            : Player->IsClownfish()
                ? TEXT("STAGE 4 REACHED  -  BROOD RAISED!  Press [R] to play again")
                : TEXT("STAGE 4 REACHED  -  DEN CLAIMED!  Press [R] to play again");
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(Banner, TextW, TextH, MediumFont, 1.15f);
        const float BannerX = (Canvas->SizeX - TextW) * 0.5f;
        DrawRect(FLinearColor(0.06f, 0.28f, 0.20f, 0.88f), BannerX - 20.f, 84.f, TextW + 40.f, TextH + 18.f);
        DrawText(Banner, FLinearColor(0.86f, 1.f, 0.72f, 1.f), BannerX, 92.f, MediumFont, 1.15f);
    }
    else if (Mode->IsRoundLost())
    {
        const FString Banner = FString::Printf(TEXT("TIME UP!  FINAL SCORE %d / 100  -  Press [R] to retry"),
            Mode->GetTimedScore(Player));
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(Banner, TextW, TextH, MediumFont, 1.15f);
        const float BannerX = (Canvas->SizeX - TextW) * 0.5f;
        DrawRect(FLinearColor(0.36f, 0.08f, 0.08f, 0.88f), BannerX - 20.f, 84.f, TextW + 40.f, TextH + 18.f);
        DrawText(Banner, FLinearColor(1.f, 0.78f, 0.66f, 1.f), BannerX, 92.f, MediumFont, 1.15f);
    }
    else if (Player->GetGrowthBannerTime() > 0.f)
    {
        const FString Banner = FString::Printf(TEXT("STAGE %d REACHED  -  BITE DAMAGE %d"),
            Stage, Player->GetBiteDamage());
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(Banner, TextW, TextH, MediumFont, 1.15f);
        const float BannerX = (Canvas->SizeX - TextW) * 0.5f;
        DrawRect(FLinearColor(0.04f, 0.24f, 0.22f, 0.85f), BannerX - 18.f, 84.f, TextW + 36.f, TextH + 16.f);
        DrawText(Banner, FLinearColor(0.72f, 1.f, 0.88f, 1.f), BannerX, 90.f, MediumFont, 1.15f);
    }

    // First-meal / Plankton / Nest subtle pin marker (matches Unity DrawFirstMealMarker).
    FVector GuideWorld = FVector::ZeroVector;
    FString GuideLabel;
    FLinearColor GuideColor;
    if (Mode->TryGetGuideWaypoint(Player, GuideWorld, GuideLabel, GuideColor))
    {
        const FVector Screen = Project(GuideWorld + FVector(0.f, 0.f, 24.f));
        if (Screen.Z > 0.f && Screen.X > 40.f && Screen.X < Canvas->SizeX - 120.f
            && Screen.Y > 60.f && Screen.Y < Canvas->SizeY - 60.f)
        {
            DrawRect(FLinearColor(0.025f, 0.055f, 0.071f, 0.85f), Screen.X - 6.f, Screen.Y - 6.f, 12.f, 12.f);
            DrawRect(GuideColor, Screen.X - 3.f, Screen.Y - 3.f, 6.f, 6.f);
            DrawText(GuideLabel, GuideColor, Screen.X + 10.f, Screen.Y - 7.f, SmallFont, 0.92f);
        }
    }

    // High-impact Feed and Grow bite teeth crosshair (active bite OR clamping held prey).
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

    // Contracting cyan suction ring on RMB swallow/suction pulse.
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

    // Holding prey status bar at bottom-center.
    if (Mode->IsHoldingPrey() && !Mode->IsRoundWon())
    {
        const FString HoldText = FString::Printf(TEXT("HOLDING %s  —  [RMB] SWALLOW  |  RELEASE [LMB] TO DROP"),
            *Mode->GetHeldPreyName().ToUpper());
        float TextW = 0.f, TextH = 0.f;
        GetTextSize(HoldText, TextW, TextH, SmallFont, 1.0f);
        const float HoldX = (Canvas->SizeX - TextW) * 0.5f;
        const float HoldY = Canvas->SizeY - 108.f;
        DrawRect(FLinearColor(0.24f, 0.14f, 0.04f, 0.86f), HoldX - 14.f, HoldY - 5.f, TextW + 28.f, TextH + 10.f);
        DrawText(HoldText, FLinearColor(1.f, 0.84f, 0.46f, 1.f), HoldX, HoldY, SmallFont, 1.0f);
    }

    // World-projected damage numbers on living fish hits only.
    for (const FDamagePopup& Popup : Mode->GetDamagePopups())
    {
        const FVector ScreenPos = Project(Popup.WorldLocation + FVector(0.f, 0.f, 28.f));
        if (ScreenPos.Z <= 0.f)
            continue;
        const float Alpha = FMath::Clamp(Popup.TimeRemaining / 0.58f, 0.f, 1.f);
        DrawText(FString::FromInt(Popup.Amount), FLinearColor(1.f, 0.86f, 0.34f, Alpha),
            ScreenPos.X, ScreenPos.Y - (1.f - Alpha) * 28.f, MediumFont, 1.25f);
    }

    // Pause overlay when paused ([P]).
    if (Mode->GetSessionState() == ENurserySessionState::Paused)
    {
        DrawRect(FLinearColor(0.01f, 0.03f, 0.05f, 0.68f), 0.f, 0.f, Canvas->SizeX, Canvas->SizeY);
        const float BoxW = 420.f, BoxH = 220.f;
        const float BoxX = (Canvas->SizeX - BoxW) * 0.5f;
        const float BoxY = (Canvas->SizeY - BoxH) * 0.5f;
        DrawRect(FLinearColor(0.03f, 0.07f, 0.10f, 0.94f), BoxX, BoxY, BoxW, BoxH);
        DrawText(TEXT("PAUSED"), FLinearColor(0.95f, 0.98f, 1.f, 1.f), BoxX + 165.f, BoxY + 18.f, MediumFont, 1.25f);
        DrawText(TEXT("[P / Enter]   Resume Dive"), FLinearColor(0.55f, 1.f, 0.84f, 1.f), BoxX + 36.f, BoxY + 66.f, SmallFont, 1.05f);
        DrawText(TEXT("[R]           Restart Round"), FLinearColor(0.88f, 0.94f, 0.98f, 0.95f), BoxX + 36.f, BoxY + 94.f, SmallFont, 1.05f);
        DrawText(TEXT("[Backspace]   Return to Title Menu"), FLinearColor(0.88f, 0.94f, 0.98f, 0.95f), BoxX + 36.f, BoxY + 122.f, SmallFont, 1.05f);
        DrawText(TEXT("WASD + Mouse: Swim | Shift: Sprint | LMB: Bite | RMB: Swallow | F: Nest"),
            FLinearColor(0.64f, 0.78f, 0.84f, 0.92f), BoxX + 20.f, BoxY + 174.f, SmallFont, 0.88f);
        return;
    }

    // Toggleable controls help overlay (bottom-left, center remains clear).
    if (Mode->IsHelpVisible())
    {
        const float HelpX = 24.f;
        const float HelpY = Canvas->SizeY - 196.f;
        DrawRect(FLinearColor(0.02f, 0.06f, 0.09f, 0.84f), HelpX, HelpY, 370.f, 172.f);
        DrawText(TEXT("CONTROLS  ([H] Close)"), FLinearColor(0.96f, 0.86f, 0.54f, 1.f), HelpX + 12.f, HelpY + 10.f, SmallFont, 1.05f);
        DrawText(TEXT("W/S + Mouse/AD: Swim & steer | Shift: Sprint | Wheel: Zoom"), FLinearColor(0.9f, 0.96f, 1.f, 0.95f), HelpX + 12.f, HelpY + 36.f, SmallFont, 1.0f);
        DrawText(TEXT("Left Click    : Bite prey or tear carcass"), FLinearColor(0.9f, 0.96f, 1.f, 0.95f), HelpX + 12.f, HelpY + 58.f, SmallFont, 1.0f);
        DrawText(TEXT("Right Click   : Swallow whole / eat flesh / plankton"), FLinearColor(0.9f, 0.96f, 1.f, 0.95f), HelpX + 12.f, HelpY + 80.f, SmallFont, 1.0f);
        DrawText(TEXT("F             : Lay eggs & feed fry (Clownfish)"), FLinearColor(0.9f, 0.96f, 1.f, 0.95f), HelpX + 12.f, HelpY + 102.f, SmallFont, 1.0f);
        DrawText(TEXT("Tab / M / R   : Switch Fish / Cycle Mode / Restart"), FLinearColor(0.9f, 0.96f, 1.f, 0.95f), HelpX + 12.f, HelpY + 124.f, SmallFont, 1.0f);
        DrawText(TEXT("Modes         : Nursery | Free Swim | Timed (10:00)"), FLinearColor(0.68f, 0.92f, 0.88f, 0.95f), HelpX + 12.f, HelpY + 146.f, SmallFont, 1.0f);
    }

    // Live FPS / Frame-Time telemetry pill ([F3] toggle) for 1080p Unreal vs Unity benchmark.
    if (Mode->IsPerfVisible())
    {
        const float FrameMs = FMath::Max(0.1f, Mode->GetSmoothedFrameMs());
        const float Fps = 1000.f / FrameMs;
        const float DepthM = FMath::Max(0.f, (100.f - Player->GetActorLocation().Z) * 0.01f);
        const FString PerfText = FString::Printf(
            TEXT("FPS %.0f  |  %.1f ms (max %.1f ms)  |  Fish %d  |  Depth %.1fm"),
            Fps, FrameMs, Mode->GetWorstFrameMs(), Mode->GetLivingFishCount(), DepthM);
        const float PillW = 420.f;
        const float PillX = Canvas->SizeX - PillW - 20.f;
        const float PillY = Canvas->SizeY - 34.f;
        DrawRect(FLinearColor(0.02f, 0.05f, 0.08f, 0.82f), PillX, PillY, PillW, 22.f);
        DrawText(PerfText, FLinearColor(0.68f, 0.96f, 0.84f, 0.98f), PillX + 10.f, PillY + 4.f, SmallFont, 0.92f);
    }
}
