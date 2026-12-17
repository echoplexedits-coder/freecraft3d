using UnrealBuildTool;
public class FreeCraft3DEditorTarget : TargetRules
{
    public FreeCraft3DEditorTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        ExtraModuleNames.Add("FreeCraft3D");
    }
}
