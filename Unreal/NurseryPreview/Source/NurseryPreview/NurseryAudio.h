#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace NurseryAudio
{
    void SetAudioVolumes(float Master, float Ambience, float Sfx);
    void PlayUiHover(UWorld* World);
    void PlayUiClick(UWorld* World);
    void PlayUiSpeciesSwap(UWorld* World);
    void PlayDivePlunge(UWorld* World);

    void PlayBiteHit(UWorld* World);
    void PlayBiteMiss(UWorld* World);
    void PlaySwallow(UWorld* World);
    void PlayGrowth(UWorld* World);
    void PlayRivalCue(UWorld* World);
    void PlayNestCue(UWorld* World);
    void PlayAbilityCue(UWorld* World, bool bPredatorLunge);
    void PlayCoilStrike(UWorld* World);
    void PlayKillChime(UWorld* World);
    void PlayDangerPulse(UWorld* World);
    void PlayFrenzyStart(UWorld* World);
    void PlayContractComplete(UWorld* World);
    void PlayDiscoveryChime(UWorld* World);
    void PlayUpgradeEvolve(UWorld* World);
    void PlayPhotoShutter(UWorld* World);
    void PlayAchievementChime(UWorld* World);
    void PlayDeathSting(UWorld* World);

    // AAA Phase D (#149): True 3D Stereo Spatialization + Biome Acoustic Reverb
    void SetBiomeReverb(uint8 ReverbKind);
    uint8 GetActiveBiomeReverb();
    void PlaySpatialRivalCue(UWorld* World, const FVector& SourceLoc, const FVector& ListenerLoc, const FVector& ListenerRight);
    void PlaySpatialBossRoar(UWorld* World, const FVector& SourceLoc, const FVector& ListenerLoc, const FVector& ListenerRight, bool bEnraged = false);
    void PlaySpatialBiteHit(UWorld* World, const FVector& SourceLoc, const FVector& ListenerLoc, const FVector& ListenerRight);

    // Phase 5 (#176): Dramatic Relief Dual-Medium Audio, 5 Surface SFX & Dynamic Kaiju Bass Scaling
    void SetPlayerScaleRatio(float ScaleRatio);
    float GetActiveKaijuPitch();
    float GetSurfaceAmbienceBlend();
    void PlaySurfaceBreach(UWorld* World, float ScaleRatio = -1.f);
    void PlayAirWhoosh(UWorld* World, float ScaleRatio = -1.f);
    void PlayWaterSplashReentry(UWorld* World, bool bSpearDive, float ScaleRatio = -1.f);
    void PlaySurfaceSkimRipple(UWorld* World, float ScaleRatio = -1.f);
    void PlayCoastalSplashDeflect(UWorld* World, float ScaleRatio = -1.f);

    void UpdateUnderwaterAmbience(UWorld* World, float DepthMeters, bool bPaused, bool bInHub = false,
        bool bThreatened = false, bool bFrenzy = false, bool bCameraAboveWater = false, float PlayerScaleRatio = 1.0f);
}
