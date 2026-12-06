#include "NurserySwimmer.h"
#include "NurseryAudio.h"
#include "NurseryPreviewMode.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/KismetMaterialLibrary.h"
#include "Materials/MaterialParameterCollection.h"
#include "Misc/App.h"

namespace
{
    constexpr float AmbushDuration = 0.45f;
    constexpr float AmbushStamina = 14.f;
    constexpr float DartDuration = 1.5f;
    constexpr float DartBurstDuration = 0.26f;
    constexpr float CoilDuration = 0.42f;
    constexpr float CoilStamina = 16.f;
    constexpr TCHAR StudioEnvMpcPath[] = TEXT("/Game/Imported/Materials/MPC_NurseryEnvironment.MPC_NurseryEnvironment");

    void ApplyCameraDofSettings(UCameraComponent* TargetCam, bool bEnableDof, bool bPhotoDof,
        float FocusDistanceCm, float TitleBlend, float ScaleRatio)
    {
        if (!TargetCam)
        {
            return;
        }
        FPostProcessSettings& PP = TargetCam->PostProcessSettings;
        PP.bOverride_DepthOfFieldFstop = bEnableDof;
        PP.bOverride_DepthOfFieldFocalDistance = bEnableDof;
        PP.bOverride_DepthOfFieldSensorWidth = bEnableDof;
        if (bEnableDof)
        {
            PP.DepthOfFieldFocalDistance = FMath::Max(45.f, FocusDistanceCm);
            const float PhotoFstop = FMath::Lerp(2.4f, 4.0f, FMath::Clamp((ScaleRatio - 1.5f) / 8.0f, 0.f, 1.f));
            PP.DepthOfFieldFstop = bPhotoDof ? PhotoFstop : FMath::Lerp(14.f, 2.8f, TitleBlend);
            PP.DepthOfFieldSensorWidth = 36.f;
        }
    }
}

float ANurserySwimmer::GetAbilityCooldownDuration() const
{
    const float Base = IsClownfish() ? 5.f : (IsMoray() ? 7.f : 6.f);
    const ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    return Base * (Mode ? Mode->GetMutationCooldownMult(Species) : 1.0f);
}

FText ANurserySwimmer::GetAbilityDisplayName() const
{
    if (IsClownfish()) return NSLOCTEXT("NurseryAbility", "ReefDart", "Reef Dart");
    if (IsMoray())     return NSLOCTEXT("NurseryAbility", "CoilStrike", "Coil Strike");
    return NSLOCTEXT("NurseryAbility", "AmbushLunge", "Ambush Lunge");
}

float ANurserySwimmer::GetSuctionTime() const
{
    return (HasAmbushLunge() || HasCoilStrike()) ? FMath::Max(SuctionTimer, AbilityTime) : SuctionTimer;
}

int32 ANurserySwimmer::GetBiteDamage() const
{
    const float Base = static_cast<float>(NurseryRules::BiteDamageForStage(Stage, Species));
    const ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    const float JawMult = Mode ? Mode->GetEvolutionJawMult(Species) : 1.0f;
    const float FrenzyMult = IsFrenzyActive() ? 1.50f : 1.0f;
    return FMath::Max(1, FMath::RoundToInt(Base * JawMult * FrenzyMult));
}

void ANurserySwimmer::RegisterComboHit(bool bKill)
{
    const int32 Points = bKill ? 2 : 1;
    ComboStreak += Points;
    ComboTimer = NurseryRules::ComboWindowSeconds;
    MaxComboThisDive = FMath::Max(MaxComboThisDive, ComboStreak);

    ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    if (Mode)
    {
        Mode->AdvanceContract(EContractKind::ComboStreak, ComboStreak, true);
        if (ComboStreak >= 6)
            Mode->UnlockAchievement(EAchievementId::ComboMaster);
    }

    if (!IsFrenzyActive())
    {
        FrenzyCharge = FMath::Min(NurseryRules::FrenzyChargeTarget, FrenzyCharge + Points);
        if (FrenzyCharge >= NurseryRules::FrenzyChargeTarget)
        {
            FrenzyTimeRemaining = NurseryRules::FrenzyDurationSeconds;
            FrenzyCharge = 0;
            ++FrenzyCountThisDive;
            Stamina = 100.f;
            TriggerImpactShake(1.25f);
            NurseryAudio::PlayFrenzyStart(GetWorld());
            if (Mode)
            {
                Mode->AdvanceContract(EContractKind::TriggerFrenzy, 1, false);
                Mode->NotifyFrenzyTriggered();
                Mode->TriggerGamepadHaptics(0.85f, 0.34f, true);
                Mode->PushDirectionalSubtitle(TEXT("FEEDING FRENZY! (+50% DMG)"),
                    TEXT("เข้าสู่โหมดคลั่ง FEEDING FRENZY! (ดาเมจ +50%)"), GetActorLocation(), this,
                    FLinearColor(1.f, 0.72f, 0.14f, 1.f));
            }
        }
    }
    else if (bKill)
    {
        // Reward aggressive kills during Frenzy with +0.75s flow extension (capped at 8s)!
        FrenzyTimeRemaining = FMath::Min(NurseryRules::FrenzyDurationSeconds, FrenzyTimeRemaining + 0.75f);
    }
}

void ANurserySwimmer::RefreshEvolutionStats()
{
    const ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    const float VitMult = Mode ? Mode->GetEvolutionVitalityMult(Species) : 1.0f;
    const float NewMax = NurseryRules::MaxHealthForSpecies(Species) * VitMult;
    const float Ratio = MaxHealth > 1.f ? (Health / MaxHealth) : 1.f;
    MaxHealth = NewMax;
    Health = FMath::Clamp(NewMax * Ratio, 1.f, NewMax);
    ApplyMutationVisuals();
}

EEvolutionMutation ANurserySwimmer::GetActiveMutation() const
{
    const ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    return Mode ? Mode->GetEquippedMutation(Species) : EEvolutionMutation::None;
}

void ANurserySwimmer::HealPercent(float Frac)
{
    if (Frac > 0.f && MaxHealth > 0.f)
        Health = FMath::Clamp(Health + MaxHealth * Frac, 1.f, MaxHealth);
}

void ANurserySwimmer::ApplyMutationVisuals()
{
    const EEvolutionMutation Mut = GetActiveMutation();
    const float BioVal = Mut == EEvolutionMutation::BioLuminous ? 0.14f : 0.f;
    const float BoneVal = Mut == EEvolutionMutation::ArmoredBone ? 1.f : 0.f;
    const float ShadowVal = Mut == EEvolutionMutation::AbyssShadow ? 1.f : 0.f;

    if (Fish)
    {
        Fish->SetScalarParameterValueOnMaterials(TEXT("MutationBio"), BioVal);
        Fish->SetScalarParameterValueOnMaterials(TEXT("MutationBone"), BoneVal);
        Fish->SetScalarParameterValueOnMaterials(TEXT("MutationShadow"), ShadowVal);
    }
    if (SkeletalFish)
    {
        SkeletalFish->SetScalarParameterValueOnMaterials(TEXT("MutationBio"), BioVal);
        SkeletalFish->SetScalarParameterValueOnMaterials(TEXT("MutationBone"), BoneVal);
        SkeletalFish->SetScalarParameterValueOnMaterials(TEXT("MutationShadow"), ShadowVal);
    }
}

bool ANurserySwimmer::ExecuteAbility()
{
    ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Mode || !Mode->IsPlaying() || Mode->IsPlayerDead() || IsAbilityActive() || AbilityCooldownRemaining > 0.f)
        return false;

    const bool bDart = IsClownfish();
    const bool bCoil = IsMoray();
    const float Cost = (bDart || IsFrenzyActive()) ? 0.f : (bCoil ? CoilStamina : AmbushStamina);
    if (Cost > 0.f && Stamina < Cost)
        return false;

    Stamina -= Cost;

    const float Pitch = FMath::Clamp(FRotator::NormalizeAxis(GetAimDirection().Rotation().Pitch), -58.f, 58.f);
    AbilityDirection = FRotator(Pitch, GetActorRotation().Yaw, 0.f).Vector();
    AbilityTime = bDart ? DartDuration : (bCoil ? CoilDuration : AmbushDuration);
    AbilityCooldownRemaining = GetAbilityCooldownDuration();
    if (bCoil)
        NurseryAudio::PlayCoilStrike(GetWorld());
    else
        NurseryAudio::PlayAbilityCue(GetWorld(), !bDart);
    Mode->NotifyTutorialAbility();
    return true;
}

void ANurserySwimmer::UseSpeciesAbility()
{
    ExecuteAbility();
}

void ANurserySwimmer::HandleGamepadTop()
{
    if (const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
        Mode && Mode->GetSessionState() == ENurserySessionState::Title)
    {
        SwitchSpecies();
    }
    else
    {
        UseSpeciesAbility();
    }
}

FVector ANurserySwimmer::AdvanceAbility(float DeltaSeconds)
{
    AbilityCooldownRemaining = FMath::Max(0.f, AbilityCooldownRemaining - DeltaSeconds);
    const float Before = AbilityTime;
    AbilityTime = FMath::Max(0.f, AbilityTime - DeltaSeconds);

    const bool bDart = IsClownfish();
    const bool bCoil = IsMoray();
    const float BurstCutoff = bDart ? DartDuration - DartBurstDuration : 0.f;
    const float BurstDuration = FMath::Max(0.f, Before - FMath::Max(AbilityTime, BurstCutoff));
    const float Speed = bDart ? 1050.f : (bCoil ? 1320.f : 740.f);
    return AbilityDirection * BurstDuration * Speed;
}

void ANurserySwimmer::AddHubOrbitInput(float DeltaYawDeg, float DeltaPitchDeg)
{
    const ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    const bool bInPhotoStudio = Mode && Mode->IsPhotoModeActive();
    const float PitchLimit = bInPhotoStudio ? 68.f : 26.f;
    HubYawOffset = FRotator::NormalizeAxis(HubYawOffset + DeltaYawDeg);
    HubPitchOffset = FMath::Clamp(HubPitchOffset + DeltaPitchDeg, -PitchLimit, PitchLimit);
}

void ANurserySwimmer::AddHubZoomInput(float DeltaWheel)
{
    const ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    const bool bInPhotoStudio = Mode && Mode->IsPhotoModeActive();
    const float MinZoom = bInPhotoStudio ? 0.55f : 0.68f;
    const float MaxZoom = bInPhotoStudio ? 2.20f : 1.45f;
    HubZoomMult = FMath::Clamp(HubZoomMult - DeltaWheel * 0.09f, MinZoom, MaxZoom);
}

void ANurserySwimmer::ResetHubOrbit()
{
    HubYawOffset = 0.f;
    HubPitchOffset = 0.f;
    HubZoomMult = 1.f;
}

void ANurserySwimmer::TriggerSpeciesShowcaseFlare()
{
    SpeciesFlareTime = 0.68f;
    ResetHubOrbit();
}

void ANurserySwimmer::TriggerImpactShake(float Strength)
{
    const ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    if (Mode && !Mode->IsScreenShakeEnabled())
        return;
    if (Mode && Mode->IsReducedMotionEnabled())
        Strength *= 0.25f;
    ImpactShakeTime = FMath::Max(ImpactShakeTime, FMath::Clamp(Strength * 0.24f, 0.06f, 0.36f));
}

bool ANurserySwimmer::IsHubDofActive() const
{
    return Camera && Camera->PostProcessSettings.bOverride_DepthOfFieldFstop;
}

void ANurserySwimmer::UpdateShowcase(float DeltaSeconds, bool bShowcase)
{
    ShowcaseBlend = FMath::FInterpConstantTo(ShowcaseBlend, bShowcase ? 1.f : 0.f, DeltaSeconds, 1.45f);
    SpeciesFlareTime = FMath::Max(0.f, SpeciesFlareTime - DeltaSeconds);

    if (ShowcaseLight->IsVisible() != bShowcase)
        ShowcaseLight->SetVisibility(bShowcase);
    const ANurseryPreviewMode* ModeForDof = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    const EEvolutionMutation ActiveMut = GetActiveMutation();
    if (bShowcase)
    {
        // Warm sunlit honey-pearl underwater key-fill balanced with the 3-Layer Title Coral Diorama!
        ShowcaseLight->SetRelativeLocation(FVector(56.0, -112.0, 50.0));
        ShowcaseLight->SetAttenuationRadius(390.f);
        FLinearColor RimCol = IsMoray()
            ? FLinearColor(0.68f, 1.00f, 0.86f)
            : (IsClownfish() ? FLinearColor(1.00f, 0.94f, 0.86f) : FLinearColor(1.00f, 0.93f, 0.82f));
        if (ActiveMut == EEvolutionMutation::BioLuminous)
            RimCol = FLinearColor(0.45f, 0.98f, 1.00f);
        else if (ActiveMut == EEvolutionMutation::ArmoredBone)
            RimCol = FLinearColor(1.00f, 0.90f, 0.62f);
        else if (ActiveMut == EEvolutionMutation::AbyssShadow)
            RimCol = FLinearColor(0.88f, 0.48f, 1.00f);
        ShowcaseLight->SetLightColor(RimCol);
        ShowcaseLight->SetIntensity(172.f + SpeciesFlareTime * 68.f + (ActiveMut != EEvolutionMutation::None ? 26.f : 0.f));
    }

    // #147 / #148 Bioluminescent Dive Headlamp inside dark Sunken Shipwreck, Night Dives, Abyss, or Bio-Luminous Mutation!
    if (BioDiveLight)
    {
        const bool bDarkBiome = ModeForDof && (ModeForDof->GetActiveMap() == ENurseryMap::SunkenShipwreck
            || ModeForDof->GetActiveMap() == ENurseryMap::AbyssalDropOff
            || ModeForDof->IsNightDiveActive());
        const bool bBioMut = ActiveMut == EEvolutionMutation::BioLuminous;
        // Only activate dive headlamp in dark biomes (Night, Shipwreck, Abyss) — never bleach sunlit reef rocks or the player's back in broad daylight!
        const bool bWantLight = !bShowcase && bDarkBiome;
        if (BioDiveLight->IsVisible() != bWantLight)
            BioDiveLight->SetVisibility(bWantLight);
        if (bWantLight)
        {
            const bool bWreck = ModeForDof && ModeForDof->GetActiveMap() == ENurseryMap::SunkenShipwreck;
            const FLinearColor DiveCol = bBioMut
                ? FLinearColor(0.22f, 0.88f, 1.00f)
                : (bWreck ? FLinearColor(0.46f, 0.92f, 0.84f) : FLinearColor(0.30f, 0.80f, 0.98f));
            // Bounded non-inverse-squared falloff guarantees zero near-field white blowouts on close rocks or the player fish's dorsal fin!
            const float BioScale = FMath::Clamp(GetCurrentScaleRatio(), 1.0f, 6.0f);
            BioDiveLight->SetRelativeLocation(FVector(140.0 * BioScale, 0.0, 28.0 * BioScale));
            BioDiveLight->SetUseInverseSquaredFalloff(false);
            BioDiveLight->SetLightFalloffExponent(2.4f);
            BioDiveLight->SetIntensityUnits(ELightUnits::Unitless);
            BioDiveLight->SetSourceRadius(38.f * FMath::Lerp(1.f, BioScale, 0.45f));
            BioDiveLight->SetLightColor(DiveCol);
            const float IntensityUnitless = bBioMut ? 1.45f : (bWreck ? 0.85f : 0.95f);
            const float BaseRadiusCm = bBioMut ? 760.f : 650.f;
            const float RadiusCm = BaseRadiusCm * FMath::Lerp(1.f, BioScale, 0.65f);
            BioDiveLight->SetIntensity(IntensityUnitless);
            BioDiveLight->SetAttenuationRadius(RadiusCm);
            BioDiveLight->SetVolumetricScatteringIntensity(0.20f);
        }
    }

    // Cinematic BBC Blue Planet shallow Depth-of-Field Bokeh during Hub showcase or Photo Mode (100% sharp during active diving!).
    const bool bPhotoDof = ModeForDof && ModeForDof->IsPhotoModeActive() && ModeForDof->IsPhotoDofEnabled();
    const bool bEnableDof = ShowcaseBlend > 0.05f || bPhotoDof;
    ApplyCameraDofSettings(Camera, bEnableDof, bPhotoDof, ShowcaseFocusDistance, ShowcaseBlend, GetCurrentScaleRatio());
}

void ANurserySwimmer::EvaluateCameraWaterDomain(const FVector& CameraEyeLoc, float DeltaSeconds)
{
    LastCameraEyeLocation = CameraEyeLoc;
    const UWorld* World = GetWorld();
    const double TimeSec = World ? World->GetTimeSeconds() : 0.0;
    const double WaveZ = NurseryOcean::SampleWaterSurfaceZ(CameraEyeLoc.X, CameraEyeLoc.Y, TimeSec);
    const ANurseryPreviewMode* Mode = World ? Cast<ANurseryPreviewMode>(World->GetAuthGameMode()) : nullptr;
    const bool bInPhotoStudio = Mode && Mode->IsPhotoModeActive();

    // Phase 3 (#166): Free CameraEyeZ Dual-Domain Switch with +-6cm Hysteresis deadband (zero flicker on wave chop!)
    const bool bWasAbove = bCameraAboveWater;
    constexpr double HysteresisCm = 6.0;
    if (!bCameraAboveWater && CameraEyeLoc.Z > WaveZ + HysteresisCm)
    {
        bCameraAboveWater = true;
    }
    else if (bCameraAboveWater && CameraEyeLoc.Z < WaveZ - HysteresisCm)
    {
        bCameraAboveWater = false;
    }

    // Keep Studio Photo Mode crisp above the surface; trigger Wet Lens droplets during live ocean breaches!
    const bool bAllowWetLens = !bInPhotoStudio && ShowcaseBlend < 0.15f && (!Mode || !Mode->IsReducedMotionEnabled());
    if (!bWasAbove && bCameraAboveWater && bAllowWetLens)
    {
        // Trigger 0.68s Wet Lens Droplet Refraction burst on breaking surface!
        WetLensAlpha = 1.0f;
    }

    const float Dt = FMath::Clamp(DeltaSeconds, 0.f, 0.12f);
    if (Dt > 0.f)
    {
        // Instant-Smooth 0.08s atmosphere/shader transition (1.0 / 0.08 = 12.5)
        CameraAboveWaterAlpha = FMath::FInterpConstantTo(CameraAboveWaterAlpha, bCameraAboveWater ? 1.f : 0.f, Dt, 12.5f);
        if (!bAllowWetLens)
        {
            WetLensAlpha = 0.f;
        }
        else if (WetLensAlpha > 0.f)
        {
            WetLensAlpha = FMath::Max(0.f, WetLensAlpha - Dt / 0.68f);
        }
    }
    else if (!bAllowWetLens)
    {
        WetLensAlpha = 0.f;
    }
}

void ANurserySwimmer::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime, OutResult);
    UWorld* World = GetWorld();
    ANurseryPreviewMode* Mode = World ? Cast<ANurseryPreviewMode>(World->GetAuthGameMode()) : nullptr;
    const bool bPhotoMode = Mode && Mode->IsPhotoModeActive();
    const float ScaleRatio = FMath::Max(1.0f, GetCurrentScaleRatio());
    const float CameraDt = (DeltaTime > UE_SMALL_NUMBER)
        ? DeltaTime
        : (bPhotoMode ? static_cast<float>(FMath::Clamp(FApp::GetDeltaTime(), 0.001, 0.05)) : 0.f);

    if (ShowcaseBlend <= UE_KINDA_SMALL_NUMBER && !bPhotoMode)
    {
        const FVector Focus = GetActorLocation();
        const bool bOvergrowth = IsOvergrowthActive();
        const float BodyLengthCm = IsMoray() ? 150.f
            : NurseryRules::GetProfile(IsClownfish() ? ENurserySpecies::Clownfish : ENurserySpecies::CoralHind).BodyLengthCm;

        // Stage 5+ Leviathan Overgrowth camera scaling: smooth zoom-out, dorsal framing & zero near-clip into giant mesh!
        if (Boom)
        {
            const float KaijuAlpha = bOvergrowth ? FMath::Clamp((ScaleRatio - 1.85f) / 10.0f, 0.f, 1.f) : 0.f;
            const float OffsetScale = bOvergrowth
                ? FMath::Lerp(1.0f, FMath::Clamp(ScaleRatio * 0.72f, 1.0f, 9.5f), FMath::SmoothStep(0.f, 0.35f, KaijuAlpha))
                : 1.0f;
            const FVector TargetSocket(0.0, 44.0 * OffsetScale, 38.0 * OffsetScale);
            if (DeltaTime > UE_SMALL_NUMBER)
            {
                Boom->SocketOffset = FMath::VInterpTo(Boom->SocketOffset, TargetSocket, DeltaTime, 6.0f);
            }
            else
            {
                Boom->SocketOffset = TargetSocket;
            }

            if (bOvergrowth)
            {
                const float AirArmBonus = IsAirborne() ? (52.f * FMath::Clamp(ScaleRatio * 0.65f, 1.f, 5.f)) : 0.f;
                const float MinKaijuArm = BodyLengthCm * ScaleRatio * (IsMoray() ? 1.55f : 1.75f) + AirArmBonus;
                if (Boom->TargetArmLength < MinKaijuArm)
                {
                    Boom->TargetArmLength = (DeltaTime > UE_SMALL_NUMBER)
                        ? FMath::FInterpTo(Boom->TargetArmLength, MinKaijuArm, DeltaTime, 6.5f)
                        : MinKaijuArm;
                }
            }
        }

        if (bOvergrowth)
        {
            const double MinClearDist = static_cast<double>(BodyLengthCm) * static_cast<double>(ScaleRatio)
                * (IsMoray() ? 1.18 : 1.28);
            const FVector CamOffset = OutResult.Location - Focus;
            const double CamDist = CamOffset.Size();
            if (CamDist < MinClearDist)
            {
                const FVector CamDir = CamOffset.GetSafeNormal(UE_SMALL_NUMBER, -GetActorForwardVector());
                OutResult.Location = Focus + CamDir * MinClearDist;
            }

            const float KaijuFovAlpha = FMath::Clamp((ScaleRatio - 1.85f) / 10.0f, 0.f, 1.f);
            OutResult.FOV = FMath::Lerp(OutResult.FOV, 86.f, KaijuFovAlpha * 0.85f);
        }

        if (ImpactShakeTime > 0.f)
        {
            const float NowTime = World ? static_cast<float>(World->GetTimeSeconds()) : 0.f;
            const float Amp = FMath::Clamp(ImpactShakeTime / 0.24f, 0.f, 1.f);
            OutResult.Rotation.Pitch += FMath::Sin(NowTime * 88.f) * 1.45f * Amp;
            OutResult.Rotation.Yaw += FMath::Cos(NowTime * 102.f) * 1.25f * Amp;
            OutResult.Rotation.Roll += FMath::Sin(NowTime * 116.f) * 1.65f * Amp;
        }
        EvaluateCameraWaterDomain(OutResult.Location, CameraDt);
        return;
    }

    // While paused in Studio Photo Mode, allow mouse-wheel dolly zoom even though axis delegates pause with the world.
    if (bPhotoMode && World && World->IsPaused())
    {
        if (const APlayerController* PC = Cast<APlayerController>(GetController()))
        {
            const float WheelDelta = PC->GetInputAnalogKeyState(EKeys::MouseWheelAxis);
            if (!FMath::IsNearlyZero(WheelDelta))
            {
                AddHubZoomInput(WheelDelta);
            }
        }
    }

    const ENurseryHubView HubView = Mode ? Mode->GetHubView() : ENurseryHubView::Home;
    const bool bLoadoutView = HubView == ENurseryHubView::Loadout || bPhotoMode;
    const float EffectiveBlend = bPhotoMode ? 1.f : ShowcaseBlend;

    const double NowSec = World ? World->GetTimeSeconds() : 0.0;
    // Use ActorLocation so Skeletal Coral Hind (which hides static Fish mesh) stays dead-center in the Hub/Photo spotlight!
    const FVector Focus = GetActorLocation();
    const float BodyLength = IsMoray() ? (bPhotoMode ? 132.f : 116.f)
        : NurseryRules::GetProfile(IsClownfish() ? ENurserySpecies::Clownfish : ENurserySpecies::CoralHind).BodyLengthCm;

    const FVector FollowOffset = OutResult.Location - Focus;
    const FVector ToFollowView = FollowOffset.GetSafeNormal(UE_SMALL_NUMBER, -GetActorForwardVector());
    const double Blend = FMath::SmoothStep(0.f, 1.f, EffectiveBlend);

    FVector ViewDirection = FVector::ForwardVector;
    if (bPhotoMode)
    {
        // Studio Photo Mode: true world-up 360-deg yaw & +-68-deg pitch spherical orbit (zero gimbal twist underwater or mid-breach!)
        const double ActorYawDeg = static_cast<double>(GetActorRotation().Yaw);
        const double AzimuthRad = FMath::DegreesToRadians(ActorYawDeg - 143.4 + static_cast<double>(HubYawOffset));
        const double BasePitchDeg = IsAirborne() ? 10.0 : 12.5;
        const double ElevationDeg = FMath::Clamp(BasePitchDeg + static_cast<double>(HubPitchOffset), -78.0, 78.0);
        const double ElevationRad = FMath::DegreesToRadians(ElevationDeg);
        const double CosEl = FMath::Cos(ElevationRad);
        ViewDirection = FVector(
            CosEl * FMath::Cos(AzimuthRad),
            CosEl * FMath::Sin(AzimuthRad),
            FMath::Sin(ElevationRad)).GetSafeNormal();
    }
    else
    {
        // Base hero 3/4 portrait vector + interactive user 360-degree turntable yaw/pitch orbit!
        const FVector BaseLocalView = FVector(
            0.64 + 0.05 * FMath::Sin(NowSec * .39),
            -0.78,
            -0.14 + 0.025 * FMath::Sin(NowSec * .51)).GetSafeNormal();
        const FRotator UserOrbit(HubPitchOffset, HubYawOffset, 0.f);
        const FVector OrbitedLocal = UserOrbit.RotateVector(BaseLocalView).GetSafeNormal();
        const FVector ToTitleView = GetActorRotation().RotateVector(OrbitedLocal).GetSafeNormal();

        // Orbit the fish when handing off to the follow view, keeping the camera outside the model.
        const FQuat Orbit = FQuat::FindBetweenNormals(ToFollowView, ToTitleView);
        ViewDirection = FQuat::Slerp(FQuat::Identity, Orbit, Blend).RotateVector(ToFollowView);
    }

    // Dynamic zoom framing: golden-ratio hero portrait on Sanctuary Home, scale-aware studio framing for Stage 1..5+ Kaiju in Photo Mode!
    const double BaseRadiusMult = bPhotoMode
        ? (IsMoray() ? 2.40 : 2.95)
        : (bLoadoutView
            ? (IsMoray() ? 2.55 : 3.25)
            : (IsMoray() ? 2.36 : 2.74));
    const double PhotoScaleMult = bPhotoMode ? static_cast<double>(ScaleRatio) : 1.0;
    const double TargetRadius = static_cast<double>(BodyLength) * BaseRadiusMult * PhotoScaleMult * static_cast<double>(HubZoomMult);
    const double Radius = bPhotoMode ? TargetRadius : FMath::Lerp(FMath::Max(100.0, FollowOffset.Size()), TargetRadius, Blend);

    FVector Location = Focus + ViewDirection * Radius;
    if (World)
    {
        const FCollisionQueryParams Query(SCENE_QUERY_STAT(NurseryShowcaseCamera), false, this);
        const FCollisionObjectQueryParams ReefObjects(ECC_WorldStatic);
        const float ProbeRadius = bPhotoMode ? FMath::Clamp(12.f * FMath::Sqrt(ScaleRatio), 12.f, 36.f) : 10.f;
        FHitResult Hit;
        if (World->SweepSingleByObjectType(Hit, Focus, Location, FQuat::Identity, ReefObjects,
            FCollisionShape::MakeSphere(ProbeRadius), Query) && !Hit.bStartPenetrating)
        {
            if (bPhotoMode)
            {
                const double MinFishClearance = FMath::Max(
                    static_cast<double>(GetCapsuleRadius()) + 24.0,
                    static_cast<double>(BodyLength) * static_cast<double>(ScaleRatio) * 0.58);
                if (Hit.Distance < MinFishClearance)
                {
                    const FVector ElevatedDir = (ViewDirection + FVector(0.0, 0.0, 0.72)).GetSafeNormal();
                    const FVector ElevatedLoc = Focus + ElevatedDir * Radius;
                    FHitResult ElevatedHit;
                    if (!World->SweepSingleByObjectType(ElevatedHit, Focus, ElevatedLoc, FQuat::Identity, ReefObjects,
                        FCollisionShape::MakeSphere(ProbeRadius), Query) || ElevatedHit.bStartPenetrating)
                    {
                        Location = ElevatedLoc;
                    }
                    else
                    {
                        Location = (ElevatedHit.Distance > Hit.Distance) ? ElevatedHit.Location : Hit.Location;
                    }
                }
                else
                {
                    Location = Hit.Location;
                }
            }
            else
            {
                Location = Hit.Location;
            }
        }
    }

    ShowcaseFocusDistance = static_cast<float>(FVector::Dist(Location, Focus));

    // Framing balance:
    // - Home (Sanctuary): shift camera target slightly left so fish sits in the golden-ratio center-right ocean clear of the menu & title card!
    // - Loadout / Photo Mode: center fish squarely so ZERO panels overlap nose or tail!
    const FVector ViewRight = FVector::CrossProduct(FVector::UpVector, Focus - Location).GetSafeNormal();
    const double RightShift = bLoadoutView ? 0.0 : -0.30;
    const FVector FramingTarget = bPhotoMode
        ? Focus
        : (Focus + ViewRight * (BodyLength * RightShift * Blend) + FVector(0.0, 0.0, bLoadoutView ? -2.0 : 6.0));
    const FQuat LookAt = (FramingTarget - Location).GetSafeNormal(UE_SMALL_NUMBER, -ViewDirection).Rotation().Quaternion();
    const double LookAtWeight = FMath::SmoothStep(0.0, 0.45, Blend);
    OutResult.Location = Location;
    OutResult.Rotation = bPhotoMode
        ? LookAt.Rotator()
        : FQuat::Slerp(OutResult.Rotation.Quaternion(), LookAt, LookAtWeight).Rotator();

    const float PhotoTargetFov = Mode ? FMath::Clamp(Mode->GetPhotoFov(), 32.f, 92.f) : 56.f;
    OutResult.FOV = bPhotoMode
        ? PhotoTargetFov
        : FMath::Lerp(OutResult.FOV, bLoadoutView ? 45.f : 43.f, static_cast<float>(Blend));

    const bool bPrevAbove = bCameraAboveWater;
    const float PrevAboveAlpha = CameraAboveWaterAlpha;
    const double PrevEyeZ = LastCameraEyeLocation.Z;

    EvaluateCameraWaterDomain(OutResult.Location, CameraDt);

    if (bPhotoMode)
    {
        const bool bPhotoDof = Mode && Mode->IsPhotoDofEnabled();
        ApplyCameraDofSettings(Camera, bPhotoDof, bPhotoDof, ShowcaseFocusDistance, 0.f, ScaleRatio);
        UpdateUnderwaterGrade();
        if (Camera && Camera->PostProcessBlendWeight > 0.f)
        {
            OutResult.PostProcessBlendWeight = Camera->PostProcessBlendWeight;
            OutResult.PostProcessSettings = Camera->PostProcessSettings;
        }

        // Update world underwater/above-water atmosphere live while paused when orbiting across the surface or depth!
        const bool bDomainChanged = (bCameraAboveWater != bPrevAbove)
            || !FMath::IsNearlyEqual(CameraAboveWaterAlpha, PrevAboveAlpha, 0.001f)
            || FMath::Abs(OutResult.Location.Z - PrevEyeZ) > 2.0;
        if (bDomainChanged && Mode && World)
        {
            const APlayerController* FirstPC = World->GetFirstPlayerController();
            if (FirstPC && FirstPC->GetPawn() == this)
            {
                Mode->SetPhotoFov(Mode->GetPhotoFov());
            }
            else if (UMaterialParameterCollection* EnvMpcAsset = LoadObject<UMaterialParameterCollection>(nullptr, StudioEnvMpcPath))
            {
                const double WaveZ = NurseryOcean::SampleWaterSurfaceZ(
                    OutResult.Location.X, OutResult.Location.Y, World->GetTimeSeconds());
                const float EyeDepthM = FMath::Max(0.f, static_cast<float>((WaveZ - OutResult.Location.Z) * 0.01));
                UKismetMaterialLibrary::SetScalarParameterValue(World, EnvMpcAsset, FName("CameraAboveWater"), CameraAboveWaterAlpha);
                UKismetMaterialLibrary::SetScalarParameterValue(World, EnvMpcAsset, FName("WetLensAlpha"), WetLensAlpha);
                UKismetMaterialLibrary::SetScalarParameterValue(World, EnvMpcAsset, FName("DepthMeters"), EyeDepthM);
            }
        }
    }
}

void ANurserySwimmer::UpdateUnderwaterGrade()
{
    if (!Camera)
    {
        return;
    }
    const ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    const bool bPhotoMode = Mode && Mode->IsPhotoModeActive();
    const float SampleZ = bPhotoMode
        ? static_cast<float>(LastCameraEyeLocation.Z)
        : static_cast<float>(GetActorLocation().Z);
    const float Depth = FMath::SmoothStep(0.f, 1.f, FMath::GetRangePct(-160.f, -1250.f, SampleZ));
    const float FrenzyBoost = IsFrenzyActive() ? FMath::Clamp(FrenzyTimeRemaining / 1.5f, 0.f, 1.f) : 0.f;
    const float NightF = Mode ? Mode->GetNightFactor() : 0.f;
    const float DuskF = Mode ? Mode->GetDuskFactor() : 0.f;
    const ENurseryMap ActiveMap = Mode ? Mode->GetActiveMap() : ENurseryMap::AndamanLagoon;
    const bool bWreckMap = ActiveMap == ENurseryMap::SunkenShipwreck;
    const bool bMangroveMap = ActiveMap == ENurseryMap::MangroveNursery;
    const float Above = CameraAboveWaterAlpha;
    const float KaijuClarity = IsOvergrowthActive()
        ? FMath::Clamp((GetCurrentScaleRatio() - 1.85f) / 10.0f, 0.f, 1.f)
        : 0.f;

    FPostProcessSettings& Grade = Camera->PostProcessSettings;
    const float SoftTitle = ShowcaseBlend;
    const FVector4 UnderContrast(
        1.12 - 0.14 * SoftTitle + 0.08 * FrenzyBoost + 0.06 * NightF + (bWreckMap ? 0.06 : 0.0) + 0.03 * KaijuClarity,
        1.12 - 0.14 * SoftTitle + 0.05 * FrenzyBoost + 0.05 * NightF + (bWreckMap ? 0.05 : 0.0) + 0.03 * KaijuClarity,
        1.12 - 0.14 * SoftTitle + 0.06 * NightF + (bWreckMap ? 0.05 : 0.0) + 0.03 * KaijuClarity, 1.0);
    const FVector4 AirContrast(1.06 + 0.05 * DuskF, 1.05 + 0.03 * DuskF, 1.05 + 0.04 * NightF, 1.0);
    Grade.ColorContrast = FMath::Lerp(UnderContrast, AirContrast, Above);

    FVector4 DayGain = FMath::Lerp(FVector4(1.02, 1.0, .99, 1.), FVector4(.81, .94, 1.07, 1.), Depth);
    if (bWreckMap)
        DayGain = FVector4(0.82, 0.96, 0.94, 1.0);
    else if (bMangroveMap)
        DayGain = FMath::Lerp(FVector4(0.98, 1.06, 0.88, 1.0), FVector4(0.88, 1.06, 1.15, 1.0), SoftTitle * 0.86f);
    const FVector4 DuskGain(1.08, 0.94, 0.88, 1.0);
    const FVector4 NightGain(0.76, 0.94, 1.14, 1.0);
    const FVector4 TimeGain = FMath::Lerp(FMath::Lerp(DayGain, DuskGain, DuskF * 0.55f), NightGain, NightF);
    const FVector4 UnderGain = TimeGain + FVector4(0.14 * FrenzyBoost - 0.04 * SoftTitle, 0.06 * FrenzyBoost + 0.04 * SoftTitle, -0.05 * FrenzyBoost + 0.10 * SoftTitle, 0.0);
    const FVector4 AirGain = FMath::Lerp(FMath::Lerp(FVector4(1.04, 1.02, 0.98, 1.0), FVector4(1.14, 0.93, 0.80, 1.0), DuskF), FVector4(0.76, 0.88, 1.12, 1.0), NightF);
    Grade.ColorGain = FMath::Lerp(UnderGain, AirGain, Above);

    const FVector4 PlayShadows = FMath::Lerp(FMath::Lerp(FVector4(.77, .89, 1.02, 1.), FVector4(.58, .74, 1.03, 1.), Depth), FVector4(.42, .64, .98, 1.), NightF);
    const FVector4 FantasyTitleShadows(0.84, 1.04, 1.16, 1.0);
    const FVector4 UnderShadows = FMath::Lerp(PlayShadows, FantasyTitleShadows, SoftTitle * 0.72f);
    const FVector4 AirShadows = FMath::Lerp(FVector4(0.92, 0.96, 1.02, 1.0), FVector4(0.68, 0.78, 0.98, 1.0), NightF);
    Grade.ColorGainShadows = FMath::Lerp(UnderShadows, AirShadows, Above);

    const FVector4 UnderHighlights = FMath::Lerp(FVector4(1.08, 1.025, .93, 1.), FVector4(.93, .99, 1.065, 1.), Depth)
        + FVector4(0.12 * FrenzyBoost + 0.08 * DuskF + 0.05 * SoftTitle, 0.05 * FrenzyBoost + (bMangroveMap ? 0.04 : 0.0) + 0.04 * SoftTitle, -0.04 * FrenzyBoost + 0.06 * NightF + 0.02 * SoftTitle, 0.0);
    const FVector4 AirHighlights = FMath::Lerp(FVector4(1.06, 1.03, 0.97, 1.0), FVector4(1.18, 0.88, 0.68, 1.0), DuskF);
    Grade.ColorGainHighlights = FMath::Lerp(UnderHighlights, AirHighlights, Above);

    const bool bDeadFade = Mode && Mode->IsPlayerDead();
    const float DeathFade = bDeadFade ? FMath::Clamp(Mode->GetDeathElapsedSeconds() / 0.55f, 0.f, 1.f) : 0.f;
    const float UnderVignette = FMath::Max(0.08f, FMath::Lerp(.21f, .35f, Depth) - .11f * SoftTitle - .06f * KaijuClarity + .10f * FrenzyBoost + .08f * NightF + (bWreckMap ? .10f : 0.f) + 0.28f * DeathFade);
    Grade.VignetteIntensity = FMath::Lerp(UnderVignette, 0.12f + 0.24f * DeathFade, Above);
    const float UnderBloom = FMath::Lerp(.32f, .42f, Depth) + .28f * SoftTitle + .22f * FrenzyBoost + .34f * NightF + (bWreckMap ? .18f : 0.f);
    Grade.BloomIntensity = FMath::Lerp(UnderBloom, 0.36f + 0.24f * DuskF, Above);
    const float UnderExposure = FMath::Lerp(-.42f, -.25f, Depth) + .24f * SoftTitle + .12f * KaijuClarity - .10f * NightF - (bWreckMap ? .12f : 0.f) - 0.35f * DeathFade;
    Grade.AutoExposureBias = FMath::Lerp(UnderExposure, -0.18f - 0.18f * NightF - 0.30f * DeathFade, Above);

    // #151 Accessibility: Real-time Colorblind Daltonization Camera Grading!
    const EColorblindMode CbMode = Mode ? Mode->GetColorblindMode() : EColorblindMode::Off;
    Grade.bOverride_ColorSaturation = (CbMode != EColorblindMode::Off) || bDeadFade;
    if (bDeadFade && CbMode == EColorblindMode::Off)
    {
        const float Sat = FMath::Lerp(1.0f, 0.42f, DeathFade);
        Grade.ColorSaturation = FVector4(Sat, Sat * 0.88f, Sat * 0.92f, 1.0);
    }
    if (CbMode == EColorblindMode::Protanopia)
    {
        Grade.ColorGain *= FVector4(0.92, 1.05, 1.14, 1.0);
        Grade.ColorSaturation = FVector4(0.88, 1.08, 1.18, 1.0);
    }
    else if (CbMode == EColorblindMode::Deuteranopia)
    {
        Grade.ColorGain *= FVector4(1.08, 0.92, 1.14, 1.0);
        Grade.ColorSaturation = FVector4(1.12, 0.88, 1.18, 1.0);
    }
    else if (CbMode == EColorblindMode::Tritanopia)
    {
        Grade.ColorGain *= FVector4(1.12, 1.06, 0.86, 1.0);
        Grade.ColorSaturation = FVector4(1.16, 1.10, 0.82, 1.0);
    }
}
