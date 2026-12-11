"""Check the saved UE packages, not just the source catalog."""
import json
from pathlib import Path
import unreal as ue

root = Path(__file__).resolve().parents[1]
output = root / "Saved/Automation/editor-audit.json"
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text('{"status":"running"}', encoding="utf8")
registry = ue.AssetRegistryHelpers.get_asset_registry()
registry.scan_paths_synchronous(["/Game/ImpulsAI"], True)
options = ue.AssetRegistryDependencyOptions(include_soft_package_references=True,
                                            include_hard_package_references=True)
packages = registry.get_assets_by_path("/Game/ImpulsAI", recursive=True)
assert packages
external = set()
for asset in packages:
    assert "ObjectRedirector" not in str(asset.asset_class_path), asset.package_name
    for name in registry.get_dependencies(asset.package_name, options):
        path = str(name)
        if path.startswith("/Game/") and not path.startswith("/Game/ImpulsAI/"):
            external.add(path)
        if path.startswith("/Game/ImpulsAI/"):
            assert ue.EditorAssetLibrary.does_asset_exist(path),path
assert not external, external
for suffix in ("*.umap","*.uasset"):
    assert all(p.is_relative_to(root/"Content/ImpulsAI") for p in (root/"Content").rglob(suffix))
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
result = {"packages":len(packages),"outsideGameRoot":sorted(external),"levels":{}}
base = ue.EditorAssetLibrary.load_blueprint_class("/Game/ImpulsAI/Blueprints/BP_GeoObject")
for name in ["Workshop","L_Earth"]:
    assert levels.load_level("/Game/ImpulsAI/Maps/"+name)
    labels = []
    for actor in actors.get_all_level_actors():
        label = actor.get_actor_label()
        assert label.isascii(), label
        if label=="Earth":
            assert actor.get_class().get_name()=="BP_Earth_C"
            bp=next(item for item in packages if str(item.asset_name)=="BP_Earth")
            parent=str(bp.get_tag_value("ParentClass"))
            assert base and base.get_path_name() in parent,parent
            result["inheritance"]="BP_GeoObject > BP_Earth"
        labels.append(label)
    result["levels"][name]=sorted(labels)
assert "Earth" in result["levels"]["L_Earth"]
assert {"Tank_A","Tank_B","Site","Vehicle","Installation"} <= set(result["levels"]["Workshop"])
result["status"]="pass"
output.write_text(json.dumps(result,indent=2),encoding="utf8")
ue.log("IMPULS_PACKAGES_OK")
