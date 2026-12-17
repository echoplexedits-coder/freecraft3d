using UnrealBuildTool;
public class FreeCraft3DTarget : TargetRules
{
    public FreeCraft3DTarget(TargetInfo target) : base(target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V6;
        ExtraModuleNames.Add("FreeCraft3D");
    }
}
