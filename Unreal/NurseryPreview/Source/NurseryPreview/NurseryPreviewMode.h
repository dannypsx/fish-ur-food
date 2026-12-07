#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "InputCoreTypes.h"
#include "NurserySwimmer.h"
#include "NurseryTypes.h"
#include "NurseryPreviewMode.generated.h"

class AStaticMeshActor;
class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class USkyAtmosphereComponent;
class UExponentialHeightFogComponent;
class UVolumetricCloudComponent;
class UMaterialParameterCollection;
class UNiagaraSystem;

UCLASS()
class NURSERYPREVIEW_API ANurseryPreviewMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ANurseryPreviewMode();

    bool IsPlayerThreatened() const { return bPlayerThreatened; }
    bool TryGetNearestThreatDirection(const ANurserySwimmer* Player, FVector& OutThreatLocation, float& OutUrgency, bool& OutIsBoss) const;
    bool BlocksSight(const FVector& Start, const FVector& End) const;
    bool ResolvePlayerBite(ANurserySwimmer* Player, const FVector& Origin, const FVector& Aim);
    bool TryFindBiteAssistTarget(const ANurserySwimmer* Player, FVector& OutTargetPos) const;
    int32 GetMaxSimultaneousPredatorStrikers(const ANurserySwimmer* Player) const;
    // Phase 2 (#160-#163): 260m Bay & 100% Coastal Anti-Beaching API
    void RegisterCoastalExclusionZone(const FVector2D& CenterXY, float DryRadius, float BufferRadius = -1.f);
    void ClearCoastalExclusionZones() { CoastalExclusionZones.Reset(); }
    bool ApplyCoastalAntiBeaching(FVector& InOutPos, FVector& InOutVel, double SurfaceZ);
    const TArray<FCoastalExclusionZone>& GetCoastalExclusionZones() const { return CoastalExclusionZones; }
    int32 GetCoastalDeflectCount() const { return CoastalDeflectCount; }
    FMealPrompt QueryPlayerMeal(const ANurserySwimmer* Player) const;
    bool TryPlayerSwallow(ANurserySwimmer* Player);
    void ReleaseHeldPrey(ANurserySwimmer* Player);
    bool IsHoldingPrey() const { return HeldFishIndex != INDEX_NONE && ReefFish.IsValidIndex(HeldFishIndex) && !ReefFish[HeldFishIndex].bRemoved; }
    FString GetHeldPreyName() const;

    bool IsRivalContesting() const { return ActiveSpecies == EPlayerSpecies::CoralHind && FirstGoal == EFirstMealGoal::ContestCatch; }
    bool IsPlayerHiddenAtHideout(const FVector& PlayerPos) const;
    bool IsPlayerInShelter(const FVector& PlayerPos) const;
    bool IsNestThreatened(const FVector& Site) const;
    bool IsRoundWon() const { return bRoundWon; }
    bool IsRoundLost() const { return bRoundLost; }
    bool IsHelpVisible() const { return bShowHelp; }
    bool IsPerfVisible() const { return bShowPerf; }
    float GetSmoothedFrameMs() const { return SmoothedFrameMs; }
    float GetWorstFrameMs() const { return WorstFrameMs; }
    int32 GetBestTimedScore() const { return BestTimedScore; }
    float GetBestSurvivalSeconds() const { return BestSurvivalSeconds; }
    float GetSurvivalElapsed() const { return SurvivalElapsed; }
    ENurseryDifficulty GetDifficulty() const { return Difficulty; }
    void SetDifficulty(ENurseryDifficulty NewDiff);
    float GetDifficultyDamageMult() const;
    float GetDifficultySpeedMult() const;
    float GetDifficultyRecoveryMult() const;
    float GetSurvivalDangerMult() const;
    void HandleSurvivalDeath(ANurserySwimmer* Player);
    bool IsPlayerDead() const { return bPlayerDead; }
    float GetDeathElapsedSeconds() const { return DeathElapsedSeconds; }
    FString GetDeathKillerName(bool bThai) const;
    int32 GetDeathStageReached() const { return DeathStageReached; }
    int32 GetDeathKills() const { return DeathKills; }
    float GetDeathDiveDuration() const { return DeathDiveDuration; }
    void HandlePlayerDeath(ANurserySwimmer* Player, const FString& KillerEn = TEXT(""), const FString& KillerTh = TEXT(""));
    void RespawnAfterDeath(ANurserySwimmer* Player);

    // #59 Hit Stop & Camera Shake + #90 Graphics Quality Profiles + #66 Dynamic Ocean Events
    bool IsScreenShakeEnabled() const { return bScreenShake; }
    bool IsHitStopEnabled() const { return bHitStop; }
    void SetScreenShakeEnabled(bool bEnabled);
    void SetHitStopEnabled(bool bEnabled);
    int32 GetGraphicsQuality() const { return GraphicsQuality; }
    void SetGraphicsQuality(int32 Level);
    void CycleGraphicsQuality();
    void TriggerHitStop(float DurationSeconds = 0.045f);
    EOceanEventKind GetActiveOceanEvent() const { return ActiveOceanEvent; }
    float GetOceanEventBannerTime() const { return OceanEventBannerTime; }
    FString GetOceanEventBannerText() const;
    void TriggerOceanEvent(EOceanEventKind Kind, const ANurserySwimmer* Player);

    int32 GetSavedTotalKills() const { return SavedTotalKills; }
    int32 GetApexClearedCount() const { return (bCoralHindCleared ? 1 : 0) + (bClownfishCleared ? 1 : 0) + (bMorayCleared ? 1 : 0); }
    bool IsCoralHindCleared() const { return bCoralHindCleared; }
    bool IsClownfishCleared() const { return bClownfishCleared; }
    bool IsMorayCleared() const { return bMorayCleared; }
    bool IsWhaleSharkOverhead(const ANurserySwimmer* Player) const;
    int32 GetLivingFishCount() const;
    bool TryGetGuideWaypoint(const ANurserySwimmer* Player, FVector& OutLocation, FString& OutLabel, FLinearColor& OutColor) const;
    bool IsDenGuardCleared() const;
    float GetDenHoldTime() const { return DenHoldTime; }
    float GetTimedRemaining() const { return TimedRemaining; }
    int32 GetTimedScore(const ANurserySwimmer* Player) const;
    ENurserySessionState GetSessionState() const { return SessionState; }
    bool IsPlaying() const { return SessionState == ENurserySessionState::Playing; }
    ENurseryDiveMode GetDiveMode() const { return DiveMode; }
    ENurseryMap GetActiveMap() const { return ActiveMap; }
    ENurseryLanguage GetLanguage() const { return Language; }
    bool IsThai() const { return Language == ENurseryLanguage::Thai; }
    EPlayerSpecies GetActiveSpecies() const { return ActiveSpecies; }
    ENestState GetNestState() const { return NestState; }
    float GetEggTimeRemaining() const { return EggTime; }
    int32 GetBroodFed() const { return BroodFed; }
    int32 GetProvisions() const { return Provisions; }
    bool IsNestUnderThreat() const { return bNestUnderThreat; }
    FVector GetHideoutLocation() const { return HideoutLocation; }
    FVector GetDenLocation() const { return DenLocation; }
    FVector GetActiveNestLocation() const { return ActiveNestLocation; }
    FVector GetStartLocationFor(EPlayerSpecies Species) const;
    FVector GetHuntStartLocation() const;
    FString GetObjectiveText(const ANurserySwimmer* Player) const;
    const TArray<FDamagePopup>& GetDamagePopups() const { return DamagePopups; }
    bool TryTendNest(ANurserySwimmer* Player);
    void SwitchPlayerSpecies(ANurserySwimmer* Player, EPlayerSpecies NewSpecies);
    void SetDiveMode(ANurserySwimmer* Player, ENurseryDiveMode NewMode);
    void SetActiveMap(ANurserySwimmer* Player, ENurseryMap NewMap);
    void ToggleLanguage();
    void StartDive(ANurserySwimmer* Player);
    void TogglePauseState();
    void ReturnToTitle(ANurserySwimmer* Player);
    void ToggleHelpOverlay() { bShowHelp = !bShowHelp; }
    void TogglePerfOverlay() { bShowPerf = !bShowPerf; WorstFrameMs = 0.f; }
    void RestartRound(ANurserySwimmer* Player);

    // Full Rebindable Keybinds + Tabbed Settings + 2-Layer Hub & Codex + Clean Quit
    FKey GetKeybind(ENurseryKeyAction Action) const;
    FString GetKeybindLabel(ENurseryKeyAction Action) const;
    void SetKeybind(ENurseryKeyAction Action, const FKey& NewKey);
    void ResetDefaultKeybinds();
    bool HasKeybindConflict(ENurseryKeyAction Action) const;
    FString GetLastConflictNotice() const { return LastConflictNotice; }
    float GetConflictNoticeTime() const { return ConflictNoticeTime; }
    static FString GetActionDisplayName(ENurseryKeyAction Action, bool bThai);

    ENurseryHubView GetHubView() const { return HubView; }
    void SetHubView(ENurseryHubView NewView) { HubView = NewView; }
    int32 GetSettingsTab() const { return SettingsTab; }
    void SetSettingsTab(int32 Tab) { SettingsTab = FMath::Clamp(Tab, 0, 2); if (SettingsTab != 0) RebindingActionIndex = INDEX_NONE; }
    int32 GetCodexIndex() const { return CodexIndex; }
    void SetCodexIndex(int32 Idx) { CodexIndex = FMath::Clamp(Idx, 0, 6); }

    float GetMasterVolume() const { return MasterVolume; }
    float GetAmbienceVolume() const { return AmbienceVolume; }
    float GetSfxVolume() const { return SfxVolume; }
    float GetMouseSensitivity() const { return MouseSensitivity; }
    bool IsInvertLookY() const { return bInvertLookY; }
    void SetMasterVolume(float V, bool bSaveNow = true);
    void SetAmbienceVolume(float V, bool bSaveNow = true);
    void SetSfxVolume(float V, bool bSaveNow = true);
    void SetMouseSensitivity(float V, bool bSaveNow = true);
    void FlushPendingSave();
    void SetInvertLookY(bool bInvert);
    int32 GetWindowModeIndex() const;
    void CycleWindowMode();
    void ApplyAudioSettings() const;

    bool IsKeybindsModalOpen() const { return bShowKeybinds; }
    void SetKeybindsModalOpen(bool bOpen) { bShowKeybinds = bOpen; if (!bOpen) RebindingActionIndex = INDEX_NONE; }
    int32 GetRebindingActionIndex() const { return RebindingActionIndex; }
    void SetRebindingActionIndex(int32 Index) { RebindingActionIndex = Index; }
    void ApplyCursorModeForSession();
    void QuitToDesktop();

    // ========================================================================
    // AAA Phase A Retention Core (#132-#139 + #49, #61, #92)
    // ========================================================================
    // #133 Pearls Currency & Evolution Lab (4 stats x 5 tiers per species)
    int32 GetPearls() const { return Pearls; }
    void AddPearls(int32 Amount);
    int32 GetEvolutionLevel(EPlayerSpecies Species, EEvolutionStat Stat) const;
    bool CanPurchaseEvolution(EPlayerSpecies Species, EEvolutionStat Stat) const;
    bool PurchaseEvolution(EPlayerSpecies Species, EEvolutionStat Stat, ANurserySwimmer* Player = nullptr);
    float GetEvolutionVitalityMult(EPlayerSpecies Species) const;
    float GetEvolutionJawMult(EPlayerSpecies Species) const;
    float GetEvolutionFinsMult(EPlayerSpecies Species) const;
    float GetEvolutionGillsMult(EPlayerSpecies Species) const;
    int32 GetEvolutionSpeciesTab() const { return EvolutionSpeciesTab; }
    void SetEvolutionSpeciesTab(int32 Tab) { EvolutionSpeciesTab = FMath::Clamp(Tab, 0, 2); }

    // #134 Dive Contracts (3 goals per dive)
    const TArray<FDiveContract>& GetActiveContracts() const { return ActiveContracts; }
    void GenerateDiveContracts(EPlayerSpecies Species, ENurseryDiveMode Mode);
    void AdvanceContract(EContractKind Kind, int32 Value, bool bSetAbsolute = false);
    static FString GetContractDescription(const FDiveContract& C, bool bThai);
    FString GetContractToastText() const { return ContractToastText; }
    float GetContractToastTime() const { return ContractToastTime; }

    // #135 Dive Report Summary
    const FDiveReportSummary& GetLastDiveReport() const { return LastDiveReport; }
    void BankAndBuildDiveReport(ANurserySwimmer* Player, bool bVictory, bool bDied);
    void EndDiveToReport(ANurserySwimmer* Player, bool bVictory, bool bDied);
    int32 GetTotalDivesCompleted() const { return TotalDivesCompleted; }
    int32 GetBestComboEver() const { return BestComboEver; }
    float GetDiveElapsedSeconds() const { return DiveElapsedSeconds; }

    // #136 Codex Discovery (Subnautica-style live scanning)
    bool IsCodexSpeciesDiscovered(int32 CodexIdx) const;
    int32 GetDiscoveredSpeciesCount() const;
    bool DiscoverCodexSpecies(int32 CodexIdx, bool bGrantReward = true);
    FString GetDiscoveryBannerText() const { return DiscoveryBannerText; }
    float GetDiscoveryBannerTime() const { return DiscoveryBannerTime; }

    // #138 / #49 Interactive First-Dive Tutorial (6 steps)
    bool IsTutorialCompleted() const { return bTutorialCompleted; }
    bool IsTutorialActive() const { return !bTutorialCompleted && TutorialStep < 5; }
    int32 GetTutorialStep() const { return TutorialStep; }
    float GetTutorialStepFrac() const;
    float GetTutorialDoneBannerTime() const { return TutorialDoneBannerTime; }
    void NotifyTutorialSwim(float DistCm);
    void NotifyTutorialSprint(float Dt);
    void NotifyTutorialBite();
    void NotifyTutorialSwallow();
    void NotifyTutorialAbility();
    void SkipTutorial();
    void ResetTutorial();

    // #139 / #179 Studio Photo Mode (freeze, 360 orbit, live FOV, live lighting cycle, DOF, hide HUD, HighResShot)
    bool IsPhotoModeActive() const { return bPhotoMode; }
    bool IsPhotoToolbarHidden() const { return bPhotoHideToolbar; }
    bool IsPhotoDofEnabled() const { return bPhotoDofEnabled; }
    float GetPhotoFlashAlpha() const { return PhotoFlashAlpha; }
    float GetPhotoSavedToastTime() const { return PhotoSavedToastTime; }
    float GetPhotoFov() const { return PhotoFov; }
    void SetPhotoFov(float NewFov);
    void AdjustPhotoFov(float DeltaDeg);
    void CyclePhotoTimeOfDay(ANurserySwimmer* Player);
    ETimeOfDayPreset GetPhotoLightingPreset() const { return TimeOfDayPreset; }
    void TogglePhotoMode(ANurserySwimmer* Player);
    void TogglePhotoToolbar() { bPhotoHideToolbar = !bPhotoHideToolbar; }
    void TogglePhotoDof() { bPhotoDofEnabled = !bPhotoDofEnabled; }
    void TriggerPhotoCapture();

    // Phase 6 (#178, #181): Endless Leviathan Overgrowth, Prestige Rebirth & Living Ocean Boss Tiers
    bool IsOvergrowthFinaleActive() const { return bOvergrowthFinaleActive; }
    float GetOvergrowthFinaleLengthMeters() const { return OvergrowthFinaleLengthMeters; }
    int32 GetOvergrowthFinalePearls() const { return OvergrowthFinalePearls; }
    float GetBestKaijuLengthMeters() const { return BestKaijuLengthMeters; }
    int32 GetApexPrestigeLevel() const { return ApexPrestigeLevel; }
    int32 GetActiveBossTier() const { return ActiveBossTier; }
    int32 GetHighestBossTierSlain() const { return HighestBossTierSlain; }
    void TriggerOvergrowthFinale(ANurserySwimmer* Player);
    void TriggerApexRebirth(ANurserySwimmer* Player);
    void UpdateUnderwaterAtmosphere(const ANurserySwimmer* Player);

    // ========================================================================
    // AAA Phase B Visual Overhaul (#140-#145): Seabed, Anemones, 800-Boids, Day/Night Bioluminescence
    // ========================================================================
    ETimeOfDayPreset GetTimeOfDayPreset() const { return TimeOfDayPreset; }
    void SetTimeOfDayPreset(ETimeOfDayPreset Preset);
    void CycleTimeOfDayPreset();
    float GetTimeOfDayPhase() const { return TimeOfDayPhase; }
    float GetNightFactor() const;
    float GetDuskFactor() const;
    bool IsNightDiveActive() const { return GetNightFactor() >= 0.55f; }
    FString GetTimeOfDayLabel(bool bThai) const;
    int32 GetActiveMassBoidsCount() const;
    int32 GetSpawnedAnemoneCount() const { return SpawnedAnemoneCount; }

    // ========================================================================
    // AAA Phase C Content & Depth (#146 Apex Bounties, #147 Shipwreck & Mangrove, #148 Mutations)
    // ========================================================================
    // #148 Evolution Mutations (Cosmetic Shader + Perk Sets per species)
    bool IsMutationUnlocked(EPlayerSpecies Species, EEvolutionMutation Mut) const;
    EEvolutionMutation GetEquippedMutation(EPlayerSpecies Species) const;
    int32 GetMutationCost(EEvolutionMutation Mut) const;
    bool CanPurchaseMutation(EPlayerSpecies Species, EEvolutionMutation Mut) const;
    bool PurchaseOrEquipMutation(EPlayerSpecies Species, EEvolutionMutation Mut, ANurserySwimmer* Player = nullptr);
    void UnequipMutation(EPlayerSpecies Species, ANurserySwimmer* Player = nullptr);
    float GetMutationDamageTakenMult(EPlayerSpecies Species) const;
    float GetMutationCooldownMult(EPlayerSpecies Species) const;
    float GetMutationStealthDetectMult(EPlayerSpecies Species) const;

    // #146 Named Apex Bounties (4 Biome Bosses with unique attack patterns & HP bar)
    bool HasActiveBossNearby(const ANurserySwimmer* Player, FString& OutName, FString& OutTitle,
        int32& OutHP, int32& OutMaxHP, bool& OutEnraged, EApexBossId& OutBossId) const;
    bool IsBossDefeatedEver(EApexBossId Id) const;
    int32 GetDefeatedBossCount() const;
    bool IsActiveBossAlive() const;
    FVector GetActiveBossLocation() const;
    FString GetBossBannerText() const { return BossBannerText; }
    float GetBossBannerTime() const { return BossBannerTime; }
    static FString GetBossName(EApexBossId Id, bool bThai);
    static FString GetBossTitle(EApexBossId Id, bool bThai);
    static FString GetMapDisplayName(ENurseryMap Map, bool bThai);
    int32 GetLandmarkPropCount() const { return AbyssPropActors.Num(); }

    // ========================================================================
    // AAA Phase D Polish & Platform (#149 Spatial Audio, #150 Haptics, #151 Accessibility, #152 30 Achievements)
    // ========================================================================
    // #150 Gamepad Haptics (Force Feedback)
    bool IsGamepadHapticsEnabled() const { return bGamepadHaptics; }
    void SetGamepadHapticsEnabled(bool bEnabled);
    void TriggerGamepadHaptics(float Intensity, float DurationSeconds, bool bHeavyLowMotor = true);

    // #151 Accessibility Options (Colorblind, UI Text Scale, Reduced Motion, Audio Subtitles)
    EColorblindMode GetColorblindMode() const { return ColorblindMode; }
    void SetColorblindMode(EColorblindMode Mode);
    void CycleColorblindMode();
    EUiTextScale GetUiTextScale() const { return UiTextScale; }
    void SetUiTextScale(EUiTextScale Scale);
    void CycleUiTextScale();
    float GetUiTextScaleFactor() const;
    bool IsReducedMotionEnabled() const { return bReducedMotion; }
    void SetReducedMotionEnabled(bool bEnabled);
    bool IsAudioSubtitlesEnabled() const { return bAudioSubtitles; }
    void SetAudioSubtitlesEnabled(bool bEnabled);
    void PushDirectionalSubtitle(const FString& MessageEn, const FString& MessageTh, const FVector& SourceLoc,
        const ANurserySwimmer* Player, const FLinearColor& Color);
    const TArray<FAudioSubtitleEntry>& GetActiveSubtitles() const { return ActiveSubtitles; }

    // #152 30 Achievements & Lifetime Career Stats + Trophy Room UI State
    bool IsAchievementUnlocked(EAchievementId Id) const;
    int32 GetUnlockedAchievementCount() const;
    bool UnlockAchievement(EAchievementId Id, bool bGrantBonus = true);
    void EvaluateCareerAchievements(const ANurserySwimmer* Player);
    static FString GetAchievementName(EAchievementId Id, bool bThai);
    static FString GetAchievementDesc(EAchievementId Id, bool bThai);
    FString GetAchievementToastTitle() const { return AchievementToastTitle; }
    FString GetAchievementToastDesc() const { return AchievementToastDesc; }
    float GetAchievementToastTime() const { return AchievementToastTime; }
    int32 GetTrophyTab() const { return TrophyTab; }
    void SetTrophyTab(int32 Tab) { TrophyTab = FMath::Clamp(Tab, 0, 1); }
    int32 GetTrophyPage() const { return TrophyPage; }
    void SetTrophyPage(int32 Page) { TrophyPage = FMath::Clamp(Page, 0, 3); }
    float GetLifetimeDiveSeconds() const { return LifetimeDiveSeconds; }
    int32 GetLifetimeFrenzies() const { return LifetimeFrenzies; }
    int32 GetLifetimeContractsDone() const { return LifetimeContractsDone; }
    int32 GetLifetimePearlsEarned() const { return LifetimePearlsEarned; }
    int32 GetLifetimePhotosTaken() const { return LifetimePhotosTaken; }
    int32 GetUnlockedMutationTotalCount() const;
    void NotifyFrenzyTriggered();
    void NotifyStageReached(int32 NewStage);
    // Phase 3 (#166): Dual-Domain Volumetric Cloud & Fog telemetry
    bool HasVolumetricCloud() const { return VolumetricCloudComp.IsValid(); }
    float GetCurrentFogDensity() const;
    // Phase 4 (#171-#172): 360-degree Above-Water Archipelago Vista, MassSeabirds & Title Diorama
    int32 GetAboveWaterVistaActorCount() const { return AboveWaterVistaActors.Num(); }
    int32 GetActiveSeabirdCount() const { return SeabirdOrbits.Num(); }
    int32 GetCoastalExclusionZoneCount() const { return CoastalExclusionZones.Num(); }
    // Phase 5 (#174-#177): Niagara GPU Fluid VFX & 2,048+ GPU Plankton Field
    void SpawnSurfaceBreachVFX(const FVector& SurfaceLoc, const FVector& LaunchVel, float ScaleFactor);
    void SpawnSplashReentryVFX(const FVector& SurfaceLoc, float ImpactSpeed, float ScaleFactor, bool bSpearDive);
    void SpawnCoastalDeflectVFX(const FVector& SurfaceLoc, const FVector& PushNormal, float ScaleFactor);
    int32 GetActivePlanktonCardCount() const;
    bool HasAllPhase5NiagaraAssets() const;
    int32 GetLegacySphereVfxCount() const { return BloodPlumes.Num(); }

    // Phase 7 (#87 Crash Log & Bug Report Export, #93 Frame Time / Memory / Load-Time Budget)
    float GetWorldLoadMs() const { return WorldLoadMs; }
    bool ExportBugReportBundle(FString& OutPath);
    FString GetBugReportToastText() const { return BugReportToastText; }
    float GetBugReportToastTime() const { return BugReportToastTime; }

protected:
    virtual void BeginPlay() override;
    virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
    virtual void Tick(float DeltaSeconds) override;

private:
    int32 SpawnFish(ENurserySpecies Species, const FVector& Location, const FVector& Home,
        int32 SchoolIndex, float Phase, bool bScavenger = false, bool bDenGuard = false);
    void SpawnMorsel(const FVector& Location, EFoodKind Kind, int32 SourceFishIndex = INDEX_NONE);
    void DropPlanktonForage();
    void SpawnBloodPlume(const FVector& Location);
    void SpawnKillBurst(const FVector& Location);
    void SpawnSprintBubble(const FVector& Location);
    void RemoveFish(int32 Index);
    void ClearBrood();
    void PopulateCreatures();
    bool CanSwallowWhole(const ANurserySwimmer* Player, const FReefFish& Target, float& OutDistSq) const;
    int32 FindReachableMorsel(const ANurserySwimmer* Player) const;
    int32 FindSwallowableWholePrey(const ANurserySwimmer* Player) const;
    bool NearSite(const FVector& Pos, const FVector& Site, float RadiusCm) const;

    void AdvanceSchool(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceScavenger(FReefFish& Rival, float DeltaSeconds, ANurserySwimmer* Player);
    bool AdvancePredatorHunt(FReefFish& Predator, float DeltaSeconds, ANurserySwimmer* Player,
        double DetectionRange, FVector& Target, float& Speed);
    void MoveReefFish(FReefFish& Fish, const FVector& DesiredHeading, float Speed,
        float DeltaSeconds, float TurnRate, float Radius, double FloorClearance, double Ceiling, float RecoilDecay,
        const AActor* AttackTarget = nullptr);
    void AdvanceMoray(FReefFish& Eel, float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceOpenPredator(FReefFish& Hunter, float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceApexBoss(FReefFish& Boss, float DeltaSeconds, ANurserySwimmer* Player);
    void SpawnBiomeApexBoss();
    void RespawnBiomeApexBoss(const ANurserySwimmer* Player);
    void AdvanceDenGuard(FReefFish& Guard, float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceDen(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceBrood(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceMorsels(float DeltaSeconds);
    void AdvanceBloodPlumes(float DeltaSeconds);
    void AdvancePopups(float DeltaSeconds);
    void AdvanceTimedClock(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceOceanEvents(float DeltaSeconds, const ANurserySwimmer* Player);
    void AdvanceSpeciesDiscovery(const ANurserySwimmer* Player);
    void BuildMarineSnow();
    void BuildBubbleVents();
    void BuildGodRays();
    void BuildMassBoidsSchools();
    void BuildOuterBayReefRings();
    void BuildAboveWaterVista();
    void BuildMassSeabirds();
    void AdvanceMassSeabirds(float DeltaSeconds);
    void BuildTitleCoralDiorama();
    void AdvanceMassBoidsSchools(float DeltaSeconds, const ANurserySwimmer* Player);
    bool TryBiteMassBoid(ANurserySwimmer* Player, const FVector& Origin, const FVector& Aim, float BaseReach, bool bWideStrike);
    FVector FindNearestCoralCover(const FVector& FromPos, const FVector& AvoidPos) const;
    bool AdvancePredatorHuntAI(FReefFish& Predator, float DeltaSeconds, double SearchRange, FVector& Target, float& Speed);
    void BuildShelterSwimThrough();
    void BuildWhaleShark();
    void BuildMapLandmarkProps();
    void AdvanceWhaleShark(float DeltaSeconds);
    void EnforceBigFishCollisions(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceBubbleVents(float DeltaSeconds);
    void AdvanceMarineSnow(float DeltaSeconds, const ANurserySwimmer* Player);
    void AdvanceHeldPrey(float DeltaSeconds, ANurserySwimmer* Player);
    void PullSuctionFood(float DeltaSeconds, const ANurserySwimmer* Player);
    void RefillPreyIfLow(float DeltaSeconds);
    void UpdateBeacons(const ANurserySwimmer* Player);
    void LoadProgress();
    void SaveProgress();
    void RunSmokeTest();
    bool RunPredatorSmokeTest(ANurserySwimmer* Player);
    bool RunAbilityAndMoraySmokeTest(ANurserySwimmer* Player);
    FString BuildDiagnosticSessionContext(const ANurserySwimmer* Player) const;
    void LogCapturePerfTelemetry(const ANurserySwimmer* Player) const;
    void TriggerCaptureHighResShot() const;

    TArray<FReefFish> ReefFish;
    TArray<FEdibleMorsel> Morsels;
    TArray<FBloodPlume> BloodPlumes;
    TArray<FDamagePopup> DamagePopups;
    TArray<TWeakObjectPtr<AStaticMeshActor>> BroodActors;
    TArray<FVector> SnowOffsets;

    ENurserySessionState SessionState = ENurserySessionState::Title;
    ENurseryDiveMode DiveMode = ENurseryDiveMode::FreeSwim;
    ENurseryMap ActiveMap = ENurseryMap::AndamanLagoon;
    ENurseryLanguage Language = ENurseryLanguage::English;
    EPlayerSpecies ActiveSpecies = EPlayerSpecies::CoralHind;
    TArray<TWeakObjectPtr<AActor>> AbyssPropActors;
    TArray<TWeakObjectPtr<AActor>> AboveWaterVistaActors;
    struct FSeabirdOrbit
    {
        FVector2D CenterXY = FVector2D::ZeroVector;
        float Radius = 6500.f;
        float AltitudeZ = 1400.f;
        float Phase = 0.f;
        float AngularSpeed = 0.08f;
        float Scale = 1.0f;
        float BobAmp = 85.f;
        float BobFreq = 0.45f;
    };
    TWeakObjectPtr<UInstancedStaticMeshComponent> MassSeabirdsMesh;
    TArray<FSeabirdOrbit> SeabirdOrbits;
    TArray<FTransform> SeabirdTransforms;
    EFirstMealGoal FirstGoal = EFirstMealGoal::HuntFirstMeal;
    ENestState NestState = ENestState::Empty;
    int32 FirstCatchIndex = INDEX_NONE;
    int32 ScavengerIndex = INDEX_NONE;
    int32 DenGuardIndex = INDEX_NONE;
    int32 MorayIndex = INDEX_NONE;
    int32 HeldFishIndex = INDEX_NONE;
    float HoldClampTimer = 0.f;
    int32 BroodFed = 0;
    int32 Provisions = 0;
    int32 ForageIndex = 0;
    int32 BestTimedScore = 0;
    int32 SavedTotalKills = 0;
    bool bCoralHindCleared = false;
    bool bClownfishCleared = false;
    bool bMorayCleared = false;
    TWeakObjectPtr<AStaticMeshActor> WhaleSharkActor;
    float WhaleSharkPhase = 0.f;
    FVector WhaleSharkForward = FVector::ForwardVector;
    float WhaleKrillTimer = 4.f;
    FVector HideoutLocation = FVector::ZeroVector;
    FVector DenLocation = FVector::ZeroVector;
    FVector PrimaryNestLocation = FVector::ZeroVector;
    FVector ReserveNestLocation = FVector::ZeroVector;
    FVector ActiveNestLocation = FVector::ZeroVector;
    FVector SchoolAlarmOrigin = FVector::ZeroVector;
    float SchoolAlarmTime = 0.f;
    FVector BloodScentOrigin = FVector::ZeroVector;
    float BloodScentTime = 0.f;
    float DenHoldTime = 0.f;
    float TimedRemaining = NurseryRules::TimedRoundDurationSeconds;
    float EggTime = 0.f;
    float NestExposure = 0.f;
    float ForageTimer = 5.f;
    float PreyRefillTimer = 8.f;
    float BubbleTimer = 0.f;
    float SmoothedFrameMs = 16.6f;
    float WorstFrameMs = 0.f;
    bool bNestUnderThreat = false;
    bool bPlayerThreatened = false;
    bool bRoundWon = false;
    bool bRoundLost = false;
    bool bPlayerDead = false;
    float DeathElapsedSeconds = 0.f;
    FString DeathKillerEn;
    FString DeathKillerTh;
    int32 DeathStageReached = 1;
    int32 DeathKills = 0;
    float DeathDiveDuration = 0.f;
    bool bShowHelp = false;
    bool bShowPerf = false;
    bool bShowKeybinds = false;
    int32 RebindingActionIndex = INDEX_NONE;
    TArray<FKey> Keybinds;
    ENurseryHubView HubView = ENurseryHubView::Home;
    int32 SettingsTab = 0;
    int32 CodexIndex = 0;
    float MasterVolume = 1.0f;
    float AmbienceVolume = 0.85f;
    float SfxVolume = 0.90f;
    float MouseSensitivity = 1.0f;
    bool bInvertLookY = false;
    bool bScreenShake = true;
    bool bHitStop = true;
    int32 GraphicsQuality = 2;
    ENurseryDifficulty Difficulty = ENurseryDifficulty::Normal;
    float SurvivalElapsed = 0.f;
    float BestSurvivalSeconds = 0.f;
    float HitStopRemaining = 0.f;
    EOceanEventKind ActiveOceanEvent = EOceanEventKind::None;
    float OceanEventTimer = 140.f;
    float OceanEventBannerTime = 0.f;
    int32 NextOceanEventCycle = 0;
    FString LastConflictNotice;
    float ConflictNoticeTime = 0.f;
    FVector FirstArchCenter = FVector::ZeroVector;
    FVector FirstArchThroughDir = FVector::RightVector;
    TWeakObjectPtr<AStaticMeshActor> HideoutBeacon;
    TWeakObjectPtr<AStaticMeshActor> DenBeacon;
    TWeakObjectPtr<AStaticMeshActor> NestBeacon;
    TWeakObjectPtr<UInstancedStaticMeshComponent> MarineSnowMesh;
    TWeakObjectPtr<UInstancedStaticMeshComponent> BubbleVentMesh;
    TArray<FVector> BubbleVentOrigins;
    TArray<FTransform> BubbleVentTransforms;
    float BubbleVentTime = 0.f;
    int32 CaptureFrameCount = 0;
    TWeakObjectPtr<UDirectionalLightComponent> SunLightComp;
    TWeakObjectPtr<USkyLightComponent> SkyLightComp;
    TWeakObjectPtr<USkyAtmosphereComponent> SkyAtmosphereComp;
    TWeakObjectPtr<UExponentialHeightFogComponent> FogComp;
    TWeakObjectPtr<UVolumetricCloudComponent> VolumetricCloudComp;

    // AAA Phase A Retention Core state
    int32 Pearls = 0;
    int32 EvolutionLevels[12] = { 0,0,0,0, 0,0,0,0, 0,0,0,0 };
    int32 EvolutionSpeciesTab = 0;
    uint8 DiscoveredSpeciesMask = 1;
    bool bTutorialCompleted = false;
    int32 TutorialStep = 0;
    float TutorialStepAccum = 0.f;
    float TutorialDoneBannerTime = 0.f;
    int32 TotalDivesCompleted = 0;
    int32 BestComboEver = 0;
    int32 ContractsCycleSeed = 0;

    TArray<FDiveContract> ActiveContracts;
    FString ContractToastText;
    float ContractToastTime = 0.f;
    FString DiscoveryBannerText;
    float DiscoveryBannerTime = 0.f;

    float DiveElapsedSeconds = 0.f;
    int32 DiveMaxStage = 1;
    int32 DiveAccumulatedKills = 0;
    int32 DiveNewDiscoveries = 0;
    int32 DiveContractPearls = 0;
    int32 DiveDiscoveryPearls = 0;
    int32 DiveTutorialPearls = 0;
    bool bDiveBanked = false;
    FDiveReportSummary LastDiveReport;

    bool bPhotoMode = false;
    bool bPhotoHideToolbar = false;
    bool bPhotoDofEnabled = true;
    float PhotoFlashAlpha = 0.f;
    float PhotoSavedToastTime = 0.f;
    float PhotoFov = 56.f;
    ETimeOfDayPreset PrePhotoTimeOfDayPreset = ETimeOfDayPreset::DynamicCycle;
    float PrePhotoTimeOfDayPhase = 0.22f;
    bool bPhotoSavedPreTime = false;

    // Phase 6 (#178, #181): Endless Leviathan Overgrowth, Prestige & Boss Tier Respawn
    bool bOvergrowthFinaleActive = false;
    float OvergrowthFinaleLengthMeters = 0.f;
    int32 OvergrowthFinalePearls = 0;
    float BestKaijuLengthMeters = 0.f;
    int32 ApexPrestigeLevel = 0;
    int32 TotalOvergrowthEndings = 0;
    int32 ActiveBossTier = 1;
    float BossRespawnTimer = 0.f;
    int32 HighestBossTierSlain = 0;

    // AAA Phase B Visual Overhaul state (#140-#145)
    UPROPERTY(Transient) TObjectPtr<UMaterialParameterCollection> EnvMpc = nullptr;
    // Phase 5 (#174-#175): Cached GPU Stateless Niagara Fluid Systems
    UPROPERTY(Transient) TObjectPtr<UNiagaraSystem> NsSurfaceBreachBurst = nullptr;
    UPROPERTY(Transient) TObjectPtr<UNiagaraSystem> NsAirborneDropletTrail = nullptr;
    UPROPERTY(Transient) TObjectPtr<UNiagaraSystem> NsSplashReentryCrown = nullptr;
    UPROPERTY(Transient) TObjectPtr<UNiagaraSystem> NsTailBubbleRibbon = nullptr;
    UPROPERTY(Transient) TObjectPtr<UNiagaraSystem> NsMarineSnowPlankton = nullptr;
    UPROPERTY(Transient) TObjectPtr<UNiagaraSystem> NsCombatBloodScaleBurst = nullptr;
    TWeakObjectPtr<UInstancedStaticMeshComponent> MassBoidsMesh;
    TArray<FMassBoid> MassBoids;
    TArray<FTransform> MassBoidTransforms;
    TArray<FVector> CoralCoverSites;
    TArray<FCoastalExclusionZone> CoastalExclusionZones;
    int32 CoastalDeflectCount = 0;
    int32 ActivePlayerStrikersThisFrame = 0;
    float MassBoidsTime = 0.f;
    int32 SpawnedAnemoneCount = 0;
    ETimeOfDayPreset TimeOfDayPreset = ETimeOfDayPreset::DynamicCycle;
    float TimeOfDayPhase = 0.22f;
    float DiveNightSeconds = 0.f;

    // AAA Phase C Content state (#146 Apex Bounties, #147 4 Biomes, #148 Evolution Mutations)
    uint8 UnlockedMutationsMask[3] = { 0, 0, 0 };
    uint8 EquippedMutations[3] = { 0, 0, 0 };
    uint8 DefeatedBossesMask = 0;
    int32 ActiveBossIndex = INDEX_NONE;
    int32 DiveBossesSlain = 0;
    int32 DiveBountyPearls = 0;
    FString BossBannerText;
    float BossBannerTime = 0.f;

    // AAA Phase D state (#149 Spatial Subtitles, #150 Haptics, #151 Accessibility, #152 30 Achievements & Career Stats)
    bool bGamepadHaptics = true;
    EColorblindMode ColorblindMode = EColorblindMode::Off;
    EUiTextScale UiTextScale = EUiTextScale::Normal;
    bool bReducedMotion = false;
    bool bAudioSubtitles = true;
    TArray<FAudioSubtitleEntry> ActiveSubtitles;
    uint64 UnlockedAchievementsMask = 0;
    float LifetimeDiveSeconds = 0.f;
    int32 LifetimeFrenzies = 0;
    int32 LifetimeContractsDone = 0;
    int32 LifetimePearlsEarned = 0;
    int32 LifetimePhotosTaken = 0;
    FString AchievementToastTitle;
    FString AchievementToastDesc;
    float AchievementToastTime = 0.f;
    int32 TrophyTab = 0;
    int32 TrophyPage = 0;

    // Phase 7 (#87 & #93): Diagnostics, Load-Time Telemetry & 1080p Render-State Diff Cache
    float WorldLoadMs = 0.f;
    FString BugReportToastText;
    float BugReportToastTime = 0.f;
    float CrashSnapshotRefreshTimer = 0.f;
    uint32 MassBoidsTickFrame = 0;
    uint32 SeabirdsTickFrame = 0;
    float SeabirdsAccumDt = 0.f;
    bool bCloudsAboveWaterMode = true;
    bool bAtmoCacheInitialized = false;
    FRotator CachedSunRotation = FRotator::ZeroRotator;
    float CachedFogDensity = -1.f;
    float CachedFogStartDist = -1.f;
    float CachedFogExtinction = -1.f;
    FLinearColor CachedFogInscatter = FLinearColor::Black;
    FColor CachedFogAlbedo = FColor::Black;
    float CachedSunIntensity = -1.f;
    FLinearColor CachedSunColor = FLinearColor::White;
    float CachedSunVolScat = -1.f;
    FLinearColor CachedSkyAtmoLum = FLinearColor::White;
    float CachedSkyAtmoMie = -1.f;
    float CachedSkyLightInt = -1.f;
    FLinearColor CachedSkyLightColor = FLinearColor::White;
    uint8 CachedReverbMap = 255;
    float CachedMpcNight = -99.f;
    float CachedMpcDusk = -99.f;
    float CachedMpcSunEl = -99.f;
    float CachedMpcCaust = -99.f;
    float CachedMpcBiolum = -99.f;
    float CachedMpcAbove = -99.f;
    float CachedMpcWet = -99.f;
    float CachedMpcDepth = -99.f;
    float CachedMpcBiome = -99.f;
    float CachedMpcStorm = -99.f;
    float CachedMpcScale = -99.f;
    FVector CachedMpcPlayerPos = FVector(1e9, 1e9, 1e9);
};
