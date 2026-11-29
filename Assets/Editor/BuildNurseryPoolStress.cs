using System;
using System.IO;
using UnityEditor;
using UnityEditor.Build.Reporting;

public static class BuildNurseryPoolStress
{
    [MenuItem("FISH UR FOOD/Build Pool Stress Test")]
    public static void Windows()
    {
        const string output = "Build/PoolStress";
        Directory.CreateDirectory(output);
        BuildReport build = BuildPipeline.BuildPlayer(new BuildPlayerOptions
        {
            scenes = new[] { "Assets/Scenes/Nursery.unity" },
            locationPathName = output + "/FishUrFood.exe",
            target = BuildTarget.StandaloneWindows64,
            options = BuildOptions.Development
        });
        if (build.summary.result != BuildResult.Succeeded)
            throw new InvalidOperationException($"Pool stress build failed: {build.summary.result}");
    }
}
