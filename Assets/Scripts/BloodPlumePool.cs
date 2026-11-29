using System;
using System.Collections.Generic;
using Unity.Profiling;
using UnityEngine;
using UnityEngine.Pool;
using Object = UnityEngine.Object;

internal sealed class BloodPlumePool : IDisposable
{
    static readonly ProfilerMarker CreateMarker = new ProfilerMarker("FishUrFood.Pool.CreatePlume");
    readonly ObjectPool<ParticleSystem> entries;
    readonly List<(ParticleSystem plume, float returnAt)> active = new List<(ParticleSystem, float)>();
    Material material;

    internal BloodPlumePool()
    {
        entries = new ObjectPool<ParticleSystem>(Create, actionOnRelease: Hide, actionOnDestroy: Destroy, maxSize: 32);
    }

    internal int CountAll => entries.CountAll;

    internal void Emit(Vector3 position)
    {
        ParticleSystem plume = entries.Get();
        plume.transform.position = position;
        plume.gameObject.SetActive(true);
        plume.Play();
        plume.Emit(15);
        active.Add((plume, Time.time + 1));
    }

    internal void Advance(float now)
    {
        for (int i = active.Count - 1; i >= 0; i--)
        {
            if (now < active[i].returnAt) continue;
            entries.Release(active[i].plume);
            active.RemoveAt(i);
        }
    }

    internal void Clear()
    {
        foreach (var entry in active)
            if (entry.plume) entries.Release(entry.plume);
        active.Clear();
    }

    public void Dispose()
    {
        Clear();
        entries.Dispose();
        if (material) Object.Destroy(material);
    }

    ParticleSystem Create()
    {
        using var measurement = CreateMarker.Auto();
        var plume = new GameObject("Blood plume").AddComponent<ParticleSystem>();
        plume.Stop(true, ParticleSystemStopBehavior.StopEmittingAndClear);
        var main = plume.main;
        main.playOnAwake = false;
        main.loop = false;
        main.startLifetime = .66f;
        main.startSize = .12f;
        main.startSpeed = .48f;
        main.startColor = new Color(.57f, .055f, .12f, .68f);
        if (!material) material = new Material(Resources.Load<Shader>("Plume"));
        plume.GetComponent<ParticleSystemRenderer>().sharedMaterial = material;
        var emission = plume.emission;
        emission.rateOverTime = 0;
        plume.gameObject.SetActive(false);
        return plume;
    }

    static void Hide(ParticleSystem plume)
    {
        plume.Stop(true, ParticleSystemStopBehavior.StopEmittingAndClear);
        plume.gameObject.SetActive(false);
    }

    static void Destroy(ParticleSystem plume)
    {
        if (plume) Object.Destroy(plume.gameObject);
    }
}
