#include "NurseryAudio.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundWaveProcedural.h"

namespace
{
    constexpr int32 SampleRate = 22050;

    float GMasterVolume = 1.0f;
    float GAmbienceVolume = 0.85f;
    float GSfxVolume = 0.90f;

    TWeakObjectPtr<UWorld> AmbienceWorld;
    TWeakObjectPtr<UAudioComponent> AmbienceComponent;
    TWeakObjectPtr<USoundWaveProcedural> AmbienceWave;
    TArray<int16> AmbienceLoopPcm;

    TWeakObjectPtr<UAudioComponent> HubMusicComponent;
    TWeakObjectPtr<USoundWaveProcedural> HubMusicWave;
    TArray<int16> HubMusicLoopPcm;
    float CurrentMusicGain = 0.f;

    double LastDangerPulseTime = -10.0;
    double LastHoverSfxTime = -10.0;

    void PlayPCM(UWorld* World, const TArray<int16>& Samples, float Volume = 0.65f)
    {
        if (!World || Samples.Num() == 0 || IsRunningCommandlet())
            return;

        const float FinalVol = FMath::Clamp(Volume * GMasterVolume * GSfxVolume, 0.f, 1.5f);
        if (FinalVol <= 0.002f)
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
        UGameplayStatics::PlaySound2D(World, Wave, FinalVol);
    }

    TArray<int16> MakeUiHoverSound()
    {
        // Delicate aquatic water-droplet crystalline tick (ABZU / Subnautica inspired).
        const int32 Count = FMath::RoundToInt(SampleRate * 0.048f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        float Phase = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float Freq = FMath::Lerp(960.f, 1480.f, T * T);
            Phase += UE_TWO_PI * Freq / SampleRate;
            const float Env = FMath::SmoothStep(0.f, 1.f, T * 24.f) * FMath::Exp(-6.8f * T);
            const float Sample = FMath::Sin(Phase) * Env * 0.24f;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28000.f);
        }
        return Out;
    }

    TArray<int16> MakeUiClickSound()
    {
        // Warm aquatic marimba / wooden water-bell confirmation.
        const int32 Count = FMath::RoundToInt(SampleRate * 0.115f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        float P1 = 0.f, P2 = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            P1 += UE_TWO_PI * FMath::Lerp(520.f, 659.25f, FMath::Min(1.f, T * 3.f)) / SampleRate;
            P2 += UE_TWO_PI * 1046.5f / SampleRate;
            const float Env1 = FMath::SmoothStep(0.f, 1.f, T * 40.f) * FMath::Exp(-5.4f * T);
            const float Env2 = FMath::Exp(-14.f * T);
            const float Sample = (FMath::Sin(P1) * 0.68f * Env1 + FMath::Sin(P2) * 0.28f * Env2) * 0.34f;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28000.f);
        }
        return Out;
    }

    TArray<int16> MakeSpeciesSwapSound()
    {
        // Playful rising bubble stream + oceanic harmonic shimmer on switching species.
        const int32 Count = FMath::RoundToInt(SampleRate * 0.34f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(4271);
        float NoiseLp = 0.f;
        float P1 = 0.f, P2 = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            NoiseLp = FMath::Lerp(NoiseLp, Rng.FRandRange(-1.f, 1.f), 0.10f);
            P1 += UE_TWO_PI * FMath::Lerp(293.66f, 587.33f, T) / SampleRate;
            P2 += UE_TWO_PI * FMath::Lerp(440.0f, 880.0f, T) / SampleRate;
            const float BubbleBurst = FMath::Sin(UE_TWO_PI * (320.f + 540.f * FMath::Fmod(T * 4.f, 1.f)) * T) * 0.14f;
            const float Env = FMath::SmoothStep(0.f, 1.f, T * 18.f) * FMath::Exp(-3.4f * T) * (1.f - T);
            const float Sample = Env * (NoiseLp * 0.35f + FMath::Sin(P1) * 0.26f + FMath::Sin(P2) * 0.18f + BubbleBurst);
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28000.f);
        }
        return Out;
    }

    TArray<int16> MakeDivePlungeSound()
    {
        // Cinematic deep-water sub-bass plunge + shimmering oceanic major-9th chord + rushing bubbles!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.78f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(9917);
        float LowNoise = 0.f, MidNoise = 0.f;
        float SubP = 0.f;
        const float ChordHz[4] = { 293.66f, 440.0f, 554.37f, 659.25f };
        float ChordP[4] = { 0.f, 0.f, 0.f, 0.f };
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float W = Rng.FRandRange(-1.f, 1.f);
            LowNoise = FMath::Lerp(LowNoise, W, 0.06f);
            MidNoise = FMath::Lerp(MidNoise, W, 0.24f);
            SubP += UE_TWO_PI * FMath::Lerp(135.f, 48.f, T) / SampleRate;
            const float PlungeEnv = FMath::SmoothStep(0.f, 1.f, T * 16.f) * FMath::Exp(-2.6f * T) * (1.f - T);
            float Chord = 0.f;
            for (int32 n = 0; n < 4; ++n)
            {
                ChordP[n] += UE_TWO_PI * ChordHz[n] / SampleRate;
                const float Start = n * 0.045f;
                if (T >= Start)
                {
                    const float Lt = (T - Start) / FMath::Max(0.05f, 1.f - Start);
                    Chord += FMath::Sin(ChordP[n]) * FMath::SmoothStep(0.f, 1.f, Lt * 14.f) * FMath::Exp(-2.2f * Lt) * 0.13f;
                }
            }
            const float Sample = PlungeEnv * (LowNoise * 0.52f + MidNoise * 0.18f + FMath::Sin(SubP) * 0.34f) + Chord;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28500.f);
        }
        return Out;
    }

    TArray<int16> MakeChillHubMusicLoop()
    {
        // 12-second seamless chill oceanic ambient pad + delicate underwater harp arpeggio (Dmaj9 -> Bm7 -> Gmaj9 -> Asus2).
        constexpr float Duration = 12.0f;
        const int32 Count = FMath::RoundToInt(SampleRate * Duration);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);

        // 4 serene 3-second chord bars in warm underwater D Lydian/Major palette
        const float PadChords[4][3] = {
            { 146.83f, 220.00f, 277.18f }, // Dmaj7 (D3, A3, C#4)
            { 123.47f, 185.00f, 220.00f }, // Bm7   (B2, F#3, A3)
            { 196.00f, 246.94f, 293.66f }, // Gmaj  (G3, B3, D4)
            { 164.81f, 220.00f, 293.66f }  // A7sus (E3, A3, D4)
        };
        const float HarpNotes[16] = {
            587.33f, 739.99f, 880.00f, 1108.73f,
            493.88f, 659.25f, 739.99f, 880.00f,
            392.00f, 587.33f, 739.99f, 987.77f,
            440.00f, 587.33f, 659.25f, 880.00f
        };

        float PadPhase[3] = { 0.f, 0.f, 0.f };
        float HarpPhase = 0.f;
        float CurHz[3] = { PadChords[0][0], PadChords[0][1], PadChords[0][2] };
        int32 PrevNote = -1;

        for (int32 i = 0; i < Count; ++i)
        {
            const float Sec = static_cast<float>(i) / static_cast<float>(SampleRate);
            const float T = Sec / Duration;
            const int32 Bar = FMath::Clamp(FMath::FloorToInt(Sec / 3.0f), 0, 3);

            // Smooth warm pad chord morphing with slow breathing ocean shimmer
            const float Breathe = 0.72f + 0.28f * FMath::Sin(UE_TWO_PI * T * 2.0f);
            float Pad = 0.f;
            for (int32 v = 0; v < 3; ++v)
            {
                CurHz[v] = FMath::Lerp(CurHz[v], PadChords[Bar][v], 0.00045f);
                PadPhase[v] += UE_TWO_PI * CurHz[v] / SampleRate;
                Pad += (FMath::Sin(PadPhase[v]) * 0.78f + FMath::Sin(PadPhase[v] * 2.0f) * 0.12f) * (0.11f * Breathe);
            }

            // Gentle underwater harp pluck every 0.75 seconds
            const int32 NoteIdx = FMath::Clamp(FMath::FloorToInt(Sec / 0.75f), 0, 15);
            const float NoteLocal = Sec - NoteIdx * 0.75f;
            if (NoteIdx != PrevNote)
            {
                HarpPhase = 0.f;
                PrevNote = NoteIdx;
            }
            HarpPhase += UE_TWO_PI * HarpNotes[NoteIdx] / SampleRate;
            const float HarpEnv = FMath::SmoothStep(0.f, 1.f, NoteLocal * 35.f) * FMath::Exp(-3.8f * NoteLocal);
            const float Harp = (FMath::Sin(HarpPhase) * 0.80f + FMath::Sin(HarpPhase * 2.0f) * 0.14f) * HarpEnv * 0.11f;

            // Seamless crossfade window at loop edges
            const float Seam = FMath::Min(1.f, FMath::Min(T * 16.f, (1.f - T) * 16.f));
            const float Sample = (Pad + Harp) * Seam;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 24000.f);
        }
        return Out;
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

            const float White = Random.FRandRange(-1.f, 1.f);
            Lp1 = FMath::Lerp(Lp1, White, 0.032f);
            Lp2 = FMath::Lerp(Lp2, Lp1, 0.025f);

            const float Swell = 0.65f + 0.35f * FMath::Sin(LoopAngle * 1.0f);
            const float SubHum = FMath::Sin(LoopAngle * 220.f) * 0.045f + FMath::Sin(LoopAngle * 330.f) * 0.025f;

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

            const float SeamFade = FMath::Min(1.f, FMath::Min(T * 18.f, (1.f - T) * 18.f));
            const float Sample = (Lp2 * 1.85f * Swell + SubHum + BubbleSample) * SeamFade;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 24000.f);
        }
        return Out;
    }
}

namespace NurseryAudio
{
    void SetAudioVolumes(float Master, float Ambience, float Sfx)
    {
        GMasterVolume = FMath::Clamp(Master, 0.f, 1.f);
        GAmbienceVolume = FMath::Clamp(Ambience, 0.f, 1.f);
        GSfxVolume = FMath::Clamp(Sfx, 0.f, 1.f);
    }

    void PlayUiHover(UWorld* World)
    {
        if (!World)
            return;
        const double Now = World->GetTimeSeconds();
        if (Now - LastHoverSfxTime < 0.045)
            return;
        LastHoverSfxTime = Now;
        PlayPCM(World, MakeUiHoverSound(), 0.36f);
    }

    void PlayUiClick(UWorld* World)       { PlayPCM(World, MakeUiClickSound(), 0.56f); }
    void PlayUiSpeciesSwap(UWorld* World) { PlayPCM(World, MakeSpeciesSwapSound(), 0.58f); }
    void PlayDivePlunge(UWorld* World)    { PlayPCM(World, MakeDivePlungeSound(), 0.72f); }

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

    void UpdateUnderwaterAmbience(UWorld* World, float DepthMeters, bool bPaused, bool bInHub)
    {
        if (!World || IsRunningCommandlet())
            return;

        if (AmbienceLoopPcm.Num() == 0)
            AmbienceLoopPcm = MakeUnderwaterAmbienceLoop();
        if (HubMusicLoopPcm.Num() == 0)
            HubMusicLoopPcm = MakeChillHubMusicLoop();

        if (AmbienceWorld.Get() != World || !AmbienceComponent.IsValid() || !AmbienceWave.IsValid())
        {
            AmbienceWorld = World;
            CurrentMusicGain = 0.f;

            USoundWaveProcedural* LoopWave = NewObject<USoundWaveProcedural>();
            if (LoopWave)
            {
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

            USoundWaveProcedural* MusicWave = NewObject<USoundWaveProcedural>();
            if (MusicWave)
            {
                MusicWave->SetSampleRate(SampleRate);
                MusicWave->NumChannels = 1;
                MusicWave->Duration = INDEFINITELY_LOOPING_DURATION;
                MusicWave->SoundGroup = SOUNDGROUP_Music;
                MusicWave->bLooping = false;
                MusicWave->QueueAudio(reinterpret_cast<const uint8*>(HubMusicLoopPcm.GetData()),
                    HubMusicLoopPcm.Num() * sizeof(int16));
                HubMusicWave = MusicWave;
                HubMusicComponent = UGameplayStatics::SpawnSound2D(World, MusicWave, 0.01f, 1.f, 0.f, nullptr, false, false);
            }
        }

        if (USoundWaveProcedural* Wave = AmbienceWave.Get())
        {
            const int32 LoopBytes = AmbienceLoopPcm.Num() * static_cast<int32>(sizeof(int16));
            if (Wave->GetAvailableAudioByteCount() < LoopBytes)
                Wave->QueueAudio(reinterpret_cast<const uint8*>(AmbienceLoopPcm.GetData()), LoopBytes);
        }

        if (USoundWaveProcedural* MusicWave = HubMusicWave.Get())
        {
            const int32 MusicBytes = HubMusicLoopPcm.Num() * static_cast<int32>(sizeof(int16));
            if (MusicWave->GetAvailableAudioByteCount() < MusicBytes)
                MusicWave->QueueAudio(reinterpret_cast<const uint8*>(HubMusicLoopPcm.GetData()), MusicBytes);
        }

        const float AmbScale = GMasterVolume * GAmbienceVolume;
        if (UAudioComponent* Comp = AmbienceComponent.Get())
        {
            const float DepthFrac = FMath::Clamp(DepthMeters / 22.f, 0.f, 1.f);
            // Warm, breathing ocean swell on Hub (0.26); softly muffled only while Paused (0.11).
            const float BaseVol = bInHub ? 0.26f : (bPaused ? 0.11f : FMath::Lerp(0.24f, 0.36f, DepthFrac));
            const float TargetPitch = bPaused ? 0.84f : FMath::Lerp(1.06f, 0.78f, DepthFrac);
            Comp->SetVolumeMultiplier(FMath::Max(0.001f, BaseVol * AmbScale));
            Comp->SetPitchMultiplier(TargetPitch);
        }

        if (UAudioComponent* MusicComp = HubMusicComponent.Get())
        {
            // Smooth cold-boot musical swell on Hub, whisper on Pause, fade silently during active diving!
            const float TargetMusic = bInHub ? 0.25f : (bPaused ? 0.06f : 0.0f);
            CurrentMusicGain = FMath::Lerp(CurrentMusicGain, TargetMusic, 0.045f);
            MusicComp->SetVolumeMultiplier(FMath::Max(0.0005f, CurrentMusicGain * AmbScale));
            MusicComp->SetPitchMultiplier(bPaused ? 0.94f : 1.0f);
        }
    }
}
