#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/Pawn.h"
#include "NurseryTypes.h"
#include "NurseryPreviewMode.generated.h"

class UCameraComponent;
class UCapsuleComponent;
class UStaticMeshComponent;
class USpringArmComponent;
class AStaticMeshActor;
class UInstancedStaticMeshComponent;
class UDirectionalLightComponent;
class USkyLightComponent;
class UExponentialHeightFogComponent;

UCLASS()
class NURSERYPREVIEW_API ANurserySwimmer : public APawn
{
    GENERATED_BODY()

public:
    ANurserySwimmer();

    float GetHealth() const { return Health; }
    float GetMaxHealth() const { return MaxHealth; }
    float GetStamina() const { return Stamina; }
    float GetGut() const { return Gut; }
    float GetDigested() const { return Digested; }
    int32 GetStage() const { return Stage; }
    int32 GetKills() const { return Kills; }
    EPlayerSpecies GetPlayerSpecies() const { return Species; }
    bool IsClownfish() const { return Species == EPlayerSpecies::Clownfish; }
    int32 GetBiteDamage() const { return NurseryRules::BiteDamageForStage(Stage, Species); }
    float GetCurrentScale() const { return CurrentScale; }
    float GetGrowthBannerTime() const { return GrowthBannerTime; }
    bool IsSprinting() const { return bActiveSprint; }
    bool IsHoldingBite() const { return bHoldingBite; }
    bool IsBiteActive() const { return BiteElapsed >= 0.f; }
    float GetBiteElapsed() const { return BiteElapsed; }
    float GetBiteOpening() const { return BiteOpening; }
    float GetBitePunch() const { return BitePunch; }
    float GetSuctionTime() const { return SuctionTimer; }
    float GetOuchTime() const { return OuchTime; }

    FVector GetMouthLocation() const;
    FVector GetAimDirection() const;

    bool CanStoreNutrition(float Amount) const;
    bool AddToGut(float Amount);
    void AdvanceDigestion(float DeltaSeconds, bool bSprintPenalty);
    void RegisterKill() { ++Kills; }
    void TriggerBitePunch() { BitePunch = 1.f; }
    void ApplyPredatorDamage(float Amount);
    void ResetToStart(const FVector& StartLocation, EPlayerSpecies NewSpecies);
    void PromoteToStage(int32 NewStage);

    bool ExecuteBite();
    bool ExecuteSwallow();

protected:
    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

private:
    void Swim(float Value);
    void Strafe(float Value);
    void Turn(float Value);
    void LookUp(float Value);
    void ZoomCamera(float Value);
    void StartSprint();
    void StopSprint();
    void Bite();
    void ReleaseBite();
    void Swallow();
    void TendNest();
    void SwitchSpecies();
    void CycleMode();
    void ToggleHelp();
    void TogglePerf();
    void ConfirmDive();
    void TogglePause();
    void BackToTitle();
    void RequestRestart();
    void ApplySpeciesAppearance();
    void ApplyGrowthScale();
    void AdvanceSwimPhase(float DeltaSeconds, float Rate);

    UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Fish;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;

    EPlayerSpecies Species = EPlayerSpecies::CoralHind;
    FVector2D SwimInput = FVector2D::ZeroVector;
    bool bSprinting = false;
    bool bActiveSprint = false;
    bool bSprintExhausted = false;
    bool bHoldingBite = false;
    float Health = 100.f;
    float MaxHealth = 100.f;
    float Stamina = 100.f;
    float Gut = 0.f;
    float Digested = 0.f;
    int32 Stage = 1;
    int32 Kills = 0;
    float CurrentScale = 1.02f;
    float BaseMeshScale = 1.f;
    float BaseMeshYaw = 0.f;
    float SwimPace = 0.f;
    float SwimPhase = 0.f;
    float TurnBend = 0.f;
    float VisualPitch = 0.f;
    float VisualRoll = 0.f;
    float DesiredArmLength = 270.f;
    float BiteElapsed = -1.f;
    float BiteRecovery = 0.f;
    float BiteOpening = 0.f;
    bool bBiteResolved = false;
    float BitePunch = 0.f;
    float SuctionTimer = 0.f;
    float OuchTime = 0.f;
    float GrowthBannerTime = 0.f;
    double NextSwallowTime = 0.0;
};

UCLASS()
class NURSERYPREVIEW_API ANurseryPreviewMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ANurseryPreviewMode();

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
    int32 GetLivingFishCount() const;
    bool TryGetGuideWaypoint(const ANurserySwimmer* Player, FVector& OutLocation, FString& OutLabel, FLinearColor& OutColor) const;
    bool IsDenGuardCleared() const;
    float GetDenHoldTime() const { return DenHoldTime; }
    float GetTimedRemaining() const { return TimedRemaining; }
    int32 GetTimedScore(const ANurserySwimmer* Player) const;
    ENurserySessionState GetSessionState() const { return SessionState; }
    bool IsPlaying() const { return SessionState == ENurserySessionState::Playing; }
    ENurseryDiveMode GetDiveMode() const { return DiveMode; }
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
    void StartDive(ANurserySwimmer* Player);
    void TogglePauseState();
    void ReturnToTitle(ANurserySwimmer* Player);
    void ToggleHelpOverlay() { bShowHelp = !bShowHelp; }
    void TogglePerfOverlay() { bShowPerf = !bShowPerf; WorstFrameMs = 0.f; }
    void RestartRound(ANurserySwimmer* Player);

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
        float DeltaSeconds, float TurnRate, float Radius, double FloorClearance, double Ceiling, float RecoilDecay);
    void AdvanceDenGuard(FReefFish& Guard, float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceDen(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceBrood(float DeltaSeconds, ANurserySwimmer* Player);
    void AdvanceMorsels(float DeltaSeconds);
    void AdvanceBloodPlumes(float DeltaSeconds);
    void AdvancePopups(float DeltaSeconds);
    void AdvanceTimedClock(float DeltaSeconds, ANurserySwimmer* Player);
    void BuildMarineSnow();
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

    TArray<FReefFish> ReefFish;
    TArray<FEdibleMorsel> Morsels;
    TArray<FBloodPlume> BloodPlumes;
    TArray<FDamagePopup> DamagePopups;
    TArray<TWeakObjectPtr<AStaticMeshActor>> BroodActors;
    TArray<FVector> SnowOffsets;

    ENurserySessionState SessionState = ENurserySessionState::Title;
    ENurseryDiveMode DiveMode = ENurseryDiveMode::Nursery;
    EPlayerSpecies ActiveSpecies = EPlayerSpecies::CoralHind;
    EFirstMealGoal FirstGoal = EFirstMealGoal::HuntFirstMeal;
    ENestState NestState = ENestState::Empty;
    int32 FirstCatchIndex = INDEX_NONE;
    int32 ScavengerIndex = INDEX_NONE;
    int32 DenGuardIndex = INDEX_NONE;
    int32 HeldFishIndex = INDEX_NONE;
    float HoldClampTimer = 0.f;
    int32 BroodFed = 0;
    int32 Provisions = 0;
    int32 ForageIndex = 0;
    int32 BestTimedScore = 0;
    int32 SavedTotalKills = 0;
    bool bCoralHindCleared = false;
    bool bClownfishCleared = false;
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
    bool bRoundWon = false;
    bool bRoundLost = false;
    bool bShowHelp = false;
    bool bShowPerf = false;
    TWeakObjectPtr<AStaticMeshActor> HideoutBeacon;
    TWeakObjectPtr<AStaticMeshActor> DenBeacon;
    TWeakObjectPtr<AStaticMeshActor> NestBeacon;
    TWeakObjectPtr<UInstancedStaticMeshComponent> MarineSnowMesh;
    TWeakObjectPtr<UDirectionalLightComponent> SunLightComp;
    TWeakObjectPtr<USkyLightComponent> SkyLightComp;
    TWeakObjectPtr<UExponentialHeightFogComponent> FogComp;
};
