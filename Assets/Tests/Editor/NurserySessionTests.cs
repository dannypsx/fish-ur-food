using System;
using System.Collections;
using System.Reflection;
using NUnit.Framework;
using UnityEngine;
using UnityEngine.TestTools;
using Object = UnityEngine.Object;

public sealed class NurserySessionTests
{
    const BindingFlags Members = BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic;

    [UnityTest]
    public IEnumerator BothSpeciesKeepTheirCameraMovementAndRoundTransitions()
    {
        yield return new EnterPlayMode();

        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        object session = Read(dive, "session");
        object player = Read(dive, "player");
        var hero = (Transform)Read(dive, "hero");
        var camera = (Camera)Property(Read(dive, "chaseCamera"), "View");
        Assert.That(Property(session, "Current").ToString(), Is.EqualTo("Title"));
        Assert.That(camera.fieldOfView, Is.EqualTo(52f));

        Begin(dive, "Clownfish");
        Assert.That(camera.fieldOfView, Is.EqualTo(69f));
        Assert.That(hero.localScale.x, Is.EqualTo(.8f));
        CheckMovementAndCamera(dive, player, hero, camera);

        Vector3 pausedAt = hero.position;
        Call(session, "TogglePause");
        Call(dive, "Update");
        Assert.That(Property(session, "Current").ToString(), Is.EqualTo("Paused"));
        Assert.That(hero.position, Is.EqualTo(pausedAt));
        Call(session, "ResumeOrRetry");
        Assert.That(hero.position, Is.EqualTo(pausedAt));

        // Drive the actual nest and feeding rules from the grown fish checkpoint.
        Write(dive, "level", 2);
        var nestPoint = (Vector3)typeof(Dive).GetProperty("NestPoint",
            BindingFlags.NonPublic | BindingFlags.Static).GetValue(null);
        hero.position = nestPoint;
        Call(dive, "UpdateBrood", 0f, true);
        Assert.That(Read(dive, "nest").ToString(), Is.EqualTo("Eggs"));
        Call(dive, "UpdateBrood", 15f, false);
        Write(dive, "provisions", 3);
        for (int feed = 0; feed < 3; feed++) Call(dive, "UpdateBrood", 0f, true);
        Assert.That(Property(session, "Current").ToString(), Is.EqualTo("Won"));
        Call(session, "ResumeOrRetry");
        Assert.That(Read(dive, "nest").ToString(), Is.EqualTo("Complete"));

        Call(session, "ShowSpeciesPicker");
        Begin(dive, "Grouper");
        Assert.That(camera.fieldOfView, Is.EqualTo(69f));
        Assert.That(hero.localScale.x, Is.EqualTo(1.02f));
        Assert.That(Property(player, "Pace"), Is.EqualTo(0f));
        CheckMovementAndCamera(dive, player, hero, camera);

        // The normal dive update ends the round when health runs out.
        Write(dive, "health", -100f);
        Call(dive, "Update");
        Assert.That(Property(session, "Current").ToString(), Is.EqualTo("Dead"));
        Call(session, "ResumeOrRetry");
        Assert.That(Property(session, "Current").ToString(), Is.EqualTo("Dive"));
        Assert.That(Read(dive, "health"), Is.EqualTo(100f));
        Assert.That(Property(player, "Pace"), Is.EqualTo(0f));

        // Hold the existing den after the guard leaves. Losing access restarts the timer.
        Write(dive, "level", 3);
        Write(dive, "guardRetreated", true);
        var den = (Vector3)Read(dive, "denPoint");
        hero.position = den;
        Call(dive, "UpdateDen", 11f);
        Assert.That(Property(session, "Current").ToString(), Is.EqualTo("Dive"));
        hero.position = den + Vector3.right * 5;
        Call(dive, "UpdateDen", 1f);
        Assert.That(Read(dive, "denHoldTime"), Is.EqualTo(0f));
        hero.position = den;
        Call(dive, "UpdateDen", 12f);
        Assert.That(Property(session, "Current").ToString(), Is.EqualTo("Won"));

        yield return new ExitPlayMode();
    }

    static void CheckMovementAndCamera(Dive dive, object player, Transform hero, Camera camera)
    {
        var origin = new Vector3(0, -1.5f, -12);
        hero.SetPositionAndRotation(origin, Quaternion.identity);
        var wall = new GameObject("Nursery test reef");
        wall.layer = 8;
        try
        {
            BoxCollider collider = wall.AddComponent<BoxCollider>();
            collider.size = new Vector3(8f, 5f, .1f);
            wall.transform.position = origin + Vector3.forward * 1.4f;
            Physics.SyncTransforms();

            for (int frame = 0; frame < 20; frame++)
            {
                Call(player, "Accelerate", 1f, false, .05f);
                Call(player, "Swim", 0f, .05f);
            }
            Assert.That(hero.position.z, Is.GreaterThan(origin.z + .3f));
            Assert.That(hero.position.z, Is.LessThan(wall.transform.position.z));
            Assert.That(LagoonWorld.CanFit(hero.position, hero.forward, hero.localScale.x), Is.True);
            float oldScale = hero.localScale.x;
            Call(player, "Grow", oldScale * 1.5f);
            Assert.That(hero.localScale.x, Is.EqualTo(oldScale));

            hero.position = origin;
            wall.transform.position = origin - Vector3.forward * 1.4f;
            Physics.SyncTransforms();
            object chase = Read(dive, "chaseCamera");
            Vector3 mouth = BiteResolver.Mouth(hero, (SpeciesDefinition)Property(dive, "PlayerProfile"));
            Call(chase, "Follow", hero, mouth, 0f, 1f);
            Assert.That(camera.transform.position.z, Is.GreaterThan(wall.transform.position.z));

            collider.enabled = false;
            Physics.SyncTransforms();
            Call(chase, "Follow", hero, mouth, 0f, 1f);
            Assert.That(camera.transform.position.z, Is.LessThan(wall.transform.position.z));
        }
        finally
        {
            Object.DestroyImmediate(wall);
        }
    }

    static void Begin(Dive dive, string species)
    {
        Type type = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
        Call(dive, "Begin", Enum.Parse(type, species));
    }

    static object Read(object owner, string name) => owner.GetType().GetField(name, Members).GetValue(owner);
    static void Write(object owner, string name, object value) => owner.GetType().GetField(name, Members).SetValue(owner, value);
    static object Property(object owner, string name) => owner.GetType().GetProperty(name, Members).GetValue(owner);
    static void Call(object owner, string name, params object[] args) =>
        owner.GetType().GetMethod(name, Members).Invoke(owner, args);
}
