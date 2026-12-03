using UnrealBuildTool;

public class SignalFoundryTarget : TargetRules
{
    public SignalFoundryTarget(TargetInfo Target) : base(Target)
    {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.V5;
        IncludeOrderVersion = EngineIncludeOrderVersion.Unreal5_5;
        ExtraModuleNames.Add("SignalFoundry");
    }
}
