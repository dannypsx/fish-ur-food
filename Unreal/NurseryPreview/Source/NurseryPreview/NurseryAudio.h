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
    void UpdateUnderwaterAmbience(UWorld* World, float DepthMeters, bool bPaused, bool bInHub = false,
        bool bThreatened = false, bool bFrenzy = false);
}
