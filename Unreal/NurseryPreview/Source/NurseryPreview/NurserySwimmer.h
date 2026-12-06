#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "NurseryTypes.h"
#include "NurserySwimmer.generated.h"

class UCameraComponent;
class UCapsuleComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UAnimSequence;
class USpringArmComponent;
class UPointLightComponent;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;

UCLASS()
class NURSERYPREVIEW_API ANurserySwimmer : public APawn
{
    GENERATED_BODY()

public:
    ANurserySwimmer();
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;

    float GetHealth() const { return Health; }
    float GetMaxHealth() const { return MaxHealth; }
    float GetStamina() const { return Stamina; }
    float GetGut() const { return Gut; }
    float GetDigested() const { return Digested; }
    int32 GetStage() const { return Stage; }
    int32 GetKills() const { return Kills; }
    EPlayerSpecies GetPlayerSpecies() const { return Species; }
    bool IsClownfish() const { return Species == EPlayerSpecies::Clownfish; }
    bool IsMoray() const { return Species == EPlayerSpecies::MorayEel; }
    int32 GetBiteDamage() const;
    int32 GetBiomassScore() const { return BiomassScore; }

    // #132 Feeding Frenzy Combo System
    void RegisterComboHit(bool bKill);
    bool IsFrenzyActive() const { return FrenzyTimeRemaining > 0.f; }
    float GetFrenzyTimeRemaining() const { return FrenzyTimeRemaining; }
    int32 GetComboStreak() const { return ComboStreak; }
    float GetComboTimer() const { return ComboTimer; }
    int32 GetFrenzyCharge() const { return FrenzyCharge; }
    int32 GetMaxComboThisDive() const { return MaxComboThisDive; }
    int32 GetFrenzyCountThisDive() const { return FrenzyCountThisDive; }
    void RefreshEvolutionStats();
    void ApplyMutationVisuals();
    EEvolutionMutation GetActiveMutation() const;
    void HealPercent(float Frac);
    void AddBiomass(int32 Points) { BiomassScore = FMath::Max(0, BiomassScore + Points); }
    void RestoreStamina(float Amount) { Stamina = FMath::Clamp(Stamina + Amount, 0.f, 100.f); }
    float GetCurrentScale() const { return CurrentScale; }
    float GetCurrentScaleRatio() const { return CurrentScale / FMath::Max(0.1f, NurseryRules::StageScale(1, Species)); }
    float GetGrowthBannerTime() const { return GrowthBannerTime; }
    bool IsSprinting() const { return bActiveSprint; }
    bool IsHoldingBite() const { return bHoldingBite; }
    bool IsBiteActive() const { return BiteElapsed >= 0.f; }
    float GetBiteElapsed() const { return BiteElapsed; }
    float GetBiteOpening() const { return BiteOpening; }
    float GetBitePunch() const { return BitePunch; }
    float GetSuctionTime() const;
    float GetAbilityCooldownRemaining() const { return AbilityCooldownRemaining; }
    float GetAbilityCooldownDuration() const;
    bool IsAbilityActive() const { return AbilityTime > 0.f; }
    FText GetAbilityDisplayName() const;
    bool HasReefDartEvasion() const { return IsClownfish() && IsAbilityActive(); }
    bool HasAmbushLunge() const { return Species == EPlayerSpecies::CoralHind && IsAbilityActive(); }
    bool HasCoilStrike() const { return IsMoray() && IsAbilityActive(); }
    bool IsInCreviceAmbush() const { return IsMoray() && bCreviceAmbush; }
    bool IsInWhaleSlipstream() const { return bInWhaleSlipstream; }
    void SetWhaleSlipstream(bool bActive) { bInWhaleSlipstream = bActive; }
    float GetLeviathanDeflectTime() const { return LeviathanDeflectTime; }
    void TriggerLeviathanDeflect() { LeviathanDeflectTime = 1.9f; BitePunch = 0.70f; }
    float GetCapsuleRadius() const;
    bool IsUsingSkeletalMesh() const { return bUsingSkeletalMesh; }
    bool IsUsingSmoothSkeletalBlend() const;
    // Phase 2 (#161-#163): Surface Swim, Pure Momentum Breach & Porpoise Chain telemetry
    ESwimMedium GetSwimMedium() const { return SwimMedium; }
    bool IsAirborne() const { return SwimMedium == ESwimMedium::Airborne; }
    bool IsSurfaceSkimming() const { return SwimMedium == ESwimMedium::SurfaceSkim; }
    int32 GetPorpoiseChain() const { return PorpoiseChain; }
    float GetSpearBoostRemaining() const { return SpearBoostTimer; }
    float GetLastBreachPeakMeters() const { return LastBreachPeakMeters; }
    float GetBreachBannerTimer() const { return BreachBannerTimer; }
    FVector GetAirVelocity() const { return AirVelocity; }
    void TriggerBreachLaunch(const FVector& RawVelocity, bool bCarryingPrey);
    void SimulateSurfaceControls(float ForwardIn, float VerticalIn, bool bSprintIn);
    // Phase 3 (#166-#168): Free CameraEyeZ Dual-Domain (+-6cm Hysteresis), Wet Lens & Wet Fish Scales
    bool IsCameraAboveWater() const { return bCameraAboveWater; }
    float GetCameraAboveWaterAlpha() const { return CameraAboveWaterAlpha; }
    float GetWetLensAlpha() const { return WetLensAlpha; }
    float GetFishWetSheen() const { return FishWetSheen; }
    FVector GetLastCameraEyeLocation() const { return LastCameraEyeLocation; }
    void EvaluateCameraWaterDomain(const FVector& CameraEyeLoc, float DeltaSeconds);
    // Phase 5 (#174-#175): Owned Niagara GPU Fluid Components telemetry
    bool HasOwnedNiagaraComponents() const { return AirborneDropletVFX != nullptr && TailBubbleVFX != nullptr && PlanktonVFX != nullptr; }
    int32 GetLoadedSkeletalClipCount() const
    {
        return (AnimIdleHover ? 1 : 0) + (AnimSwimSlow ? 1 : 0) + (AnimSwimFast ? 1 : 0)
            + (AnimTurnL ? 1 : 0) + (AnimTurnR ? 1 : 0) + (AnimBite ? 1 : 0);
    }
    float GetOuchTime() const { return OuchTime; }

    FVector GetMouthLocation() const;
    FVector GetAimDirection() const;

    bool CanStoreNutrition(float Amount) const;
    bool AddToGut(float Amount);
    void AdvanceDigestion(float DeltaSeconds, bool bSprintPenalty);
    void RegisterKill() { ++Kills; }
    void TriggerBitePunch() { BitePunch = 1.f; }
    void TriggerImpactShake(float Strength = 1.f);
    float GetImpactShakeTime() const { return ImpactShakeTime; }
    void ApplyPredatorDamage(float Amount, const FString& KillerEn = TEXT(""), const FString& KillerTh = TEXT(""));
    void ResetToStart(const FVector& StartLocation, EPlayerSpecies NewSpecies);
    void PromoteToStage(int32 NewStage);

    // Phase 6 (#178): Endless Leviathan Overgrowth
    bool IsOvergrowthActive() const { return Stage >= 5; }
    int32 GetOvergrowthTier() const { return FMath::Max(0, Stage - 4); }
    float GetPlayerLengthMeters() const;
    float GetOvergrowthProgress() const;
    void AdvanceOvergrowth(float BiomassDelta);
    void UpdateUnderwaterGrade();

    bool ExecuteAbility();
    bool ExecuteBite();
    bool ExecuteSwallow();
    bool TryInputSwitchSpecies();
    bool TryInputCycleMode();
    bool TryInputCycleMap();

    // Interactive Hub 360 Turntable, Zoom, Bokeh DOF & Species Showcase Flare
    void AddHubOrbitInput(float DeltaYawDeg, float DeltaPitchDeg);
    void AddHubZoomInput(float DeltaWheel);
    void ResetHubOrbit();
    void TriggerSpeciesShowcaseFlare();
    float GetHubYawOffset() const { return HubYawOffset; }
    float GetHubZoomMult() const { return HubZoomMult; }
    float GetShowcaseBlend() const { return ShowcaseBlend; }
    bool IsHubDofActive() const;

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
    void UseSpeciesAbility();
    void HandleGamepadTop();
    FVector AdvanceAbility(float DeltaSeconds);
    void CycleMode();
    void CycleMap();
    void ToggleLanguage();
    void ToggleHelp();
    void TogglePerf();
    void ConfirmDive();
    void TogglePause();
    void BackToTitle();
    void RequestRestart();
    void ApplySpeciesAppearance();
    void ApplyGrowthScale();
    void AdvanceSwimPhase(float DeltaSeconds, float Rate);
    void UpdateSkeletalAnimation(bool bTitle, float SpeedFrac, bool bFastSwim);
    void UpdateShowcase(float DeltaSeconds, bool bShowcase);

    UPROPERTY(VisibleAnywhere) TObjectPtr<UCapsuleComponent> Body;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UStaticMeshComponent> Fish;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> SkeletalFish;
    UPROPERTY(VisibleAnywhere) TObjectPtr<USpringArmComponent> Boom;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UCameraComponent> Camera;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> ShowcaseLight;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UPointLightComponent> BioDiveLight;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> AnimIdleHover;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> AnimSwimSlow;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> AnimSwimFast;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> AnimTurnL;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> AnimTurnR;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> AnimBite;
    UPROPERTY(Transient) TObjectPtr<UAnimSequence> ActiveSkelAnim;
    bool bUsingSkeletalMesh = false;
    float SkelMeshScale = 1.f;
    FQuat SkelBaseRot = FQuat::Identity;
    float ShowcaseBlend = 0.f;
    float HubYawOffset = 0.f;
    float HubPitchOffset = 0.f;
    float HubZoomMult = 1.f;
    float SpeciesFlareTime = 0.f;
    float ShowcaseFocusDistance = 120.f;

    EPlayerSpecies Species = EPlayerSpecies::CoralHind;
    FVector2D SwimInput = FVector2D::ZeroVector;
    float VerticalInput = 0.f;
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
    int32 BiomassScore = 0;
    bool bCreviceAmbush = false;
    bool bInWhaleSlipstream = false;
    float LeviathanDeflectTime = 0.f;
    float CurrentScale = 1.02f;
    float BaseMeshScale = 1.f;
    float BaseMeshYaw = 0.f;
    float SwimPace = 0.f;
    float SwimPhase = 0.f;
    float BurstCoastPhase = 0.f;
    float HoverTime = 0.f;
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
    float AbilityTime = 0.f;
    float AbilityCooldownRemaining = 0.f;
    FVector AbilityDirection = FVector::ForwardVector;
    float OuchTime = 0.f;
    float ImpactShakeTime = 0.f;
    float GrowthBannerTime = 0.f;
    double NextSwallowTime = 0.0;

    // #132 Feeding Frenzy Combo
    int32 ComboStreak = 0;
    float ComboTimer = 0.f;
    int32 FrenzyCharge = 0;
    float FrenzyTimeRemaining = 0.f;
    int32 MaxComboThisDive = 0;
    int32 FrenzyCountThisDive = 0;

    // Phase 2 (#161-#163): Pure Momentum Surface Swim, Cinematic Breach & Porpoise Chain
    ESwimMedium SwimMedium = ESwimMedium::Underwater;
    FVector AirVelocity = FVector::ZeroVector;
    float AirElapsed = 0.f;
    float AirRollAngle = 0.f;
    double BreachPeakZ = 100.0;
    float LastBreachPeakMeters = 0.f;
    float BreachBannerTimer = 0.f;
    int32 PorpoiseChain = 0;
    float PorpoiseWindowTimer = 0.f;
    float SpearBoostTimer = 0.f;
    float ReentryPlungeTimer = 0.f;

    // Phase 3 (#166-#168): CameraEyeZ Dual-Domain, Beer-Lambert PP Blendable, Wet Lens & WetSheen
    UPROPERTY(Transient) TObjectPtr<UMaterialInterface> UnderwaterPostProcessMat = nullptr;
    FVector LastCameraEyeLocation = FVector(0.0, 0.0, -250.0);
    bool bCameraAboveWater = false;
    float CameraAboveWaterAlpha = 0.f;
    float WetLensAlpha = 0.f;
    float FishWetSheen = 0.15f;
    float LastPushedWetSheen = -1.f;

    // Phase 5 (#174-#176): Owned GPU Stateless Niagara Fluid VFX + Aerial Whoosh & Surface Skim Audio state
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNiagaraComponent> AirborneDropletVFX;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNiagaraComponent> TailBubbleVFX;
    UPROPERTY(VisibleAnywhere) TObjectPtr<UNiagaraComponent> PlanktonVFX;
    bool bAirApexWhooshPlayed = false;
    float SurfaceSkimRippleTimer = 0.f;

    // Phase 6 (#178): Endless Leviathan Overgrowth accumulated biomass beyond Stage 4
    float OvergrowthBiomass = 0.f;
};
