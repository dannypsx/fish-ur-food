#if DEVELOPMENT_BUILD
using System;
using System.Collections;
using System.Collections.Generic;
using System.IO;
using System.Reflection;
using Unity.Profiling;
using UnityEngine;
using UnityEngine.Profiling;
using Stopwatch = System.Diagnostics.Stopwatch;

internal sealed class NurseryPoolStress : MonoBehaviour
{
    const BindingFlags Members = BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic;
    const int Steps = 12000;
    const int TraceSteps = 200;
    const float StepSeconds = .05f;
    static readonly ProfilerMarker ExerciseMarker = new ProfilerMarker("FishUrFood.Pool.StressExercise");
    string output;

    [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
    static void Attach()
    {
        string[] flags = Environment.GetCommandLineArgs();
        int index = Array.IndexOf(flags, "-nursery-pool-stress");
        if (index < 0) return;
        if (index + 1 == flags.Length)
        {
            Debug.LogError("Pass an output directory after -nursery-pool-stress.");
            Application.Quit(2);
            return;
        }
        var probe = new GameObject("Nursery pool stress probe").AddComponent<NurseryPoolStress>();
        probe.output = Path.GetFullPath(flags[index + 1]);
    }

    IEnumerator Start()
    {
        yield return null;
        Dive dive = FindFirstObjectByType<Dive>();
        if (!dive)
        {
            Debug.LogError("Nursery pool stress requires the Dive scene.");
            Application.Quit(2);
            yield break;
        }
        Directory.CreateDirectory(output);
        var profiles = (SpeciesDefinition[])Field(dive, "species");
        profiles[3] = Instantiate(profiles[3]);
        profiles[3].playerHealth = 100000;
        Type species = typeof(Dive).GetNestedType("PlayerSpecies", BindingFlags.NonPublic);
        Method(dive, "Begin").Invoke(dive, new[] { Enum.Parse(species, "Grouper") });
        var food = (FoodSystem)Field(dive, "food");
        var hero = (Transform)Field(dive, "hero");
        hero.SetPositionAndRotation(new Vector3(0, -1.25f, -12), Quaternion.identity);
        foreach (object animal in (IList)Field(dive, "school"))
            animal.GetType().GetField("hp", Members).SetValue(animal, 100000);

        Application.runInBackground = true;
        Application.targetFrameRate = -1;
        QualitySettings.vSyncCount = 0;
        Time.captureDeltaTime = StepSeconds;
        MethodInfo spawn = Method(dive, "Spawn");
        MethodInfo remove = Method(dive, "Remove");
        MethodInfo blood = Method(dive, "Blood");
        var fishIds = new HashSet<int>();
        var foodIds = new HashSet<int>();
        int consumed = 0;
        int generation0 = GC.CollectionCount(0);
        double startedAt = Time.timeAsDouble;
        long elapsedTicks = 0;
        long startClock = Stopwatch.GetTimestamp();

        try
        {
            for (int step = 1; step <= Steps; step++)
            {
                yield return null;
                if (step == Steps - TraceSteps + 1)
                {
                    Profiler.maxUsedMemory = 32 * 1024 * 1024;
                    Profiler.logFile = Path.Combine(output, "NurseryPools.raw");
                    Profiler.enableBinaryLog = true;
                    Profiler.enabled = true;
                }
                if (step % 5 == 0)
                {
                    long start = Stopwatch.GetTimestamp();
                    using (ExerciseMarker.Auto())
                    {
                        object fish = spawn.Invoke(dive, new object[] { 0, hero.position + 4 * Vector3.right, false });
                        fishIds.Add(((Transform)Field(fish, "model")).GetInstanceID());
                        remove.Invoke(dive, new[] { fish });
                        Vector3 mouth = BiteResolver.Mouth(hero, profiles[3]);
                        food.Drop(mouth + .08f * hero.forward, SpeciesDefinition.Food.Flesh);
                        FoodSystem.Piece piece = food.FindNear(hero, profiles[3]);
                        if (piece != null)
                        {
                            foodIds.Add(piece.Model.GetInstanceID());
                            float gut = 0;
                            if (food.TryEat(hero, profiles[3], piece, ref gut)) consumed++;
                        }
                        blood.Invoke(dive, new object[] { mouth });
                    }
                    elapsedTicks += Stopwatch.GetTimestamp() - start;
                }
                if (step % 40 == 0)
                    food.Drop(new Vector3(24, -1, -28), SpeciesDefinition.Food.Plankton);
            }
        }
        finally
        {
            Profiler.enabled = false;
            Profiler.logFile = "";
        }

        double simulatedSeconds = Time.timeAsDouble - startedAt;
        double realSeconds = (Stopwatch.GetTimestamp() - startClock) / (double)Stopwatch.Frequency;
        double exerciseMilliseconds = elapsedTicks * 1000d / Stopwatch.Frequency / (Steps / 5);
        string[] rows = {
            "steps,simulated_seconds,wall_seconds,exercise_calls,avg_exercise_ms,fish_models_seen,eaten_food_models_seen,meals_claimed,gen0_collections,final_fish_pool,final_food_pool,final_plume_pool",
            FormattableString.Invariant($"{Steps},{simulatedSeconds:F3},{realSeconds:F3},{Steps / 5},{exerciseMilliseconds:F6},{fishIds.Count},{foodIds.Count},{consumed},{GC.CollectionCount(0) - generation0},{Count(Field(dive, "fishModels", false), "CountAll")},{Count(food, "ModelCount")},{Count(Field(dive, "plumePool", false), "CountAll")}")
        };
        File.WriteAllLines(Path.Combine(output, "NurseryPools.csv"), rows);
        bool valid = Math.Abs(simulatedSeconds - 600) < .2 && consumed == Steps / 5;
        if (valid) Debug.Log("Nursery pool stress finished all 12,000 updates and 2,400 food claims.");
        else Debug.LogError($"Unexpected stress workload: {simulatedSeconds:F3}s and {consumed} meals.");
        Application.Quit(valid ? 0 : 2);
    }

    static object Field(object owner, string name, bool required = true)
    {
        FieldInfo field = owner.GetType().GetField(name, Members);
        if (field == null && required) throw new MissingFieldException(owner.GetType().Name, name);
        return field?.GetValue(owner);
    }

    static MethodInfo Method(object owner, string name) => owner.GetType().GetMethod(name, Members);

    static string Count(object owner, string name) =>
        owner?.GetType().GetProperty(name, Members)?.GetValue(owner)?.ToString() ?? "";
}
#endif
