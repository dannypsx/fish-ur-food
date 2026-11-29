using System.Collections.Generic;
using System.Reflection;
using NUnit.Framework;
using UnityEngine;

public sealed class FishAiTests
{
    const BindingFlags PrivateInstance = BindingFlags.Instance | BindingFlags.NonPublic;
    readonly List<GameObject> fixtures = new List<GameObject>();

    [TearDown]
    public void DestroyFixtures()
    {
        foreach (GameObject fixture in fixtures) Object.DestroyImmediate(fixture);
        fixtures.Clear();
    }

    [Test]
    public void SpatialGridUpdatesCellsAndClearsOldFish()
    {
        var grid = new FishSpatialGrid();
        FishAI fish = Spawn("Chromis", new Vector3(-.1f, -2, -2), 0);
        FishAI far = Spawn("Chromis", new Vector3(38, -2, 38), 1);
        var nearby = new List<FishAI>();
        Vector3 start = fish.model.position;
        grid.Add(fish);
        grid.Add(far);
        grid.Collect(start, .05f, nearby);
        Assert.That(nearby, Is.EqualTo(new[] { fish }));

        fish.model.position += Vector3.right * .2f;
        grid.UpdatePosition(fish);
        grid.Collect(start, .05f, nearby);
        Assert.That(nearby, Is.Empty);
        grid.Collect(fish.model.position, .05f, nearby);
        Assert.That(nearby, Is.EqualTo(new[] { fish }));

        grid.Remove(fish);
        grid.Collect(fish.model.position, .05f, nearby);
        Assert.That(nearby, Is.Empty);
        grid.Clear();
        grid.Collect(far.model.position, .05f, nearby);
        Assert.That(nearby, Is.Empty);
    }

    [Test]
    public void OpponentAndCarcassQueriesKeepPrioritiesAcrossCellsAndRespectReef()
    {
        Dive dive = Fixture("Dive").AddComponent<Dive>();
        var grid = (FishSpatialGrid)typeof(Dive).GetField("schoolGrid", PrivateInstance).GetValue(dive);
        Vector3 start = new Vector3(0, -2, 0);
        FishAI hunter = Spawn("Grouper", start, 0);
        FishAI first = Spawn("CoralSentinel", start + Vector3.right * 7, 1);
        FishAI second = Spawn("CoralSentinel", start - Vector3.right * 7, 2);
        FishAI prey = Spawn("Chromis", start + Vector3.forward * 4.3f, 3);
        FishAI outOfRange = Spawn("CoralSentinel", start + Vector3.forward * 11, 4);
        foreach (FishAI fish in new[] { hunter, first, second, prey, outOfRange }) grid.Add(fish);

        Assert.That(Opponent(dive, hunter, float.PositiveInfinity), Is.SameAs(first));
        Assert.That(Opponent(dive, hunter, 7 * .78f), Is.Null, "An equally scored player stays selected.");
        var wall = Fixture("Reef");
        wall.layer = 8;
        wall.transform.position = start + Vector3.right * 3.5f;
        wall.AddComponent<BoxCollider>().size = new Vector3(.1f, 2, 2);
        Physics.SyncTransforms();
        Assert.That(Opponent(dive, hunter, float.PositiveInfinity), Is.SameAs(second));

        first.ApplyDamage(first.hp);
        second.ApplyDamage(second.hp);
        outOfRange.ApplyDamage(outOfRange.hp);
        Assert.That(Call(dive, "FindCarcass", start), Is.SameAs(second));
        second.portions = 0;
        Assert.That(Call(dive, "FindCarcass", start), Is.Null, "A blocked corpse and one at the radius are excluded.");
        Assert.That(Opponent(dive, hunter, float.PositiveInfinity), Is.SameAs(prey));
    }

    [Test]
    public void ClearWaterShortcutFallsBackForNearbyReefAndForLongSweeps()
    {
        var clearance = new ReefClearance();
        var start = new Vector3(3.2f, -1.5f, -12.5f);
        Vector3 shortMove = start + Vector3.right * 1.1f;
        Assert.That(clearance.IsClear(start, shortMove, 1), Is.True);
        Assert.That(LagoonWorld.Swim(start, shortMove, Vector3.right, 1, clearance),
            Is.EqualTo(LagoonWorld.Swim(start, shortMove, Vector3.right, 1)));
        Assert.That(clearance.IsClear(start, start + Vector3.right * 8, 1), Is.False);
        Assert.That(clearance.IsClear(start, shortMove, 6), Is.False);

        var wall = Fixture("Reef across a cell boundary");
        wall.layer = 8;
        wall.transform.position = start + Vector3.right * 1.3f;
        wall.AddComponent<BoxCollider>().size = new Vector3(.1f, 2, 2);
        Physics.SyncTransforms();
        clearance.BeginFrame();

        Assert.That(clearance.IsClear(start, shortMove, 1), Is.False);
        Vector3 blocked = LagoonWorld.Swim(start, shortMove, Vector3.right, 1, clearance);
        Assert.That(blocked, Is.EqualTo(LagoonWorld.Swim(start, shortMove, Vector3.right, 1)));
        Assert.That(blocked.x, Is.LessThan(shortMove.x));
        Assert.That(LagoonWorld.CanFit(blocked, Vector3.right, 1), Is.True);
    }

    [Test]
    public void DamageAndDeathUpdateOnlyTheStruckFish()
    {
        FishAI hunter = Spawn("Grouper", Vector3.zero, 0);
        FishAI prey = Spawn("Grouper", Vector3.forward, 1);
        hunter.TryStartAttack(prey.model, false, prey);
        Assert.That(hunter.opponent, Is.SameAs(prey));
        Assert.That(hunter.AdvanceAttack(.12f), Is.EqualTo(.5f).Within(.0001f));

        Assert.That(hunter.ApplyDamage(1), Is.False);
        Assert.That(hunter.fear, Is.EqualTo(5));
        Assert.That(hunter.ApplyDamage(hunter.hp), Is.True);
        Assert.That(hunter.windup, Is.Zero);
        Assert.That(hunter.opponent, Is.Null);
        Assert.That(hunter.carcassLife, Is.EqualTo(85));
        Assert.That(prey.hp, Is.EqualTo(prey.profile.spawnHealth));
    }

    static object Opponent(Dive dive, FishAI fish, float playerDistance) =>
        Call(dive, "FindOpponent", fish, fish.model.position, playerDistance);

    static object Call(Dive dive, string method, params object[] args) =>
        typeof(Dive).GetMethod(method, PrivateInstance).Invoke(dive, args);

    FishAI Spawn(string name, Vector3 position, int order)
    {
        Transform model = Fixture(name).transform;
        model.position = position;
        return new FishAI(model, SpeciesDefinition.LoadNursery(name), order, 0);
    }

    GameObject Fixture(string name)
    {
        var fixture = new GameObject(name);
        fixtures.Add(fixture);
        return fixture;
    }
}
