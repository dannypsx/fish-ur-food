using UnityEditor;
using UnityEditor.Build.Reporting;
using System.IO;

public static class BuildDive {
    [MenuItem("FISH UR FOOD/Build Windows Demo")]
    public static void Windows() => BuildWindows("Build", BuildOptions.None);

    [MenuItem("FISH UR FOOD/Build AI Benchmark")]
    public static void WindowsAiBenchmark() => BuildWindows("Build/AiBenchmark", BuildOptions.Development);

    static void BuildWindows(string output, BuildOptions buildOptions)
    {
        Directory.CreateDirectory(output);
        var options = new BuildPlayerOptions
        {
            scenes = new[] { "Assets/Scenes/Nursery.unity" },
            locationPathName = Path.Combine(output, "FishUrFood.exe"),
            target = BuildTarget.StandaloneWindows64,
            options = buildOptions
        };
        var result = BuildPipeline.BuildPlayer(options);
        if (result.summary.result != BuildResult.Succeeded)
            throw new System.Exception("Windows build failed: " + result.summary.result);
        UnityEngine.Debug.Log("Windows demo ready in " + output + "/");
    }
}
