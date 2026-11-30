#include "NurseryPreviewMode.h"
#include "NurseryAudio.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"

namespace
{
    constexpr double WindupRange = 235.0;
    constexpr double ContactRange = 135.0;
    constexpr double ScentRange = 880.0;
    constexpr double DenLeash = 620.0;
    constexpr float WindupSeconds = 0.40f;
    constexpr float StrikeSeconds = 0.32f;
}

bool ANurseryPreviewMode::AdvancePredatorHunt(FReefFish& Predator, float DeltaSeconds,
    ANurserySwimmer* Player, double DetectionRange, FVector& Target, float& Speed)
{
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Predator.Species);
    const FVector Position = Predator.Actor->GetActorLocation();
    Predator.AttackCooldown = FMath::Max(0.f, Predator.AttackCooldown - DeltaSeconds);
    Predator.PursuitMemory = FMath::Max(0.f, Predator.PursuitMemory - DeltaSeconds);

    const FVector PlayerPos = Player ? Player->GetActorLocation() : Position;
    const double DistanceSq = FVector::DistSquared(Position, PlayerPos);
    const bool bSheltered = Player && Player->IsClownfish() && IsPlayerInShelter(PlayerPos);
    const bool bVisible = Player && !bSheltered && DistanceSq <= FMath::Square(DetectionRange)
        && !BlocksSight(Position, PlayerPos);
    const float PlayerLength = Player
        ? NurseryRules::GetProfile(Player->IsClownfish() ? ENurserySpecies::Clownfish : ENurserySpecies::CoralHind).BodyLengthCm
            * Player->GetCurrentScale() / NurseryRules::StageScale(1, Player->GetPlayerSpecies())
        : 0.f;
    const bool bDefending = Predator.bDenGuard || Predator.bContesting;
    const bool bCanHunt = Player && PlayerLength < Profile.BodyLengthCm * (bDefending ? 1.08f : 0.90f);

    if (Predator.StrikeTime > 0.f)
    {
        const FVector ToPlayer = (PlayerPos - Position).GetSafeNormal();
        Predator.StrikeTime = FMath::Max(0.f, Predator.StrikeTime - DeltaSeconds);
        Target = Position + Predator.StrikeDirection * 800.0;
        Speed = Profile.ChaseSpeedCm * 1.65f;
        if (bVisible && bCanHunt && DistanceSq <= FMath::Square(ContactRange)
            && FVector::DotProduct(Predator.StrikeDirection, ToPlayer) >= 0.62)
        {
            Predator.StrikeTime = 0.f;
            SpawnBloodPlume(PlayerPos);
            Player->ApplyPredatorDamage(Profile.DamageToPlayer);
        }
        return true;
    }

    if (bVisible && PlayerLength > Profile.BodyLengthCm * 1.10f)
    {
        Predator.StrikeWindup = 0.f;
        Predator.PursuitMemory = 0.f;
        Target = Position + (Position - PlayerPos).GetSafeNormal() * 550.0;
        Speed = Profile.FleeSpeedCm;
        return true;
    }

    if (bVisible && bCanHunt)
    {
        Predator.LastSeenPlayerPosition = PlayerPos;
        Predator.PursuitMemory = 0.85f;
        Target = PlayerPos;
        Speed = Profile.ChaseSpeedCm * 0.66f;
        if (Predator.StrikeWindup > 0.f)
        {
            Predator.StrikeWindup = FMath::Max(0.f, Predator.StrikeWindup - DeltaSeconds);
            Speed = Profile.SwimSpeedCm * 0.25f;
            if (Predator.StrikeWindup <= 0.f)
            {
                Predator.StrikeTime = StrikeSeconds;
                Predator.AttackCooldown = 1.6f;
            }
        }
        else if (Predator.AttackCooldown <= 0.f && DistanceSq <= FMath::Square(WindupRange))
        {
            Predator.StrikeWindup = WindupSeconds;
            Predator.StrikeDirection = (PlayerPos - Position).GetSafeNormal();
            Speed = Profile.SwimSpeedCm * 0.25f;
            NurseryAudio::PlayRivalCue(GetWorld());
        }
        else if (Predator.AttackCooldown > 0.f && DistanceSq < FMath::Square(ContactRange))
        {
            Target = Position - (PlayerPos - Position).GetSafeNormal() * 500.0;
            Speed = Profile.SwimSpeedCm;
        }
        return true;
    }

    Predator.StrikeWindup = 0.f;
    if (bSheltered || !bCanHunt)
        Predator.PursuitMemory = 0.f;

    if (Predator.PursuitMemory > 0.f
        && FVector::DistSquared(Position, Predator.LastSeenPlayerPosition) > FMath::Square(70.0))
    {
        Target = Predator.LastSeenPlayerPosition;
        Speed = Profile.ChaseSpeedCm * 0.66f;
        return true;
    }
    return false;
}

void ANurseryPreviewMode::AdvanceDenGuard(FReefFish& Guard, float DeltaSeconds, ANurserySwimmer* Player)
{
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Guard.Species);
    AStaticMeshActor* Actor = Guard.Actor.Get();
    const FVector Position = Actor->GetActorLocation();
    const double Time = GetWorld()->GetTimeSeconds();
    FVector Target = DenLocation + FVector(
        180.0 * FMath::Sin(Time * 0.35 + Guard.Phase),
        160.0 * FMath::Cos(Time * 0.30 + Guard.Phase),
        30.0 * FMath::Sin(Time * 0.5));
    float Speed = Profile.SwimSpeedCm;

    if (Guard.bGuardRetreated)
    {
        Guard.StrikeWindup = 0.f;
        Guard.StrikeTime = 0.f;
        Target = FVector(3100.0, 900.0, -520.0);
        Speed = Profile.FleeSpeedCm;
    }
    else
    {
        const bool bPlayerInTerritory = Player
            && FVector::DistSquared(Player->GetActorLocation(), DenLocation) < FMath::Square(DenLeash);
        const bool bHunting = AdvancePredatorHunt(Guard, DeltaSeconds, bPlayerInTerritory ? Player : nullptr,
            DenLeash, Target, Speed);
        if (!bHunting && BloodScentTime > 0.f
            && FVector::DistSquared(DenLocation, BloodScentOrigin) < FMath::Square(DenLeash)
            && FVector::DistSquared(Position, BloodScentOrigin) > FMath::Square(80.0))
        {
            Target = BloodScentOrigin;
            Speed = Profile.ChaseSpeedCm * 0.66f;
        }
    }

    Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("JawOpen"),
        Guard.StrikeTime > 0.f ? 1.f : (Guard.StrikeWindup > 0.f ? 0.42f : 0.f));
    MoveReefFish(Guard, (Target - Position).GetSafeNormal(), Speed,
        DeltaSeconds, 4.f, 20.f, 75.0, -95.0, 5.f);
}

void ANurseryPreviewMode::AdvanceScavenger(FReefFish& Rival, float DeltaSeconds, ANurserySwimmer* Player)
{
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Rival.Species);
    AStaticMeshActor* Actor = Rival.Actor.Get();
    const FVector Position = Actor->GetActorLocation();
    const double Time = GetWorld()->GetTimeSeconds();
    FVector Target = Rival.Home + FVector(
        260.0 * FMath::Sin(Time * 0.25), 240.0 * FMath::Cos(Time * 0.21), 40.0 * FMath::Sin(Time * 0.4));
    float Speed = Profile.SwimSpeedCm;

    const bool bHunting = AdvancePredatorHunt(Rival, DeltaSeconds, Player, Rival.bContesting ? 750.0 : 680.0, Target, Speed);
    const bool bSmellsBlood = BloodScentTime > 0.f
        && FVector::DistSquared(Position, BloodScentOrigin) <= FMath::Square(ScentRange);
    if (!bHunting && (bSmellsBlood || Rival.bContesting))
    {
        int32 CarcassIndex = INDEX_NONE;
        double BestDistanceSq = FMath::Square(ScentRange);
        for (int32 Index = 0; Index < ReefFish.Num(); ++Index)
        {
            const FReefFish& Fish = ReefFish[Index];
            if (!Fish.bDead || Fish.bRemoved || Fish.bHeldByPlayer || !Fish.Actor.IsValid()
                || Fish.Portions <= 0 || (Index == FirstCatchIndex && !Rival.bContesting))
            {
                continue;
            }

            const FVector CarcassPosition = Fish.Actor->GetActorLocation();
            const double CarcassDistanceSq = FVector::DistSquared(Position, CarcassPosition);
            if (Index == FirstCatchIndex || (bSmellsBlood && CarcassDistanceSq < BestDistanceSq
                && FVector::DistSquared(BloodScentOrigin, CarcassPosition) < FMath::Square(360.0)))
            {
                CarcassIndex = Index;
                BestDistanceSq = CarcassDistanceSq;
                if (Index == FirstCatchIndex)
                    break;
            }
        }

        if (CarcassIndex != INDEX_NONE)
        {
            FReefFish& Carcass = ReefFish[CarcassIndex];
            Target = Carcass.Actor->GetActorLocation();
            Speed = Profile.ChaseSpeedCm;
            if (Rival.AttackCooldown <= 0.f && BestDistanceSq < FMath::Square(140.0) && !BlocksSight(Position, Target))
            {
                Rival.AttackCooldown = 2.f;
                if (--Carcass.Portions <= 0)
                    RemoveFish(CarcassIndex);
            }
        }
        else if (bSmellsBlood && FVector::DistSquared(Position, BloodScentOrigin) > FMath::Square(80.0))
        {
            Target = BloodScentOrigin;
            Speed = Profile.ChaseSpeedCm * 0.66f;
        }
    }

    Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("JawOpen"),
        Rival.StrikeTime > 0.f ? 1.f : (Rival.StrikeWindup > 0.f ? 0.42f : 0.f));
    MoveReefFish(Rival, (Target - Position).GetSafeNormal(), Speed,
        DeltaSeconds, Speed > Profile.SwimSpeedCm ? 5.f : 3.5f, 20.f, 75.0, -95.0, 5.f);
}

bool ANurseryPreviewMode::RunPredatorSmokeTest(ANurserySwimmer* Player)
{
    FReefFish& Rival = ReefFish[ScavengerIndex];
    const FReefFish SavedRival = Rival;
    const FVector OpenWater(-3000.0, 3200.0, -300.0);
    const FVector Nearby = OpenWater + FVector(115.0, 0.0, 0.0);
    const auto RestartTrial = [&]()
    {
        Rival = SavedRival;
        Rival.AttackCooldown = 0.f;
        Rival.StrikeWindup = 0.f;
        Rival.StrikeTime = 0.f;
        Rival.PursuitMemory = 0.f;
        Rival.Recoil = FVector::ZeroVector;
        Rival.Heading = FVector::ForwardVector;
        Rival.Actor->SetActorLocation(OpenWater);
        BloodScentTime = 0.f;
        Player->ResetToStart(Nearby, EPlayerSpecies::CoralHind);
    };

    RestartTrial();
    AdvanceScavenger(Rival, .05f, Player);
    const bool bWindup = Rival.StrikeWindup > 0.f && Player->GetHealth() == Player->GetMaxHealth();
    for (int32 Step = 0; Step < 15; ++Step)
        AdvanceScavenger(Rival, .05f, Player);
    const float ExpectedDamage = NurseryRules::GetProfile(Rival.Species).DamageToPlayer;
    const bool bOneHit = FMath::IsNearlyEqual(Player->GetMaxHealth() - Player->GetHealth(), ExpectedDamage);

    RestartTrial();
    AdvanceScavenger(Rival, .05f, Player);
    Player->SetActorLocation(OpenWater + FVector(90.0, -350.0, 0.0));
    for (int32 Step = 0; Step < 15; ++Step)
        AdvanceScavenger(Rival, .05f, Player);
    const bool bDodge = Player->GetHealth() == Player->GetMaxHealth();

    RestartTrial();
    Player->PromoteToStage(4);
    for (int32 Step = 0; Step < 10; ++Step)
        AdvanceScavenger(Rival, .05f, Player);
    const bool bRetreat = Rival.Actor->GetActorLocation().X < OpenWater.X
        && Rival.StrikeWindup <= 0.f && Player->GetHealth() == Player->GetMaxHealth();

    RestartTrial();
    Rival.Heading = -FVector::ForwardVector;
    SpawnBloodPlume(OpenWater - FVector(500.0, 0.0, 0.0));
    for (int32 Step = 0; Step < 8; ++Step)
        AdvanceScavenger(Rival, .05f, nullptr);
    const bool bFollowsScent = Rival.Actor->GetActorLocation().X < OpenWater.X - 70.0;

    UE_LOG(LogTemp, Display, TEXT("NURSERY_PREDATOR_AI (windup=%d, oneHit=%d, dodge=%d, retreat=%d, scent=%d)"),
        bWindup, bOneHit, bDodge, bRetreat, bFollowsScent);
    return bWindup && bOneHit && bDodge && bRetreat && bFollowsScent;
}
