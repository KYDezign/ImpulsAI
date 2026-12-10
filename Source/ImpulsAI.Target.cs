using UnrealBuildTool;
public class ImpulsAITarget : TargetRules {
    public ImpulsAITarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Game;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("ImpulsAI");
    }
}
