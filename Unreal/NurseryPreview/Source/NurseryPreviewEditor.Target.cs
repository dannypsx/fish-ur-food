using UnrealBuildTool;

public class NurseryPreviewEditorTarget : TargetRules
{
    public NurseryPreviewEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        ExtraModuleNames.Add("NurseryPreview");
    }
}
