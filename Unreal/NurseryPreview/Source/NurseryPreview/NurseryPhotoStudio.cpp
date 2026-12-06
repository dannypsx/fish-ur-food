#include "NurseryPreviewMode.h"
#include "NurseryAudio.h"
#include "NurserySwimmer.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"

namespace
{
    constexpr float PhotoFovDefaultDeg = 56.f;
    constexpr float PhotoFovMinDeg = 32.f;
    constexpr float PhotoFovMaxDeg = 92.f;
    constexpr float PhotoDayPhase = 0.22f;
    constexpr float PhotoDuskPhase = 0.52f;
    constexpr float PhotoNightPhase = 0.74f;

    ANurserySwimmer* ResolvePhotoPlayer(UWorld* World, ANurserySwimmer* Candidate)
    {
        if (Candidate)
        {
            return Candidate;
        }
        if (World)
        {
            if (APlayerController* PC = World->GetFirstPlayerController())
            {
                return Cast<ANurserySwimmer>(PC->GetPawn());
            }
        }
        return nullptr;
    }
}

void ANurseryPreviewMode::TogglePhotoMode(ANurserySwimmer* Player)
{
    if (SessionState != ENurserySessionState::Playing && !bPhotoMode)
    {
        return;
    }
    if (!bPhotoMode && bPlayerDead)
    {
        return;
    }

    UWorld* World = GetWorld();
    ANurserySwimmer* ActivePlayer = ResolvePhotoPlayer(World, Player);

    // Works seamlessly underwater, surface-skimming, re-entry plunging, and mid-breach (ESwimMedium::Airborne)!
    bPhotoMode = !bPhotoMode;
    bPhotoHideToolbar = false;

    if (bPhotoMode)
    {
        PrePhotoTimeOfDayPreset = TimeOfDayPreset;
        PrePhotoTimeOfDayPhase = TimeOfDayPhase;
        bPhotoSavedPreTime = true;
        PhotoFov = FMath::IsFinite(PhotoFov)
            ? FMath::Clamp(PhotoFov, PhotoFovMinDeg, PhotoFovMaxDeg)
            : PhotoFovDefaultDeg;

        // Keep GameMode & player tickable for Studio Photo controls/flash/camera while freezing fish, droplets & waves!
        SetTickableWhenPaused(true);
        if (ActivePlayer)
        {
            ActivePlayer->SetTickableWhenPaused(true);
            ActivePlayer->ResetHubOrbit();
        }
        if (World)
        {
            UGameplayStatics::SetGamePaused(World, true);
        }
        if (ActivePlayer)
        {
            UpdateUnderwaterAtmosphere(ActivePlayer);
        }
    }
    else
    {
        if (bPhotoSavedPreTime)
        {
            TimeOfDayPreset = PrePhotoTimeOfDayPreset;
            TimeOfDayPhase = PrePhotoTimeOfDayPhase;
            bPhotoSavedPreTime = false;
        }
        PhotoFov = PhotoFovDefaultDeg;

        SetTickableWhenPaused(false);
        if (ActivePlayer)
        {
            ActivePlayer->SetTickableWhenPaused(false);
        }
        if (World)
        {
            UGameplayStatics::SetGamePaused(World, false);
        }
        if (ActivePlayer)
        {
            UpdateUnderwaterAtmosphere(ActivePlayer);
        }
    }

    ApplyCursorModeForSession();
}

void ANurseryPreviewMode::SetPhotoFov(float NewFov)
{
    PhotoFov = FMath::IsFinite(NewFov)
        ? FMath::Clamp(NewFov, PhotoFovMinDeg, PhotoFovMaxDeg)
        : PhotoFovDefaultDeg;

    if (bPhotoMode)
    {
        if (ANurserySwimmer* ActivePlayer = ResolvePhotoPlayer(GetWorld(), nullptr))
        {
            UpdateUnderwaterAtmosphere(ActivePlayer);
        }
    }
}

void ANurseryPreviewMode::AdjustPhotoFov(float DeltaDeg)
{
    if (!FMath::IsFinite(DeltaDeg))
    {
        return;
    }
    SetPhotoFov(PhotoFov + DeltaDeg);
}

void ANurseryPreviewMode::CyclePhotoTimeOfDay(ANurserySwimmer* Player)
{
    ETimeOfDayPreset NextPreset = ETimeOfDayPreset::SunlitDay;
    if (TimeOfDayPreset == ETimeOfDayPreset::SunlitDay)
    {
        NextPreset = ETimeOfDayPreset::GoldenDusk;
    }
    else if (TimeOfDayPreset == ETimeOfDayPreset::GoldenDusk)
    {
        NextPreset = ETimeOfDayPreset::BiolumNight;
    }
    else if (TimeOfDayPreset == ETimeOfDayPreset::BiolumNight)
    {
        NextPreset = ETimeOfDayPreset::SunlitDay;
    }
    else
    {
        // DynamicCycle: jump directly to the next visually distinct Studio lighting preset.
        if (GetNightFactor() >= 0.55f)
        {
            NextPreset = ETimeOfDayPreset::SunlitDay;
        }
        else if (GetDuskFactor() >= 0.45f)
        {
            NextPreset = ETimeOfDayPreset::BiolumNight;
        }
        else
        {
            NextPreset = ETimeOfDayPreset::GoldenDusk;
        }
    }

    TimeOfDayPreset = NextPreset;
    if (NextPreset == ETimeOfDayPreset::GoldenDusk)
    {
        TimeOfDayPhase = PhotoDuskPhase;
    }
    else if (NextPreset == ETimeOfDayPreset::BiolumNight)
    {
        TimeOfDayPhase = PhotoNightPhase;
    }
    else
    {
        TimeOfDayPhase = PhotoDayPhase;
    }

    if (ANurserySwimmer* ActivePlayer = ResolvePhotoPlayer(GetWorld(), Player))
    {
        UpdateUnderwaterAtmosphere(ActivePlayer);
    }
}

void ANurseryPreviewMode::TriggerPhotoCapture()
{
    UWorld* World = GetWorld();
    if (!bPhotoMode || !World)
    {
        return;
    }

    PhotoFlashAlpha = bReducedMotion ? 0.f : 0.85f;
    PhotoSavedToastTime = 3.2f;
    ++LifetimePhotosTaken;

    // Never overwrite the player's saved TimeOfDay preference with a temporary Photo Studio lighting preview.
    const ETimeOfDayPreset StudioPreviewPreset = TimeOfDayPreset;
    if (bPhotoSavedPreTime)
    {
        TimeOfDayPreset = PrePhotoTimeOfDayPreset;
    }
    UnlockAchievement(EAchievementId::DeepPhotographer);
    SaveProgress();
    if (bPhotoSavedPreTime)
    {
        TimeOfDayPreset = StudioPreviewPreset;
    }

    NurseryAudio::PlayPhotoShutter(World);
    TriggerGamepadHaptics(0.28f, 0.08f, false);

    if (!FParse::Param(FCommandLine::Get(), TEXT("NurserySmoke")))
    {
        if (APlayerController* PC = World->GetFirstPlayerController())
        {
            PC->ConsoleCommand(TEXT("HighResShot 1920x1080"));
        }
    }
}
