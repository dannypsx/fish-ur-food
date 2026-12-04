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

    float PlayerLength(const ANurserySwimmer& Player)
    {
        const ENurserySpecies Species = Player.IsClownfish() ? ENurserySpecies::Clownfish
            : (Player.IsMoray() ? ENurserySpecies::Moray : ENurserySpecies::CoralHind);
        return NurseryRules::GetProfile(Species).BodyLengthCm
            * Player.GetCurrentScale() / NurseryRules::StageScale(1, Player.GetPlayerSpecies());
    }
}

bool ANurseryPreviewMode::AdvancePredatorHunt(FReefFish& Predator, float DeltaSeconds,
    ANurserySwimmer* Player, double DetectionRange, FVector& Target, float& Speed)
{
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Predator.Species);
    const FVector Position = Predator.Actor->GetActorLocation();
    Predator.AttackCooldown = FMath::Max(0.f, Predator.AttackCooldown - DeltaSeconds);
    Predator.PursuitMemory = FMath::Max(0.f, Predator.PursuitMemory - DeltaSeconds);

    if (Player && Player->HasReefDartEvasion())
    {
        Predator.StrikeWindup = 0.f;
        Predator.StrikeTime = 0.f;
        Predator.PursuitMemory = 0.f;
        return false;
    }

    const FVector PlayerPos = Player ? Player->GetActorLocation() : Position;
    const double DistanceSq = FVector::DistSquared(Position, PlayerPos);
    const bool bWhaleRefuge = Player && Player->IsInWhaleSlipstream();
    const bool bSheltered = bWhaleRefuge || (Player && Player->IsClownfish() && IsPlayerInShelter(PlayerPos));
    const bool bVisible = Player && !bSheltered && DistanceSq <= FMath::Square(DetectionRange)
        && !BlocksSight(Position, PlayerPos);
    const float Length = Player ? PlayerLength(*Player) : 0.f;
    const bool bDefending = Predator.bDenGuard || Predator.bContesting;
    const bool bCanHunt = Player && Length < Profile.BodyLengthCm * (bDefending ? 1.08f : 0.90f);

    bPlayerThreatened |= bVisible && bCanHunt;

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

    if (bVisible && Length > Profile.BodyLengthCm * 1.10f)
    {
        Predator.StrikeWindup = 0.f;
        Predator.PursuitMemory = 0.f;
        Target = Position + (Position - PlayerPos).GetSafeNormal() * 550.0;
        Speed = Profile.FleeSpeedCm;
        return true;
    }

    const bool bCruiser = Predator.Species == ENurserySpecies::ReefShark || Predator.Species == ENurserySpecies::Barracuda;

    if (bVisible && bCanHunt)
    {
        const float NightAggro = IsNightDiveActive() ? 1.12f : 1.0f;
        const float DiffSpeed = GetDifficultySpeedMult() * GetSurvivalDangerMult() * NightAggro;
        Predator.LastSeenPlayerPosition = PlayerPos;
        Predator.PursuitMemory = 0.85f;
        Target = PlayerPos;
        Speed = Profile.ChaseSpeedCm * (bCruiser ? 0.82f : 0.66f) * DiffSpeed;
        if (Predator.StrikeWindup > 0.f)
        {
            Predator.StrikeWindup = FMath::Max(0.f, Predator.StrikeWindup - DeltaSeconds);
            // Obligate cruisers (Sharks & Barracudas) NEVER stop dead in mid-water: they glide sleekly forward!
            Speed = bCruiser ? (Profile.SwimSpeedCm * 0.88f) : (Profile.SwimSpeedCm * 0.25f);
            if (Predator.StrikeWindup <= 0.f)
            {
                Predator.StrikeTime = StrikeSeconds;
                Predator.AttackCooldown = 1.85f;
            }
        }
        else if (Predator.AttackCooldown <= 0.f && DistanceSq <= FMath::Square(bCruiser ? 290.0 : WindupRange))
        {
            Predator.StrikeWindup = WindupSeconds;
            Predator.StrikeDirection = (PlayerPos - Position).GetSafeNormal();
            Speed = bCruiser ? (Profile.SwimSpeedCm * 0.88f) : (Profile.SwimSpeedCm * 0.25f);
            NurseryAudio::PlayRivalCue(GetWorld());
        }
        else if (Predator.AttackCooldown > 0.f && DistanceSq < FMath::Square(bCruiser ? 380.0 : ContactRange))
        {
            if (bCruiser)
            {
                // Real shark behavior: bank cleanly out in a wide predatory circling arc instead of backing up in place!
                const FVector Radial = (Position - PlayerPos).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
                const FVector Tangent = FVector::CrossProduct(FVector::UpVector, Radial).GetSafeNormal();
                Target = PlayerPos + (Radial * 440.0 + Tangent * 380.0);
                Speed = Profile.SwimSpeedCm * 1.15f;
            }
            else
            {
                Target = Position - (PlayerPos - Position).GetSafeNormal() * 500.0;
                Speed = Profile.SwimSpeedCm;
            }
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

void ANurseryPreviewMode::AdvanceOpenPredator(FReefFish& Hunter, float DeltaSeconds, ANurserySwimmer* Player)
{
    // Open-water Apex AI for Great Barracuda (fast burst hunter) & Blacktip Reef Shark (wide cruiser + blood frenzy).
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Hunter.Species);
    AStaticMeshActor* Actor = Hunter.Actor.Get();
    const FVector Position = Actor->GetActorLocation();
    const double Time = GetWorld()->GetTimeSeconds();
    const bool bShark = Hunter.Species == ENurserySpecies::ReefShark;
    const double PatrolR = bShark ? 880.0 : 580.0;
    const double OrbitRate = bShark ? 0.19 : 0.34;

    FVector Target = Hunter.Home + FVector(
        PatrolR * FMath::Cos(Time * OrbitRate + Hunter.Phase),
        PatrolR * 0.72 * FMath::Sin(Time * OrbitRate + Hunter.Phase),
        45.0 * FMath::Sin(Time * 0.45 + Hunter.Phase));
    float Speed = Profile.SwimSpeedCm;

    const double DetectRange = bShark ? 980.0 : 760.0;
    const bool bHunting = AdvancePredatorHunt(Hunter, DeltaSeconds, Player, DetectRange, Target, Speed);

    // Sharks & Barracudas surge straight toward fresh blood plumes from long range!
    const double FrenzyRange = bShark ? 1650.0 : 1050.0;
    if (!bHunting && BloodScentTime > 0.f
        && FVector::DistSquared(Position, BloodScentOrigin) <= FMath::Square(FrenzyRange)
        && FVector::DistSquared(Position, BloodScentOrigin) > FMath::Square(110.0))
    {
        Target = BloodScentOrigin;
        Speed = Profile.ChaseSpeedCm * 0.85f;
    }

    Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("JawOpen"),
        Hunter.StrikeTime > 0.f ? 1.f : (Hunter.StrikeWindup > 0.f ? 0.48f : 0.f));
    // Smooth natural wide turning arcs for sharks (never snapping 180 deg in place!)
    const float TurnRate = bShark ? 2.15f : 3.6f;
    MoveReefFish(Hunter, (Target - Position).GetSafeNormal(), FMath::Max(Speed, bShark ? 180.f : 160.f),
        DeltaSeconds, TurnRate, bShark ? 34.f : 18.f, bShark ? 120.0 : 80.0, -110.0, 4.5f,
        Hunter.StrikeTime > 0.f ? Player : nullptr);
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

void ANurseryPreviewMode::AdvanceMoray(FReefFish& Eel, float DeltaSeconds, ANurserySwimmer* Player)
{
    constexpr double AmbushRange = 320.0;
    constexpr double BiteRange = 112.0;
    constexpr float Telegraph = 0.46f;
    constexpr float Rush = 0.38f;
    constexpr float Recovery = 2.6f;

    AStaticMeshActor* Actor = Eel.Actor.Get();
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Eel.Species);
    const FVector Position = Actor->GetActorLocation();
    const FVector PlayerPos = Player ? Player->GetActorLocation() : Position;
    const bool bInTerritory = Player && FVector::DistSquared(Eel.Home, PlayerPos) <= FMath::Square(AmbushRange);
    const bool bApex = bInTerritory && Player->GetStage() >= 4;
    const bool bCanAmbush = bInTerritory && !bApex && PlayerLength(*Player) < Profile.BodyLengthCm
        && !Player->HasReefDartEvasion() && !(Player->IsClownfish() && IsPlayerInShelter(PlayerPos))
        && !BlocksSight(Position, PlayerPos);

    Eel.AttackCooldown = FMath::Max(0.f, Eel.AttackCooldown - DeltaSeconds);
    if (bApex)
    {
        Eel.StrikeWindup = 0.f;
        Eel.StrikeTime = 0.f;
        Eel.AttackCooldown = FMath::Max(Eel.AttackCooldown, .65f);
    }
    else if (Player && Player->HasReefDartEvasion())
    {
        // The dart drops the lock, even once the eel has left its crevice.
        if (Eel.StrikeWindup > 0.f || Eel.StrikeTime > 0.f)
            Eel.AttackCooldown = Recovery;
        Eel.StrikeWindup = 0.f;
        Eel.StrikeTime = 0.f;
    }

    FVector Target = Eel.Home;
    float Speed = Profile.SwimSpeedCm;
    bool bRushThisFrame = false;
    if (Eel.StrikeTime > 0.f)
    {
        bRushThisFrame = true;
        Eel.StrikeTime = FMath::Max(0.f, Eel.StrikeTime - DeltaSeconds);
        Target = Position + Eel.StrikeDirection * 800.0;
        Speed = Profile.ChaseSpeedCm * 1.60f;
    }
    else if (bCanAmbush && Eel.StrikeWindup > 0.f)
    {
        Eel.StrikeWindup = FMath::Max(0.f, Eel.StrikeWindup - DeltaSeconds);
        Target = PlayerPos;
        Speed = 0.f;
        if (Eel.StrikeWindup <= 0.f)
        {
            Eel.StrikeDirection = (PlayerPos - Position).GetSafeNormal();
            Eel.StrikeTime = Rush;
            Eel.AttackCooldown = Recovery;
        }
    }
    else if (bCanAmbush && Eel.AttackCooldown <= 0.f && FVector::DistSquared(Position, Eel.Home) < FMath::Square(85.0))
    {
        Eel.StrikeWindup = Telegraph;
        Target = PlayerPos;
        Speed = 0.f;
        NurseryAudio::PlayRivalCue(GetWorld());
    }
    else
    {
        Eel.StrikeWindup = 0.f;
        if (Eel.AttackCooldown <= 0.f)
        {
            const double Peek = 26.0 + 17.0 * FMath::Sin(GetWorld()->GetTimeSeconds() * 0.9 + Eel.Phase);
            Target += FVector(Peek, 0.0, 0.0);
            Speed = 45.f;
        }
        Speed = FMath::Min(Speed, FVector::Dist(Position, Target) * 3.f);
    }

    bPlayerThreatened |= bCanAmbush && (Eel.StrikeWindup > 0.f || Eel.StrikeTime > 0.f || bRushThisFrame);
    MoveReefFish(Eel, (Target - Position).GetSafeNormal(), Speed,
        DeltaSeconds, 6.f, 17.f, 75.0, -95.0, 5.f, bRushThisFrame ? Player : nullptr);

    if (bRushThisFrame && bCanAmbush)
    {
        const FVector Contact = Actor->GetActorLocation();
        const FVector ToPlayer = PlayerPos - Contact;
        if (ToPlayer.SizeSquared() <= FMath::Square(BiteRange)
            && FVector::DotProduct(Eel.StrikeDirection, ToPlayer.GetSafeNormal()) >= .30
            && !BlocksSight(Contact, PlayerPos))
        {
            Eel.StrikeTime = 0.f;
            SpawnBloodPlume(PlayerPos);
            Player->ApplyPredatorDamage(Profile.DamageToPlayer);
        }
    }

    UStaticMeshComponent* Mesh = Actor->GetStaticMeshComponent();
    Mesh->SetScalarParameterValueOnMaterials(TEXT("JawOpen"),
        Eel.StrikeTime > 0.f ? 1.f : (Eel.StrikeWindup > 0.f ? .53f : 0.f));
    Mesh->SetScalarParameterValueOnMaterials(TEXT("SwimAmp"), bRushThisFrame ? 1.45f : .47f);
}

bool ANurseryPreviewMode::RunAbilityAndMoraySmokeTest(ANurserySwimmer* Player)
{
    const ENurserySessionState SavedSession = SessionState;
    SessionState = ENurserySessionState::Playing;
    const FVector OpenWater(-3000.0, 3200.0, -300.0);
    Player->ResetToStart(OpenWater, EPlayerSpecies::CoralHind);
    Player->SetActorRotation(FRotator::ZeroRotator);

    // A test prey and food chunk sit beyond standard bite/suction range.
    const FVector Mouth = Player->GetMouthLocation();
    const int32 PreyIndex = SpawnFish(ENurserySpecies::Chromis, Mouth + FVector(195, 0, 0), OpenWater, 103, 0.f);
    SpawnMorsel(Mouth + FVector(310, 0, 0), EFoodKind::Flesh);
    AStaticMeshActor* Food = Morsels.Last().Actor.Get();
    const bool bMissWithoutAbility = !ResolvePlayerBite(Player, Mouth, FVector::ForwardVector);
    const bool bAmbushActivated = Player->ExecuteAbility() && Player->IsAbilityActive()
        && Player->GetAbilityCooldownRemaining() == 6.f && FMath::IsNearlyEqual(Player->GetStamina(), 86.f)
        && !Player->ExecuteAbility() && Player->GetSuctionTime() >= .44f;
    const bool bWidenedBite = ResolvePlayerBite(Player, Mouth, FVector::ForwardVector);
    const FVector BeforePull = Food->GetActorLocation();
    PullSuctionFood(.05f, Player);
    const bool bWidenedSuction = Food->GetActorLocation().X < BeforePull.X;
    Player->TickActor(.1f, LEVELTICK_All, Player->PrimaryActorTick);
    const bool bAmbushBurst = Player->GetActorLocation().X > OpenWater.X + 50.0
        && Player->GetAbilityCooldownRemaining() < 6.f;
    RemoveFish(PreyIndex);
    ReefFish.Pop();

    Player->ResetToStart(OpenWater, EPlayerSpecies::Clownfish);
    Player->SetActorRotation(FRotator::ZeroRotator);
    const bool bDartActivated = Player->ExecuteAbility() && Player->GetAbilityCooldownRemaining() == 5.f
        && Player->HasReefDartEvasion() && !Player->ExecuteAbility();
    Player->TickActor(.1f, LEVELTICK_All, Player->PrimaryActorTick);
    const bool bDartBurst = Player->GetActorLocation().X > OpenWater.X + 80.0;
    Player->TickActor(.3f, LEVELTICK_All, Player->PrimaryActorTick);
    const FVector AfterDart = Player->GetActorLocation();
    Player->TickActor(.1f, LEVELTICK_All, Player->PrimaryActorTick);
    const bool bDartLingers = Player->HasReefDartEvasion() && Player->GetActorLocation().Equals(AfterDart, .1);

    FReefFish& Eel = ReefFish[MorayIndex];
    const FReefFish SavedEel = Eel;
    const FTransform SavedTransform = Eel.Actor->GetActorTransform();
    const auto ResetEel = [&](const FVector& Home)
    {
        Eel = SavedEel;
        Eel.Home = Home;
        Eel.Heading = FVector::ForwardVector;
        Eel.StrikeWindup = Eel.StrikeTime = Eel.AttackCooldown = 0.f;
        Eel.Actor->SetActorLocation(Home);
        bPlayerThreatened = false;
    };

    ResetEel(OpenWater);
    Player->SetActorLocation(OpenWater + FVector(200, 0, 0));
    AdvanceMoray(Eel, .05f, Player);
    const bool bDartBreaksAggro = Eel.StrikeWindup == 0.f && !IsPlayerThreatened();

    ResetEel(OpenWater);
    Player->ResetToStart(OpenWater + FVector(200, 0, 0), EPlayerSpecies::CoralHind);
    AdvanceMoray(Eel, .05f, Player);
    const bool bMorayWarns = Eel.StrikeWindup > 0.f && IsPlayerThreatened()
        && Player->GetHealth() == Player->GetMaxHealth();
    for (int32 Step = 0; Step < 18; ++Step)
        AdvanceMoray(Eel, .05f, Player);
    const float MorayDamage = Player->GetMaxHealth() - Player->GetHealth();
    const bool bMorayHits = FMath::IsNearlyEqual(MorayDamage,
        NurseryRules::GetProfile(ENurserySpecies::Moray).DamageToPlayer);
    const double AfterStrikeSq = FVector::DistSquared(Eel.Actor->GetActorLocation(), Eel.Home);
    for (int32 Step = 0; Step < 14; ++Step)
        AdvanceMoray(Eel, .05f, Player);
    const bool bMorayReturns = FVector::DistSquared(Eel.Actor->GetActorLocation(), Eel.Home) < AfterStrikeSq;

    ResetEel(PrimaryNestLocation + FVector(210, 0, 0));
    Player->ResetToStart(PrimaryNestLocation, EPlayerSpecies::Clownfish);
    AdvanceMoray(Eel, .05f, Player);
    const bool bMorayRespectsShelter = Eel.StrikeWindup == 0.f && !IsPlayerThreatened();

    ResetEel(OpenWater);
    Eel.Actor->SetActorLocation(OpenWater + FVector(95, 0, 0));
    Player->ResetToStart(OpenWater + FVector(220, 0, 0), EPlayerSpecies::CoralHind);
    Player->PromoteToStage(4);
    for (int32 Step = 0; Step < 12; ++Step)
        AdvanceMoray(Eel, .05f, Player);
    const bool bMorayRetracts = Eel.Actor->GetActorLocation().X < OpenWater.X + 70.0
        && Eel.StrikeWindup == 0.f && !IsPlayerThreatened();

    Eel = SavedEel;
    Eel.Actor->SetActorTransform(SavedTransform);
    SessionState = SavedSession;
    bPlayerThreatened = false;

    const bool bAmbush = bMissWithoutAbility && bAmbushActivated && bAmbushBurst && bWidenedBite && bWidenedSuction;
    const bool bDart = bDartActivated && bDartBurst && bDartLingers && bDartBreaksAggro;
    UE_LOG(LogTemp, Display, TEXT("NURSERY_ABILITIES_MORAY (ambush=%d, dart=%d, windup=%d, strike=%d, returns=%d, shelter=%d, apex=%d, damage=%.0f)"),
        bAmbush, bDart, bMorayWarns, bMorayHits, bMorayReturns, bMorayRespectsShelter, bMorayRetracts, MorayDamage);
    return bAmbush && bDart && bMorayWarns && bMorayHits && bMorayReturns && bMorayRespectsShelter && bMorayRetracts;
}
