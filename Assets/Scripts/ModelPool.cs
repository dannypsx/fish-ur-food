using System;
using Unity.Profiling;
using UnityEngine;
using UnityEngine.Pool;
using Object = UnityEngine.Object;

internal sealed class ModelPool : IDisposable
{
    static readonly ProfilerMarker CreateMarker = new ProfilerMarker("FishUrFood.Pool.CreateModel");
    readonly ObjectPool<Transform> entries;
    readonly Material material;

    internal ModelPool(Material material, int maxInactive)
    {
        this.material = material;
        entries = new ObjectPool<Transform>(Create, actionOnRelease: Hide, actionOnDestroy: Destroy,
            maxSize: maxInactive);
    }

    internal Transform Rent(string name, Mesh mesh, Vector3 position, float scale = 1)
    {
        Transform model = entries.Get();
        model.name = name;
        model.GetComponent<MeshFilter>().sharedMesh = mesh;
        model.GetComponent<MeshRenderer>().SetPropertyBlock(null);
        model.SetPositionAndRotation(position, Quaternion.identity);
        model.localScale = Vector3.one * scale;
        model.gameObject.SetActive(true);
        return model;
    }

    internal void Release(Transform model)
    {
        if (model) entries.Release(model);
    }

    internal int CountAll => entries.CountAll;

    public void Dispose() => entries.Dispose();

    Transform Create()
    {
        using var measurement = CreateMarker.Auto();
        Transform model = LagoonWorld.Model("Pooled model", null, material).transform;
        model.gameObject.SetActive(false);
        return model;
    }

    static void Hide(Transform model) => model.gameObject.SetActive(false);

    static void Destroy(Transform model)
    {
        if (model) Object.Destroy(model.gameObject);
    }
}
