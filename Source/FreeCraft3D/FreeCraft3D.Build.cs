using UnrealBuildTool;
public class FreeCraft3D : ModuleRules
{
    public FreeCraft3D(ReadOnlyTargetRules target) : base(target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new [] {"Core","CoreUObject","Engine","InputCore","ProceduralMeshComponent"});
    }
}
