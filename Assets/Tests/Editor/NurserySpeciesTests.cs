using System;
using System.Collections;
using System.Reflection;
using NUnit.Framework;
using UnityEngine;
using UnityEngine.TestTools;
using Object = UnityEngine.Object;

public sealed class NurserySpeciesTests
{
    const BindingFlags Members = BindingFlags.Instance | BindingFlags.NonPublic | BindingFlags.Public;

    [UnityTest]
    public IEnumerator RuntimeUsesTunedSpeciesValuesAndKeepsHealthPerFish()
    {
        yield return new EnterPlayMode();

        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        var profiles = (SpeciesDefinition[])Read(dive, "species");
        SpeciesDefinition originalGrouper = profiles[3];
        SpeciesDefinition originalChromis = profiles[0];
        SpeciesDefinition grouper = Object.Instantiate(originalGrouper);
        SpeciesDefinition chromis = Object.Instantiate(originalChromis);
        try
        {
            profiles[3] = grouper;
            profiles[0] = chromis;
            grouper.playerHealth = 125;
            grouper.swimSpeed = 2;
            grouper.sprintSpeed = 5;
            grouper.digestionPerSecond = .2f;
            grouper.mouthOffset = new Vector3(0, -.08f, .8f);
            grouper.growthStages[0].scale = .95f;
            grouper.growthStages[0].biteDamage = 11;
            chromis.spawnHealth = 36;
            chromis.spawnScale = .36f;

            Type speciesType = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
            Call(dive, "Begin", Enum.Parse(speciesType, "Grouper"));
            var hero = (Transform)Read(dive, "hero");
            var school = (IList)Read(dive, "school");
            var target = (Transform)Read(school[3], "model");
            Assert.That(Read(dive, "health"), Is.EqualTo(125f));
            Assert.That(hero.localScale.x, Is.EqualTo(.95f));
            Assert.That(Read(school[3], "hp"), Is.EqualTo(36));
            Assert.That(target.localScale.x, Is.EqualTo(.36f));

            object player = Read(dive, "player");
            Call(player, "Accelerate", 1f, false, 1f);
            Assert.That(Pace(player), Is.EqualTo(2f));
            Call(player, "Accelerate", 1f, true, 1f);
            Assert.That(Pace(player), Is.EqualTo(5f));

            hero.SetPositionAndRotation(new Vector3(0, -3.8f, -12), Quaternion.identity);
            Vector3 mouth = BiteResolver.Mouth(hero, grouper);
            Assert.That(Vector3.Distance(mouth, hero.TransformPoint(0, -.08f, .8f)), Is.LessThan(.001f));
            target.SetPositionAndRotation(mouth + Vector3.right * .2f + Vector3.forward * .08f, hero.rotation);
            grouper.biteReach = .01f;
            Assert.That(BiteResolver.TryGetBiteContact(hero, grouper, mouth, mouth, target, chromis, out _, out _), Is.False);
            grouper.biteReach = .4f;
            Assert.That(BiteResolver.TryGetBiteContact(hero, grouper, mouth, mouth, target, chromis, out _, out _), Is.True);

            Call(dive, "Bite", school[3], mouth);
            Assert.That(Read(school[3], "hp"), Is.EqualTo(25));
            Assert.That(Read(school[4], "hp"), Is.EqualTo(36));
            Assert.That(chromis.spawnHealth, Is.EqualTo(36));

            typeof(Dive).GetField("gut", Members).SetValue(dive, .5f);
            Call(dive, "AdvanceDigestion", 1f, false);
            Assert.That((float)Read(dive, "gut"), Is.EqualTo(.3f).Within(.0001f));
            Assert.That((float)Read(dive, "digested"), Is.EqualTo(.2f).Within(.0001f));
        }
        finally
        {
            profiles[3] = originalGrouper;
            profiles[0] = originalChromis;
            Object.Destroy(grouper);
            Object.Destroy(chromis);
        }

        yield return new ExitPlayMode();
    }

    [Test]
    public void SwallowPolicyRequiresDietStageSizeAndClearWater()
    {
        SpeciesDefinition grouper = SpeciesDefinition.LoadNursery("Grouper");
        SpeciesDefinition clownfish = SpeciesDefinition.LoadNursery("Clownfish");
        SpeciesDefinition chromis = SpeciesDefinition.LoadNursery("Chromis");
        SpeciesDefinition juvenile = SpeciesDefinition.LoadNursery("JuvenileChromis");
        var consumer = new GameObject("Consumer").transform;
        var prey = new GameObject("Prey").transform;
        var reef = new GameObject("Reef").transform;
        try
        {
            consumer.position = new Vector3(0, -3.8f, -12);
            prey.position = BiteResolver.Mouth(consumer, grouper) + Vector3.forward * .11f;
            prey.localScale = Vector3.one * .28f;
            Assert.That(FoodSystem.CanSwallow(consumer, grouper, prey, juvenile, 1, true, 1, out _), Is.True);
            Assert.That(FoodSystem.CanSwallow(consumer, grouper, prey, juvenile, 1, false, 1, out _), Is.False);
            Assert.That(FoodSystem.CanSwallow(consumer, grouper, prey, juvenile, 1, true, 0, out _), Is.False);
            Assert.That(FoodSystem.CanSwallow(consumer, clownfish, prey, juvenile, 1, true, 1, out _), Is.False);

            prey.localScale = Vector3.one * .4f;
            Assert.That(FoodSystem.CanSwallow(consumer, grouper, prey, chromis, 2, false, 3, out _), Is.False);
            Assert.That(FoodSystem.CanSwallow(consumer, grouper, prey, chromis, 3, false, 3, out _), Is.True);
            prey.localScale = Vector3.one * .6f;
            Assert.That(FoodSystem.CanSwallow(consumer, grouper, prey, chromis, 3, false, 3, out _), Is.False);

            prey.localScale = Vector3.one * .28f;
            reef.position = consumer.position + Vector3.forward * .5f;
            reef.gameObject.layer = 8;
            reef.gameObject.AddComponent<BoxCollider>().size = new Vector3(1, 1, .03f);
            Physics.SyncTransforms();
            Assert.That(FoodSystem.CanSwallow(consumer, grouper, prey, juvenile, 1, true, 1, out _), Is.False);
        }
        finally
        {
            Object.DestroyImmediate(reef.gameObject);
            Object.DestroyImmediate(prey.gameObject);
            Object.DestroyImmediate(consumer.gameObject);
        }
    }

    static object Read(object owner, string field) => owner.GetType().GetField(field, Members).GetValue(owner);

    static float Pace(object player) => (float)player.GetType().GetProperty("Pace", Members).GetValue(player);

    static void Call(object owner, string method, params object[] args) =>
        owner.GetType().GetMethod(method, Members).Invoke(owner, args);
}
