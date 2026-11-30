using System.Collections;
using System.Reflection;
using NUnit.Framework;
using UnityEngine;
using UnityEngine.TestTools;
using Object = UnityEngine.Object;

// #118: the rock swim-through beside the clownfish shelter.
public sealed class NurserySwimThroughTests
{
    const BindingFlags Members = BindingFlags.Instance | BindingFlags.Static | BindingFlags.Public | BindingFlags.NonPublic;
    const int ReefMask = 1 << 8;
    const float StageOneClownfish = .8f, SmallestHind = 1.02f, ChasingHind = 1.65f;
    const float Step = 1 / 60f;

    static Vector3 ShelterEnd => LagoonWorld.SwimThroughShelterEnd;
    static Vector3 OpenEnd => LagoonWorld.SwimThroughOpenEnd;
    static Vector3 Inward => (ShelterEnd - OpenEnd).normalized;

    [UnityTest]
    public IEnumerator StageOneClownfishSwimsThroughWhileHindsMustGoAround()
    {
        yield return new EnterPlayMode();
        Dive dive = Object.FindFirstObjectByType<Dive>();
        Assert.That(dive, Is.Not.Null);
        yield return null;

        Call(dive, "BeginHighlighted");
        var hero = (Transform)Read(dive, "hero");
        var camera = (ChaseCamera)Read(dive, "chaseCamera");
        Assert.That(hero.localScale.x, Is.EqualTo(StageOneClownfish).Within(.001f), "Nursery starts as a stage-1 clownfish");

        var rock = GameObject.Find(LagoonWorld.SwimThroughName);
        Assert.That(rock, Is.Not.Null);
        Assert.That(rock.layer, Is.EqualTo(8));
        Assert.That(rock.GetComponent<MeshCollider>().sharedMesh, Is.SameAs(rock.GetComponent<MeshFilter>().sharedMesh));

        // The shelter end opens onto the shelter, in sight of it.
        var nest = (Vector3)typeof(Dive).GetProperty("NestPoint", Members).GetValue(null);
        Assert.That(Vector3.Distance(ShelterEnd, nest), Is.LessThan(1.8f));
        Assert.That(LagoonWorld.BlocksSight(ShelterEnd - Inward * .1f, nest), Is.False);

        // Stage-1 clownfish: in from open water (also a little off the axis) and back out, camera never in rock.
        Vector3 across = Vector3.Cross(Vector3.up, Inward);
        foreach (Vector3 offset in new[] { Vector3.zero, across * .15f, -across * .15f, Vector3.up * .25f, Vector3.down * .25f })
        {
            AssertPasses(hero, camera, OpenEnd - Inward * 1.4f + offset, ShelterEnd + Inward * 1.4f, $"inward, offset {offset}");
            AssertPasses(hero, camera, ShelterEnd + Inward * 1.4f + offset, OpenEnd - Inward * 1.4f, $"outward, offset {offset}");
        }

        // Coral hinds: neither mouth fits them, and swimming at either mouth stops outside it.
        foreach (float scale in new[] { SmallestHind, ChasingHind })
        {
            foreach (Vector3 mouth in new[] { ShelterEnd, OpenEnd })
                foreach (Vector3 heading in new[] { Inward, -Inward })
                    Assert.That(LagoonWorld.CanFit(mouth, heading, scale), Is.False, $"hind {scale} fits in the mouth at {mouth}");
            AssertStopsAtMouth(OpenEnd - Inward * 2.2f, Inward, OpenEnd, scale);
            AssertStopsAtMouth(ShelterEnd + Inward * 2.2f, -Inward, ShelterEnd, scale);
        }

        // Swimming at the rock from the side never moves the fish through it.
        Vector3 middle = Vector3.Lerp(ShelterEnd, OpenEnd, .5f);
        foreach (Vector3 approach in new[] { middle - across * 2.4f, middle + across * 2.4f, middle + Vector3.up * 2.6f })
        {
            Vector3 heading = (middle - approach).normalized;
            Vector3 position = LagoonWorld.FindOpenWater(approach, StageOneClownfish);
            for (int i = 0; i < 240; i++)
            {
                Vector3 next = LagoonWorld.Swim(position, position + heading * 7 * Step, heading, StageOneClownfish);
                Assert.That(LagoonWorld.BlocksSight(position, next), Is.False, "moved through the rock");
                position = next;
            }
        }

        yield return new ExitPlayMode();
    }

    static void AssertPasses(Transform hero, ChaseCamera camera, Vector3 from, Vector3 to, string label)
    {
        Vector3 heading = (to - from).normalized;
        float scale = hero.localScale.x;
        hero.SetPositionAndRotation(from, Quaternion.LookRotation(heading));
        Assert.That(LagoonWorld.CanFit(from, heading, scale), Is.True, $"{label}: start is blocked");
        camera.Reset(hero, hero.position + heading * scale);
        for (int i = 0; i < 300; i++)
        {
            hero.position = LagoonWorld.Swim(hero.position, hero.position + heading * 3.7f * Step, heading, scale);
            camera.Follow(hero, hero.position + heading * scale, 0, 1 - Mathf.Exp(-Step * 9));
            Vector3 eye = camera.View.transform.position;
            Assert.That(LagoonWorld.BlocksSight(hero.position + Vector3.up * .26f, eye), Is.False, $"{label}: camera behind rock");
            Assert.That(Physics.CheckSphere(eye, camera.View.nearClipPlane, ReefMask, QueryTriggerInteraction.Ignore), Is.False,
                $"{label}: camera inside rock");
            if (Vector3.Dot(hero.position - to, heading) >= 0) return;
        }
        Assert.Fail($"{label}: stuck at {hero.position}");
    }

    static void AssertStopsAtMouth(Vector3 from, Vector3 heading, Vector3 mouth, float scale)
    {
        Vector3 position = LagoonWorld.FindOpenWater(from, scale);
        Assert.That(Vector3.Distance(position, from), Is.LessThan(.01f), $"hind {scale}: start is blocked");
        for (int i = 0; i < 300; i++)
            position = LagoonWorld.Swim(position, position + heading * 7 * Step, heading, scale);
        Assert.That(Vector3.Dot(position - mouth, heading), Is.LessThan(0), $"hind {scale} got into the bore at {position}");
    }

    static object Read(object owner, string name) => owner.GetType().GetField(name, Members).GetValue(owner);
    static void Call(object owner, string name, params object[] args) => owner.GetType().GetMethod(name, Members).Invoke(owner, args);
}
