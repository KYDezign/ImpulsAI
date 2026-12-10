import unreal as ue

provider = ue.SourceControl.current_provider()
if provider != "Git":
    raise RuntimeError("ImpulsAI source control provider: " + provider)
ue.log("IMPULSAI_GIT_PROVIDER_OK")
