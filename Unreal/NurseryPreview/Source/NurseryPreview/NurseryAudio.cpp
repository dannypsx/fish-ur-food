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
    uint8 GActiveBiomeReverb = 0; // 0=OpenLagoon, 1=AbyssalTrench, 2=ShipwreckCavern, 3=MangroveShallows

    TWeakObjectPtr<UWorld> AmbienceWorld;
    TWeakObjectPtr<UAudioComponent> AmbienceComponent;
    TWeakObjectPtr<USoundWaveProcedural> AmbienceWave;
    TArray<int16> AmbienceLoopPcm;

    TWeakObjectPtr<UAudioComponent> HubMusicComponent;
    TWeakObjectPtr<USoundWaveProcedural> HubMusicWave;
    TArray<int16> HubMusicLoopPcm;
    float CurrentHubGain = 0.f;

    TWeakObjectPtr<UAudioComponent> ExploreMusicComponent;
    TWeakObjectPtr<USoundWaveProcedural> ExploreMusicWave;
    TArray<int16> ExploreMusicLoopPcm;
    float CurrentExploreGain = 0.f;

    TWeakObjectPtr<UAudioComponent> DangerMusicComponent;
    TWeakObjectPtr<USoundWaveProcedural> DangerMusicWave;
    TArray<int16> DangerMusicLoopPcm;
    float CurrentDangerGain = 0.f;

    TWeakObjectPtr<UAudioComponent> FrenzyMusicComponent;
    TWeakObjectPtr<USoundWaveProcedural> FrenzyMusicWave;
    TArray<int16> FrenzyMusicLoopPcm;
    float CurrentFrenzyGain = 0.f;

    // Phase 5 (#176): Channel 6 Surface Ambience (Surf Waves + Tropical Breeze + Distant Seabirds) & Kaiju Bass Scaling
    TWeakObjectPtr<UAudioComponent> SurfaceAmbienceComponent;
    TWeakObjectPtr<USoundWaveProcedural> SurfaceAmbienceWave;
    TArray<int16> SurfaceAmbienceLoopPcm;
    float CurrentSurfaceBlend = 0.f;
    float GPlayerScaleRatio = 1.0f;

    double LastDangerPulseTime = -10.0;
    double LastHoverSfxTime = -10.0;
    double LastSkimRippleTime = -10.0;
    double LastCoastalSplashTime = -10.0;

    float ComputeKaijuPitch(float ScaleRatio)
    {
        const float Effective = ScaleRatio > 0.f ? ScaleRatio : GPlayerScaleRatio;
        return FMath::Clamp(1.0f / FMath::Pow(FMath::Max(0.75f, Effective), 0.42f), 0.44f, 1.12f);
    }

    float ComputeKaijuVolumeBoost(float ScaleRatio)
    {
        const float Effective = ScaleRatio > 0.f ? ScaleRatio : GPlayerScaleRatio;
        return FMath::Clamp(1.0f + FMath::Max(0.f, Effective - 1.0f) * 0.08f, 1.0f, 1.28f);
    }

    void PlayPCM(UWorld* World, const TArray<int16>& Samples, float Volume = 0.65f, float Pitch = 1.0f)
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
        UGameplayStatics::PlaySound2D(World, Wave, FinalVol, FMath::Clamp(Pitch, 0.35f, 1.75f));
    }

    // #149 True 3D Binaural/Stereo Spatialization + Distance Muffle + 4-Biome Acoustic Reverb + Kaiju Pitch!
    void PlaySpatialPCM(UWorld* World, const TArray<int16>& MonoSamples, const FVector& SourceLoc,
        const FVector& ListenerLoc, const FVector& ListenerRight, float MaxRange, float Volume = 0.72f, float Pitch = 1.0f)
    {
        if (!World || MonoSamples.Num() == 0 || IsRunningCommandlet())
            return;

        const FVector Delta = SourceLoc - ListenerLoc;
        const float Dist = static_cast<float>(Delta.Size());
        if (Dist > MaxRange * 1.35f)
            return;

        const float DistFrac = FMath::Clamp(Dist / FMath::Max(100.f, MaxRange), 0.f, 1.f);
        const float Atten = 1.0f / (1.0f + FMath::Square(DistFrac * 2.15f));
        const float FinalVol = FMath::Clamp(Volume * Atten * GMasterVolume * GSfxVolume, 0.f, 1.5f);
        if (FinalVol <= 0.004f)
            return;

        const FVector Dir = Dist > 1.f ? (Delta / Dist) : FVector::ForwardVector;
        const float Pan = FMath::Clamp(static_cast<float>(FVector::DotProduct(Dir, ListenerRight.GetSafeNormal())), -1.f, 1.f);
        const float Angle = (Pan + 1.f) * (UE_PI * 0.25f);
        const float GainL = FMath::Cos(Angle);
        const float GainR = FMath::Sin(Angle);
        const int32 ItdSamples = FMath::RoundToInt(FMath::Abs(Pan) * 12.f); // up to ~0.55ms interaural delay

        // Apply underwater distance absorption (low-pass filter) + biome acoustic reverb tail!
        const int32 InCount = MonoSamples.Num();
        const int32 TailSamples = GActiveBiomeReverb == 1 ? FMath::RoundToInt(SampleRate * 0.56f)
            : (GActiveBiomeReverb == 2 ? FMath::RoundToInt(SampleRate * 0.34f) : FMath::RoundToInt(SampleRate * 0.20f));
        const int32 TotalFrames = InCount + TailSamples;

        TArray<float> Wet;
        Wet.SetNumZeroed(TotalFrames);
        const float LpAlpha = FMath::Lerp(0.95f, 0.14f, DistFrac);
        float LpState = 0.f;
        for (int32 i = 0; i < InCount; ++i)
        {
            const float Dry = static_cast<float>(MonoSamples[i]) / 32767.f;
            LpState = FMath::Lerp(LpState, Dry, LpAlpha);
            Wet[i] = LpState;
        }

        // Biome-specific acoustic early reflections & cavern/trench echo taps
        struct FRevTap { int32 Delay; float Gain; };
        TArray<FRevTap, TInlineAllocator<4>> Taps;
        if (GActiveBiomeReverb == 1) // Abyssal Trench — deep vast canyon echo
        {
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.110f), 0.34f });
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.230f), 0.24f });
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.375f), 0.16f });
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.510f), 0.10f });
        }
        else if (GActiveBiomeReverb == 2) // Shipwreck Cavern — enclosed hull metallic slapback
        {
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.038f), 0.42f });
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.082f), 0.30f });
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.138f), 0.20f });
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.215f), 0.12f });
        }
        else if (GActiveBiomeReverb == 3) // Mangrove Shallows — warm soft root absorption
        {
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.028f), 0.16f });
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.064f), 0.09f });
        }
        else // Open Lagoon — crisp sunlit mid-water reflection
        {
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.065f), 0.18f });
            Taps.Add({ FMath::RoundToInt(SampleRate * 0.140f), 0.10f });
        }

        TArray<float> OutMono;
        OutMono.SetNumUninitialized(TotalFrames);
        for (int32 i = 0; i < TotalFrames; ++i)
        {
            float Sum = Wet[i];
            for (const FRevTap& Tap : Taps)
            {
                const int32 Src = i - Tap.Delay;
                if (Src >= 0)
                    Sum += Wet[Src] * Tap.Gain;
            }
            OutMono[i] = FMath::Clamp(Sum, -1.f, 1.f);
        }

        // Interleave 2-channel Stereo PCM with ITD delay on the far ear!
        TArray<int16> Stereo;
        Stereo.SetNumUninitialized(TotalFrames * 2);
        const int32 DelayL = Pan > 0.f ? ItdSamples : 0;
        const int32 DelayR = Pan < 0.f ? ItdSamples : 0;
        for (int32 i = 0; i < TotalFrames; ++i)
        {
            const float SL = (i >= DelayL) ? (OutMono[i - DelayL] * GainL) : 0.f;
            const float SR = (i >= DelayR) ? (OutMono[i - DelayR] * GainR) : 0.f;
            Stereo[i * 2]     = static_cast<int16>(FMath::Clamp(SL, -1.f, 1.f) * 29000.f);
            Stereo[i * 2 + 1] = static_cast<int16>(FMath::Clamp(SR, -1.f, 1.f) * 29000.f);
        }

        USoundWaveProcedural* Wave = NewObject<USoundWaveProcedural>();
        if (!Wave)
            return;
        Wave->SetSampleRate(SampleRate);
        Wave->NumChannels = 2;
        Wave->Duration = static_cast<float>(TotalFrames) / static_cast<float>(SampleRate);
        Wave->SoundGroup = SOUNDGROUP_Effects;
        Wave->bLooping = false;
        Wave->QueueAudio(reinterpret_cast<const uint8*>(Stereo.GetData()), Stereo.Num() * sizeof(int16));
        UGameplayStatics::PlaySound2D(World, Wave, FinalVol, FMath::Clamp(Pitch, 0.35f, 1.75f));
    }

    TArray<int16> MakeBossRoarSound(bool bEnraged)
    {
        // Deep terrifying underwater Apex Boss leviathan growl + jagged resonant surge!
        const int32 Count = FMath::RoundToInt(SampleRate * (bEnraged ? 0.85f : 0.62f));
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(bEnraged ? 7711 : 5503);
        float Lp = 0.f, SubP = 0.f, MidP = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            Lp = FMath::Lerp(Lp, Rng.FRandRange(-1.f, 1.f), 0.08f);
            const float BaseHz = bEnraged ? FMath::Lerp(118.f, 44.f, T) : FMath::Lerp(96.f, 52.f, T);
            SubP += UE_TWO_PI * BaseHz / SampleRate;
            MidP += UE_TWO_PI * (BaseHz * 2.48f) / SampleRate;
            const float Env = FMath::SmoothStep(0.f, 1.f, T * 14.f) * FMath::Exp(-2.2f * T) * (1.f - T);
            const float Growl = FMath::Sin(SubP) * 0.54f + FMath::Sin(MidP) * (bEnraged ? 0.30f : 0.18f) + Lp * 0.42f;
            Out[i] = static_cast<int16>(FMath::Clamp(Growl * Env, -1.f, 1.f) * 29000.f);
        }
        return Out;
    }

    TArray<int16> MakeAchievementChimeSound()
    {
        // Sparkling AAA trophy unlock chime (rising crystalline D-F#-A-D5 oceanic chord shimmer)!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.88f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        const float Notes[4] = { 587.33f, 739.99f, 880.00f, 1174.66f };
        float P[4] = { 0.f, 0.f, 0.f, 0.f };
        for (int32 i = 0; i < Count; ++i)
        {
            const float Sec = static_cast<float>(i) / static_cast<float>(SampleRate);
            float Sum = 0.f;
            for (int32 n = 0; n < 4; ++n)
            {
                const float Start = n * 0.075f;
                if (Sec < Start) continue;
                const float Local = Sec - Start;
                P[n] += UE_TWO_PI * Notes[n] / SampleRate;
                const float Env = FMath::SmoothStep(0.f, 1.f, Local * 38.f) * FMath::Exp(-3.6f * Local);
                Sum += (FMath::Sin(P[n]) * 0.72f + FMath::Sin(P[n] * 2.f) * 0.20f) * Env * 0.24f;
            }
            Out[i] = static_cast<int16>(FMath::Clamp(Sum, -1.f, 1.f) * 28500.f);
        }
        return Out;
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

    TArray<int16> MakeExploreMusicLoop()
    {
        // Track 2 (#61 / #137): 12s lush sunlit ABZU-inspired reef exploration (warm ocean cello + pentatonic marimba).
        constexpr float Duration = 12.0f;
        const int32 Count = FMath::RoundToInt(SampleRate * Duration);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);

        const float BassRoots[4] = { 130.81f, 146.83f, 110.00f, 98.00f }; // C3 -> D3 -> A2 -> G2
        const float Fifths[4]    = { 196.00f, 220.00f, 164.81f, 146.83f };
        const float MarimbaNotes[16] = {
            523.25f, 659.25f, 783.99f, 587.33f,
            587.33f, 783.99f, 880.00f, 659.25f,
            440.00f, 523.25f, 659.25f, 783.99f,
            392.00f, 523.25f, 587.33f, 659.25f
        };
        float P1 = 0.f, P2 = 0.f, MP = 0.f;
        float CurRoot = BassRoots[0], CurFifth = Fifths[0];
        int32 PrevNote = -1;

        for (int32 i = 0; i < Count; ++i)
        {
            const float Sec = static_cast<float>(i) / static_cast<float>(SampleRate);
            const float T = Sec / Duration;
            const int32 Bar = FMath::Clamp(FMath::FloorToInt(Sec / 3.0f), 0, 3);
            CurRoot = FMath::Lerp(CurRoot, BassRoots[Bar], 0.0005f);
            CurFifth = FMath::Lerp(CurFifth, Fifths[Bar], 0.0005f);
            P1 += UE_TWO_PI * CurRoot / SampleRate;
            P2 += UE_TWO_PI * CurFifth / SampleRate;
            const float Swell = 0.65f + 0.35f * FMath::Sin(UE_TWO_PI * T * 3.0f);
            const float WarmPad = (FMath::Sin(P1) * 0.55f + FMath::Sin(P2) * 0.35f + FMath::Sin(P1 * 2.f) * 0.10f) * 0.18f * Swell;

            const int32 NoteIdx = FMath::Clamp(FMath::FloorToInt(Sec / 0.75f), 0, 15);
            const float Local = Sec - NoteIdx * 0.75f;
            if (NoteIdx != PrevNote) { MP = 0.f; PrevNote = NoteIdx; }
            MP += UE_TWO_PI * MarimbaNotes[NoteIdx] / SampleRate;
            const float MEnv = FMath::SmoothStep(0.f, 1.f, Local * 32.f) * FMath::Exp(-5.2f * Local);
            const float Marimba = (FMath::Sin(MP) * 0.82f + FMath::Sin(MP * 2.f) * 0.14f) * MEnv * 0.11f;

            const float Seam = FMath::Min(1.f, FMath::Min(T * 16.f, (1.f - T) * 16.f));
            Out[i] = static_cast<int16>(FMath::Clamp((WarmPad + Marimba) * Seam, -1.f, 1.f) * 24000.f);
        }
        return Out;
    }

    TArray<int16> MakeDangerMusicLoop()
    {
        // Track 3 (#61 / #92 / #137): 8s tense Jaws/Subnautica predator ostinato (low pulsing D minor + heartbeat thrum).
        constexpr float Duration = 8.0f;
        const int32 Count = FMath::RoundToInt(SampleRate * Duration);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);

        const float Ostinato[8] = { 73.42f, 77.78f, 73.42f, 87.31f, 73.42f, 77.78f, 65.41f, 69.30f }; // D2 Eb2 D2 F2 D2 Eb2 C2 C#2
        float SubP = 0.f, StrP = 0.f, HighP = 0.f;
        float CurHz = Ostinato[0];

        for (int32 i = 0; i < Count; ++i)
        {
            const float Sec = static_cast<float>(i) / static_cast<float>(SampleRate);
            const float T = Sec / Duration;
            const int32 Step = FMath::Clamp(FMath::FloorToInt(Sec / 1.0f), 0, 7);
            const float BeatT = FMath::Fmod(Sec, 0.5f) / 0.5f;
            CurHz = FMath::Lerp(CurHz, Ostinato[Step], 0.002f);

            SubP += UE_TWO_PI * CurHz / SampleRate;
            StrP += UE_TWO_PI * (CurHz * 2.f) / SampleRate;
            HighP += UE_TWO_PI * (CurHz * 4.5f) / SampleRate; // dissonant tritone shimmer

            const float Pulse = FMath::SmoothStep(0.f, 1.f, BeatT * 14.f) * FMath::Exp(-4.2f * BeatT);
            const float Bass = (FMath::Sin(SubP) * 0.72f + FMath::Sin(StrP) * 0.28f) * (0.14f + 0.28f * Pulse);
            const float Tension = FMath::Sin(HighP) * (0.04f + 0.03f * FMath::Sin(UE_TWO_PI * T * 4.f));

            const float Seam = FMath::Min(1.f, FMath::Min(T * 16.f, (1.f - T) * 16.f));
            Out[i] = static_cast<int16>(FMath::Clamp((Bass + Tension) * Seam, -1.f, 1.f) * 25000.f);
        }
        return Out;
    }

    TArray<int16> MakeFrenzyMusicLoop()
    {
        // Track 4 (#61 / #137): 8s high-energy Feeding Frenzy synth pulse + uplifting heroic reef arpeggio!
        constexpr float Duration = 8.0f;
        const int32 Count = FMath::RoundToInt(SampleRate * Duration);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);

        const float BassLine[4] = { 146.83f, 174.61f, 196.00f, 220.00f }; // D3 F3 G3 A3
        const float Arp[16] = {
            587.33f, 739.99f, 880.00f, 1174.66f,
            698.46f, 880.00f, 1046.50f, 1396.91f,
            783.99f, 987.77f, 1174.66f, 1567.98f,
            880.00f, 1108.73f, 1318.51f, 1760.00f
        };
        float BassP = 0.f, ArpP = 0.f;
        int32 PrevArp = -1;

        for (int32 i = 0; i < Count; ++i)
        {
            const float Sec = static_cast<float>(i) / static_cast<float>(SampleRate);
            const float T = Sec / Duration;
            const int32 Bar = FMath::Clamp(FMath::FloorToInt(Sec / 2.0f), 0, 3);
            const float BeatT = FMath::Fmod(Sec, 0.25f) / 0.25f;
            BassP += UE_TWO_PI * BassLine[Bar] / SampleRate;
            const float KickEnv = FMath::Exp(-5.5f * BeatT);
            const float Bass = (FMath::Sin(BassP) * 0.65f + FMath::Sin(BassP * 0.5f) * 0.35f) * (0.12f + 0.22f * KickEnv);

            const int32 ArpIdx = FMath::Clamp(FMath::FloorToInt(Sec / 0.25f), 0, 31) % 16;
            const float Local = FMath::Fmod(Sec, 0.25f);
            if (ArpIdx != PrevArp) { ArpP = 0.f; PrevArp = ArpIdx; }
            ArpP += UE_TWO_PI * Arp[ArpIdx] / SampleRate;
            const float ArpEnv = FMath::SmoothStep(0.f, 1.f, Local * 55.f) * FMath::Exp(-9.5f * Local);
            const float Lead = (FMath::Sin(ArpP) * 0.72f + FMath::Sin(ArpP * 2.f) * 0.22f) * ArpEnv * 0.16f;

            const float Seam = FMath::Min(1.f, FMath::Min(T * 16.f, (1.f - T) * 16.f));
            Out[i] = static_cast<int16>(FMath::Clamp((Bass + Lead) * Seam, -1.f, 1.f) * 25000.f);
        }
        return Out;
    }

    TArray<int16> MakeFrenzyStartSound()
    {
        // Explosive golden oceanic power surge + rising heroic triad!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.65f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        const float Hz[3] = { 293.66f, 440.00f, 587.33f };
        float P[3] = { 0.f, 0.f, 0.f };
        float SweepP = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            SweepP += UE_TWO_PI * FMath::Lerp(95.f, 340.f, T) / SampleRate;
            float Sum = FMath::Sin(SweepP) * FMath::Exp(-3.2f * T) * 0.34f;
            for (int32 n = 0; n < 3; ++n)
            {
                P[n] += UE_TWO_PI * Hz[n] * (1.f + 0.08f * T) / SampleRate;
                const float Env = FMath::SmoothStep(0.f, 1.f, T * 20.f) * FMath::Exp(-2.6f * T);
                Sum += (FMath::Sin(P[n]) * 0.75f + FMath::Sin(P[n] * 2.f) * 0.20f) * Env * 0.18f;
            }
            Out[i] = static_cast<int16>(FMath::Clamp(Sum, -1.f, 1.f) * 29000.f);
        }
        return Out;
    }

    TArray<int16> MakeDiscoveryChimeSound()
    {
        // Subnautica-inspired sonar scan ping + sparkling major-7th discovery flourish!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.76f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        const float Notes[4] = { 523.25f, 659.25f, 783.99f, 987.77f }; // Cmaj7
        float P[4] = { 0.f, 0.f, 0.f, 0.f };
        for (int32 i = 0; i < Count; ++i)
        {
            const float Sec = static_cast<float>(i) / static_cast<float>(SampleRate);
            float Sum = 0.f;
            for (int32 n = 0; n < 4; ++n)
            {
                const float Start = n * 0.075f;
                if (Sec < Start) continue;
                const float Local = Sec - Start;
                P[n] += UE_TWO_PI * Notes[n] / SampleRate;
                const float Env = FMath::SmoothStep(0.f, 1.f, Local * 45.f) * FMath::Exp(-4.2f * Local);
                Sum += (FMath::Sin(P[n]) * 0.80f + FMath::Sin(P[n] * 3.f) * 0.12f) * Env * 0.20f;
            }
            Out[i] = static_cast<int16>(FMath::Clamp(Sum, -1.f, 1.f) * 28000.f);
        }
        return Out;
    }

    TArray<int16> MakeContractFanfareSound()
    {
        // Crisp joyful 3-step golden reward fanfare!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.58f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        const float Notes[3] = { 587.33f, 739.99f, 880.00f }; // D5 F#5 A5
        float P[3] = { 0.f, 0.f, 0.f };
        for (int32 i = 0; i < Count; ++i)
        {
            const float Sec = static_cast<float>(i) / static_cast<float>(SampleRate);
            float Sum = 0.f;
            for (int32 n = 0; n < 3; ++n)
            {
                const float Start = n * 0.095f;
                if (Sec < Start) continue;
                const float Local = Sec - Start;
                P[n] += UE_TWO_PI * Notes[n] / SampleRate;
                const float Env = FMath::SmoothStep(0.f, 1.f, Local * 38.f) * FMath::Exp(-4.8f * Local);
                Sum += (FMath::Sin(P[n]) * 0.78f + FMath::Sin(P[n] * 2.f) * 0.18f) * Env * 0.24f;
            }
            Out[i] = static_cast<int16>(FMath::Clamp(Sum, -1.f, 1.f) * 28500.f);
        }
        return Out;
    }

    TArray<int16> MakeUpgradeEvolveSound()
    {
        // Bio-harmonic ascending evolution shimmer + warm pearl chime!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.52f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        float P1 = 0.f, P2 = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            P1 += UE_TWO_PI * FMath::Lerp(329.63f, 659.25f, T) / SampleRate;
            P2 += UE_TWO_PI * FMath::Lerp(493.88f, 987.77f, T) / SampleRate;
            const float Env = FMath::SmoothStep(0.f, 1.f, T * 22.f) * FMath::Exp(-3.4f * T);
            const float Sample = (FMath::Sin(P1) * 0.55f + FMath::Sin(P2) * 0.40f) * Env * 0.42f;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28500.f);
        }
        return Out;
    }

    TArray<int16> MakePhotoShutterSound()
    {
        // Crisp mechanical waterproof camera shutter double-click!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.14f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(7741);
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float Click1 = FMath::Exp(-55.f * T);
            const float Click2 = T > 0.36f ? FMath::Exp(-65.f * (T - 0.36f)) * 0.72f : 0.f;
            const float Sample = Rng.FRandRange(-1.f, 1.f) * (Click1 + Click2) * 0.65f;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28000.f);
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

    // Phase 5 (#176): Channel 6 — Seamless 6-second Andaman Surface Ambience (Ocean Surf + Tropical Sea Breeze + Distant Seabirds)
    TArray<int16> MakeSurfaceAmbienceLoop()
    {
        constexpr float Duration = 6.0f;
        const int32 Count = FMath::RoundToInt(SampleRate * Duration);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(5193);

        float SurfLp = 0.f;
        float SurfLp2 = 0.f;
        float BreezeLp = 0.f;
        float BreezeHpPrev = 0.f;
        float GullPhase = 0.f;

        for (int32 i = 0; i < Count; ++i)
        {
            const float Sec = static_cast<float>(i) / static_cast<float>(SampleRate);
            const float T = Sec / Duration;
            const float White = Rng.FRandRange(-1.f, 1.f);

            // Rolling turquoise ocean surf waves (two staggered crests across 6 seconds)
            SurfLp = FMath::Lerp(SurfLp, White, 0.085f);
            SurfLp2 = FMath::Lerp(SurfLp2, SurfLp, 0.12f);
            const float WaveCrest = 0.45f + 0.35f * FMath::Sin(UE_TWO_PI * T * 1.0f) + 0.20f * FMath::Sin(UE_TWO_PI * T * 2.0f + 1.1f);
            const float Surf = SurfLp2 * 1.55f * WaveCrest;

            // Crisp airy tropical sea breeze (band-pass filtered shimmer)
            BreezeLp = FMath::Lerp(BreezeLp, White, 0.34f);
            const float BreezeBand = BreezeLp - BreezeHpPrev * 0.72f;
            BreezeHpPrev = BreezeLp;
            const float BreezeSwell = 0.58f + 0.42f * FMath::Sin(UE_TWO_PI * T * 1.0f + 2.2f);
            const float Breeze = BreezeBand * 0.22f * BreezeSwell;

            // Subtle distant Andaman sea-tern / gull glides at Sec=1.35..1.85 and Sec=4.10..4.55
            float Gull = 0.f;
            auto SampleGull = [&](float StartSec, float LenSec, float HighHz, float LowHz, float Gain)
            {
                if (Sec >= StartSec && Sec < StartSec + LenSec)
                {
                    const float Gt = (Sec - StartSec) / LenSec;
                    const float Hz = FMath::Lerp(HighHz, LowHz, Gt * Gt) + 45.f * FMath::Sin(UE_TWO_PI * Gt * 3.0f);
                    GullPhase += UE_TWO_PI * Hz / SampleRate;
                    const float Env = FMath::Sin(PI * Gt) * FMath::Exp(-1.6f * Gt);
                    Gull += (FMath::Sin(GullPhase) * 0.75f + FMath::Sin(GullPhase * 2.f) * 0.20f) * Env * Gain;
                }
            };
            SampleGull(1.30f, 0.48f, 1980.f, 1340.f, 0.055f);
            SampleGull(4.05f, 0.42f, 1820.f, 1280.f, 0.042f);

            const float SeamFade = FMath::Min(1.f, FMath::Min(T * 18.f, (1.f - T) * 18.f));
            const float Sample = (Surf + Breeze + Gull) * SeamFade;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 24000.f);
        }
        return Out;
    }

    // Phase 5 (#176): 5 Cached Procedural Surface SFX
    TArray<int16> MakeSurfaceBreachSound()
    {
        // Explosive refreshing water-surface rupture + foaming upward spray hiss + bright aquatic lift!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.54f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(5401);
        float LowN = 0.f, HighN = 0.f, HpPrev = 0.f;
        float SubP = 0.f, LiftP = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float W = Rng.FRandRange(-1.f, 1.f);
            LowN = FMath::Lerp(LowN, W, 0.12f);
            HighN = FMath::Lerp(HighN, W, 0.62f);
            const float Spray = HighN - HpPrev * 0.65f;
            HpPrev = HighN;
            SubP += UE_TWO_PI * FMath::Lerp(165.f, 64.f, T) / SampleRate;
            LiftP += UE_TWO_PI * FMath::Lerp(280.f, 690.f, FMath::Sqrt(T)) / SampleRate;
            const float BurstEnv = FMath::SmoothStep(0.f, 1.f, T * 34.f) * FMath::Exp(-4.2f * T);
            const float SprayEnv = FMath::SmoothStep(0.f, 1.f, T * 18.f) * FMath::Exp(-2.6f * T) * (1.f - T);
            const float Sample = BurstEnv * (FMath::Sin(SubP) * 0.42f + LowN * 0.46f)
                + SprayEnv * (Spray * 0.58f + FMath::Sin(LiftP) * 0.14f);
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 29000.f);
        }
        return Out;
    }

    TArray<int16> MakeAirWhooshSound()
    {
        // Silky open-air wind rush & weightless aerial glide whoosh near breach apex!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.42f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(5402);
        float Lp = 0.f, HpPrev = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float W = Rng.FRandRange(-1.f, 1.f);
            const float Cutoff = FMath::Lerp(0.16f, 0.42f, FMath::Sin(PI * T));
            Lp = FMath::Lerp(Lp, W, Cutoff);
            const float Band = Lp - HpPrev * 0.78f;
            HpPrev = Lp;
            const float Env = FMath::Sin(PI * T) * FMath::Sin(PI * T);
            Out[i] = static_cast<int16>(FMath::Clamp(Band * Env * 0.85f, -1.f, 1.f) * 26000.f);
        }
        return Out;
    }

    TArray<int16> MakeWaterSplashReentrySound(bool bSpearDive)
    {
        // Spear Dive = sleek slicing entry + rushing bubble vortex + sparkling harmonic reward!
        // Belly-Flop = huge booming cannonball surface clap + churning sub-bass shockwave!
        const int32 Count = FMath::RoundToInt(SampleRate * (bSpearDive ? 0.64f : 0.76f));
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(bSpearDive ? 5403 : 5404);
        float LowN = 0.f, MidN = 0.f, SubP = 0.f, VortexP = 0.f, ChimeP = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float W = Rng.FRandRange(-1.f, 1.f);
            LowN = FMath::Lerp(LowN, W, bSpearDive ? 0.14f : 0.08f);
            MidN = FMath::Lerp(MidN, W, bSpearDive ? 0.44f : 0.32f);
            SubP += UE_TWO_PI * (bSpearDive ? FMath::Lerp(180.f, 68.f, T) : FMath::Lerp(132.f, 38.f, FMath::Sqrt(T))) / SampleRate;
            VortexP += UE_TWO_PI * FMath::Lerp(240.f, 520.f, T) / SampleRate;
            ChimeP += UE_TWO_PI * 783.99f / SampleRate;

            const float ImpactEnv = FMath::SmoothStep(0.f, 1.f, T * 50.f) * FMath::Exp((bSpearDive ? -5.8f : -3.2f) * T);
            const float FoamEnv = FMath::SmoothStep(0.f, 1.f, T * 16.f) * FMath::Exp(-2.8f * T) * (1.f - T);
            float Sample = 0.f;
            if (bSpearDive)
            {
                const float Vortex = FMath::Sin(VortexP) * FoamEnv * 0.16f;
                const float Reward = T > 0.10f ? FMath::Sin(ChimeP) * FMath::Exp(-6.5f * (T - 0.10f)) * 0.18f : 0.f;
                Sample = ImpactEnv * (FMath::Sin(SubP) * 0.36f + MidN * 0.48f) + FoamEnv * LowN * 0.40f + Vortex + Reward;
            }
            else
            {
                const float Clap = FMath::Exp(-24.f * T) * MidN * 0.72f;
                Sample = Clap + ImpactEnv * (FMath::Sin(SubP) * 0.62f + LowN * 0.56f) + FoamEnv * MidN * 0.38f;
            }
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 29500.f);
        }
        return Out;
    }

    TArray<int16> MakeSurfaceSkimRippleSound()
    {
        // Delicate frothy dorsal-fin wave-crest slicing & water lapping!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.24f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(5405);
        float Lp = 0.f, HpPrev = 0.f, BubP = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float W = Rng.FRandRange(-1.f, 1.f);
            Lp = FMath::Lerp(Lp, W, 0.38f);
            const float Crisp = Lp - HpPrev * 0.62f;
            HpPrev = Lp;
            BubP += UE_TWO_PI * FMath::Lerp(480.f, 820.f, T) / SampleRate;
            const float Env = FMath::Sin(PI * T) * FMath::Exp(-1.8f * T);
            const float Sample = (Crisp * 0.42f + FMath::Sin(BubP) * 0.10f) * Env;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 24000.f);
        }
        return Out;
    }

    TArray<int16> MakeCoastalSplashDeflectSound()
    {
        // Foaming karst-cliff surf rebound & gentle watery current deflection!
        const int32 Count = FMath::RoundToInt(SampleRate * 0.36f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(5406);
        float LowN = 0.f, HighN = 0.f, SubP = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            const float W = Rng.FRandRange(-1.f, 1.f);
            LowN = FMath::Lerp(LowN, W, 0.12f);
            HighN = FMath::Lerp(HighN, W, 0.48f);
            SubP += UE_TWO_PI * FMath::Lerp(110.f, 58.f, T) / SampleRate;
            const float Env = FMath::SmoothStep(0.f, 1.f, T * 26.f) * FMath::Exp(-3.6f * T) * (1.f - T);
            const float Sample = Env * (LowN * 0.46f + HighN * 0.32f + FMath::Sin(SubP) * 0.28f);
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 27500.f);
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
        static const TArray<int16> Pcm = MakeUiHoverSound();
        PlayPCM(World, Pcm, 0.36f);
    }

    void PlayUiClick(UWorld* World)       { static const TArray<int16> P = MakeUiClickSound(); PlayPCM(World, P, 0.56f); }
    void PlayUiSpeciesSwap(UWorld* World) { static const TArray<int16> P = MakeSpeciesSwapSound(); PlayPCM(World, P, 0.58f); }
    void PlayDivePlunge(UWorld* World)    { static const TArray<int16> P = MakeDivePlungeSound(); PlayPCM(World, P, 0.72f); }

    void PlayBiteHit(UWorld* World)
    {
        static const TArray<int16> P = MakeBiteSound(true);
        PlayPCM(World, P, 0.78f * ComputeKaijuVolumeBoost(-1.f), ComputeKaijuPitch(-1.f));
    }
    void PlayBiteMiss(UWorld* World)
    {
        static const TArray<int16> P = MakeBiteSound(false);
        PlayPCM(World, P, 0.46f, ComputeKaijuPitch(-1.f));
    }
    void PlaySwallow(UWorld* World)
    {
        static const TArray<int16> P = MakeSwallowSound();
        PlayPCM(World, P, 0.68f * ComputeKaijuVolumeBoost(-1.f), FMath::Lerp(1.0f, ComputeKaijuPitch(-1.f), 0.65f));
    }
    void PlayGrowth(UWorld* World)   { static const TArray<int16> P = MakeGrowthArpeggio(); PlayPCM(World, P, 0.72f); }
    void PlayRivalCue(UWorld* World) { static const TArray<int16> P = MakeTone(145.f, 88.f, 0.34f, 0.44f); PlayPCM(World, P, 0.72f); }
    void PlayNestCue(UWorld* World)  { static const TArray<int16> P = MakeChord(523.2f, 659.2f, 0.28f, 0.26f); PlayPCM(World, P, 0.58f); }
    void PlayAbilityCue(UWorld* World, bool bPredatorLunge)
    {
        static const TArray<int16> PLunge = MakeAbilitySound(true);
        static const TArray<int16> PDart  = MakeAbilitySound(false);
        PlayPCM(World, bPredatorLunge ? PLunge : PDart, 0.70f);
    }
    void PlayCoilStrike(UWorld* World)
    {
        static const TArray<int16> PLunge = MakeAbilitySound(true);
        static const TArray<int16> PSub   = MakeTone(165.f, 54.f, 0.30f, 0.48f);
        PlayPCM(World, PLunge, 0.78f);
        PlayPCM(World, PSub, 0.72f);
    }
    void PlayKillChime(UWorld* World)
    {
        static const TArray<int16> P = MakeChord(440.f, 659.25f, 0.22f, 0.26f);
        PlayPCM(World, P, 0.56f);
    }

    void PlayDangerPulse(UWorld* World)
    {
        if (!World)
            return;
        const double Now = World->GetTimeSeconds();
        if (Now - LastDangerPulseTime < 1.35)
            return;
        LastDangerPulseTime = Now;
        static const TArray<int16> P = MakeTone(82.f, 48.f, 0.24f, 0.46f);
        PlayPCM(World, P, 0.62f);
    }

    void PlayFrenzyStart(UWorld* World)      { static const TArray<int16> P = MakeFrenzyStartSound(); PlayPCM(World, P, 0.78f); }
    void PlayContractComplete(UWorld* World) { static const TArray<int16> P = MakeContractFanfareSound(); PlayPCM(World, P, 0.70f); }
    void PlayDiscoveryChime(UWorld* World)   { static const TArray<int16> P = MakeDiscoveryChimeSound(); PlayPCM(World, P, 0.72f); }
    void PlayUpgradeEvolve(UWorld* World)    { static const TArray<int16> P = MakeUpgradeEvolveSound(); PlayPCM(World, P, 0.72f); }
    void PlayPhotoShutter(UWorld* World)     { static const TArray<int16> P = MakePhotoShutterSound(); PlayPCM(World, P, 0.65f); }
    TArray<int16> MakeDeathStingSound()
    {
        // Dramatic deep-water sub-bass descent + mournful minor ocean bell + muffled bubble exhale.
        const int32 Count = FMath::RoundToInt(SampleRate * 0.92f);
        TArray<int16> Out;
        Out.SetNumUninitialized(Count);
        FRandomStream Rng(8813);
        float LowNoise = 0.f;
        float SubP = 0.f, BellA = 0.f, BellB = 0.f;
        for (int32 i = 0; i < Count; ++i)
        {
            const float T = static_cast<float>(i) / static_cast<float>(Count);
            LowNoise = FMath::Lerp(LowNoise, Rng.FRandRange(-1.f, 1.f), 0.05f);
            SubP  += UE_TWO_PI * FMath::Lerp(118.f, 38.f, FMath::Sqrt(T)) / SampleRate;
            BellA += UE_TWO_PI * 220.f / SampleRate;
            BellB += UE_TWO_PI * 261.63f / SampleRate; // Minor third (A3 + C4)
            const float SubEnv  = FMath::SmoothStep(0.f, 1.f, T * 24.f) * FMath::Exp(-2.3f * T);
            const float BellEnv = FMath::SmoothStep(0.f, 1.f, T * 18.f) * FMath::Exp(-3.4f * T);
            const float Sample  = FMath::Sin(SubP) * 0.56f * SubEnv
                + (FMath::Sin(BellA) * 0.22f + FMath::Sin(BellB) * 0.16f) * BellEnv
                + LowNoise * 0.26f * SubEnv;
            Out[i] = static_cast<int16>(FMath::Clamp(Sample, -1.f, 1.f) * 28500.f);
        }
        return Out;
    }

    void PlayAchievementChime(UWorld* World) { static const TArray<int16> P = MakeAchievementChimeSound(); PlayPCM(World, P, 0.78f); }
    void PlayDeathSting(UWorld* World)       { static const TArray<int16> P = MakeDeathStingSound(); PlayPCM(World, P, 0.84f); }

    void SetBiomeReverb(uint8 ReverbKind)
    {
        GActiveBiomeReverb = FMath::Clamp<uint8>(ReverbKind, 0, 3);
    }

    uint8 GetActiveBiomeReverb()
    {
        return GActiveBiomeReverb;
    }

    void PlaySpatialRivalCue(UWorld* World, const FVector& SourceLoc, const FVector& ListenerLoc, const FVector& ListenerRight)
    {
        static const TArray<int16> P = MakeTone(145.f, 88.f, 0.34f, 0.44f);
        PlaySpatialPCM(World, P, SourceLoc, ListenerLoc, ListenerRight, 1800.f, 0.80f);
    }

    void PlaySpatialBossRoar(UWorld* World, const FVector& SourceLoc, const FVector& ListenerLoc, const FVector& ListenerRight, bool bEnraged)
    {
        static const TArray<int16> PNorm = MakeBossRoarSound(false);
        static const TArray<int16> PRage = MakeBossRoarSound(true);
        PlaySpatialPCM(World, bEnraged ? PRage : PNorm, SourceLoc, ListenerLoc, ListenerRight, 2600.f, bEnraged ? 0.92f : 0.82f);
    }

    void PlaySpatialBiteHit(UWorld* World, const FVector& SourceLoc, const FVector& ListenerLoc, const FVector& ListenerRight)
    {
        static const TArray<int16> P = MakeBiteSound(true);
        PlaySpatialPCM(World, P, SourceLoc, ListenerLoc, ListenerRight, 1200.f,
            0.80f * ComputeKaijuVolumeBoost(-1.f), ComputeKaijuPitch(-1.f));
    }

    // Phase 5 (#176): Kaiju Bass Scaling & 5 Cached Surface SFX
    void SetPlayerScaleRatio(float ScaleRatio)
    {
        GPlayerScaleRatio = FMath::Clamp(ScaleRatio, 0.5f, 12.0f);
    }

    float GetActiveKaijuPitch()
    {
        return ComputeKaijuPitch(GPlayerScaleRatio);
    }

    float GetSurfaceAmbienceBlend()
    {
        return CurrentSurfaceBlend;
    }

    void PlaySurfaceBreach(UWorld* World, float ScaleRatio)
    {
        static const TArray<int16> P = MakeSurfaceBreachSound();
        PlayPCM(World, P, 0.84f * ComputeKaijuVolumeBoost(ScaleRatio), ComputeKaijuPitch(ScaleRatio));
    }

    void PlayAirWhoosh(UWorld* World, float ScaleRatio)
    {
        static const TArray<int16> P = MakeAirWhooshSound();
        PlayPCM(World, P, 0.54f, FMath::Lerp(1.0f, ComputeKaijuPitch(ScaleRatio), 0.45f));
    }

    void PlayWaterSplashReentry(UWorld* World, bool bSpearDive, float ScaleRatio)
    {
        static const TArray<int16> PSpear = MakeWaterSplashReentrySound(true);
        static const TArray<int16> PBelly = MakeWaterSplashReentrySound(false);
        const float BaseVol = bSpearDive ? 0.80f : 0.94f;
        PlayPCM(World, bSpearDive ? PSpear : PBelly,
            BaseVol * ComputeKaijuVolumeBoost(ScaleRatio), ComputeKaijuPitch(ScaleRatio));
    }

    void PlaySurfaceSkimRipple(UWorld* World, float ScaleRatio)
    {
        if (!World)
            return;
        const double Now = World->GetTimeSeconds();
        if (Now - LastSkimRippleTime < 0.42)
            return;
        LastSkimRippleTime = Now;
        static const TArray<int16> P = MakeSurfaceSkimRippleSound();
        PlayPCM(World, P, 0.34f, FMath::Lerp(1.0f, ComputeKaijuPitch(ScaleRatio), 0.35f));
    }

    void PlayCoastalSplashDeflect(UWorld* World, float ScaleRatio)
    {
        if (!World)
            return;
        const double Now = World->GetTimeSeconds();
        if (Now - LastCoastalSplashTime < 0.38)
            return;
        LastCoastalSplashTime = Now;
        static const TArray<int16> P = MakeCoastalSplashDeflectSound();
        PlayPCM(World, P, 0.62f * ComputeKaijuVolumeBoost(ScaleRatio), ComputeKaijuPitch(ScaleRatio));
    }

    void UpdateUnderwaterAmbience(UWorld* World, float DepthMeters, bool bPaused, bool bInHub, bool bThreatened, bool bFrenzy,
        bool bCameraAboveWater, float PlayerScaleRatio)
    {
        SetPlayerScaleRatio(PlayerScaleRatio);

        // Smooth 0.18s Dramatic Relief crossfade (speed 14.0 -> ~93% blend in 0.18s) even in smoke tests!
        const float AudioDt = World ? FMath::Clamp(World->GetDeltaSeconds(), 0.016f, 0.06f) : 0.016f;
        const float TargetSurface = (bCameraAboveWater && !bInHub) ? 1.0f : 0.0f;
        CurrentSurfaceBlend = FMath::FInterpTo(CurrentSurfaceBlend, TargetSurface, AudioDt, 14.0f);

        if (!World || IsRunningCommandlet())
            return;

        if (AmbienceLoopPcm.Num() == 0)        AmbienceLoopPcm = MakeUnderwaterAmbienceLoop();
        if (SurfaceAmbienceLoopPcm.Num() == 0) SurfaceAmbienceLoopPcm = MakeSurfaceAmbienceLoop();
        if (HubMusicLoopPcm.Num() == 0)        HubMusicLoopPcm = MakeChillHubMusicLoop();
        if (ExploreMusicLoopPcm.Num() == 0)    ExploreMusicLoopPcm = MakeExploreMusicLoop();
        if (DangerMusicLoopPcm.Num() == 0)     DangerMusicLoopPcm = MakeDangerMusicLoop();
        if (FrenzyMusicLoopPcm.Num() == 0)     FrenzyMusicLoopPcm = MakeFrenzyMusicLoop();

        auto SpawnLoopStream = [&](const TArray<int16>& Pcm, ESoundGroup Group, float InitVol,
            TWeakObjectPtr<USoundWaveProcedural>& OutWave, TWeakObjectPtr<UAudioComponent>& OutComp)
        {
            USoundWaveProcedural* W = NewObject<USoundWaveProcedural>();
            if (!W) return;
            W->SetSampleRate(SampleRate);
            W->NumChannels = 1;
            W->Duration = INDEFINITELY_LOOPING_DURATION;
            W->SoundGroup = Group;
            W->bLooping = false;
            W->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), Pcm.Num() * sizeof(int16));
            OutWave = W;
            OutComp = UGameplayStatics::SpawnSound2D(World, W, InitVol, 1.f, 0.f, nullptr, false, false);
        };

        if (AmbienceWorld.Get() != World || !AmbienceComponent.IsValid() || !AmbienceWave.IsValid())
        {
            auto StopOld = [](TWeakObjectPtr<UAudioComponent>& CompPtr)
            {
                if (UAudioComponent* Old = CompPtr.Get())
                {
                    Old->Stop();
                    Old->DestroyComponent();
                }
                CompPtr.Reset();
            };
            StopOld(AmbienceComponent);
            StopOld(SurfaceAmbienceComponent);
            StopOld(HubMusicComponent);
            StopOld(ExploreMusicComponent);
            StopOld(DangerMusicComponent);
            StopOld(FrenzyMusicComponent);

            AmbienceWorld = World;
            CurrentHubGain = 0.f;
            CurrentExploreGain = 0.f;
            CurrentDangerGain = 0.f;
            CurrentFrenzyGain = 0.f;

            SpawnLoopStream(AmbienceLoopPcm, SOUNDGROUP_Default, 0.24f, AmbienceWave, AmbienceComponent);
            SpawnLoopStream(SurfaceAmbienceLoopPcm, SOUNDGROUP_Default, 0.001f, SurfaceAmbienceWave, SurfaceAmbienceComponent);
            SpawnLoopStream(HubMusicLoopPcm, SOUNDGROUP_Music, 0.005f, HubMusicWave, HubMusicComponent);
            SpawnLoopStream(ExploreMusicLoopPcm, SOUNDGROUP_Music, 0.005f, ExploreMusicWave, ExploreMusicComponent);
            SpawnLoopStream(DangerMusicLoopPcm, SOUNDGROUP_Music, 0.005f, DangerMusicWave, DangerMusicComponent);
            SpawnLoopStream(FrenzyMusicLoopPcm, SOUNDGROUP_Music, 0.005f, FrenzyMusicWave, FrenzyMusicComponent);
        }

        auto KeepLoopFed = [](TWeakObjectPtr<USoundWaveProcedural>& WavePtr, const TArray<int16>& Pcm)
        {
            if (USoundWaveProcedural* Wave = WavePtr.Get())
            {
                const int32 Bytes = Pcm.Num() * static_cast<int32>(sizeof(int16));
                if (Wave->GetAvailableAudioByteCount() < Bytes)
                    Wave->QueueAudio(reinterpret_cast<const uint8*>(Pcm.GetData()), Bytes);
            }
        };
        KeepLoopFed(AmbienceWave, AmbienceLoopPcm);
        KeepLoopFed(SurfaceAmbienceWave, SurfaceAmbienceLoopPcm);
        KeepLoopFed(HubMusicWave, HubMusicLoopPcm);
        KeepLoopFed(ExploreMusicWave, ExploreMusicLoopPcm);
        KeepLoopFed(DangerMusicWave, DangerMusicLoopPcm);
        KeepLoopFed(FrenzyMusicWave, FrenzyMusicLoopPcm);

        const float AmbScale = GMasterVolume * GAmbienceVolume;
        const float DepthFrac = FMath::Clamp(DepthMeters / 22.f, 0.f, 1.f);

        // Channel 1: Underwater Muffled Reef Ambience (ducks smoothly to 12% when CameraEye breaks into air!)
        if (UAudioComponent* Comp = AmbienceComponent.Get())
        {
            const float ReverbPitch = GActiveBiomeReverb == 1 ? 0.86f
                : (GActiveBiomeReverb == 2 ? 0.90f : (GActiveBiomeReverb == 3 ? 1.08f : 1.0f));
            const float BaseVol = bInHub ? 0.26f : (bPaused ? 0.11f : FMath::Lerp(0.24f, 0.36f, DepthFrac));
            const float UnderDuck = FMath::Lerp(1.0f, 0.12f, CurrentSurfaceBlend);
            const float TargetPitch = bPaused ? 0.84f : (FMath::Lerp(1.06f, 0.78f, DepthFrac) * ReverbPitch);
            Comp->SetVolumeMultiplier(FMath::Max(0.001f, BaseVol * UnderDuck * AmbScale));
            Comp->SetPitchMultiplier(TargetPitch);
        }

        // Channel 6 (#176): Dramatic Relief Surface Ambience (Ocean Surf + Sea Breeze + Distant Seabirds)
        if (UAudioComponent* SurfComp = SurfaceAmbienceComponent.Get())
        {
            const float SurfVol = (bPaused ? 0.12f : 0.34f) * CurrentSurfaceBlend;
            SurfComp->SetVolumeMultiplier(FMath::Max(0.0005f, SurfVol * AmbScale));
            SurfComp->SetPitchMultiplier(GActiveBiomeReverb == 1 ? 0.92f : 1.02f);
        }

        // Adaptive 4-Track Dynamic Soundtrack (#61 + #92 Danger Ducking + #137 + #176 Dramatic Relief Open-Air Presence!)
        const bool bActivePlay = !bInHub && !bPaused;
        const float AirPresenceBoost = FMath::Lerp(1.0f, 1.18f, CurrentSurfaceBlend);
        const float TargetHub     = bInHub ? 0.25f : (bPaused ? 0.06f : 0.0f);
        // Explore ducks cleanly to 0.03 (~14% of normal) when Threatened or Frenzy so predator/combat cues cut through!
        const float TargetExplore = bActivePlay ? ((bFrenzy ? 0.02f : (bThreatened ? 0.03f : 0.21f)) * AirPresenceBoost) : 0.0f;
        const float TargetDanger  = (bActivePlay && bThreatened && !bFrenzy) ? (0.27f * AirPresenceBoost) : 0.0f;
        const float TargetFrenzy  = (bActivePlay && bFrenzy) ? (0.29f * AirPresenceBoost) : 0.0f;

        CurrentHubGain     = FMath::FInterpTo(CurrentHubGain,     TargetHub,     AudioDt, 3.4f);
        CurrentExploreGain = FMath::FInterpTo(CurrentExploreGain, TargetExplore, AudioDt, 3.4f);
        CurrentDangerGain  = FMath::FInterpTo(CurrentDangerGain,  TargetDanger,  AudioDt, 5.2f);
        CurrentFrenzyGain  = FMath::FInterpTo(CurrentFrenzyGain,  TargetFrenzy,  AudioDt, 5.8f);

        // Native UE Low-Pass Filter sweeps wide open (950-2400 Hz underwater -> 18,500 Hz open sky!) for crisp Dramatic Relief!
        const float UnderMusicLpf = FMath::Lerp(2400.f, 950.f, DepthFrac);
        const float MusicLpfHz = FMath::Lerp(UnderMusicLpf, 18500.f, CurrentSurfaceBlend);
        const float AirSparklePitch = FMath::Lerp(1.0f, 1.022f, CurrentSurfaceBlend);

        auto ApplyMusicFilter = [&](UAudioComponent* Comp, float Gain, float Pitch)
        {
            if (!Comp)
                return;
            Comp->SetVolumeMultiplier(FMath::Max(0.0005f, Gain * AmbScale));
            Comp->SetPitchMultiplier(Pitch);
            Comp->SetLowPassFilterEnabled(!bInHub);
            if (!bInHub)
                Comp->SetLowPassFilterFrequency(MusicLpfHz);
        };

        ApplyMusicFilter(HubMusicComponent.Get(), CurrentHubGain, bPaused ? 0.94f : 1.0f);
        ApplyMusicFilter(ExploreMusicComponent.Get(), CurrentExploreGain,
            FMath::Lerp(1.02f, 0.96f, DepthFrac) * AirSparklePitch);
        ApplyMusicFilter(DangerMusicComponent.Get(), CurrentDangerGain, AirSparklePitch);
        ApplyMusicFilter(FrenzyMusicComponent.Get(), CurrentFrenzyGain, AirSparklePitch);
    }
}
