using System;
using System.Collections;
using System.Collections.Generic;
using System.Reflection;
using NUnit.Framework;
using UnityEngine;
using UnityEngine.TestTools;
using Object = UnityEngine.Object;

public sealed class NurseryBiteTests
{
    const BindingFlags InstanceMembers = BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic;
    const float Frame = .05f;
    readonly List<GameObject> fixtures = new List<GameObject>();

    [TearDown]
    public void DestroyFixtures()
    {
        foreach (GameObject fixture in fixtures)
            Object.DestroyImmediate(fixture);
        fixtures.Clear();
    }

    [TestCase(1.02f, .40f, "Grouper", "Chromis")]
    [TestCase(.80f, .28f, "Clownfish", "JuvenileChromis")]
    public void DistantFishNeverProducesAContact(float playerScale, float preyScale, string playerSpecies, string preySpecies)
    {
        Transform player = MakeFish(new Vector3(0, -3.8f, -12), playerScale);
        Transform prey = MakeFish(new Vector3(25, -3, 20), preyScale);
        SpeciesDefinition profile = SpeciesDefinition.LoadNursery(playerSpecies);
        SpeciesDefinition target = SpeciesDefinition.LoadNursery(preySpecies);
        Vector3 mouth = BiteResolver.Mouth(player, profile);

        Assert.That(BiteResolver.TryGetBiteContact(player, profile, mouth, mouth, prey, target, out _, out _), Is.False);
    }

    [Test]
    public void ReachableContactIsNearTheMouth()
    {
        Transform player = MakeFish(new Vector3(0, -3.8f, -12), 1.02f);
        SpeciesDefinition profile = SpeciesDefinition.LoadNursery("Grouper");
        SpeciesDefinition target = SpeciesDefinition.LoadNursery("Chromis");
        Vector3 mouth = BiteResolver.Mouth(player, profile);
        Transform prey = MakeFish(mouth + Vector3.forward * .23f, .40f);

        Assert.That(BiteResolver.TryGetBiteContact(player, profile, mouth, mouth, prey, target, out _, out Vector3 contact), Is.True);
        Assert.That(Vector3.Distance(mouth, contact), Is.LessThan(.25f));
    }

    [TestCase(.55f)]
    [TestCase(.96f)]
    public void ReefBlocksBothSegmentsOfTheBite(float wallOffset)
    {
        Transform player = MakeFish(new Vector3(0, -3.8f, -12), 1.02f);
        SpeciesDefinition profile = SpeciesDefinition.LoadNursery("Grouper");
        SpeciesDefinition target = SpeciesDefinition.LoadNursery("Chromis");
        Vector3 mouth = BiteResolver.Mouth(player, profile);
        Transform prey = MakeFish(player.position + Vector3.forward * 1.31f, .40f);
        var barrier = MakeFish(player.position + Vector3.forward * wallOffset, 1f).gameObject;
        barrier.layer = 8;
        barrier.AddComponent<BoxCollider>().size = new Vector3(1, 1, .02f);
        Physics.SyncTransforms();

        Assert.That(BiteResolver.TryGetBiteContact(player, profile, mouth, mouth, prey, target, out _, out _), Is.False);
    }

    [UnityTest]
    public IEnumerator APressedBiteDamagesOneFishOnce()
    {
        yield return new EnterPlayMode();

        Dive dive = Object.FindFirstObjectByType<Dive>();
        if (dive == null)
            dive = new GameObject("Nursery regression").AddComponent<Dive>();
        yield return null;

        Type speciesType = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
        Call(dive, "Begin", Enum.Parse(speciesType, "Grouper"));
        var hero = (Transform)Read(dive, "hero");
        hero.SetPositionAndRotation(new Vector3(0, -3.8f, -12), Quaternion.identity);
        var school = (IList)Read(dive, "school");
        var food = (FoodSystem)Read(dive, "food");
        object chromis = school[3];
        var prey = (Transform)Read(chromis, "model");
        foreach (object fish in school)
            ((Transform)Read(fish, "model")).position = new Vector3(25, -3, 20);

        int originalFoodCount = food.Count;
        Call(dive, "TryStartBite", true);
        FinishBite(dive);
        Assert.That(Read(chromis, "hp"), Is.EqualTo(24));
        Assert.That((float)Read(dive, "damageTime"), Is.LessThanOrEqualTo(0));
        Assert.That(food.Count, Is.EqualTo(originalFoodCount));

        ((BiteResolver)Read(dive, "bite")).Recover(1);
        prey.SetPositionAndRotation(BiteResolver.Mouth(hero, PlayerProfile(dive)) + Vector3.forward * .08f, hero.rotation);
        Call(dive, "TryStartBite", true);
        Call(dive, "UpdateBite", Frame);
        Call(dive, "UpdateBite", Frame);
        Assert.That(Read(chromis, "hp"), Is.EqualTo(24), "Windup must not deal damage.");
        FinishBite(dive);
        Assert.That(Read(chromis, "hp"), Is.EqualTo(7), "Multiple contact frames must resolve one hit.");
        Assert.That(Read(dive, "biteDamage"), Is.EqualTo(17));

        yield return new ExitPlayMode();
    }

    [Test]
    public void BiteStartsOnceAndRespectsRecoveryAndStamina()
    {
        var bite = new BiteResolver();
        float stamina = 25;
        int probes = 0, misses = 0;
        bool Miss(Vector3 from, Vector3 to)
        {
            probes++;
            Assert.That(from.z, Is.InRange(BiteResolver.Windup - .0001f, .25f));
            Assert.That(to.z, Is.InRange(BiteResolver.Windup, .2501f));
            return false;
        }

        for (int frame = 0; frame < 10; frame++)
        {
            bite.TryStart(ref stamina, Vector3.zero);
            if (bite.Advance(Frame, Vector3.forward * ((frame + 1) * Frame), Miss)) misses++;
            if (frame < 2) Assert.That(probes, Is.Zero);
        }

        Assert.That(stamina, Is.EqualTo(15));
        Assert.That(probes, Is.GreaterThan(0));
        Assert.That(misses, Is.EqualTo(1));
        Assert.That(bite.Active, Is.False);
        bite.TryStart(ref stamina, Vector3.zero);
        Assert.That(bite.Active, Is.False);
        bite.Recover(1);
        bite.TryStart(ref stamina, Vector3.zero);
        Assert.That(bite.Active, Is.True);
        Assert.That(stamina, Is.EqualTo(5));
        bite.Reset();
        bite.TryStart(ref stamina, Vector3.zero);
        Assert.That(bite.Active, Is.False);
    }

    [UnityTest]
    public IEnumerator CarcassPortionsAreConservedAndOneFishClaimsEachPiece()
    {
        yield return new EnterPlayMode();

        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        Type species = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
        Call(dive, "Begin", Enum.Parse(species, "Grouper"));
        var bite = (BiteResolver)Read(dive, "bite");
        var hero = (Transform)Read(dive, "hero");
        var school = (IList)Read(dive, "school");
        var food = (FoodSystem)Read(dive, "food");
        object chromis = school[3];
        object scavenger = school[66];
        var prey = (Transform)Read(chromis, "model");
        var rival = (Transform)Read(scavenger, "model");
        foreach (object fish in school)
            ((Transform)Read(fish, "model")).position = new Vector3(25, -3, 20);

        hero.SetPositionAndRotation(new Vector3(0, -3.8f, -12), Quaternion.identity);
        Vector3 mouth = BiteResolver.Mouth(hero, PlayerProfile(dive));
        prey.SetPositionAndRotation(mouth + Vector3.forward * .08f, hero.rotation);
        for (int n = 0; n < 2; n++)
        {
            bite.Recover(1);
            Call(dive, "TryStartBite", true);
            FinishBite(dive);
        }

        Assert.That(Read(chromis, "hp"), Is.EqualTo(0));
        int originalFood = food.Count;
        int originalPortions = (int)Read(chromis, "portions");
        Write(dive, "damageTime", 0f);

        for (int cut = 0; cut < originalPortions; cut++)
        {
            bite.Recover(1);
            Call(dive, "TryStartBite", true);
            FinishBite(dive);
            Assert.That((int)Read(chromis, "portions") + food.Count - originalFood, Is.EqualTo(originalPortions));
            Assert.That(Read(dive, "damageTime"), Is.EqualTo(0f), "Tearing a corpse does not report damage.");
        }

        Assert.That(food.HasPieceFrom(chromis), Is.True, "Objective still sees pieces after the carcass is removed.");
        Assert.That(school.Contains(chromis), Is.False);
        bite.Recover(1);
        Call(dive, "TryStartBite", true);
        FinishBite(dive);
        Assert.That(food.Count, Is.EqualTo(originalFood + originalPortions));

        Call(dive, "SelectMeal");
        var piece = (FoodSystem.Piece)Read(dive, "nearFood");
        Assert.That(piece, Is.Not.Null);
        rival.rotation = hero.rotation;
        rival.localScale = hero.localScale;
        var rivalProfile = (SpeciesDefinition)Read(scavenger, "profile");
        rival.position += piece.Model.position - BiteResolver.Mouth(rival, rivalProfile);
        Assert.That(food.FindNear(rival, rivalProfile), Is.SameAs(piece));
        Write(dive, "gut", .50f);
        Call(dive, "Eat");
        Assert.That(Read(dive, "gut"), Is.EqualTo(.50f));
        Assert.That(food.Count, Is.EqualTo(originalFood + originalPortions));

        Call(dive, "Scavenge", scavenger, null);
        Assert.That(Read(scavenger, "gut"), Is.EqualTo(FoodSystem.PortionAmount));
        Write(dive, "gut", 0f);
        Call(dive, "Eat");
        Assert.That(Read(dive, "gut"), Is.EqualTo(0f), "A stale player selection cannot eat an AI claim.");
        Assert.That(food.Count, Is.EqualTo(originalFood + originalPortions - 1));
        Call(dive, "SelectMeal");
        Call(dive, "Eat");
        Assert.That(Read(dive, "gut"), Is.EqualTo(FoodSystem.PortionAmount));
        Assert.That(Read(dive, "firstGoal").ToString(), Is.EqualTo("ContestCatch"));

        yield return new ExitPlayMode();
    }

    [UnityTest]
    public IEnumerator GrouperCanSwallowAConfirmedJuvenileCatchOnce()
    {
        yield return new EnterPlayMode();

        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;
        Type species = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
        Call(dive, "Begin", Enum.Parse(species, "Grouper"));
        var hero = (Transform)Read(dive, "hero");
        var school = (IList)Read(dive, "school");
        var juvenile = school[0];
        foreach (object fish in school)
            ((Transform)Read(fish, "model")).position = new Vector3(25, -3, 20);
        hero.SetPositionAndRotation(new Vector3(0, -3.8f, -12), Quaternion.identity);
        var prey = (Transform)Read(juvenile, "model");
        prey.SetPositionAndRotation(BiteResolver.Mouth(hero, PlayerProfile(dive)) + Vector3.forward * .08f, hero.rotation);

        Call(dive, "SelectMeal");
        Call(dive, "Eat");
        Assert.That(Read(dive, "gut"), Is.EqualTo(0f), "The juvenile must be caught first.");

        Call(dive, "TryStartBite", true);
        FinishBite(dive);
        Assert.That(Read(juvenile, "hp"), Is.EqualTo(0));
        Assert.That(Read(dive, "biteDamage"), Is.EqualTo(6));

        Call(dive, "SelectMeal");
        Call(dive, "Eat");
        Call(dive, "Eat");
        Assert.That(Read(dive, "gut"), Is.EqualTo(((SpeciesDefinition)Read(juvenile, "profile")).wholePreyNutrition));
        Assert.That(school.Contains(juvenile), Is.False);

        yield return new ExitPlayMode();
    }

    [UnityTest]
    public IEnumerator ClownfishEatsPlanktonAndStoresFoodForItsBrood()
    {
        yield return new EnterPlayMode();

        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;
        Type species = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
        Call(dive, "Begin", Enum.Parse(species, "Clownfish"));
        var hero = (Transform)Read(dive, "hero");
        var food = (FoodSystem)Read(dive, "food");
        food.Clear();
        Vector3 spot = BiteResolver.Mouth(hero, PlayerProfile(dive)) + Vector3.up * .08f;

        food.Drop(spot, SpeciesDefinition.Food.Flesh);
        Call(dive, "SelectMeal");
        Call(dive, "Eat");
        Assert.That(food.Count, Is.EqualTo(1));
        Assert.That(Read(dive, "gut"), Is.EqualTo(0f));

        food.Drop(spot, SpeciesDefinition.Food.Plankton);
        Call(dive, "SelectMeal");
        Call(dive, "Eat");
        Assert.That(Read(dive, "gut"), Is.EqualTo(FoodSystem.PortionAmount));
        Assert.That(Read(dive, "firstGoal").ToString(), Is.EqualTo("ReturnToShelter"));

        Write(dive, "level", 2);
        food.Drop(spot, SpeciesDefinition.Food.Plankton);
        Call(dive, "SelectMeal");
        Call(dive, "Eat");
        Assert.That(Read(dive, "provisions"), Is.EqualTo(1));
        Assert.That(food.Count, Is.EqualTo(1));

        yield return new ExitPlayMode();
    }

    Transform MakeFish(Vector3 position, float scale)
    {
        var fixture = new GameObject("Nursery bite test fixture");
        fixtures.Add(fixture);
        fixture.transform.position = position;
        fixture.transform.localScale = Vector3.one * scale;
        return fixture.transform;
    }

    static void FinishBite(Dive dive)
    {
        for (int frame = 0; frame < 12; frame++)
            Call(dive, "UpdateBite", Frame);
    }

    static SpeciesDefinition PlayerProfile(Dive dive) =>
        (SpeciesDefinition)typeof(Dive).GetProperty("PlayerProfile", InstanceMembers).GetValue(dive);

    static object Read(object owner, string field) =>
        owner.GetType().GetField(field, InstanceMembers).GetValue(owner);

    static void Write(Dive dive, string field, object value) =>
        typeof(Dive).GetField(field, InstanceMembers).SetValue(dive, value);

    static void Call(Dive dive, string method, params object[] args) =>
        typeof(Dive).GetMethod(method, InstanceMembers).Invoke(dive, args);
}
