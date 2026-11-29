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

        Profiler.maxUsedMemory = 32 * 1024 * 1024;
        Profiler.logFile = Path.Combine(destination, "NurseryAI.raw");
        Profiler.enableBinaryLog = true;
        Profiler.enabled = true;
        try
        {
            using var output = new StreamWriter(Path.Combine(destination, "NurseryAI.csv"));
            output.WriteLine("sample,calls,cpu_ms");
            int lastStep = dive.BenchmarkStep;
            for (int frame = 1; frame <= CaptureFrames; frame++)
            {
                yield return null;
                if (dive.BenchmarkFishCount != FishCount || dive.BenchmarkStep != lastStep + 1)
                {
                    Debug.LogError($"Nursery AI sample {frame} expected {FishCount} fish and step {lastStep + 1}, " +
                        $"but got {dive.BenchmarkFishCount} fish and step {dive.BenchmarkStep}.");
                    Application.Quit(2);
                    yield break;
                }
                lastStep = dive.BenchmarkStep;
                output.WriteLine(FormattableString.Invariant($"{frame},1,{dive.BenchmarkStepMilliseconds:F6}"));
            }

            Debug.Log($"Nursery AI benchmark recorded {CaptureFrames} frames with {FishCount} fish " +
                $"at {Screen.width}x{Screen.height} on {SystemInfo.processorType} and {SystemInfo.graphicsDeviceName}.");
        }
        finally
        {
            Profiler.enabled = false;
            Profiler.logFile = "";
        }
        Application.Quit();
    }
}
#endif
