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
}
