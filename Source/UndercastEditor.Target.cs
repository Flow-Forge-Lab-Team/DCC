using UnrealBuildTool;

public class UndercastEditorTarget : TargetRules
{
    public UndercastEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V7;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_8;
        ExtraModuleNames.Add("Undercast");
    }
}
