#include "NurserySwimmer.h"
#include "NurseryAudio.h"
#include "NurseryPreviewMode.h"

#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"

namespace
{
    constexpr float AmbushDuration = 0.45f;
    constexpr float AmbushStamina = 14.f;
    constexpr float DartDuration = 1.5f;
    constexpr float DartBurstDuration = 0.26f;
    constexpr float CoilDuration = 0.42f;
    constexpr float CoilStamina = 16.f;
}

float ANurserySwimmer::GetAbilityCooldownDuration() const
{
    if (IsClownfish()) return 5.f;
    if (IsMoray())     return 7.f;
    return 6.f;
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

bool ANurserySwimmer::ExecuteAbility()
{
    const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Mode || !Mode->IsPlaying() || IsAbilityActive() || AbilityCooldownRemaining > 0.f)
        return false;

    const bool bDart = IsClownfish();
    const bool bCoil = IsMoray();
    const float Cost = bDart ? 0.f : (bCoil ? CoilStamina : AmbushStamina);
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
    HubYawOffset = FRotator::NormalizeAxis(HubYawOffset + DeltaYawDeg);
    HubPitchOffset = FMath::Clamp(HubPitchOffset + DeltaPitchDeg, -26.f, 26.f);
}

void ANurserySwimmer::AddHubZoomInput(float DeltaWheel)
{
    HubZoomMult = FMath::Clamp(HubZoomMult - DeltaWheel * 0.09f, 0.68f, 1.45f);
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
    ImpactShakeTime = FMath::Max(ImpactShakeTime, FMath::Clamp(Strength * 0.24f, 0.08f, 0.36f));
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
    if (bShowcase)
    {
        ShowcaseLight->SetRelativeLocation(FVector(-18.0, -88.0, 87.0));
        // Per-species cinematic rim tinting (warm coral-aqua / sunlit tropical / emerald moray).
        const FLinearColor RimCol = IsMoray()
            ? FLinearColor(0.42f, 0.96f, 0.72f)
            : (IsClownfish() ? FLinearColor(0.76f, 0.92f, 1.00f) : FLinearColor(0.66f, 0.86f, 1.00f));
        ShowcaseLight->SetLightColor(RimCol);
        ShowcaseLight->SetIntensity(54.f + SpeciesFlareTime * 32.f);
    }

    // Cinematic BBC Blue Planet shallow Depth-of-Field Bokeh during Hub showcase (100% sharp during active diving!).
    if (Camera)
    {
        FPostProcessSettings& PP = Camera->PostProcessSettings;
        const bool bEnableDof = ShowcaseBlend > 0.05f;
        PP.bOverride_DepthOfFieldFstop = bEnableDof;
        PP.bOverride_DepthOfFieldFocalDistance = bEnableDof;
        PP.bOverride_DepthOfFieldSensorWidth = bEnableDof;
        if (bEnableDof)
        {
            PP.DepthOfFieldFocalDistance = FMath::Max(45.f, ShowcaseFocusDistance);
            PP.DepthOfFieldFstop = FMath::Lerp(14.f, 2.8f, ShowcaseBlend);
            PP.DepthOfFieldSensorWidth = 36.f;
        }
    }
}

void ANurserySwimmer::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
    Super::CalcCamera(DeltaTime, OutResult);
    if (ShowcaseBlend <= UE_KINDA_SMALL_NUMBER)
    {
        if (ImpactShakeTime > 0.f)
        {
            const float Time = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f;
            const float Amp = FMath::Clamp(ImpactShakeTime / 0.24f, 0.f, 1.f);
            OutResult.Rotation.Pitch += FMath::Sin(Time * 88.f) * 1.45f * Amp;
            OutResult.Rotation.Yaw += FMath::Cos(Time * 102.f) * 1.25f * Amp;
            OutResult.Rotation.Roll += FMath::Sin(Time * 116.f) * 1.65f * Amp;
        }
        return;
    }

    const ANurseryPreviewMode* Mode = GetWorld() ? Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode()) : nullptr;
    const ENurseryHubView HubView = Mode ? Mode->GetHubView() : ENurseryHubView::Home;
    const bool bLoadoutView = HubView == ENurseryHubView::Loadout;

    const double Time = GetWorld()->GetTimeSeconds();
    // Use ActorLocation so Skeletal Coral Hind (which hides static Fish mesh) stays dead-center in the Hub spotlight!
    const FVector Focus = GetActorLocation();
    const float BodyLength = IsMoray() ? 116.f
        : NurseryRules::GetProfile(IsClownfish() ? ENurserySpecies::Clownfish : ENurserySpecies::CoralHind).BodyLengthCm;

    // Base hero 3/4 portrait vector + interactive user 360-degree turntable yaw/pitch orbit!
    const FVector BaseLocalView = FVector(
        0.64 + 0.05 * FMath::Sin(Time * .39),
        -0.78,
        -0.14 + 0.025 * FMath::Sin(Time * .51)).GetSafeNormal();
    const FRotator UserOrbit(HubPitchOffset, HubYawOffset, 0.f);
    const FVector OrbitedLocal = UserOrbit.RotateVector(BaseLocalView).GetSafeNormal();
    const FVector ToTitleView = GetActorRotation().RotateVector(OrbitedLocal).GetSafeNormal();

    const FVector FollowOffset = OutResult.Location - Focus;
    const FVector ToFollowView = FollowOffset.GetSafeNormal(UE_SMALL_NUMBER, -GetActorForwardVector());
    const double Blend = FMath::SmoothStep(0.f, 1.f, ShowcaseBlend);

    // Orbit the fish when handing off to the follow view, keeping the camera outside the model.
    const FQuat Orbit = FQuat::FindBetweenNormals(ToFollowView, ToTitleView);
    const FVector ViewDirection = FQuat::Slerp(FQuat::Identity, Orbit, Blend).RotateVector(ToFollowView);

    // Dynamic zoom framing: closer dramatic hero portrait on Clean Sanctuary Home, spacious zero-clip center frame on Loadout!
    const double BaseRadiusMult = bLoadoutView
        ? (IsMoray() ? 2.55 : 3.25)
        : (IsMoray() ? 2.30 : 2.65);
    const double TargetRadius = BodyLength * BaseRadiusMult * static_cast<double>(HubZoomMult);
    const double Radius = FMath::Lerp(FMath::Max(100.0, FollowOffset.Size()), TargetRadius, Blend);

    FVector Location = Focus + ViewDirection * Radius;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(NurseryShowcaseCamera), false, this);
    const FCollisionObjectQueryParams ReefObjects(ECC_WorldStatic);
    FHitResult Hit;
    if (GetWorld()->SweepSingleByObjectType(Hit, Focus, Location, FQuat::Identity, ReefObjects,
        FCollisionShape::MakeSphere(10.f), Query) && !Hit.bStartPenetrating)
    {
        Location = Hit.Location;
    }

    ShowcaseFocusDistance = static_cast<float>(FVector::Dist(Location, Focus));

    // Framing balance:
    // - Home (Sanctuary): shift camera target slightly left so fish sits serenely in the wide open center-right ocean!
    // - Loadout (Aquarium Prep): center fish squarely (0.04 slight offset) so ZERO panels overlap nose or tail!
    const FVector ViewRight = FVector::CrossProduct(FVector::UpVector, Focus - Location).GetSafeNormal();
    const double RightShift = bLoadoutView ? 0.0 : -0.24;
    const FVector FramingTarget = Focus + ViewRight * (BodyLength * RightShift * Blend)
        + FVector(0.0, 0.0, bLoadoutView ? -2.0 : 4.0);
    const FQuat LookAt = (FramingTarget - Location).Rotation().Quaternion();
    const double LookAtWeight = FMath::SmoothStep(0.0, 0.45, Blend);
    OutResult.Location = Location;
    OutResult.Rotation = FQuat::Slerp(OutResult.Rotation.Quaternion(), LookAt, LookAtWeight).Rotator();
    OutResult.FOV = FMath::Lerp(OutResult.FOV, bLoadoutView ? 45.f : 43.f, static_cast<float>(Blend));
}

void ANurserySwimmer::UpdateUnderwaterGrade()
{
    const float Z = static_cast<float>(GetActorLocation().Z);
    const float Depth = FMath::SmoothStep(0.f, 1.f, FMath::GetRangePct(-160.f, -1250.f, Z));
    FPostProcessSettings& Grade = Camera->PostProcessSettings;
    Grade.ColorContrast = FVector4(1.12, 1.12, 1.12, 1.0);
    Grade.ColorGain = FMath::Lerp(FVector4(1.02, 1.0, .99, 1.), FVector4(.81, .94, 1.07, 1.), Depth);
    Grade.ColorGainShadows = FMath::Lerp(FVector4(.77, .89, 1.02, 1.), FVector4(.58, .74, 1.03, 1.), Depth);
    Grade.ColorGainHighlights = FMath::Lerp(FVector4(1.08, 1.025, .93, 1.), FVector4(.93, .99, 1.065, 1.), Depth);
    Grade.VignetteIntensity = FMath::Lerp(.21f, .35f, Depth) + .08f * ShowcaseBlend;
    Grade.BloomIntensity = FMath::Lerp(.32f, .42f, Depth);
    Grade.AutoExposureBias = FMath::Lerp(-.42f, -.25f, Depth);
}
