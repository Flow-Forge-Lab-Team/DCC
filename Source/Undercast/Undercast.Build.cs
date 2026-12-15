using UnrealBuildTool;

public class Undercast : ModuleRules
{
    public Undercast(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        if (Target.Platform == UnrealTargetPlatform.Mac) PublicFrameworks.Add("GameController");
        PrivateDependencyModuleNames.AddRange(new[] { "RenderCore", "RHI", "ImageCore" });
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore", "ProceduralMeshComponent" });
    }
}
