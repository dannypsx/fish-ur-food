#pragma once

#include "CoreMinimal.h"

class UWorld;

namespace NurseryAudio
{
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
    void UpdateUnderwaterAmbience(UWorld* World, float DepthMeters, bool bPaused);
}
