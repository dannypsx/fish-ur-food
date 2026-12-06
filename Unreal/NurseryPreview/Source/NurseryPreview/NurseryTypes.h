#pragma once

#include "CoreMinimal.h"

class AStaticMeshActor;

enum class ENurserySpecies : uint8
{
    JuvenileChromis,
    Chromis,
    CoralHind,
    RivalPredator,
    Clownfish,
    Moray,
    Barracuda,
    ReefShark
};

enum class EPlayerSpecies : uint8
{
    CoralHind,
    Clownfish,
    MorayEel
};

enum class ENurseryMap : uint8
{
    AndamanLagoon = 0,
    AbyssalDropOff = 1,
    SunkenShipwreck = 2,
    MangroveNursery = 3
};

enum class EEvolutionMutation : uint8
{
    None = 0,
    BioLuminous = 1,
    ArmoredBone = 2,
    AbyssShadow = 3
};

enum class EApexBossId : uint8
{
    None = 0,
    OldScar = 1,
    Phantom = 2,
    Ironjaw = 3,
    MangroveKing = 4
};

enum class ENurseryLanguage : uint8
{
    English,
    Thai
};

enum class ENurseryKeyAction : uint8
{
    SwimForward,
    SwimBackward,
    SteerLeft,
    SteerRight,
    SwimUp,
    SwimDown,
    Sprint,
    Bite,
    Swallow,
    Ability,
    Interact,
    Pause,
    Help,
    PerfFps,
    PhotoMode,
    Count
};

enum class EFoodKind : uint8
{
    Flesh,
    Plankton
};

enum class ENestState : uint8
{
    Empty,
    Eggs,
    Fry,
    Complete
};

enum class ENurseryDiveMode : uint8
{
    Nursery,
    FreeSwim,
    Timed,
    Survival
};

enum class ENurseryDifficulty : uint8
{
    Chill,
    Normal,
    Apex
};

enum class EOceanEventKind : uint8
{
    None,
    ChromisMigration,
    GiantCarcass,
    SharkRaid
};

enum class ETimeOfDayPreset : uint8
{
    DynamicCycle = 0,
    SunlitDay = 1,
    GoldenDusk = 2,
    BiolumNight = 3
};

struct FMassBoid
{
    FVector Position = FVector::ZeroVector;
    FVector Velocity = FVector::ForwardVector;
    FVector CloudOffset = FVector::ZeroVector;
    int32 SchoolId = 0;
    float Scale = 0.34f;
    float Phase = 0.f;
    float SpeedMult = 1.f;
    // Phase 1 (#155): Biteable MassBoids respawn & panic scatter burst
    float RespawnTimer = 0.f;
    float ScatterTimer = 0.f;
    FVector ScatterImpulse = FVector::ZeroVector;
};

// Phase 1 (#157): Marine-Biology Fish AI State Machine
enum class EFishAIState : uint8
{
    ForageCoral = 0,
    SchoolCruise = 1,
    AlertFreeze = 2,
    SeekCoralCover = 3,
    HuntPrey = 4
};

// Phase 2 (#161-#163): Dual-Medium Surface Swim & Pure Momentum Breach States
enum class ESwimMedium : uint8
{
    Underwater = 0,
    SurfaceSkim = 1,
    Airborne = 2,
    ReentryPlunge = 3
};

// Phase 2 (#163): Prop-Only Above-Water Coastal Exclusion Barrier (100% Anti-Beaching Guarantee!)
struct FCoastalExclusionZone
{
    FVector2D CenterXY = FVector2D::ZeroVector;
    float DryRadius = 260.f;
    float BufferRadius = 370.f;
};

namespace NurseryOcean
{
    constexpr double WaterSurfaceBaseZ = 100.0;
    constexpr double BayPlayableRadiusCm = 13000.0;     // 260m x 260m Andaman Ocean Bay (11x original area!)
    constexpr double BayCurrentStartRadiusCm = 12200.0; // Soft warm return current zone (zero hard glass walls!)

    // Shared 3-Wave Gerstner surface elevation (synced 1:1 with Phase 3 M_NurseryWaterReef GPU shader!)
    inline double SampleWaterSurfaceZ(double X, double Y, double TimeSeconds)
    {
        const double W1 = 11.5 * FMath::Sin(X * 0.0022 + Y * 0.0014 + TimeSeconds * 1.15);
        const double W2 =  6.8 * FMath::Sin(-X * 0.0031 + Y * 0.0028 + TimeSeconds * 1.62 + 1.1);
        const double W3 =  3.4 * FMath::Sin(X * 0.0054 - Y * 0.0049 + TimeSeconds * 2.35 + 2.4);
        return WaterSurfaceBaseZ + W1 + W2 + W3;
    }
}

enum class ENurserySessionState : uint8
{
    Title,
    Playing,
    Paused
};

enum class ENurseryHubView : uint8
{
    Home,
    Loadout,
    Codex,
    Evolution,
    DiveReport,
    Trophies
};

// AAA Phase D (#149-#152) Spatial Reverb, Accessibility & 30 Achievements
enum class EBiomeReverbKind : uint8
{
    OpenLagoon = 0,
    AbyssalTrench = 1,
    ShipwreckCavern = 2,
    MangroveShallows = 3
};

enum class EColorblindMode : uint8
{
    Off = 0,
    Protanopia = 1,
    Deuteranopia = 2,
    Tritanopia = 3
};

enum class EUiTextScale : uint8
{
    Small = 0,
    Normal = 1,
    Large = 2
};

enum class EAchievementId : uint8
{
    FirstBlood = 0,
    ReefHunter = 1,
    ApexPredator50 = 2,
    OceanScourge = 3,
    ComboMaster = 4,
    FrenzyUnleashed = 5,
    UnstoppableFrenzy = 6,
    GrowingStrong = 7,
    ReefDominant = 8,
    ApexLeviathan = 9,
    GrouperSovereign = 10,
    AnemoneGuardian = 11,
    CreviceReaper = 12,
    TriSpeciesMaster = 13,
    TutorialGraduate = 14,
    MarineBiologist = 15,
    EncyclopediaComplete = 16,
    NightDiver = 17,
    ShipwreckExplorer = 18,
    MangroveWanderer = 19,
    ScarSlayer = 20,
    PhantomBane = 21,
    Ironbreaker = 22,
    Regicide = 23,
    ApexEmperor = 24,
    FirstEvolution = 25,
    MutantAwakened = 26,
    PearlTycoon = 27,
    ContractPro = 28,
    DeepPhotographer = 29,
    ReefPhotographer = DeepPhotographer,
    SkyDiver = 30,
    PorpoiseFlow = 31,
    TooBigForTheSea = 32,
    Count = 33
};

struct FAudioSubtitleEntry
{
    FString Text;
    FLinearColor Color = FLinearColor::White;
    float TimeRemaining = 0.f;
};

enum class EEvolutionStat : uint8
{
    Vitality = 0,
    Jaw = 1,
    Fins = 2,
    Gills = 3,
    Count = 4
};

enum class EContractKind : uint8
{
    HuntPrey,
    ReachStage,
    ComboStreak,
    TriggerFrenzy,
    DiscoverSpecies,
    HuntPredator,
    ForagePlankton,
    SlayApexBoss
};

struct FDiveContract
{
    EContractKind Kind = EContractKind::HuntPrey;
    int32 Progress = 0;
    int32 Target = 3;
    int32 RewardPearls = 35;
    bool bCompleted = false;
    bool bRewardGranted = false;
};

struct FDiveReportSummary
{
    bool bValid = false;
    bool bVictory = false;
    bool bDied = false;
    EPlayerSpecies Species = EPlayerSpecies::CoralHind;
    ENurseryDiveMode Mode = ENurseryDiveMode::FreeSwim;
    ENurseryMap Map = ENurseryMap::AndamanLagoon;
    float DurationSeconds = 0.f;
    int32 Kills = 0;
    int32 MaxStage = 1;
    int32 MaxCombo = 0;
    int32 FrenzyCount = 0;
    int32 NewDiscoveries = 0;
    int32 ContractsCompleted = 0;
    int32 HuntPearls = 0;
    int32 GrowthPearls = 0;
    int32 ComboPearls = 0;
    int32 ContractPearls = 0;
    int32 DiscoveryPearls = 0;
    int32 TutorialPearls = 0;
    int32 NightBonusPearls = 0;
    int32 BossesSlain = 0;
    int32 BountyPearls = 0;
    int32 TotalPearls = 0;
};

enum class EFirstMealGoal : uint8
{
    HuntFirstMeal,
    ScavengeCatch,
    ContestCatch,
    Complete
};

struct FSpeciesProfile
{
    const TCHAR* DisplayName = TEXT("Fish");
    float BodyLengthCm = 42.f;
    float SpawnScale = 0.40f;
    float BodyWidthCm = 26.f;
    int32 MaxHealth = 24;
    int32 CarcassPortions = 3;
    int32 MinSwallowStage = 0;
    bool bSwallowAfterDeath = false;
    float WholePreyNutrition = 0.24f;
    float SwimSpeedCm = 96.f;
    float FleeSpeedCm = 246.f;
    float ChaseSpeedCm = 300.f;
    float DamageToPlayer = 0.f;
    const TCHAR* MaterialPath = nullptr;
};

struct FReefFish
{
    TWeakObjectPtr<AStaticMeshActor> Actor;
    ENurserySpecies Species = ENurserySpecies::Chromis;
    FVector Home = FVector::ZeroVector;
    FVector Heading = FVector::ForwardVector;
    FVector Recoil = FVector::ZeroVector;
    float Phase = 0.f;
    int32 School = 0;
    int32 Health = 24;
    int32 MaxHealth = 24;
    int32 Portions = 3;
    FVector LastThreatPosition = FVector::ZeroVector;
    FVector LastSeenPlayerPosition = FVector::ZeroVector;
    float Fear = 0.f;
    float PursuitMemory = 0.f;
    float CarcassLife = 0.f;
    float AttackCooldown = 0.f;
    float StrikeWindup = 0.f;
    float StrikeTime = 0.f;
    FVector StrikeDirection = FVector::ForwardVector;
    float BaseScale = 1.f;
    bool bDead = false;
    bool bRemoved = false;
    bool bScavenger = false;
    bool bContesting = false;
    bool bDenGuard = false;
    bool bGuardRetreated = false;
    bool bHeldByPlayer = false;
    bool bApexBoss = false;
    EApexBossId BossId = EApexBossId::None;
    int32 BossComboLeft = 0;
    bool bBossEnraged = false;
    float CarcassRoll = 0.f;
    // Biological swimming kinematics (continuous phase, spine C-curve, banking roll, synchronized Burst-and-Coast).
    float SwimPhase = 0.f;
    float TurnBend = 0.f;
    float BankRoll = 0.f;
    float KickCycle = 0.f;
    float SmoothedSpeed = 0.f;
    // Phase 1 (#157/#158): Marine-Biology AI state machine & AI-vs-AI prey targeting
    EFishAIState AIState = EFishAIState::SchoolCruise;
    float StateTimer = 0.f;
    FVector ForageSpot = FVector::ZeroVector;
    int32 HuntTargetIndex = INDEX_NONE;
};

struct FBloodPlume
{
    TWeakObjectPtr<AStaticMeshActor> Actor;
    FVector Drift = FVector::ZeroVector;
    float Age = 0.f;
    float Lifetime = 0.65f;
    float BaseScale = 0.14f;
    bool bIsBubble = false;
};

struct FEdibleMorsel
{
    TWeakObjectPtr<AStaticMeshActor> Actor;
    EFoodKind Kind = EFoodKind::Flesh;
    int32 SourceFishIndex = INDEX_NONE;
    float Life = 65.f;
    float Nutrition = 0.15f;
};

struct FDamagePopup
{
    FVector WorldLocation = FVector::ZeroVector;
    int32 Amount = 0;
    float TimeRemaining = 0.f;
};

struct FMealPrompt
{
    bool bAvailable = false;
    bool bWholePrey = false;
    FString Label;
};

namespace NurseryRules
{
    constexpr float StomachCapacity = 0.61f;
    constexpr float FleshPortionNutrition = 0.15f;
    constexpr float BiteStaminaCost = 10.f;
    constexpr float BiteCooldownSeconds = 0.55f;
    constexpr float SwallowCooldownSeconds = 0.35f;
    constexpr float DigestionPerSecond = 0.048f;
    constexpr float ClownfishDigestionPerSecond = 0.095f;
    constexpr float MaxWholePreyScaleRatio = 0.50f;
    constexpr float HideoutRadiusCm = 220.f;
    constexpr float DenRadiusCm = 240.f;
    constexpr float DenHoldRequiredSeconds = 12.f;
    constexpr int32 DenGuardRetreatHealth = 60;
    constexpr int32 PreyRefillFloor = 16;
    constexpr float ShelterRadiusCm = 165.f;
    constexpr float HatchDurationSeconds = 14.f;
    constexpr float NestExposureLimitSeconds = 5.f;
    constexpr float NestThreatRadiusCm = 420.f;
    constexpr float TimedRoundDurationSeconds = 600.f;
    constexpr int32 MaxEvolutionTier = 5;
    constexpr int32 FrenzyChargeTarget = 6;
    constexpr float ComboWindowSeconds = 3.5f;
    constexpr float FrenzyDurationSeconds = 8.0f;
    constexpr int32 CodexSpeciesCount = 7;

    // Phase 6 (#178): Endless Leviathan Overgrowth constants & kaiju scaling thresholds
    constexpr float OvergrowthFinaleLengthMeters = 18.0f;
    constexpr float OvergrowthMaxLengthMeters = 22.0f;
    constexpr float OvergrowthStage5Threshold = 0.35f;
    constexpr float OvergrowthStage6Threshold = 1.25f;
    constexpr float OvergrowthStage7Threshold = 2.40f;
    constexpr float OvergrowthStage8Threshold = 3.80f;

    inline int32 EvolutionCostForTier(int32 CurrentTier)
    {
        static const int32 Costs[MaxEvolutionTier] = { 30, 65, 110, 170, 250 };
        return (CurrentTier >= 0 && CurrentTier < MaxEvolutionTier) ? Costs[CurrentTier] : 0;
    }

    inline int32 BaseMutationCost(EEvolutionMutation Mut)
    {
        switch (Mut)
        {
        case EEvolutionMutation::BioLuminous: return 120;
        case EEvolutionMutation::ArmoredBone: return 140;
        case EEvolutionMutation::AbyssShadow: return 160;
        default:                              return 0;
        }
    }

    inline EApexBossId BossForMap(ENurseryMap Map)
    {
        switch (Map)
        {
        case ENurseryMap::AndamanLagoon:   return EApexBossId::OldScar;
        case ENurseryMap::AbyssalDropOff:  return EApexBossId::Phantom;
        case ENurseryMap::SunkenShipwreck: return EApexBossId::Ironjaw;
        case ENurseryMap::MangroveNursery: return EApexBossId::MangroveKing;
        default:                           return EApexBossId::OldScar;
        }
    }

    inline uint8 BossBitMask(EApexBossId Id)
    {
        const uint8 Val = static_cast<uint8>(Id);
        return (Val >= 1 && Val <= 4) ? static_cast<uint8>(1u << (Val - 1)) : 0u;
    }

    inline float VitalityMultForTier(int32 Tier) { return 1.0f + 0.08f * FMath::Clamp(Tier, 0, MaxEvolutionTier); }
    inline float JawMultForTier(int32 Tier)      { return 1.0f + 0.07f * FMath::Clamp(Tier, 0, MaxEvolutionTier); }
    inline float FinsMultForTier(int32 Tier)     { return 1.0f + 0.04f * FMath::Clamp(Tier, 0, MaxEvolutionTier); }
    inline float GillsMultForTier(int32 Tier)    { return 1.0f + 0.12f * FMath::Clamp(Tier, 0, MaxEvolutionTier); }

    inline int32 CodexIndexForSpecies(ENurserySpecies Species)
    {
        switch (Species)
        {
        case ENurserySpecies::CoralHind:
        case ENurserySpecies::RivalPredator:   return 0;
        case ENurserySpecies::Clownfish:       return 1;
        case ENurserySpecies::Moray:           return 2;
        case ENurserySpecies::JuvenileChromis:
        case ENurserySpecies::Chromis:         return 3;
        case ENurserySpecies::Barracuda:       return 4;
        case ENurserySpecies::ReefShark:       return 5;
        default:                               return 3;
        }
    }

    inline int32 CodexIndexForPlayer(EPlayerSpecies Species)
    {
        switch (Species)
        {
        case EPlayerSpecies::Clownfish: return 1;
        case EPlayerSpecies::MorayEel:  return 2;
        default:                        return 0;
        }
    }

    inline const FSpeciesProfile& GetProfile(ENurserySpecies Species)
    {
        static const FSpeciesProfile Juvenile = {
            TEXT("Juvenile chromis"), 36.f, 0.28f, 18.f, 6, 1, 1, true, 0.24f, 138.f, 290.f, 0.f, 0.f,
            nullptr
        };
        static const FSpeciesProfile Chromis = {
            TEXT("Blue-green chromis"), 52.f, 0.40f, 24.f, 24, 3, 3, false, 0.30f, 178.f, 345.f, 0.f, 0.f,
            nullptr
        };
        static const FSpeciesProfile CoralHind = {
            TEXT("Coral hind"), 122.f, 1.02f, 30.f, 100, 9, 0, false, 0.30f, 370.f, 370.f, 700.f, 0.f,
            nullptr
        };
        static const FSpeciesProfile Rival = {
            TEXT("Rival grouper"), 176.f, 1.48f, 36.f, 140, 6, 0, false, 0.30f, 115.f, 260.f, 320.f, 29.f,
            nullptr
        };
        static const FSpeciesProfile Clownfish = {
            TEXT("Ocellaris clownfish"), 96.f, 0.80f, 36.f, 100, 4, 0, false, 0.30f, 370.f, 370.f, 700.f, 0.f,
            nullptr
        };

        static const FSpeciesProfile Moray = {
            TEXT("Giant moray"), 195.f, 1.63f, 26.f, 135, 5, 0, false, 0.30f, 180.f, 220.f, 400.f, 34.f,
            nullptr
        };
        static const FSpeciesProfile Barracuda = {
            TEXT("Great barracuda"), 148.f, 1.24f, 22.f, 88, 4, 0, false, 0.30f, 225.f, 470.f, 510.f, 26.f,
            nullptr
        };
        static const FSpeciesProfile ReefShark = {
            TEXT("Blacktip reef shark"), 228.f, 1.92f, 42.f, 220, 8, 0, false, 0.30f, 205.f, 380.f, 455.f, 42.f,
            nullptr
        };

        switch (Species)
        {
        case ENurserySpecies::Moray:           return Moray;
        case ENurserySpecies::Barracuda:       return Barracuda;
        case ENurserySpecies::ReefShark:       return ReefShark;
        case ENurserySpecies::JuvenileChromis: return Juvenile;
        case ENurserySpecies::Chromis:         return Chromis;
        case ENurserySpecies::CoralHind:       return CoralHind;
        case ENurserySpecies::RivalPredator:   return Rival;
        case ENurserySpecies::Clownfish:       return Clownfish;
        default:                               return Chromis;
        }
    }

    inline float StageNutritionThreshold(int32 Stage, EPlayerSpecies Species = EPlayerSpecies::CoralHind)
    {
        if (Species == EPlayerSpecies::Clownfish)
        {
            switch (Stage)
            {
            case 1:  return 0.00f;
            case 2:  return 0.64f;
            case 3:  return 1.20f;
            default: return 1.82f;
            }
        }
        if (Species == EPlayerSpecies::MorayEel)
        {
            switch (Stage)
            {
            case 1:  return 0.00f;
            case 2:  return 0.48f;
            case 3:  return 1.14f;
            default: return 1.96f;
            }
        }
        switch (Stage)
        {
        case 1:  return 0.00f;
        case 2:  return 0.44f;
        case 3:  return 1.02f;
        default: return 1.78f;
        }
    }

    inline float BaseLengthCmForPlayer(EPlayerSpecies Species)
    {
        const ENurserySpecies Spec = Species == EPlayerSpecies::Clownfish ? ENurserySpecies::Clownfish
            : (Species == EPlayerSpecies::MorayEel ? ENurserySpecies::Moray : ENurserySpecies::CoralHind);
        return GetProfile(Spec).BodyLengthCm;
    }

    inline float StageScale(int32 Stage, EPlayerSpecies Species = EPlayerSpecies::CoralHind)
    {
        if (Stage >= 5)
        {
            const float Stage1Scale = Species == EPlayerSpecies::Clownfish ? 0.80f
                : (Species == EPlayerSpecies::MorayEel ? 1.15f : 1.02f);
            float TargetMeters = 4.8f;
            if (Stage == 6)      TargetMeters = 9.2f;
            else if (Stage == 7) TargetMeters = 13.6f;
            else if (Stage >= 8) TargetMeters = FMath::Min(OvergrowthMaxLengthMeters, OvergrowthFinaleLengthMeters + static_cast<float>(Stage - 8) * 1.5f);
            const float BaseCm = FMath::Max(10.f, BaseLengthCmForPlayer(Species));
            return ((TargetMeters * 100.f) / BaseCm) * Stage1Scale;
        }
        if (Species == EPlayerSpecies::Clownfish)
            return Stage <= 1 ? 0.80f : 1.13f;
        if (Species == EPlayerSpecies::MorayEel)
        {
            switch (Stage)
            {
            case 1:  return 1.15f;
            case 2:  return 1.48f;
            case 3:  return 1.82f;
            default: return 2.20f;
            }
        }
        switch (Stage)
        {
        case 1:  return 1.02f;
        case 2:  return 1.2888f;
        case 3:  return 1.58f;
        default: return 1.85f;
        }
    }

    inline float ScaleForLengthMeters(float LengthMeters, EPlayerSpecies Species = EPlayerSpecies::CoralHind)
    {
        const float BaseCm = FMath::Max(10.f, BaseLengthCmForPlayer(Species));
        return ((LengthMeters * 100.f) / BaseCm) * StageScale(1, Species);
    }

    inline int32 BiteDamageForStage(int32 Stage, EPlayerSpecies Species = EPlayerSpecies::CoralHind)
    {
        const int32 OvergrowthTier = FMath::Max(0, Stage - 4);
        if (Species == EPlayerSpecies::Clownfish)
            return (Stage <= 1 ? 8 : 13) + OvergrowthTier * 14;
        if (Species == EPlayerSpecies::MorayEel)
        {
            if (OvergrowthTier > 0)
                return 54 + OvergrowthTier * 26;
            switch (Stage)
            {
            case 1:  return 24;
            case 2:  return 32;
            case 3:  return 42;
            default: return 54;
            }
        }
        if (OvergrowthTier > 0)
            return 29 + OvergrowthTier * 22;
        switch (Stage)
        {
        case 1:  return 17;
        case 2:  return 23;
        default: return 29;
        }
    }

    inline float MaxHealthForSpecies(EPlayerSpecies Species)
    {
        return Species == EPlayerSpecies::MorayEel ? 135.f : 100.f;
    }

    inline float ScaleAtNutrition(float Digested, EPlayerSpecies Species = EPlayerSpecies::CoralHind)
    {
        if (Species == EPlayerSpecies::Clownfish)
        {
            const float T = FMath::Clamp(Digested / StageNutritionThreshold(2, Species), 0.f, 1.f);
            return FMath::Lerp(StageScale(1, Species), StageScale(2, Species), T);
        }
        if (Digested <= StageNutritionThreshold(2, Species))
        {
            const float T = FMath::Clamp(Digested / StageNutritionThreshold(2, Species), 0.f, 1.f);
            return FMath::Lerp(StageScale(1, Species), StageScale(2, Species), T);
        }
        if (Digested <= StageNutritionThreshold(3, Species))
        {
            const float T = FMath::Clamp((Digested - StageNutritionThreshold(2, Species)) /
                (StageNutritionThreshold(3, Species) - StageNutritionThreshold(2, Species)), 0.f, 1.f);
            return FMath::Lerp(StageScale(2, Species), StageScale(3, Species), T);
        }
        const float T = FMath::Clamp((Digested - StageNutritionThreshold(3, Species)) /
            (StageNutritionThreshold(4, Species) - StageNutritionThreshold(3, Species)), 0.f, 1.f);
        return FMath::Lerp(StageScale(3, Species), StageScale(4, Species), T);
    }
}
