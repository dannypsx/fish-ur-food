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

    FString PredatorDisplayName(ENurserySpecies Species, bool bThai)
    {
        switch (Species)
        {
        case ENurserySpecies::RivalPredator: return bThai ? TEXT("ปลาเก๋าแดงเจ้าถิ่น") : TEXT("Rival Grouper");
        case ENurserySpecies::Barracuda:     return bThai ? TEXT("ปลาสากยักษ์") : TEXT("Great Barracuda");
        case ENurserySpecies::ReefShark:     return bThai ? TEXT("ฉลามครีบดำ") : TEXT("Blacktip Reef Shark");
        case ENurserySpecies::Moray:         return bThai ? TEXT("ปลาไหลมอเรย์ยักษ์") : TEXT("Giant Moray");
        default:                             return bThai ? TEXT("นักล่าแห่งแนวปะการัง") : TEXT("Reef Predator");
        }
    }
}

int32 ANurseryPreviewMode::GetMaxSimultaneousPredatorStrikers(const ANurserySwimmer* Player) const
{
    if (!Player)
        return 1;
    // Stage 1 fairness: at most 1 non-boss predator winds up / lunges at a time (no unfair Stage-1 dogpiling!).
    return Player->GetStage() <= 1 ? 1 : 2;
}

bool ANurseryPreviewMode::AdvancePredatorHuntAI(FReefFish& Predator, float DeltaSeconds,
    double SearchRange, FVector& Target, float& Speed)
{
    // Phase 1 (#158): Living AI-vs-AI Food Chain — open predators stalk & hunt ambient prey schools!
    // Never deplete the reef below PreyRefillFloor and never interfere with the scripted FirstCatchIndex.
    if (Predator.bDead || Predator.bRemoved || Predator.bContesting || Predator.bDenGuard || !Predator.Actor.IsValid())
        return false;

    int32 LivingPreyCount = 0;
    for (const FReefFish& F : ReefFish)
    {
        if (!F.bDead && !F.bRemoved && (F.Species == ENurserySpecies::Chromis || F.Species == ENurserySpecies::JuvenileChromis))
            ++LivingPreyCount;
    }
    if (LivingPreyCount <= NurseryRules::PreyRefillFloor)
    {
        Predator.HuntTargetIndex = INDEX_NONE;
        return false;
    }

    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Predator.Species);
    const FVector Position = Predator.Actor->GetActorLocation();

    auto IsValidPrey = [&](int32 Idx) -> bool
    {
        if (!ReefFish.IsValidIndex(Idx) || Idx == FirstCatchIndex)
            return false;
        const FReefFish& P = ReefFish[Idx];
        if (P.bDead || P.bRemoved || P.bHeldByPlayer || !P.Actor.IsValid())
            return false;
        if (P.Species != ENurserySpecies::Chromis && P.Species != ENurserySpecies::JuvenileChromis)
            return false;
        const FVector PPos = P.Actor->GetActorLocation();
        return FVector::DistSquared(Position, PPos) <= FMath::Square(SearchRange * 1.25) && !BlocksSight(Position, PPos);
    };

    if (!IsValidPrey(Predator.HuntTargetIndex))
    {
        Predator.HuntTargetIndex = INDEX_NONE;
        double BestSq = FMath::Square(SearchRange);
        for (int32 i = 0; i < ReefFish.Num(); ++i)
        {
            if (i == FirstCatchIndex)
                continue;
            const FReefFish& P = ReefFish[i];
            if (P.bDead || P.bRemoved || P.bHeldByPlayer || !P.Actor.IsValid())
                continue;
            if (P.Species != ENurserySpecies::Chromis && P.Species != ENurserySpecies::JuvenileChromis)
                continue;
            const FVector PPos = P.Actor->GetActorLocation();
            const double DSq = FVector::DistSquared(Position, PPos);
            if (DSq < BestSq && !BlocksSight(Position, PPos))
            {
                BestSq = DSq;
                Predator.HuntTargetIndex = i;
            }
        }
    }

    if (Predator.HuntTargetIndex == INDEX_NONE)
        return false;

    FReefFish& Prey = ReefFish[Predator.HuntTargetIndex];
    const FVector PreyPos = Prey.Actor->GetActorLocation();
    const double DistSq = FVector::DistSquared(Position, PreyPos);

    Predator.AIState = EFishAIState::HuntPrey;
    Target = PreyPos;
    Speed = Profile.ChaseSpeedCm * 0.84f;

    if (Predator.AttackCooldown <= 0.f && DistSq <= FMath::Square(125.0))
    {
        Predator.AttackCooldown = 2.6f;
        Predator.StrikeTime = 0.22f;
        Predator.StrikeDirection = (PreyPos - Position).GetSafeNormal();
        const int32 BiteDmg = 24;
        Prey.Health = FMath::Max(0, Prey.Health - BiteDmg);
        Prey.Fear = 5.f;
        Prey.LastThreatPosition = Position;
        Prey.Recoil = Predator.StrikeDirection * 140.f;
        SpawnBloodPlume(PreyPos);
        SchoolAlarmOrigin = PreyPos;
        SchoolAlarmTime = 2.4f;
        if (Prey.Health <= 0)
        {
            Prey.bDead = true;
            Prey.CarcassLife = 65.f;
            if (AStaticMeshActor* DeadActor = Prey.Actor.Get())
                DeadActor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("SwimRate"), 0.f);
            Predator.HuntTargetIndex = INDEX_NONE;
        }
    }
    return true;
}

bool ANurseryPreviewMode::AdvancePredatorHunt(FReefFish& Predator, float DeltaSeconds,
    ANurserySwimmer* Player, double DetectionRange, FVector& Target, float& Speed)
{
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Predator.Species);
    const FVector Position = Predator.Actor->GetActorLocation();
    Predator.AttackCooldown = FMath::Max(0.f, Predator.AttackCooldown - DeltaSeconds);
    Predator.PursuitMemory = FMath::Max(0.f, Predator.PursuitMemory - DeltaSeconds);

    if ((Player && Player->HasReefDartEvasion()) || IsPlayerDead())
    {
        Predator.StrikeWindup = 0.f;
        Predator.StrikeTime = 0.f;
        Predator.PursuitMemory = 0.f;
        return false;
    }

    const FVector PlayerPos = Player ? Player->GetActorLocation() : Position;
    const double DistanceSq = FVector::DistSquared(Position, PlayerPos);
    const bool bWhaleRefuge = Player && Player->IsInWhaleSlipstream();
    const bool bSheltered = bWhaleRefuge
        || (Player && Player->IsAirborne())
        || (Player && Player->IsClownfish() && IsPlayerInShelter(PlayerPos));
    const double EffectiveDetect = DetectionRange * (Player ? static_cast<double>(GetMutationStealthDetectMult(Player->GetPlayerSpecies())) : 1.0);
    const bool bVisible = Player && !IsOvergrowthFinaleActive() && !bSheltered && DistanceSq <= FMath::Square(EffectiveDetect)
        && !BlocksSight(Position, PlayerPos);
    const float Length = Player ? PlayerLength(*Player) : 0.f;

    // Phase 6 (#178): Predators & Reef Sharks FLEE IN TERROR from Stage 5+ Kaiju Overgrowth!
    const float PredatorLenCm = Profile.BodyLengthCm * FMath::Max(1.0f, Predator.BaseScale / FMath::Max(0.1f, Profile.SpawnScale));
    const bool bKaijuVisible = Player && !bSheltered
        && DistanceSq <= FMath::Square(FMath::Max(EffectiveDetect, 1550.0))
        && (DistanceSq <= FMath::Square(450.0) || !BlocksSight(Position, PlayerPos));
    if (bKaijuVisible && Player->IsOvergrowthActive() && Length > PredatorLenCm)
    {
        Predator.StrikeWindup = 0.f;
        Predator.StrikeTime = 0.f;
        Predator.PursuitMemory = 0.f;
        Predator.Fear = FMath::Max(Predator.Fear, 4.0f);
        Target = Position + (Position - PlayerPos).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector) * 850.0;
        Speed = Profile.FleeSpeedCm * 1.28f;
        return true;
    }

    const bool bDefending = Predator.bDenGuard || Predator.bContesting;
    const bool bCanHunt = Player && Length < Profile.BodyLengthCm * (bDefending ? 1.08f : 0.90f);

    bPlayerThreatened |= bVisible && bCanHunt;

    if (Predator.StrikeTime > 0.f)
    {
        ++ActivePlayerStrikersThisFrame;
        const FVector ToPlayer = (PlayerPos - Position).GetSafeNormal();
        Predator.StrikeTime = FMath::Max(0.f, Predator.StrikeTime - DeltaSeconds);
        Target = Position + Predator.StrikeDirection * 800.0;
        Speed = Profile.ChaseSpeedCm * 1.65f;
        if (bVisible && bCanHunt && DistanceSq <= FMath::Square(ContactRange)
            && FVector::DotProduct(Predator.StrikeDirection, ToPlayer) >= 0.62)
        {
            Predator.StrikeTime = 0.f;
            SpawnBloodPlume(PlayerPos);
            TriggerGamepadHaptics(0.88f, 0.22f, true);
            Player->ApplyPredatorDamage(Profile.DamageToPlayer,
                PredatorDisplayName(Predator.Species, false),
                PredatorDisplayName(Predator.Species, true));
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
        const int32 MaxStrikers = GetMaxSimultaneousPredatorStrikers(Player);
        if (Predator.StrikeWindup > 0.f)
        {
            ++ActivePlayerStrikersThisFrame;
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
            if (ActivePlayerStrikersThisFrame < MaxStrikers)
            {
                ++ActivePlayerStrikersThisFrame;
                Predator.StrikeWindup = WindupSeconds;
                Predator.StrikeDirection = (PlayerPos - Position).GetSafeNormal();
                Speed = bCruiser ? (Profile.SwimSpeedCm * 0.88f) : (Profile.SwimSpeedCm * 0.25f);
                const FVector RightVec = FVector::CrossProduct(FVector::UpVector, Player->GetAimDirection()).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
                NurseryAudio::PlaySpatialRivalCue(GetWorld(), Position, PlayerPos, RightVec);
                PushDirectionalSubtitle(
                    bCruiser ? TEXT("Predator surging to strike!") : TEXT("Rival predator lunging!"),
                    bCruiser ? TEXT("นักล่ากำลังพุ่งเข้าจู่โจม!") : TEXT("ปลานักล่าเจ้าถิ่นกำลังพุ่งกัด!"),
                    Position, Player, FLinearColor(1.0f, 0.72f, 0.20f, 1.f));
            }
            else
            {
                // Anti-Gank Predator Token: another predator is already lunging -> circle & flank menacingly at standoff range!
                const FVector Radial = (Position - PlayerPos).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
                const FVector Tangent = FVector::CrossProduct(FVector::UpVector, Radial).GetSafeNormal();
                Target = PlayerPos + (Radial * 385.0 + Tangent * 320.0);
                Speed = Profile.SwimSpeedCm * 1.10f;
            }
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
        const double GuardAlertRange = (Player && Player->IsOvergrowthActive()) ? 1400.0 : DenLeash;
        const bool bPlayerInTerritory = Player
            && FVector::DistSquared(Player->GetActorLocation(), DenLocation) < FMath::Square(GuardAlertRange);
        const bool bHunting = AdvancePredatorHunt(Guard, DeltaSeconds, bPlayerInTerritory ? Player : nullptr,
            GuardAlertRange, Target, Speed);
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
    else if (!bHunting)
    {
        AdvancePredatorHuntAI(Rival, DeltaSeconds, 560.0, Target, Speed);
    }

    Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("JawOpen"),
        Rival.StrikeTime > 0.f ? 1.f : (Rival.StrikeWindup > 0.f ? 0.42f : 0.f));
    // Marine-biology depth band: Coral Hind / Rival Grouper patrols mid-reef ledges!
    MoveReefFish(Rival, (Target - Position).GetSafeNormal(), Speed,
        DeltaSeconds, Speed > Profile.SwimSpeedCm ? 5.f : 3.5f, 20.f, 68.0, -140.0, 5.f);
}

void ANurseryPreviewMode::AdvanceOpenPredator(FReefFish& Hunter, float DeltaSeconds, ANurserySwimmer* Player)
{
    // Marine-Biology Open-Water Apex AI:
    // - Great Barracuda: sunlit upper pelagic cruiser (-28..-240 cm) stalking surface-layer shoals
    // - Blacktip Reef Shark: wide outer drop-off cruiser rising aggressively toward blood scent
    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Hunter.Species);
    AStaticMeshActor* Actor = Hunter.Actor.Get();
    const FVector Position = Actor->GetActorLocation();
    const double Time = GetWorld()->GetTimeSeconds();
    const bool bShark = Hunter.Species == ENurserySpecies::ReefShark;
    const double PatrolR = bShark ? 880.0 : 580.0;
    const double OrbitRate = bShark ? 0.19 : 0.34;
    const double HabitatBaseZ = bShark ? Hunter.Home.Z : FMath::Clamp(Hunter.Home.Z, -210.0, -75.0);

    FVector Target(
        Hunter.Home.X + PatrolR * FMath::Cos(Time * OrbitRate + Hunter.Phase),
        Hunter.Home.Y + PatrolR * 0.72 * FMath::Sin(Time * OrbitRate + Hunter.Phase),
        HabitatBaseZ + (bShark ? 45.0 : 28.0) * FMath::Sin(Time * 0.45 + Hunter.Phase));
    float Speed = Profile.SwimSpeedCm;

    const double DetectRange = bShark ? 980.0 : 760.0;
    const bool bHunting = AdvancePredatorHunt(Hunter, DeltaSeconds, Player, DetectRange, Target, Speed);

    // Sharks & Barracudas surge straight toward fresh blood plumes from long range, or hunt ambient prey schools!
    const double FrenzyRange = bShark ? 1650.0 : 1050.0;
    if (!bHunting && BloodScentTime > 0.f
        && FVector::DistSquared(Position, BloodScentOrigin) <= FMath::Square(FrenzyRange)
        && FVector::DistSquared(Position, BloodScentOrigin) > FMath::Square(110.0))
    {
        Target = BloodScentOrigin;
        Speed = Profile.ChaseSpeedCm * 0.85f;
    }
    else if (!bHunting)
    {
        AdvancePredatorHuntAI(Hunter, DeltaSeconds, bShark ? 820.0 : 680.0, Target, Speed);
    }

    Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("JawOpen"),
        Hunter.StrikeTime > 0.f ? 1.f : (Hunter.StrikeWindup > 0.f ? 0.48f : 0.f));
    // Smooth natural wide turning arcs for sharks; sunlit upper-water band for Barracuda (-28cm ceiling)!
    const float TurnRate = bShark ? 2.15f : 3.6f;
    const double CeilingZ = bShark ? -110.0 : -28.0;
    const double FloorClear = bShark ? 120.0 : 95.0;
    MoveReefFish(Hunter, (Target - Position).GetSafeNormal(), FMath::Max(Speed, bShark ? 180.f : 160.f),
        DeltaSeconds, TurnRate, bShark ? 34.f : 18.f, FloorClear, CeilingZ, 4.5f,
        Hunter.StrikeTime > 0.f ? Player : nullptr);
}

void ANurseryPreviewMode::AdvanceApexBoss(FReefFish& Boss, float DeltaSeconds, ANurserySwimmer* Player)
{
    // #146 Named Apex Boss AI: Enrage Phase (<50% HP) + Unique Biome Signature Patterns (Never flees Stage 4!).
    AStaticMeshActor* Actor = Boss.Actor.Get();
    if (!Actor)
        return;

    const FSpeciesProfile& Profile = NurseryRules::GetProfile(Boss.Species);
    const FVector Position = Actor->GetActorLocation();
    const double Time = GetWorld()->GetTimeSeconds();

    // Check Enrage Phase (<50% HP) -> ignite custom GPU BossEnraged scars/veins + 3D spatial roar cue + directional subtitle!
    const bool bShouldEnrage = Boss.Health <= FMath::Max(1, Boss.MaxHealth / 2);
    if (bShouldEnrage && !Boss.bBossEnraged)
    {
        Boss.bBossEnraged = true;
        Actor->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(TEXT("BossEnraged"), 1.0f);
        if (Player)
        {
            const FVector RightVec = FVector::CrossProduct(FVector::UpVector, Player->GetAimDirection()).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
            NurseryAudio::PlaySpatialBossRoar(GetWorld(), Position, Player->GetActorLocation(), RightVec, true);
            if (FVector::DistSquared(Position, Player->GetActorLocation()) < FMath::Square(2400.0))
            {
                Player->TriggerImpactShake(0.95f);
                TriggerGamepadHaptics(0.84f, 0.32f, true);
                PushDirectionalSubtitle(
                    FString::Printf(TEXT("APEX BOSS %s ENRAGED!"), *GetBossName(Boss.BossId, false)),
                    FString::Printf(TEXT("บอส %s เข้าสู่โหมดคลั่งดุเดือด!"), *GetBossName(Boss.BossId, true)),
                    Position, Player, FLinearColor(1.0f, 0.24f, 0.20f, 1.f));
            }
        }
        else
        {
            NurseryAudio::PlayRivalCue(GetWorld());
        }
    }

    Boss.AttackCooldown = FMath::Max(0.f, Boss.AttackCooldown - DeltaSeconds);
    Boss.PursuitMemory = FMath::Max(0.f, Boss.PursuitMemory - DeltaSeconds);

    const bool bOldScar = Boss.BossId == EApexBossId::OldScar;
    const bool bPhantom = Boss.BossId == EApexBossId::Phantom;
    const bool bIronjaw = Boss.BossId == EApexBossId::Ironjaw;
    const float RageSpeed = Boss.bBossEnraged ? 1.22f : 1.0f;
    const float NightAggro = IsNightDiveActive() ? 1.10f : 1.0f;
    const float DiffSpeed = GetDifficultySpeedMult() * GetSurvivalDangerMult() * RageSpeed * NightAggro;

    const double PatrolR = bOldScar ? 860.0 : (bIronjaw ? 740.0 : (bPhantom ? 620.0 : 520.0));
    const double OrbitRate = bIronjaw ? 0.34 : (bOldScar ? 0.22 : 0.28);
    FVector Target = Boss.Home + FVector(
        PatrolR * FMath::Cos(Time * OrbitRate + Boss.Phase),
        PatrolR * 0.78 * FMath::Sin(Time * OrbitRate + Boss.Phase),
        55.0 * FMath::Sin(Time * 0.55 + Boss.Phase));
    float Speed = Profile.SwimSpeedCm * 1.15f * RageSpeed;

    const FVector PlayerPos = Player ? Player->GetActorLocation() : Position;
    const double DistSq = FVector::DistSquared(Position, PlayerPos);
    const bool bSheltered = (Player && Player->IsInWhaleSlipstream())
        || (Player && Player->IsAirborne())
        || (Player && Player->IsClownfish() && IsPlayerInShelter(PlayerPos))
        || (Player && Player->HasReefDartEvasion());
    const double DetectRange = (bOldScar ? 1280.0 : (bIronjaw ? 1180.0 : 1040.0))
        * (Player ? static_cast<double>(GetMutationStealthDetectMult(Player->GetPlayerSpecies())) : 1.0);
    const bool bVisible = Player && !IsPlayerDead() && !IsOvergrowthFinaleActive() && !bSheltered
        && DistSq <= FMath::Square(DetectRange)
        && !BlocksSight(Position, PlayerPos);

    // Phase 6 (#178): Named Apex Bosses hold ground vs Stage 4, but FLEE IN TERROR once a Stage 5+ Kaiju outgrows them!
    const float BossScaleRatio = Boss.BaseScale / FMath::Max(0.1f, Profile.SpawnScale);
    const float BossLengthCm = Profile.BodyLengthCm * FMath::Max(1.0f, BossScaleRatio);
    const float PlayerLenCm = Player ? PlayerLength(*Player) : 0.f;
    const bool bBossFleesKaiju = Player && !IsPlayerDead() && !bSheltered
        && Player->IsOvergrowthActive() && PlayerLenCm > BossLengthCm
        && DistSq <= FMath::Square(2200.0)
        && (DistSq <= FMath::Square(550.0) || !BlocksSight(Position, PlayerPos));

    if (bBossFleesKaiju)
    {
        Boss.StrikeWindup = 0.f;
        Boss.StrikeTime = 0.f;
        Boss.BossComboLeft = 0;
        Boss.PursuitMemory = 0.f;
        Boss.Fear = FMath::Max(Boss.Fear, 4.5f);
        Target = Position + (Position - PlayerPos).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector) * 980.0;
        Speed = Profile.FleeSpeedCm * 1.32f;
    }
    else
    {
        bPlayerThreatened |= bVisible;

        if (Boss.StrikeTime > 0.f)
        {
            const FVector ToPlayer = (PlayerPos - Position).GetSafeNormal();
            Boss.StrikeTime = FMath::Max(0.f, Boss.StrikeTime - DeltaSeconds);
            Target = Position + Boss.StrikeDirection * 950.0;
            const float LungeMult = bIronjaw ? 1.82f : (bPhantom ? 1.88f : 1.72f);
            Speed = Profile.ChaseSpeedCm * LungeMult * RageSpeed;

            const double BossContactRange = bOldScar ? 175.0 : 152.0;
            if (bVisible && DistSq <= FMath::Square(BossContactRange)
                && FVector::DotProduct(Boss.StrikeDirection, ToPlayer) >= 0.52)
            {
                Boss.StrikeTime = 0.f;
                SpawnBloodPlume(PlayerPos);
                TriggerGamepadHaptics(0.95f, 0.28f, true);
                const float TierDmgMult = 1.0f + 0.22f * static_cast<float>(FMath::Max(0, ActiveBossTier - 1));
                const float BossDmg = Profile.DamageToPlayer * (Boss.bBossEnraged ? 1.32f : 1.18f) * TierDmgMult;
                Player->ApplyPredatorDamage(BossDmg,
                    GetBossName(Boss.BossId, false),
                    GetBossName(Boss.BossId, true));
            }

            // Signature Boss Multi-Dash Chain (Old Scar Double-Charge / Phantom Triple-Coil / Ironjaw Torpedo Pass!)
            if (Boss.StrikeTime <= 0.f && Boss.BossComboLeft > 0 && bVisible)
            {
                --Boss.BossComboLeft;
                Boss.StrikeWindup = Boss.bBossEnraged ? 0.24f : 0.34f;
                Boss.StrikeDirection = (PlayerPos - Position).GetSafeNormal();
                const FVector RightVec = FVector::CrossProduct(FVector::UpVector, Player->GetAimDirection()).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
                NurseryAudio::PlaySpatialBossRoar(GetWorld(), Position, PlayerPos, RightVec, Boss.bBossEnraged);
            }
        }
        else if (bVisible)
        {
            Boss.LastSeenPlayerPosition = PlayerPos;
            Boss.PursuitMemory = 1.6f;
            Target = PlayerPos;
            Speed = Profile.ChaseSpeedCm * 0.90f * DiffSpeed;

            const double TriggerRange = bIronjaw ? 420.0 : (bOldScar ? 360.0 : 320.0);
            if (Boss.StrikeWindup > 0.f)
            {
                Boss.StrikeWindup = FMath::Max(0.f, Boss.StrikeWindup - DeltaSeconds);
                Boss.StrikeDirection = (PlayerPos - Position).GetSafeNormal();
                Speed = bPhantom ? 55.f : (Profile.SwimSpeedCm * 0.85f);
                if (Boss.StrikeWindup <= 0.f)
                {
                    Boss.StrikeTime = bIronjaw ? 0.42f : 0.36f;
                    const float BaseCd = Boss.bBossEnraged ? 1.45f : 2.10f;
                    Boss.AttackCooldown = BaseCd;
                }
            }
            else if (Boss.AttackCooldown <= 0.f && DistSq <= FMath::Square(TriggerRange))
            {
                Boss.StrikeWindup = Boss.bBossEnraged ? 0.32f : 0.46f;
                Boss.StrikeDirection = (PlayerPos - Position).GetSafeNormal();
                // Arm multi-hit signature combo on initial lock!
                Boss.BossComboLeft = bOldScar ? (Boss.bBossEnraged ? 2 : 1)
                    : (bPhantom ? (Boss.bBossEnraged ? 2 : 1) : (Boss.bBossEnraged ? 1 : 0));
                const FVector RightVec = FVector::CrossProduct(FVector::UpVector, Player->GetAimDirection()).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
                NurseryAudio::PlaySpatialBossRoar(GetWorld(), Position, PlayerPos, RightVec, false);
                PushDirectionalSubtitle(
                    FString::Printf(TEXT("%s charging!"), *GetBossName(Boss.BossId, false)),
                    FString::Printf(TEXT("บอส %s กำลังพุ่งชาร์จ!"), *GetBossName(Boss.BossId, true)),
                    Position, Player, FLinearColor(1.0f, 0.56f, 0.18f, 1.f));
            }
            else if (Boss.AttackCooldown > 0.f && DistSq < FMath::Square(420.0))
            {
                const FVector Radial = (Position - PlayerPos).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
                const FVector Tangent = FVector::CrossProduct(FVector::UpVector, Radial).GetSafeNormal();
                Target = PlayerPos + (Radial * 460.0 + Tangent * 420.0);
                Speed = Profile.SwimSpeedCm * 1.25f * RageSpeed;
            }
        }
        else if (Boss.PursuitMemory > 0.f && FVector::DistSquared(Position, Boss.LastSeenPlayerPosition) > FMath::Square(90.0))
        {
            Target = Boss.LastSeenPlayerPosition;
            Speed = Profile.ChaseSpeedCm * 0.78f * RageSpeed;
        }
    }

    UStaticMeshComponent* MeshComp = Actor->GetStaticMeshComponent();
    MeshComp->SetScalarParameterValueOnMaterials(TEXT("JawOpen"),
        Boss.StrikeTime > 0.f ? 1.f : (Boss.StrikeWindup > 0.f ? 0.65f : 0.f));
    if (bPhantom)
        MeshComp->SetScalarParameterValueOnMaterials(TEXT("SwimAmp"), Boss.StrikeTime > 0.f ? 1.55f : 0.95f);

    const float TurnRate = bOldScar ? 2.55f : (bIronjaw ? 4.2f : 3.8f);
    MoveReefFish(Boss, (Target - Position).GetSafeNormal(), FMath::Max(Speed, bPhantom ? 45.f : 190.f),
        DeltaSeconds, TurnRate, bOldScar ? 44.f : 28.f, bOldScar ? 135.0 : 95.0, -110.0, 4.0f,
        Boss.StrikeTime > 0.f ? Player : nullptr);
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
        ActivePlayerStrikersThisFrame = 0;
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
    const double EffAmbush = AmbushRange * (Player ? static_cast<double>(GetMutationStealthDetectMult(Player->GetPlayerSpecies())) : 1.0);
    const float PlayerLenCm = Player ? PlayerLength(*Player) : 0.f;
    const bool bMorayFleesKaiju = Player && !IsPlayerDead() && Player->IsOvergrowthActive()
        && PlayerLenCm > Profile.BodyLengthCm
        && FVector::DistSquared(Position, PlayerPos) <= FMath::Square(1250.0);
    const bool bInTerritory = Player && !IsPlayerDead() && !IsOvergrowthFinaleActive() && FVector::DistSquared(Eel.Home, PlayerPos) <= FMath::Square(EffAmbush);
    const bool bApex = bInTerritory && Player->GetStage() >= 4;
    const bool bCanAmbush = bInTerritory && !bApex && !bMorayFleesKaiju && PlayerLenCm < Profile.BodyLengthCm
        && !Player->HasReefDartEvasion() && !(Player->IsClownfish() && IsPlayerInShelter(PlayerPos))
        && !BlocksSight(Position, PlayerPos);

    Eel.AttackCooldown = FMath::Max(0.f, Eel.AttackCooldown - DeltaSeconds);
    if (bApex || bMorayFleesKaiju)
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
    if (bMorayFleesKaiju)
    {
        Eel.Fear = FMath::Max(Eel.Fear, 4.0f);
        Target = Position + (Position - PlayerPos).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector) * 700.0;
        Speed = Profile.FleeSpeedCm * 1.25f;
    }
    else if (Eel.StrikeTime > 0.f)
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
        const FVector RightVec = FVector::CrossProduct(FVector::UpVector, Player->GetAimDirection()).GetSafeNormal(UE_SMALL_NUMBER, FVector::RightVector);
        NurseryAudio::PlaySpatialRivalCue(GetWorld(), Position, PlayerPos, RightVec);
        PushDirectionalSubtitle(TEXT("Giant Moray ambushing from crevice!"), TEXT("ปลาไหลมอเรย์ยักษ์พุ่งฉกจากซอกหิน!"),
            Position, Player, FLinearColor(0.35f, 0.96f, 0.62f, 1.f));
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
    // Marine-biology depth band: Giant Moray hugs rocky seabed crevices!
    const double MorayCeiling = FMath::Min(-160.0, Eel.Home.Z + 175.0);
    MoveReefFish(Eel, (Target - Position).GetSafeNormal(), Speed,
        DeltaSeconds, 6.f, 17.f, 36.0, MorayCeiling, 5.f, bRushThisFrame ? Player : nullptr);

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
            Player->ApplyPredatorDamage(Profile.DamageToPlayer,
                PredatorDisplayName(Eel.Species, false),
                PredatorDisplayName(Eel.Species, true));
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
