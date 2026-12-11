from pathlib import Path
import sys,unreal
root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
sys.path.insert(0,str(root/'Plugins/StreamXRBridge/Content/Python'))
from streamxr_unreal import TOOLS
folder='/Game/ImpulsAI/Models/Surface'
name='M_StreamSurface'
path=folder+'/'+name
if not (root/'Content/ImpulsAI/Models/Surface/M_StreamSurface.uasset').exists():
    result=TOOLS['ue_material'](dict(path=folder,name=name,create_only=True,tint_parameter='Tint',ambient_tint=True,
        base_color=[.32,.41,.52],metallic=.16,roughness=.54))
    assert result['material']==path
unreal.log('STREAM_SURFACE '+str(TOOLS['ue_dependencies']({'path':path})))
