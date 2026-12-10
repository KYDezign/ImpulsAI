using UnrealBuildTool;
public class ImpulsAIEditorTarget : TargetRules {
    public ImpulsAIEditorTarget(TargetInfo Target) : base(Target) {
        Type = TargetType.Editor;
        DefaultBuildSettings = BuildSettingsVersion.Latest;
        IncludeOrderVersion = EngineIncludeOrderVersion.Latest;
        ExtraModuleNames.Add("ImpulsAI");
    }
}
