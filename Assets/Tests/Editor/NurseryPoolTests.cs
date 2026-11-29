using System;
using System.Collections;
using System.Collections.Generic;
using System.Reflection;
using NUnit.Framework;
using UnityEngine;
using UnityEngine.TestTools;
using Object = UnityEngine.Object;

public sealed class NurseryPoolTests
{
    const BindingFlags Members = BindingFlags.Instance | BindingFlags.NonPublic | BindingFlags.Public;

    [UnityTest]
    public IEnumerator ReusedModelsKeepOneClaimAndTheOriginalCatch()
    {
        yield return new EnterPlayMode();
        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        Type species = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
        Call(dive, "Begin", Enum.Parse(species, "Grouper"));
        var hero = (Transform)Read(dive, "hero");
        var food = (FoodSystem)Read(dive, "food");
        var profile = (SpeciesDefinition)typeof(Dive).GetProperty("PlayerProfile", Members).GetValue(dive);
        hero.SetPositionAndRotation(new Vector3(0, -1.5f, -12), Quaternion.identity);
        food.Clear();

        object old = Call(dive, "Spawn", 0, hero.position + Vector3.right, false);
        var model = (Transform)Read(old, "model");
        var renderer = (MeshRenderer)Read(old, "renderer");
        Vector3 spot = BiteResolver.Mouth(hero, profile) + Vector3.forward * .08f;
        food.Drop(spot, SpeciesDefinition.Food.Flesh, old);
        FoodSystem.Piece stale = food.FindNear(hero, profile);
        Assert.That(stale, Is.Not.Null);
        Call(dive, "SetJaw", renderer, 1f);
        model.rotation = Quaternion.Euler(0, 50, 0);
        Call(dive, "Remove", old);
        Assert.That(model.gameObject.activeSelf, Is.False);
        Assert.That(old.GetType().GetProperty("Dead", Members).GetValue(old), Is.EqualTo(true));

        object fresh = Call(dive, "Spawn", 3, hero.position + Vector3.left, false);
        Assert.That(Read(fresh, "model"), Is.SameAs(model));
        var grid = (FishSpatialGrid)Read(dive, "schoolGrid");
        var candidates = new List<FishAI>();
        grid.Collect(model.position, 8, candidates);
        Assert.That(candidates.Contains((FishAI)fresh), Is.True);
        Assert.That(candidates.Contains((FishAI)old), Is.False);
        Assert.That(Read(fresh, "hp"), Is.EqualTo(profile.spawnHealth));
        Assert.That(model.localScale.x, Is.EqualTo(profile.spawnScale));
        Assert.That(model.rotation, Is.EqualTo(Quaternion.identity));
        var pose = new MaterialPropertyBlock();
        renderer.GetPropertyBlock(pose);
        Assert.That(pose.GetFloat(Shader.PropertyToID("_JawOpen")), Is.Zero);
        Assert.That(food.HasPieceFrom(old), Is.True);
        Assert.That(food.HasPieceFrom(fresh), Is.False);

        float gut = 0;
        Assert.That(food.TryEat(hero, profile, stale, ref gut), Is.True);
        Assert.That(stale.Model.gameObject.activeSelf, Is.False);
        food.Drop(spot, SpeciesDefinition.Food.Flesh, fresh);
        FoodSystem.Piece next = food.FindNear(hero, profile);
        Assert.That(next.Model, Is.SameAs(stale.Model));
        Assert.That(next.Life, Is.EqualTo(65f));
        Assert.That(food.HasPieceFrom(fresh), Is.True);
        Assert.That(food.HasPieceFrom(old), Is.False);
        Assert.That(food.TryEat(hero, profile, stale, ref gut), Is.False);
        Assert.That(gut, Is.EqualTo(FoodSystem.PortionAmount));
        Assert.That(food.TryEat(hero, profile, next, ref gut), Is.True);
        Assert.That(gut, Is.EqualTo(2 * FoodSystem.PortionAmount));

        food.Drop(spot, SpeciesDefinition.Food.Plankton);
        FoodSystem.Piece plankton = food.FirstPlankton();
        food.Advance(65);
        Assert.That(food.Count, Is.Zero);
        Assert.That(plankton.Model.gameObject.activeSelf, Is.False);

        yield return new ExitPlayMode();
    }

    [UnityTest]
    public IEnumerator PlumePoolClearsParticlesAndReusesAfterExpiry()
    {
        yield return new EnterPlayMode();

        using (var pool = new BloodPlumePool())
        {
            pool.Emit(Vector3.down);
            Assert.That(pool.CountAll, Is.EqualTo(1));
            ParticleSystem first = GameObject.Find("Blood plume").GetComponent<ParticleSystem>();
            pool.Advance(Time.time + 1.01f);
            Assert.That(first.gameObject.activeSelf, Is.False);
            Assert.That(first.particleCount, Is.Zero);
            pool.Emit(Vector3.up);
            Assert.That(pool.CountAll, Is.EqualTo(1));
            Assert.That(first.gameObject.activeSelf, Is.True);
            Assert.That(first.transform.position, Is.EqualTo(Vector3.up));
            pool.Clear();
            Assert.That(first.gameObject.activeSelf, Is.False);
        }

        yield return new ExitPlayMode();
    }

    static object Read(object owner, string field) => owner.GetType().GetField(field, Members).GetValue(owner);

    static object Call(Dive dive, string method, params object[] args) =>
        typeof(Dive).GetMethod(method, Members).Invoke(dive, args);
}
