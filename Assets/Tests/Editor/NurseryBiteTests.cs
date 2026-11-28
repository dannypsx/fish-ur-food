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

    delegate bool BiteContact(Transform attacker, Vector3 previous, Vector3 current,
        Transform prey, float bodyWidth, out float distanceSquared, out Vector3 contact);

    static readonly BiteContact Resolve = (BiteContact)typeof(Dive)
        .GetMethod("TryGetBiteContact", BindingFlags.Static | BindingFlags.NonPublic)
        .CreateDelegate(typeof(BiteContact));

    [TearDown]
    public void DestroyFixtures()
    {
        foreach (GameObject fixture in fixtures)
            Object.DestroyImmediate(fixture);
        fixtures.Clear();
    }

    [TestCase(1.02f, .40f, .26f)]
    [TestCase(.80f, .28f, .26f)]
    public void DistantFishNeverProducesAContact(float playerScale, float preyScale, float bodyWidth)
    {
        Transform player = MakeFish(new Vector3(0, -3.8f, -12), playerScale);
        Transform prey = MakeFish(new Vector3(25, -3, 20), preyScale);
        Vector3 mouth = Mouth(player);

        Assert.That(Resolve(player, mouth, mouth, prey, bodyWidth, out _, out _), Is.False);
    }

    [Test]
    public void ReachableContactIsNearTheMouth()
    {
        Transform player = MakeFish(new Vector3(0, -3.8f, -12), 1.02f);
        Vector3 mouth = Mouth(player);
        Transform prey = MakeFish(mouth + Vector3.forward * .23f, .40f);

        Assert.That(Resolve(player, mouth, mouth, prey, .26f, out _, out Vector3 contact), Is.True);
        Assert.That(Vector3.Distance(mouth, contact), Is.LessThan(.25f));
    }

    [TestCase(.55f)]
    [TestCase(.96f)]
    public void ReefBlocksBothSegmentsOfTheBite(float wallOffset)
    {
        Transform player = MakeFish(new Vector3(0, -3.8f, -12), 1.02f);
        Vector3 mouth = Mouth(player);
        Transform prey = MakeFish(player.position + Vector3.forward * 1.31f, .40f);
        var barrier = MakeFish(player.position + Vector3.forward * wallOffset, 1f).gameObject;
        barrier.layer = 8;
        barrier.AddComponent<BoxCollider>().size = new Vector3(1, 1, .02f);
        Physics.SyncTransforms();

        Assert.That(Resolve(player, mouth, mouth, prey, .26f, out _, out _), Is.False);
    }

    [UnityTest]
    public IEnumerator APressedBiteDamagesOneFishOnce()
    {
        yield return new EnterPlayMode();

        Dive dive = Object.FindFirstObjectByType<Dive>();
        if (dive == null)
            dive = new GameObject("Nursery regression").AddComponent<Dive>();
        yield return null;

        // The prototype still owns input and simulation in one component. Drive its
        // existing state transitions until these become the public seams in M1.
        Type speciesType = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
        Call(dive, "Begin", Enum.Parse(speciesType, "Grouper"));
        var hero = (Transform)Read(dive, "hero");
        hero.SetPositionAndRotation(new Vector3(0, -3.8f, -12), Quaternion.identity);
        var school = (IList)Read(dive, "school");
        var food = (IList)Read(dive, "food");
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

        typeof(Dive).GetField("biteRecovery", InstanceMembers).SetValue(dive, 0f);
        prey.SetPositionAndRotation(Mouth(hero) + Vector3.forward * .08f, hero.rotation);
        Call(dive, "TryStartBite", true);
        Call(dive, "UpdateBite", Frame);
        Call(dive, "UpdateBite", Frame);
        Assert.That(Read(chromis, "hp"), Is.EqualTo(24), "Windup must not deal damage.");
        FinishBite(dive);
        Assert.That(Read(chromis, "hp"), Is.EqualTo(7), "Multiple contact frames must resolve one hit.");
        Assert.That(Read(dive, "biteDamage"), Is.EqualTo(17));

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

    static Vector3 Mouth(Transform fish) => fish.TransformPoint(0, -.045f, .91f);

    static void FinishBite(Dive dive)
    {
        for (int frame = 0; frame < 12; frame++)
            Call(dive, "UpdateBite", Frame);
    }

    static object Read(object owner, string field) =>
        owner.GetType().GetField(field, InstanceMembers).GetValue(owner);

    static void Call(Dive dive, string method, params object[] args) =>
        typeof(Dive).GetMethod(method, InstanceMembers).Invoke(dive, args);
}
