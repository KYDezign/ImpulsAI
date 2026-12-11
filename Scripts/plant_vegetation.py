"""Change only the plant vegetation layer through the StreamXR editor bridge."""
from pathlib import Path
import sys, unreal, os
root=Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir()))
sys.path.insert(0,str(root/'Plugins/StreamXRBridge/Content/Python'))
from streamxr_unreal import TOOLS
level='/Game/ImpulsAI/CDS/Maps/L_MNPZ_Production'
TOOLS['ue_level']({'action':'load','path':level})
args={'label':'Env_Trees','required_tag':'Impulse.Layer.Trees'}
value=os.environ.get('IMPULS_VEGETATION','off')
assert value in ('on','off')
def inspect():
    return TOOLS['ue_actor_info'](args)['meshes']
before=inspect()
assert before
if os.environ.get('IMPULS_LAYER_WRITE')=='1':
    TOOLS['ue_update'](dict(args,mesh_visible=value=='on'))
    assert TOOLS['ue_level']({'action':'save'})['saved']
after=inspect()
unreal.log('VEGETATION '+str(after))
assert len(before)==len(after) and all(row['visible']==(value=='on') for row in after)
