"""Verify an existing package or import the local Blender export in an editor commandlet."""
from pathlib import Path
import unreal as ue
import sys

root = Path(__file__).resolve().parents[1]
plugin = root / 'Plugins/StreamXRBridge/Content/Python'
dest = '/Game/ImpulsAI/Models/Storage'
asset = dest + '/SM_Tank'
source = root / 'Art/Blender/Storage/SM_Tank.fbx'
assert source.is_file()
if not ue.EditorAssetLibrary.does_asset_exist(asset):
    (root / 'Content/ImpulsAI/Models/Storage').mkdir(parents=True, exist_ok=True)
    sys.path.insert(0, str(plugin))
    import streamxr_unreal as bridge
    result = bridge.TOOLS['ue_asset_import']({'file':str(source),'destination':dest})
    ue.log('TANK_IMPORT '+str(result))
mesh=ue.EditorAssetLibrary.load_asset(asset)
assert isinstance(mesh,ue.StaticMesh)
box=mesh.get_bounding_box()
size=box.max-box.min
ue.log('TANK_SIZE '+str(size))
assert all(abs(x-100)<0.05 for x in (size.x,size.y,size.z))
assert (box.max+box.min).length()<0.05
