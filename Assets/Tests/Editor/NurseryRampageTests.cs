using System;
using System.Collections;
using System.Reflection;
using NUnit.Framework;
using UnityEngine;
using UnityEngine.TestTools;
using Object = UnityEngine.Object;

public sealed class NurseryRampageTests
{
    const BindingFlags Members = BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic;

    static RampageRules Rules => Resources.Load<RampageRules>("NurseryRules/Rampage");

    [Test]
    public void GrowthScoresOnceAfterDeathAndReachingStageFourWins()
    {
        var round = new RampageRound(Rules, true);
        Assert.That(round.Remaining, Is.EqualTo(600f));
        Assert.That(round.DigestionRate, Is.EqualTo(.27f));
        Assert.That(round.Score, Is.Zero);

        round.Digest(.5f);
        Assert.That(round.Stage, Is.EqualTo(2));
        Assert.That(round.Score, Is.EqualTo(25));
        Assert.That(round.Die(), Is.True);
        Assert.That(round.Die(), Is.False);
        Assert.That(round.Nutrition, Is.EqualTo(.375f));
        Assert.That(round.Stage, Is.EqualTo(1));
        Assert.That(round.HighestStage, Is.EqualTo(2));
        Assert.That(round.Score, Is.EqualTo(25));
        round.Digest(.25f);
        Assert.That(round.Nutrition, Is.EqualTo(.375f));

        Assert.That(round.Advance(2f), Is.False);
        Assert.That(round.Advance(1f), Is.True);
        Assert.That(round.Advance(.1f), Is.False);
        Assert.That(round.Protected, Is.True);
        Assert.That(round.Die(), Is.False);

        round.Digest(.125f);
        Assert.That(round.Stage, Is.EqualTo(2));
        Assert.That(round.Score, Is.EqualTo(25));
        round.Digest(1f);
        Assert.That(round.Stage, Is.EqualTo(3));
        Assert.That(round.Score, Is.EqualTo(50));
        round.Digest(2f);
        Assert.That(round.Outcome, Is.EqualTo(RampageRound.Result.Won));
        Assert.That(round.Score, Is.EqualTo(100));
    }

    [Test]
    public void ThreeRecentMealsActivateFrenzyForEightSeconds()
    {
        var round = new RampageRound(Rules, false);
        Assert.That(round.DigestionRate, Is.EqualTo(.12f));
        round.RegisterMeal();
        round.Advance(10);
        round.RegisterMeal();
        round.Advance(6);
        round.RegisterMeal();
        Assert.That(round.Frenzied, Is.False, "The first meal is outside the window.");
        round.RegisterMeal();
        Assert.That(round.FrenzyRemaining, Is.EqualTo(8));
        Assert.That(round.SpeedMultiplier, Is.EqualTo(1.2f));
        Assert.That(round.DamageMultiplier, Is.EqualTo(1.25f));
        round.Advance(7);
        round.RegisterMeal();
        Assert.That(round.FrenzyRemaining, Is.EqualTo(1));
        round.Advance(1);
        Assert.That(round.Frenzied, Is.False);
        Assert.That(round.SpeedMultiplier, Is.EqualTo(1));
        Assert.That(round.DamageMultiplier, Is.EqualTo(1));
    }

    [Test]
    public void TimeoutEndsTheRoundEvenWhenRespawnIsPending()
    {
        var round = new RampageRound(Rules, true);
        round.Digest(1.5f);
        round.Advance(599);
        round.Die();
        Assert.That(round.Advance(1f), Is.False);
        Assert.That(round.Outcome, Is.EqualTo(RampageRound.Result.Timeout));
        Assert.That(round.Score, Is.EqualTo(50));
        round.Digest(4);
        Assert.That(round.Outcome, Is.EqualTo(RampageRound.Result.Timeout));
    }

    [UnityTest]
    public IEnumerator BothMenuSpeciesCanFinishARealFeedingLoopAndReplay()
    {
        yield return new EnterPlayMode();
        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        Type diveMode = typeof(Dive).GetNestedType("DiveMode", BindingFlags.NonPublic);
        Write(dive, "selectedMode", Enum.Parse(diveMode, "Timed"));
        foreach (string speciesName in new[] { "Clownfish", "Grouper" })
        {
            Type speciesType = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
            Write(dive, "highlightedSpecies", Enum.Parse(speciesType, speciesName));
            Call(dive, "BeginHighlighted");
            var round = (RampageRound)Read(dive, "rampage");
            var profile = (SpeciesDefinition)Property(dive, "PlayerProfile");
            var food = (FoodSystem)Read(dive, "food");
            var hero = (Transform)Read(dive, "hero");
            var renderer = (MeshRenderer)Read(dive, "heroRenderer");
            var session = (GameSession)Read(dive, "session");
            var diet = speciesName == "Clownfish" ? SpeciesDefinition.Food.Plankton : SpeciesDefinition.Food.Flesh;
            Assert.That(session.Current, Is.EqualTo(GameSession.State.Dive));
            PlaceForFeeding(hero);
            food.Clear();

            for (int meal = 0; meal < 4; meal++) Feed(dive, food, hero, profile, diet);
            Assert.That(round.Stage, Is.EqualTo(2));
            Assert.That(round.Frenzied, Is.True);
            int fishCount = ((IList)Read(dive, "school")).Count;

            Write(dive, "health", 0f);
            Call(dive, "BeginRampageRespawn");
            Assert.That(round.Respawning, Is.True);
            Assert.That(renderer.enabled, Is.False);
            float time = round.Remaining;
            session.TogglePause();
            Call(dive, "Update");
            Assert.That(round.Remaining, Is.EqualTo(time));
            session.TogglePause();
            Call(dive, "AdvanceRampageClock", 3f, 0f);
            Assert.That(renderer.enabled, Is.True);
            Assert.That(Read(dive, "health"), Is.EqualTo(profile.playerHealth));
            Assert.That(((IList)Read(dive, "school")).Count, Is.EqualTo(fishCount));
            Assert.That(round.Nutrition, Is.EqualTo(.45f).Within(.0001f));
            Assert.That(round.Score, Is.EqualTo(25));

            PlaceForFeeding(hero);
            for (int meal = 0; meal < 24 && round.Outcome == RampageRound.Result.Playing; meal++)
                Feed(dive, food, hero, profile, diet);
            Assert.That(round.Outcome, Is.EqualTo(RampageRound.Result.Won));
            Call(dive, "AdvanceRampageClock", .05f, .05f);
            Assert.That(session.Current, Is.EqualTo(GameSession.State.Won));
            Assert.That(round.Score, Is.EqualTo(100));

            session.StartRound();
            var replay = (RampageRound)Read(dive, "rampage");
            Assert.That(replay, Is.Not.SameAs(round));
            Assert.That(replay.Remaining, Is.EqualTo(600f));
            Assert.That(replay.Score, Is.Zero);
            Call(dive, "AdvanceRampageClock", 600f, .05f);
            Assert.That(session.Current, Is.EqualTo(GameSession.State.Dead));
            Assert.That(replay.Outcome, Is.EqualTo(RampageRound.Result.Timeout));
            session.ShowSpeciesPicker();
        }

        yield return new ExitPlayMode();
    }

    [Test]
    public void FreeSwimKeepsGrowingPastStageFourWithoutATimeLimit()
    {
        var round = new RampageRound(Rules, true, freeSwim: true);
        Assert.That(round.FreeSwim, Is.True);
        round.Advance(7200);
        for (int meal = 0; meal < 3; meal++) round.RegisterMeal();
        Assert.That(round.Frenzied, Is.False);
        round.Digest(Rules.stageFour);
        Assert.That(round.Stage, Is.EqualTo(4));
        Assert.That(round.ExtraSizeMultiplier, Is.EqualTo(1f));
        round.Digest(Rules.freeSwimGrowthStep * 2.5f);
        Assert.That(round.Stage, Is.EqualTo(6));
        Assert.That(round.StageProgress, Is.EqualTo(.5f).Within(.0001f));
        Assert.That(round.ExtraSizeMultiplier, Is.GreaterThan(1f));
        round.Advance(7200);
        Assert.That(round.Outcome, Is.EqualTo(RampageRound.Result.Playing));
    }

    [UnityTest]
    public IEnumerator DefaultFreeSwimRefillsOffscreenAndDeathRestartsAtStageOne()
    {
        yield return new EnterPlayMode();
        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        Call(dive, "BeginHighlighted");
        var round = (RampageRound)Read(dive, "rampage");
        var hero = (Transform)Read(dive, "hero");
        var school = (IList)Read(dive, "school");
        var session = (GameSession)Read(dive, "session");
        Assert.That(round.FreeSwim, Is.True);
        round.Digest(6);
        Assert.That(round.Stage, Is.GreaterThan(4));

        object predator = school[school.Count - 1];
        Assert.That(CallWithResult(dive, "CanTargetPlayer", predator), Is.False);
        Call(dive, "Bite", predator, hero.position);
        Assert.That(CallWithResult(dive, "CanTargetPlayer", predator), Is.True);

        for (int n = 0; n < 20; n++) Call(dive, "Remove", school[0]);
        int remaining = school.Count;
        Call(dive, "RefillPrey", Rules.preyRefillSeconds);
        Assert.That(school.Count, Is.EqualTo(remaining + 1));
        var replenished = (Transform)Read(school[school.Count - 1], "model");
        Assert.That(Vector3.Distance(hero.position, replenished.position), Is.GreaterThanOrEqualTo(12f));
        Assert.That(CallWithResult(dive, "IsNearCameraView", replenished.position), Is.False);

        Write(dive, "health", 0f);
        Write(dive, "gut", 0f);
        Call(dive, "Update");
        var restarted = (RampageRound)Read(dive, "rampage");
        Assert.That(restarted, Is.Not.SameAs(round));
        Assert.That(restarted.FreeSwim, Is.True);
        Assert.That(restarted.Nutrition, Is.Zero);
        Assert.That(restarted.Stage, Is.EqualTo(1));
        Assert.That(session.Current, Is.EqualTo(GameSession.State.Dive));
        Assert.That(school.Count, Is.EqualTo(68));
        Assert.That((float)Read(dive, "freshStartTime"), Is.GreaterThan(0f));

        yield return new ExitPlayMode();
    }

    [UnityTest]
    public IEnumerator FreeSwimClownfishCanReturnToShelterWithoutChangingTimedMode()
    {
        yield return new EnterPlayMode();
        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        Call(dive, "BeginHighlighted");
        var hero = (Transform)Read(dive, "hero");
        var session = (GameSession)Read(dive, "session");
        var school = (IList)Read(dive, "school");
        Vector3 shelter = (Vector3)Property(dive, "PrimaryShelter");
        Assert.That(LagoonWorld.CanFit(shelter, Vector3.forward, hero.localScale.x), Is.True);

        hero.position = shelter + Vector3.up * 2.5f;
        Assert.That(Property(dive, "ProtectedFromPredators"), Is.False);
        object[] guide = { Vector3.zero, false };
        Assert.That(CallWithResult(dive, "TryGetShelterGuide", guide), Is.False, "No optional guide before a meal.");
        Write(dive, "firstMealComplete", true);
        Assert.That(CallWithResult(dive, "TryGetShelterGuide", guide), Is.True);
        Assert.That(guide[0], Is.EqualTo(shelter));
        Assert.That(guide[1], Is.False);

        object predator = school[school.Count - 1];
        while (school.Count > 1) Call(dive, "Remove", school[0]);
        var hunter = (Transform)Read(predator, "model");
        var predatorProfile = (SpeciesDefinition)Read(predator, "profile");
        var playerProfile = (SpeciesDefinition)Property(dive, "PlayerProfile");
        hunter.SetPositionAndRotation(hero.position - predatorProfile.mouthOffset * hunter.localScale.x, Quaternion.identity);
        Vector3 mouth = BiteResolver.Mouth(hunter, predatorProfile);
        Assert.That(BiteResolver.TryGetBiteContact(hunter, predatorProfile, mouth, mouth, hero, playerProfile, out _, out _), Is.True);
        Assert.That(CallWithResult(dive, "CanTargetPlayer", predator), Is.False);
        Write(predator, "playerThreat", 3f);
        Call(dive, "MoveSchool", 0f);
        Assert.That(CallWithResult(dive, "TryGetShelterGuide", guide), Is.True);
        Assert.That(guide[1], Is.True);
        Write(predator, "windup", .01f);
        Write(predator, "aimingAtPlayer", true);
        Call(dive, "AdvancePredatorBite", predator, true, null, false, .02f);
        Assert.That((float)Read(dive, "health"), Is.LessThan(playerProfile.playerHealth));

        hero.position = shelter;
        Assert.That(Property(dive, "ProtectedFromPredators"), Is.True);
        float healthBeforeCover = (float)Read(dive, "health");
        Write(predator, "windup", .01f);
        Call(dive, "MoveSchool", .02f);
        Assert.That(Read(dive, "health"), Is.EqualTo(healthBeforeCover));
        Call(dive, "UpdateShelterVisit");
        Assert.That(Read(dive, "returnedToShelter"), Is.True);
        hero.position = shelter + Vector3.up * 2.5f;
        Assert.That(CallWithResult(dive, "TryGetShelterGuide", guide), Is.False, "A safe return completes the optional guide.");

        session.ShowSpeciesPicker();
        Type diveMode = typeof(Dive).GetNestedType("DiveMode", BindingFlags.NonPublic);
        Write(dive, "selectedMode", Enum.Parse(diveMode, "Timed"));
        Call(dive, "BeginHighlighted");
        hero.position = (Vector3)Property(dive, "PrimaryShelter");
        Assert.That(Property(dive, "ProtectedFromPredators"), Is.False);
        Assert.That(CallWithResult(dive, "TryGetShelterGuide", guide), Is.False);

        yield return new ExitPlayMode();
    }

    [UnityTest]
    public IEnumerator FreeSwimCoralHindCanShareOrLeaveAContestedCatch()
    {
        yield return new EnterPlayMode();
        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        Type speciesType = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
        Write(dive, "highlightedSpecies", Enum.Parse(speciesType, "Grouper"));
        Call(dive, "BeginHighlighted");
        var profile = (SpeciesDefinition)Property(dive, "PlayerProfile");
        var hero = (Transform)Read(dive, "hero");
        var school = (IList)Read(dive, "school");
        var food = (FoodSystem)Read(dive, "food");
        while (school.Count > 0) Call(dive, "Remove", school[0]);
        food.Clear();
        hero.SetPositionAndRotation(new Vector3(0, -1.4f, -12), Quaternion.identity);
        Vector3 mouth = BiteResolver.Mouth(hero, profile);
        object prey = Call(dive, "Spawn", 0, mouth + Vector3.forward * .12f, false);
        object neighbour = Call(dive, "Spawn", 0, mouth + Vector3.right * 2.4f, false);
        var preyModel = (Transform)Read(prey, "model");
        var neighbourModel = (Transform)Read(neighbour, "model");

        ResolveBite(dive);
        Assert.That(Read(prey, "hp"), Is.EqualTo(7), "One bite deals one hit.");
        Assert.That(CallWithResult(dive, "StartledByCatch", neighbour, neighbourModel.position), Is.True);

        ResolveBite(dive);
        Assert.That(Read(dive, "freeSwimCatch"), Is.SameAs(prey));
        Assert.That(Read(prey, "portions"), Is.EqualTo(3));

        object rival = Call(dive, "Spawn", 3, preyModel.position + Vector3.forward * 4f, false);
        var rivalModel = (Transform)Read(rival, "model");
        rivalModel.rotation = Quaternion.LookRotation(preyModel.position - rivalModel.position);
        float initialDistance = Vector3.Distance(rivalModel.position, preyModel.position);
        Call(dive, "MoveSchool", .05f);
        Assert.That(Read(dive, "catchRival"), Is.SameAs(rival));
        Assert.That(Vector3.Distance(rivalModel.position, preyModel.position), Is.LessThan(initialDistance));
        object[] hint = { null, false };
        Assert.That(CallWithResult(dive, "TryGetCatchHint", hint), Is.True);
        Assert.That(hint[1], Is.True);
        Assert.That(CallWithResult(dive, "CanTargetPlayer", rival), Is.False);

        ResolveBite(dive);
        Assert.That(Read(prey, "portions"), Is.EqualTo(2));
        Call(dive, "SelectMeal");
        Call(dive, "Eat");
        Assert.That(Read(dive, "gut"), Is.EqualTo(FoodSystem.PortionAmount));

        hero.position += Vector3.back * 10f;
        Assert.That(CallWithResult(dive, "TryGetCatchHint", hint), Is.False);
        var rivalProfile = (SpeciesDefinition)Read(rival, "profile");
        rivalModel.SetPositionAndRotation(preyModel.position - rivalProfile.mouthOffset * rivalModel.localScale.x, Quaternion.identity);
        Call(dive, "Scavenge", rival, prey);
        Assert.That(Read(prey, "portions"), Is.EqualTo(1), "The rival can eat if the player leaves.");
        Assert.That(Read(rival, "gut"), Is.EqualTo(FoodSystem.PortionAmount));
        Call(dive, "MoveSchool", 3f);
        Assert.That(CallWithResult(dive, "StartledByCatch", neighbour, neighbourModel.position), Is.False);

        yield return new ExitPlayMode();
    }

    [UnityTest]
    public IEnumerator NurseryLandmarksBlockSightAndKeepClownfishStartOpen()
    {
        yield return new EnterPlayMode();
        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        Call(dive, "BeginHighlighted");
        var hero = (Transform)Read(dive, "hero");
        Assert.That(LagoonWorld.CanFit(hero.position, hero.forward, hero.localScale.x), Is.True);
        Assert.That(LagoonWorld.BlocksSight(hero.position, hero.position + hero.forward * 1.3f), Is.False);

        var ridge = GameObject.Find("Layered Andaman limestone");
        Assert.That(ridge, Is.Not.Null);
        var collider = ridge.GetComponent<MeshCollider>();
        Assert.That(collider.sharedMesh, Is.SameAs(ridge.GetComponent<MeshFilter>().sharedMesh));
        Bounds bounds = collider.bounds;
        Vector3 start = new Vector3(bounds.min.x - .25f, bounds.center.y, bounds.center.z);
        float range = bounds.size.x + .5f;
        Assert.That(collider.Raycast(new Ray(start, Vector3.right), out _, range), Is.True);
        Assert.That(LagoonWorld.BlocksSight(start, start + Vector3.right * range), Is.True);
        Assert.That(Camera.main.depthTextureMode.HasFlag(DepthTextureMode.Depth), Is.True);

        yield return new ExitPlayMode();
    }

    static void ResolveBite(Dive dive)
    {
        ((BiteResolver)Read(dive, "bite")).Recover(1f);
        Call(dive, "TryStartBite", true);
        for (int frame = 0; frame < 10; frame++) Call(dive, "UpdateBite", .05f);
    }

    static object CallWithResult(object owner, string name, params object[] args) =>
        owner.GetType().GetMethod(name, Members).Invoke(owner, args);

    static void PlaceForFeeding(Transform hero) =>
        hero.SetPositionAndRotation(new Vector3(0, -1.25f, -12), Quaternion.identity);

    static void Feed(Dive dive, FoodSystem food, Transform hero, SpeciesDefinition profile, SpeciesDefinition.Food diet)
    {
        food.Drop(BiteResolver.Mouth(hero, profile) + .08f * hero.forward, diet);
        Call(dive, "SelectMeal");
        Call(dive, "Eat");
        Assert.That(Read(dive, "gut"), Is.EqualTo(FoodSystem.PortionAmount));
        Call(dive, "AdvanceDigestion", 2f, false);
    }

    static object Read(object owner, string name) => owner.GetType().GetField(name, Members).GetValue(owner);
    static void Write(object owner, string name, object value) => owner.GetType().GetField(name, Members).SetValue(owner, value);
    static object Property(object owner, string name) => owner.GetType().GetProperty(name, Members).GetValue(owner);
    static object Call(object owner, string name, params object[] args) =>
        owner.GetType().GetMethod(name, Members).Invoke(owner, args);
}
