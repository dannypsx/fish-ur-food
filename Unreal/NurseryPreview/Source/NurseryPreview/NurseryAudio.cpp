#include "NurseryAudio.h"

#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    constexpr int32 SampleRate = 22050;

    void PlayPCM(UWorld* World, const TArray<int16>& Samples, float Volume = 0.65f)
    {
        if (!World || Samples.Num() == 0)
            return;

        USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>();
        if (!Wave)
            return;

        Wave->SetSampleRate(SampleRate);
        Wave->NumChannels = 1;
        Wave->Duration = static_cast<float>(Samples.Num()) / static_cast<float>(SampleRate);
        Wave->SoundGroup = SOUNDGROUP_Effects;
        Wave->bLooping = false;
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()), Samples.Num() * sizeof(int16));
        UGameplayStatics::PlaySound2D(World, Wave, Volume);
    }

    TArray<int16> MakeBiteSound(bool bContact)
    {
        const int32 Count = FMath::RoundToInt(SampleRate * (bContact ? 0.19f : 0.13f));
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Random(bContact ? 119 : 57);
        float PrevNoise = 0.f;
        float Phase = 0.f;

        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float Noise = Random.FRandRange(-1.f, 1.f);
            PrevNoise = FMath::Lerp(PrevNoise, Noise, 0.18f);
            Phase += UE_TWO_PI * FMath::Lerp(bContact ? 220.f : 160.f, 65.f, T) / SampleRate;
            const float Env = FMath::SmoothStep(0.f, 1.f, T * 45.f) * FMath::Exp(-5.f * T) * (1.f - T);
            const float Sample = Env * (PrevNoise * (bContact ? 0.60f : 0.43f) + FMath::Sin(Phase) * (bContact ? 0.35f : 0.10f));
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28000.f);
        }
        return Out;
    }

    TArray<int16> MakeTone(float StartHz, float EndHz, float Duration, float Amp = 0.34f)
    {
        const int32 Count = FMath::RoundToInt(SampleRate * Duration);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        float Phase = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float Freq = FMath::Lerp(StartHz, EndHz, T);
            Phase += UE_TWO_PI * Freq / SampleRate;
            const float Env = FMath::Sin(PI * T) * FMath::Exp(-3.5f * T);
            const float Sample = FMath::Sin(Phase) * Env * Amp;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28000.f);
        }
        return Out;
    }

    TArray<int16> MakeChord(float HzA, float HzB, float Duration, float Amp = 0.28f)
    {
        const int32 Count = FMath::RoundToInt(SampleRate * Duration);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        float PhaseA = 0.f, PhaseB = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            PhaseA += UE_TWO_PI * HzA / SampleRate;
            PhaseB += UE_TWO_PI * HzB / SampleRate;
            const float Env = FMath::SmoothStep(0.f, 1.f, T * 20.f) * FMath::Exp(-3.2f * T);
            const float Sample = (FMath::Sin(PhaseA) * 0.6f + FMath::Sin(PhaseB) * 0.4f) * Env * Amp;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28000.f);
        }
        return Out;
    }
}

namespace NurseryAudio
{
    void PlayBiteHit(UWorld* World)  { PlayPCM(World, MakeBiteSound(true), 0.72f); }
    void PlayBiteMiss(UWorld* World) { PlayPCM(World, MakeBiteSound(false), 0.48f); }
    void PlaySwallow(UWorld* World)  { PlayPCM(World, MakeTone(430.f, 195.f, 0.16f, 0.34f), 0.65f); }
    void PlayGrowth(UWorld* World)   { PlayPCM(World, MakeChord(392.f, 587.3f, 0.45f, 0.30f), 0.68f); }
    void PlayRivalCue(UWorld* World) { PlayPCM(World, MakeTone(145.f, 92.f, 0.32f, 0.42f), 0.70f); }
    void PlayNestCue(UWorld* World)  { PlayPCM(World, MakeChord(523.2f, 659.2f, 0.28f, 0.26f), 0.58f); }
}
