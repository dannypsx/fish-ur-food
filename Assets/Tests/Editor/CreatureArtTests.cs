using NUnit.Framework;
using UnityEngine;
using Object = UnityEngine.Object;

public sealed class CreatureArtTests
{
    static Shader Textured => Resources.Load<Shader>("LagoonTextured");

    [Test]
    public void CoralHindLoadsWithLighterLodsThatLineUp()
    {
        var art = CreatureArt.Load("cephalopholis_miniata", Textured);
        Assert.That(art, Is.Not.Null);
        Assert.That(art.lods, Is.Not.Null.And.Length.EqualTo(3));
        Assert.That(art.lods[0], Is.SameAs(art.mesh));
        for (int i = 1; i < art.lods.Length; i++)
        {
            Mesh lod = art.lods[i];
            Assert.That(lod.triangles.Length, Is.LessThan(art.lods[i - 1].triangles.Length), $"LOD{i} is not lighter");
            Assert.That(lod.subMeshCount, Is.EqualTo(art.materials.Length), $"LOD{i} submeshes do not match the materials");
            for (int s = 0; s < lod.subMeshCount; s++)
                Assert.That(lod.GetTriangles(s).Length, Is.GreaterThan(0), $"LOD{i} submesh {s} is empty");
            Assert.That(lod.bounds.max.z, Is.EqualTo(CreatureArt.SnoutZ).Within(.03f), $"LOD{i} snout moved");
            Assert.That(lod.bounds.min.z, Is.EqualTo(art.mesh.bounds.min.z).Within(.05f), $"LOD{i} tail moved");
        }
    }

    [Test]
    public void CoralHindSwimsAtItsMotionSpecBeat()
    {
        var art = CreatureArt.Load("cephalopholis_miniata", Textured);
        Assert.That(art.swimRate, Is.EqualTo(2 * Mathf.PI * .75f).Within(.001f));
        Assert.That(art.swimScale, Is.InRange(.4f, .7f), "0.18 BL peak-to-peak should be about half the default wave");
        foreach (var material in art.materials)
        {
            Assert.That(material.GetFloat("_SwimRate"), Is.EqualTo(art.swimRate));
            Assert.That(material.GetFloat("_SwimScale"), Is.EqualTo(art.swimScale));
        }
    }

    [Test]
    public void ClownfishWithoutSpecOrLodsKeepsTheDefaultSwim()
    {
        var art = CreatureArt.Load("amphiprion_ocellaris", Textured);
        Assert.That(art, Is.Not.Null);
        Assert.That(art.lods, Is.Null);
        Assert.That(art.swimRate, Is.EqualTo(CreatureArt.DefaultSwimRate));
        Assert.That(art.swimScale, Is.EqualTo(CreatureArt.DefaultSwimScale));
    }

    [Test]
    public void CruiseNumbersAreReadEvenWithNullFields()
    {
        const string json = "{\"cruise\": {\"tail_beat_hz\": 0.75, \"tail_amplitude_pp_bl\": 0.18, \"speed_bl_per_s\": null},"
            + " \"burst\": {\"tail_beat_hz\": 1.5}}";
        Assert.That(CreatureArt.TryReadCruise(json, out float hz, out float pp), Is.True);
        Assert.That(hz, Is.EqualTo(.75f));
        Assert.That(pp, Is.EqualTo(.18f));
        Assert.That(CreatureArt.TryReadCruise("{\"cruise\": {\"tail_beat_hz\": null}}", out _, out _), Is.False);
    }

    [Test]
    public void LodChoiceFollowsScreenHeightWithHysteresis()
    {
        Assert.That(CreatureLod.Select(.50f, 0, 3), Is.EqualTo(0));
        Assert.That(CreatureLod.Select(.20f, 0, 3), Is.EqualTo(1));
        Assert.That(CreatureLod.Select(.05f, 0, 3), Is.EqualTo(2));
        Assert.That(CreatureLod.Select(.05f, 0, 2), Is.EqualTo(1), "only as many levels as meshes");
        Assert.That(CreatureLod.Select(.32f, 1, 3), Is.EqualTo(1), "just above the threshold keeps LOD1");
        Assert.That(CreatureLod.Select(.36f, 1, 3), Is.EqualTo(0));
        float closeUp = CreatureLod.ScreenHeight(CreatureArt.Length, 4f, 69f);
        Assert.That(CreatureLod.Select(closeUp, 0, 3), Is.EqualTo(0), "the chase-camera distance stays at LOD0");
    }

    [Test]
    public void PooledFishTurnLodSwappingOnAndOff()
    {
        var art = CreatureArt.Load("cephalopholis_miniata", Textured);
        var pool = new ModelPool(new Material(Shader.Find("Unlit/Color")), 4);
        try
        {
            Transform withLods = pool.Rent("hind", art.mesh, Vector3.zero, 1, art.materials, art.lods);
            Assert.That(withLods.GetComponent<CreatureLod>().enabled, Is.True);
            pool.Release(withLods);
            Transform plain = pool.Rent("plain", art.mesh, Vector3.zero);
            Assert.That(plain.GetComponent<CreatureLod>().enabled, Is.False);
            Assert.That(plain.GetComponent<MeshFilter>().sharedMesh, Is.SameAs(art.mesh));
            pool.Release(plain);
        }
        finally
        {
            // pool.Dispose() uses Object.Destroy, which edit mode does not allow
            foreach (var lod in Object.FindObjectsByType<CreatureLod>(FindObjectsInactive.Include, FindObjectsSortMode.None))
                Object.DestroyImmediate(lod.gameObject);
        }
    }
}
