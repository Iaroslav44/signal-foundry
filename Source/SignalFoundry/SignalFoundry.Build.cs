using UnrealBuildTool;

public class SignalFoundry : ModuleRules
{
    public SignalFoundry(ReadOnlyTargetRules Target) : base(Target)
    {
        PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
        PublicDependencyModuleNames.AddRange(new[] { "Core", "CoreUObject", "Engine", "InputCore" });
        PrivateDependencyModuleNames.AddRange(new[] { "ProceduralMeshComponent", "MeshDescription", "StaticMeshDescription" });
    }
}
