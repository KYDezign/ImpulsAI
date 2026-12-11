"""Synchronize the editor workshop with the offline atlas in metre units."""
import json
import math
from pathlib import Path
import unreal as ue

root = Path(__file__).resolve().parents[1]
catalog = json.loads((root / "Data/catalog.json").read_text(encoding="utf-8"))
editor = ue.get_editor_subsystem(ue.EditorActorSubsystem)
levels = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
assert levels.load_level("/Game/ImpulsAI/Maps/Workshop")
latitude, longitude = catalog["frame"]["origin"]
phi = math.radians(latitude)
eccentricity_sq = 6.6943799901413165e-3
denom = 1 - eccentricity_sq * math.sin(phi) ** 2
metres_lon = math.radians(6378137) * math.cos(phi) / math.sqrt(denom)
metres_lat = math.radians(6378137) * (1 - eccentricity_sq) / denom ** 1.5

def east(obj):
    return ((obj["lon"] - longitude + 180) % 360 - 180) * metres_lon

def north(obj):
    return (obj["lat"] - latitude) * metres_lat

existing = editor.get_all_level_actors()
material = ue.load_asset("/Game/ImpulsAI/Materials/M_Asset")
assert material
for obj in catalog["objects"]:
    matches = [actor for actor in existing if obj["id"] in map(str, actor.tags)]
    assert len(matches) <= 1
    cls = catalog["types"][obj["type"]]
    shape = "Cylinder" if obj["type"] == "Tank" else "Cube"
    mesh = ue.load_asset("/Engine/BasicShapes/" + shape)
    height = cls["height_m"]
    z = -height * 50 if obj["type"] == "Land" else height * 50
    position = ue.Vector(east(obj) * 100, -north(obj) * 100, z)
    actor = matches[0] if matches else editor.spawn_actor_from_class(ue.StaticMeshActor, position)
    actor.set_actor_label(obj["editorLabel"])
    actor.tags = [ue.Name(obj["id"])]
    actor.static_mesh_component.set_mobility(ue.ComponentMobility.MOVABLE)
    actor.static_mesh_component.set_static_mesh(mesh)
    actor.static_mesh_component.set_material(0, material)
    actor.set_actor_location(position, False, True)
    actor.set_actor_scale3d(ue.Vector(obj["w"], obj["h"], height))
assert levels.save_current_level()
assert levels.load_level("/Game/ImpulsAI/Maps/Workshop")
for obj in catalog["objects"]:
    found = [a for a in editor.get_all_level_actors() if obj["id"] in map(str, a.tags)]
    assert len(found) == 1
    center, extent = found[0].get_actor_bounds(False)
    assert abs(extent.x / 50 - obj["w"]) < .01 and abs(extent.y / 50 - obj["h"]) < .01
    assert abs(center.x / 100 - east(obj)) < .01
    assert abs(-center.y / 100 - north(obj)) < .01
ue.log("IMPULSAI_METRIC_MAP_OK")
