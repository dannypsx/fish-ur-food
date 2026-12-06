using UnrealBuildTool;

public class NurseryPreview : ModuleRules
{
    public NurseryPreview(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "RenderCore", "Slate", "SlateCore", "ProceduralMeshComponent", "Niagara" });
    }
}
