using UnrealBuildTool;

public class NurseryPreviewTarget : TargetRules
{
    public NurseryPreviewTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("NurseryPreview");
    }
}
