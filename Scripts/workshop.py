import json
from pathlib import Path
import unreal as ue

root = Path(__file__).resolve().parents[1]
catalog = json.loads((root / "Data/catalog.json").read_text())
level = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
map_path = "/Game/ImpulsAI/Maps/Workshop"
if ue.EditorAssetLibrary.does_asset_exist(map_path):
    if not level.load_level(map_path):
        raise RuntimeError("Cannot reopen Workshop")
else:
    if not level.new_level(map_path):
        raise RuntimeError("Cannot create Workshop")
    mat = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        "M_Asset", "/Game/ImpulsAI/Materials", ue.Material, ue.MaterialFactoryNew())
    expr = ue.MaterialEditingLibrary.create_material_expression(mat, ue.MaterialExpressionConstant3Vector)
    def linear(byte):
        s = byte / 255
        return ((s + 0.055) / 1.055) ** 2.4 if s > 0.04045 else s / 12.92
    rgb = bytes.fromhex(catalog["appearance"]["color_srgb"])
    expr.set_editor_property("constant", ue.LinearColor(*map(linear, rgb), 1))
    ue.MaterialEditingLibrary.connect_material_property(expr, "", ue.MaterialProperty.MP_BASE_COLOR)
    ue.MaterialEditingLibrary.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat):
        raise RuntimeError("Material save failed")
    mesh = ue.load_asset("/Engine/BasicShapes/Cylinder")
    height = catalog["display"]["illustrative_height_m"]
    for index, asset in enumerate(catalog["assets"]):
        actor = actors.spawn_actor_from_class(ue.StaticMeshActor, ue.Vector(index * 5500, 0, height * 50))
        actor.set_actor_label(asset["id"])
        actor.tags = [ue.Name(asset["id"])]
        actor.static_mesh_component.set_static_mesh(mesh)
        actor.static_mesh_component.set_material(0, mat)
        d = asset["diameter_m"]
        actor.set_actor_scale3d(ue.Vector(d, d, height))
    actors.spawn_actor_from_class(ue.DirectionalLight, ue.Vector(0,0,5000), ue.Rotator(0,-55,-35))
    if not level.save_current_level():
        raise RuntimeError("Level save failed")
for asset in catalog["assets"]:
    matches = [a for a in actors.get_all_level_actors() if asset["id"] in [str(t) for t in a.tags]]
    assert len(matches) == 1, asset["id"]
    _, extent = matches[0].get_actor_bounds(False)
    for radius in (extent.x, extent.y):
        assert abs(radius * 2 / 100 - asset["diameter_m"]) < 0.01
    assert matches[0].static_mesh_component.get_material(0).get_name() == "M_Asset"
ue.log("IMPULSAI_WORKSHOP_OK")
