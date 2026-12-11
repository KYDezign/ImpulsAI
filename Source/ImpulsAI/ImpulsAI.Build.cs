using UnrealBuildTool;
public class ImpulsAI : ModuleRules {
    public ImpulsAI(ReadOnlyTargetRules Target) : base(Target) {
        PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","Slate","SlateCore","WebBrowser","Json","UMG","HeadMountedDisplay"});
    }
}
