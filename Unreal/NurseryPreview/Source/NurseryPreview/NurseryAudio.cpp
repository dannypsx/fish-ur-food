#include "NurseryAudio.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    constexpr int32 SampleRate = 22050;

    TWeakObjectPtr<UWorld> AmbienceWorld;
    TWeakObjectPtr<UAudioComponent> AmbienceComponent;
    TWeakObjectPtr<USoundWaveProcedural> AmbienceWave;
    TArray<int16> AmbienceLoopPcm;
    double LastDangerPulseTime = -10.0;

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
        const int32 Count = FMath::RoundToInt(SampleRate * (bContact ? 0.22f : 0.14f));
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Random(bContact ? 119 : 57);
        float LowNoise = 0.f;
        float MidNoise = 0.f;
        float Phase = 0.f;
        float SubPhase = 0.f;

        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float Noise = Random.FRandRange(-1.f, 1.f);
            LowNoise = FMath::Lerp(LowNoise, Noise, 0.14f);
            MidNoise = FMath::Lerp(MidNoise, Noise, 0.42f);
            Phase += UE_TWO_PI * FMath::Lerp(bContact ? 260.f : 175.f, 62.f, T) / SampleRate;
            SubPhase += UE_TWO_PI * FMath::Lerp(115.f, 44.f, T) / SampleRate;

            const float Env = FMath::SmoothStep(0.f, 1.f, T * 50.f) * FMath::Exp(-5.2f * T) * (1.f - T);
            const float SnapEnv = bContact ? FMath::Exp(-22.f * T) : 0.f;
            const float Sample = Env * (LowNoise * (bContact ? 0.56f : 0.42f)
                + FMath::Sin(Phase) * (bContact ? 0.34f : 0.12f)
                + FMath::Sin(SubPhase) * (bContact ? 0.28f : 0.08f))
                + SnapEnv * MidNoise * 0.45f;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 29000.f);
        }
        return Out;
    }

    TArray<int16> MakeSwallowSound()
    {
        // Crisp double-gulp underwater bubble pop.
        const int32 Count = FMath::RoundToInt(SampleRate * 0.24f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        float Phase = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const bool bSecondPop = T >= 0.46f;
            const float LocalT = bSecondPop ? (T - 0.46f) / 0.54f : T / 0.46f;
            const float Freq = bSecondPop
                ? FMath::Lerp(320.f, 640.f, LocalT)
                : FMath::Lerp(410.f, 210.f, LocalT);
            Phase += UE_TWO_PI * Freq / SampleRate;
            const float Env = FMath::Sin(PI * LocalT) * FMath::Exp(-2.6f * LocalT);
            const float Sample = FMath::Sin(Phase) * Env * (bSecondPop ? 0.38f : 0.32f);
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

    TArray<int16> MakeGrowthArpeggio()
    {
        // Oceanic fantasy shimmering triad: G4 -> B4 -> D5 -> G5.
        const int32 Count = FMath::RoundToInt(SampleRate * 0.72f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        const float Notes[4] = { 392.0f, 493.88f, 587.33f, 783.99f };
        float Phases[4] = { 0.f, 0.f, 0.f, 0.f };

        for (int32 i = 0; i < Count; ++i)
        {
            const float Time = static_cast<float>(i) / static_cast<float>(SampleRate);
            float Sum = 0.f;
            for (int32 n = 0; n < 4; ++n)
            {
                const float Start = n * 0.085f;
                if (Time < Start)
                    continue;
                const float Local = Time - Start;
                Phases[n] += UE_TWO_PI * Notes[n] / SampleRate;
                const float Env = FMath::SmoothStep(0.f, 1.f, Local * 26.f) * FMath::Exp(-3.4f * Local);
                Sum += (FMath::Sin(Phases[n]) * 0.75f + FMath::Sin(Phases[n] * 2.f) * 0.15f) * Env * 0.22f;
            }
            Out[i] = static_cast<int16>(FMath::Clamp(Sum, -1.f, 1.f) * 28000.f);
        }
        return Out;
    }

    TArray<int16> MakeAbilitySound(bool bPredatorLunge)
    {
        const int32 Count = FMath::RoundToInt(SampleRate * (bPredatorLunge ? 0.28f : 0.22f));
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Random(bPredatorLunge ? 307 : 419);
        float Filtered = 0.f;
        float Phase = 0.f;

        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float Noise = Random.FRandRange(-1.f, 1.f);
            Filtered = FMath::Lerp(Filtered, Noise, bPredatorLunge ? 0.16f : 0.28f);
            const float Freq = bPredatorLunge
                ? FMath::Lerp(190.f, 72.f, T)
                : FMath::Lerp(340.f, 760.f, T);
            Phase += UE_TWO_PI * Freq / SampleRate;
            const float Env = FMath::SmoothStep(0.f, 1.f, T * 18.f) * FMath::Exp(-3.6f * T) * (1.f - T);
            const float Sample = Env * (Filtered * 0.52f + FMath::Sin(Phase) * 0.36f);
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28000.f);
        }
        return Out;
    }

    TArray<int16> MakeUnderwaterAmbienceLoop()
    {
        // 5-second seamless underwater ocean current + deep swell + delicate bubble texture.
        constexpr float Duration = 5.0f;
        const int32 Count = FMath::RoundToInt(SampleRate * Duration);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Random(8087);

        float Lp1 = 0.f;
        float Lp2 = 0.f;
        float BubblePhase = 0.f;
        float BubbleEnv = 0.f;
        float BubbleFreq = 460.f;

        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float LoopAngle = UE_TWO_PI * T;

            // Double low-pass filtered ocean bed noise (warm underwater muffle).
            const float White = Random.FRandRange(-1.f, 1.f);
            Lp1 = FMath::Lerp(Lp1, White, 0.032f);
            Lp2 = FMath::Lerp(Lp2, Lp1, 0.025f);

            // Slow breathing ocean swell + deep sub-current harmonic (integer cycles for seamless loop).
            const float Swell = 0.65f + 0.35f * FMath::Sin(LoopAngle * 1.0f);
            const float SubHum = FMath::Sin(LoopAngle * 220.f) * 0.045f + FMath::Sin(LoopAngle * 330.f) * 0.025f;

            // Occasional distant tiny reef bubble blip.
            if (BubbleEnv <= 0.001f && Random.FRand() < 0.00028f)
            {
                BubbleEnv = 1.f;
                BubbleFreq = Random.FRandRange(380.f, 720.f);
            }
            float BubbleSample = 0.f;
            if (BubbleEnv > 0.001f)
            {
                BubbleFreq += 950.f / SampleRate;
                BubblePhase += UE_TWO_PI * BubbleFreq / SampleRate;
                BubbleSample = FMath::Sin(BubblePhase) * BubbleEnv * 0.055f;
                BubbleEnv *= 0.9965f;
            }

            // Crossfade seam at loop boundaries so wrap is completely click-free.
            const float SeamFade = FMath::Min(1.f, FMath::Min(T * 18.f, (1.f - T) * 18.f));
            const float Sample = (Lp2 * 1.85f * Swell + SubHum + BubbleSample) * SeamFade;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 24000.f);
        }
        return Out;
    }
}

namespace NurseryAudio
{
    void PlayBiteHit(UWorld* World)  { PlayPCM(World, MakeBiteSound(true), 0.78f); }
    void PlayBiteMiss(UWorld* World) { PlayPCM(World, MakeBiteSound(false), 0.46f); }
    void PlaySwallow(UWorld* World)  { PlayPCM(World, MakeSwallowSound(), 0.68f); }
    void PlayGrowth(UWorld* World)   { PlayPCM(World, MakeGrowthArpeggio(), 0.72f); }
    void PlayRivalCue(UWorld* World) { PlayPCM(World, MakeTone(145.f, 88.f, 0.34f, 0.44f), 0.72f); }
    void PlayNestCue(UWorld* World)  { PlayPCM(World, MakeChord(523.2f, 659.2f, 0.28f, 0.26f), 0.58f); }
    void PlayAbilityCue(UWorld* World, bool bPredatorLunge) { PlayPCM(World, MakeAbilitySound(bPredatorLunge), 0.70f); }
    void PlayCoilStrike(UWorld* World)
    {
        PlayPCM(World, MakeAbilitySound(true), 0.78f);
        PlayPCM(World, MakeTone(165.f, 54.f, 0.30f, 0.48f), 0.72f);
    }
    void PlayKillChime(UWorld* World)
    {
        PlayPCM(World, MakeChord(440.f, 659.25f, 0.22f, 0.26f), 0.56f);
    }

    void PlayDangerPulse(UWorld* World)
    {
        if (!World)
            return;
        const double Now = World->GetTimeSeconds();
        if (Now - LastDangerPulseTime < 1.35)
            return;
        LastDangerPulseTime = Now;
        PlayPCM(World, MakeTone(82.f, 48.f, 0.24f, 0.46f), 0.62f);
    }

    void UpdateUnderwaterAmbience(UWorld* World, float DepthMeters, bool bPaused)
    {
        if (!World || IsRunningCommandlet())
            return;

        if (AmbienceLoopPcm.Num() == 0)
            AmbienceLoopPcm = MakeUnderwaterAmbienceLoop();

        if (AmbienceWorld.Get() != World || !AmbienceComponent.IsValid() || !AmbienceWave.IsValid())
        {
            AmbienceWorld = World;
            USoundWaveProcedural* LoopWave = NewObject<USoundWaveProcedural>();
            if (!LoopWave)
                return;

            LoopWave->SetSampleRate(SampleRate);
            LoopWave->NumChannels = 1;
            LoopWave->Duration = INDEFINITELY_LOOPING_DURATION;
            LoopWave->SoundGroup = SOUNDGROUP_Default;
            LoopWave->bLooping = false;
            LoopWave->QueueAudio(reinterpret_cast<const uint8*>(AmbienceLoopPcm.GetData()),
                AmbienceLoopPcm.Num() * sizeof(int16));

            AmbienceWave = LoopWave;
            AmbienceComponent = UGameplayStatics::SpawnSound2D(World, LoopWave, 0.24f, 1.f, 0.f, nullptr, false, false);
        }

        if (USoundWaveProcedural* Wave = AmbienceWave.Get())
        {
            const int32 LoopBytes = AmbienceLoopPcm.Num() * static_cast<int32>(sizeof(int16));
            if (Wave->GetAvailableAudioByteCount() < LoopBytes)
            {
                Wave->QueueAudio(reinterpret_cast<const uint8*>(AmbienceLoopPcm.GetData()), LoopBytes);
            }
        }

        if (UAudioComponent* Comp = AmbienceComponent.Get())
        {
            const float DepthFrac = FMath::Clamp(DepthMeters / 22.f, 0.f, 1.f);
            // Deeper water sounds slightly lower-pitched and fuller; paused dims ambience softly.
            const float TargetVolume = bPaused ? 0.10f : FMath::Lerp(0.22f, 0.34f, DepthFrac);
            const float TargetPitch = FMath::Lerp(1.06f, 0.78f, DepthFrac);
            Comp->SetVolumeMultiplier(TargetVolume);
            Comp->SetPitchMultiplier(TargetPitch);
        }
    }
}
