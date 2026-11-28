using UnityEditor;
using UnityEditor.Build.Reporting;
using System.IO;

public static class BuildDive {
    [MenuItem("FISH UR FOOD/Build Windows Demo")]
    public static void Windows(){
        Directory.CreateDirectory("Build");
        var options=new BuildPlayerOptions {scenes=new[]{"Assets/Scenes/Nursery.unity"},locationPathName="Build/FishUrFood.exe",target=BuildTarget.StandaloneWindows64,options=BuildOptions.None};
        var result=BuildPipeline.BuildPlayer(options);
        if(result.summary.result!=BuildResult.Succeeded)throw new System.Exception("Windows build failed: "+result.summary.result);
        UnityEngine.Debug.Log("Windows demo ready in Build/");
    }
}
