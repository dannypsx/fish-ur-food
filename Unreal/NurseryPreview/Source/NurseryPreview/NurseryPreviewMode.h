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
class UExponentialHeightFogComponent;

UCLASS()
class NURSERYPREVIEW_API ANurseryPreviewMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ANurseryPreviewMode();

    bool IsPlayerThreatened() const { return bPlayerThreatened; }
    bool BlocksSight(const FVector& Start, const FVector& End) const;
    bool ResolvePlayerBite(ANurserySwimmer* Player, const FVector& Origin, const FVector& Aim);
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

    // Full Rebindable Keybinds + Mouse Menu State + Clean Quit
    FKey GetKeybind(ENurseryKeyAction Action) const;
    FString GetKeybindLabel(ENurseryKeyAction Action) const;
    void SetKeybind(ENurseryKeyAction Action, const FKey& NewKey);
    void ResetDefaultKeybinds();
    static FString GetActionDisplayName(ENurseryKeyAction Action, bool bThai);
    bool IsKeybindsModalOpen() const { return bShowKeybinds; }
    void SetKeybindsModalOpen(bool bOpen) { bShowKeybinds = bOpen; if (!bOpen) RebindingActionIndex = INDEX_NONE; }
    int32 GetRebindingActionIndex() const { return RebindingActionIndex; }
    void SetRebindingActionIndex(int32 Index) { RebindingActionIndex = Index; }
    void ApplyCursorModeForSession();
    void QuitToDesktop();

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
    void AdvanceDenGuard(FReefFish& Guard, float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceDen(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceBrood(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceMorsels(float DeltaSeconds);
    void AdvanceBloodPlumes(float DeltaSeconds);
    void AdvancePopups(float DeltaSeconds);
    void AdvanceTimedClock(float DeltaSeconds, ANurserySwimmer* Player);
    void BuildMarineSnow();
    void BuildBubbleVents();
    void BuildGodRays();
    void BuildShelterSwimThrough();
    void BuildWhaleShark();
    void BuildMapLandmarkProps();
    void AdvanceWhaleShark(float DeltaSeconds);
    void EnforceBigFishCollisions(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceBubbleVents(float DeltaSeconds);
    void AdvanceMarineSnow(float DeltaSeconds, const ANurserySwimmer* Player);
    void AdvanceHeldPrey(float DeltaSeconds, ANurserySwimmer* Player);
    void PullSuctionFood(float DeltaSeconds, const ANurserySwimmer* Player);
    void UpdateUnderwaterAtmosphere(const ANurserySwimmer* Player);
    void RefillPreyIfLow(float DeltaSeconds);
    void UpdateBeacons(const ANurserySwimmer* Player);
    void LoadProgress();
    void SaveProgress();
    void RunSmokeTest();
    bool RunPredatorSmokeTest(ANurserySwimmer* Player);
    bool RunAbilityAndMoraySmokeTest(ANurserySwimmer* Player);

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
    bool bShowHelp = false;
    bool bShowPerf = false;
    bool bShowKeybinds = false;
    int32 RebindingActionIndex = INDEX_NONE;
    TArray<FKey> Keybinds;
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
    TWeakObjectPtr<UExponentialHeightFogComponent> FogComp;
};
