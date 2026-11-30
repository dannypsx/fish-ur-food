#include "NurserySwimmer.h"
#include "NurseryPreviewMode.h"

#include "Engine/World.h"

namespace
{
    constexpr float AmbushDuration = 0.45f;
    constexpr float AmbushStamina = 14.f;
    constexpr float DartDuration = 1.5f;
    constexpr float DartBurstDuration = 0.26f;
}

float ANurserySwimmer::GetAbilityCooldownDuration() const
{
    return IsClownfish() ? 5.f : 6.f;
}

FText ANurserySwimmer::GetAbilityDisplayName() const
{
    return IsClownfish() ? NSLOCTEXT("NurseryAbility", "ReefDart", "Reef Dart")
        : NSLOCTEXT("NurseryAbility", "AmbushLunge", "Ambush Lunge");
}

float ANurserySwimmer::GetSuctionTime() const
{
    return HasAmbushLunge() ? FMath::Max(SuctionTimer, AbilityTime) : SuctionTimer;
}

bool ANurserySwimmer::ExecuteAbility()
{
    const ANurseryPreviewMode* Mode = Cast<ANurseryPreviewMode>(GetWorld()->GetAuthGameMode());
    if (!Mode || !Mode->IsPlaying() || IsAbilityActive() || AbilityCooldownRemaining > 0.f)
        return false;

    const bool bDart = IsClownfish();
    if (!bDart && Stamina < AmbushStamina)
        return false;

    if (!bDart)
        Stamina -= AmbushStamina;

    const float Pitch = FMath::Clamp(FRotator::NormalizeAxis(GetAimDirection().Rotation().Pitch), -58.f, 58.f);
    AbilityDirection = FRotator(Pitch, GetActorRotation().Yaw, 0.f).Vector();
    AbilityTime = bDart ? DartDuration : AmbushDuration;
    AbilityCooldownRemaining = GetAbilityCooldownDuration();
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
    const float BurstCutoff = bDart ? DartDuration - DartBurstDuration : 0.f;
    const float BurstDuration = FMath::Max(0.f, Before - FMath::Max(AbilityTime, BurstCutoff));
    return AbilityDirection * BurstDuration * (bDart ? 1050.f : 740.f);
}
