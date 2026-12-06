#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "NurseryTypes.h"
#include "NurserySave.generated.h"

UCLASS()
class NURSERYPREVIEW_API UNurserySaveGame : public USaveGame
{
    GENERATED_BODY()

public:
    UPROPERTY() int32 BestTimedScore = 0;
    UPROPERTY() bool bCoralHindCleared = false;
    UPROPERTY() bool bClownfishCleared = false;
    UPROPERTY() bool bMorayCleared = false;
    UPROPERTY() int32 TotalKills = 0;
    UPROPERTY() uint8 LastSpecies = 0;
    UPROPERTY() uint8 LastMode = 0;
    UPROPERTY() uint8 LastMap = 0;
    UPROPERTY() uint8 LastLanguage = 0;
    UPROPERTY() TArray<FName> KeybindNames;

    // AAA Hub Audio / Controls / Display Settings
    UPROPERTY() bool bSettingsInitialized = false;
    UPROPERTY() float MasterVolume = 1.0f;
    UPROPERTY() float AmbienceVolume = 0.85f;
    UPROPERTY() float SfxVolume = 0.90f;
    UPROPERTY() float MouseSensitivity = 1.0f;
    UPROPERTY() bool bInvertLookY = false;
    UPROPERTY() float BestSurvivalSeconds = 0.f;
    UPROPERTY() uint8 LastDifficulty = 1;
    UPROPERTY() bool bScreenShake = true;
    UPROPERTY() bool bHitStop = true;
    UPROPERTY() int32 GraphicsQuality = 2;

    // AAA Phase A Retention Core (Pearls, Evolution Lab, Codex Discovery, First-Dive Tutorial, Lifetime Stats)
    UPROPERTY() bool bRetentionInitialized = false;
    UPROPERTY() int32 Pearls = 0;
    UPROPERTY() TArray<int32> EvolutionLevels;
    UPROPERTY() uint8 DiscoveredSpeciesMask = 1;
    UPROPERTY() bool bTutorialCompleted = false;
    UPROPERTY() int32 TotalDivesCompleted = 0;
    UPROPERTY() int32 BestComboEver = 0;
    UPROPERTY() int32 ContractsCycleSeed = 0;
    UPROPERTY() uint8 LastTimeOfDay = 0;

    // AAA Phase C Content & Depth (#146 Apex Bounties, #147 4 Biomes, #148 Evolution Mutations)
    UPROPERTY() TArray<uint8> UnlockedMutationsMask;
    UPROPERTY() TArray<uint8> EquippedMutations;
    UPROPERTY() uint8 DefeatedBossesMask = 0;

    // AAA Phase D Polish & Platform (#47 Versioned Backup, #150 Haptics, #151 Accessibility, #152 30 Achievements & Lifetime Stats)
    UPROPERTY() int32 SaveSchemaVersion = 5;
    UPROPERTY() bool bPlatformInitialized = false;
    UPROPERTY() uint8 ColorblindMode = 0;
    UPROPERTY() uint8 UiTextScale = 1;
    UPROPERTY() bool bReducedMotion = false;
    UPROPERTY() bool bAudioSubtitles = true;
    UPROPERTY() bool bGamepadHaptics = true;
    UPROPERTY() uint32 UnlockedAchievementsMask = 0;
    UPROPERTY() float LifetimeDiveSeconds = 0.f;
    UPROPERTY() int32 LifetimeFrenzies = 0;
    UPROPERTY() int32 LifetimeContractsDone = 0;
    UPROPERTY() int32 LifetimePearlsEarned = 0;
    UPROPERTY() int32 LifetimePhotosTaken = 0;

    // Phase 6 (#178, #181): Endless Leviathan Overgrowth, Prestige & 64-bit Achievement Mask
    UPROPERTY() bool bOvergrowthInitialized = false;
    UPROPERTY() uint64 UnlockedAchievementsMask64 = 0;
    UPROPERTY() int32 ApexPrestigeLevel = 0;
    UPROPERTY() float BestKaijuLengthMeters = 0.f;
    UPROPERTY() int32 TotalOvergrowthEndings = 0;
    UPROPERTY() int32 HighestBossTierSlain = 0;
};
