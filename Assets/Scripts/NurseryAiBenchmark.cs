#if DEVELOPMENT_BUILD
using System;
using System.Collections;
using System.IO;
using UnityEngine;
using UnityEngine.Profiling;

internal sealed class NurseryAiBenchmark : MonoBehaviour
{
    const int FishCount = 80;
    const int WarmupFrames = 180;
    const int CaptureFrames = 900;
    const int DiagnosticFrames = 180;
    string destination;

    [RuntimeInitializeOnLoadMethod(RuntimeInitializeLoadType.AfterSceneLoad)]
    static void Attach()
    {
        string[] flags = Environment.GetCommandLineArgs();
        int index = Array.IndexOf(flags, "-nursery-ai-benchmark");
        if (index < 0) return;
        if (index + 1 >= flags.Length)
        {
            Debug.LogError("Pass an output directory after -nursery-ai-benchmark.");
            Application.Quit(2);
            return;
        }
        var benchmark = new GameObject("Nursery AI benchmark").AddComponent<NurseryAiBenchmark>();
        benchmark.destination = Path.GetFullPath(flags[index + 1]);
    }

    IEnumerator Start()
    {
        yield return null;
        Dive dive = FindFirstObjectByType<Dive>();
        if (!dive)
        {
            Debug.LogError("Nursery AI benchmark requires the Dive scene.");
            Application.Quit(2);
            yield break;
        }

        Directory.CreateDirectory(destination);
        Application.runInBackground = true;
        QualitySettings.vSyncCount = 0;
        Application.targetFrameRate = 60;
        dive.PrepareAiBenchmark(FishCount);
        for (int frame = 0; frame < WarmupFrames; frame++) yield return null;

        // Keep binary trace I/O outside the timed sample. The trace still uses the same live run.
        var timings = new double[CaptureFrames];
        int lastStep = dive.BenchmarkStep;
        for (int frame = 0; frame < timings.Length; frame++)
        {
            yield return null;
            if (dive.BenchmarkFishCount != FishCount || dive.BenchmarkStep != lastStep + 1)
            {
                Debug.LogError($"Nursery AI sample {frame + 1} expected {FishCount} fish and step {lastStep + 1}, " +
                    $"but got {dive.BenchmarkFishCount} fish and step {dive.BenchmarkStep}.");
                Application.Quit(2);
                yield break;
            }
            lastStep = dive.BenchmarkStep;
            timings[frame] = dive.BenchmarkStepMilliseconds;
        }

        Profiler.maxUsedMemory = 32 * 1024 * 1024;
        Profiler.logFile = Path.Combine(destination, "NurseryAI.raw");
        Profiler.enableBinaryLog = true;
        Profiler.enabled = true;
        try
        {
            for (int frame = 0; frame < DiagnosticFrames; frame++) yield return null;
        }
        finally
        {
            Profiler.enabled = false;
            Profiler.logFile = "";
        }

        using (var output = new StreamWriter(Path.Combine(destination, "NurseryAI.csv")))
        {
            output.WriteLine("sample,calls,cpu_ms");
            for (int i = 0; i < timings.Length; i++)
                output.WriteLine(FormattableString.Invariant($"{i + 1},1,{timings[i]:F6}"));
        }
        Debug.Log($"Nursery AI benchmark recorded {timings.Length} frames with {FishCount} fish " +
            $"at {Screen.width}x{Screen.height}, using {SystemInfo.graphicsDeviceType}, " +
            $"on {SystemInfo.processorType} and {SystemInfo.graphicsDeviceName}.");
        Application.Quit();
    }
}
#endif
