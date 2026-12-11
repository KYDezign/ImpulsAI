"""Generate the working map from the archived UE layout and local Blender exports."""
import unreal as ue
import json,sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(root/'Scripts'))
from traffic_layout import layout
folder=root/'Art/Blender/MNPZ/Detailed'
models=json.loads((folder/'manifest.json').read_text())
dest='/Game/ImpulsAI/Models/Units'
editor=ue.EditorAssetLibrary
levels=ue.get_editor_subsystem(ue.LevelEditorSubsystem)
actors=ue.get_editor_subsystem(ue.EditorActorSubsystem)
worlds=ue.get_editor_subsystem(ue.UnrealEditorSubsystem)
prefix='/Game/ImpulsAI/CDS/Maps/'
sys.path.insert(0,str(root/'Plugins/StreamXRBridge/Content/Python'))
import streamxr_unreal as bridge
bridge.TOOLS['ue_level']({'action':'load','path':prefix+'L_CDS_MNPZ'})
def find(tag):
    matches=[a for a in actors.get_all_level_actors() if tag in [str(t) for t in a.tags]]
    assert len(matches)==1, (tag,len(matches))
    return matches[0]
before={}
for label,info in models.items():
    actor=find('Impulse.Unit.'+label[5:])
    assert actor.get_actor_label()==label
    comp=actor.get_component_by_class(ue.StaticMeshComponent)
    before[label]=(actor.get_actor_transform(),list(actor.tags))
    assert comp.static_mesh.get_name()==info['source']
    old=comp.static_mesh.get_bounding_box()
    src=folder/(info['mesh']+'.fbx')
    path=dest+'/'+info['mesh']
    if not editor.does_asset_exist(path):
        bridge.TOOLS['ue_asset_import']({'file':str(src),'destination':dest})
    mesh=editor.load_asset(path)
    assert isinstance(mesh,ue.StaticMesh),path
    new=mesh.get_bounding_box()
    delta=max((new.min-old.min).length(),(new.max-old.max).length())
    ue.log('UNIT_BOUND '+label+' deviation='+str(delta))
    # Compare with raw Blender source dimensions, not simplified render bounds.
    expected=ue.Vector(*[x*100 for x in info['size']])
    assert ((new.max-new.min)-expected).length()<.05,(label,expected,new)
    assert abs(new.min.z)<.05 and delta<1.5,(label,old,new)
    actor.modify()
    comp.modify()
    comp.set_editor_property('static_mesh',mesh)
    comp.set_editor_property('override_materials',[])
assert len(before)==27
placements=layout(root)
for label,(x,y,z,yaw,distance) in placements.items():
    mover=find('Impulse.Id.'+label)
    mover.modify()
    mover.set_actor_location_and_rotation(ue.Vector(x,y,z),ue.Rotator(0,0,yaw),False,True)
    mover.set_editor_property('StartDistance',distance)
    mover.tags=list(mover.tags)+[ue.Name('TrafficStart_'+str(round(distance,3)))]
bridge.TOOLS['ue_update']({'label':'Env_Trees','required_tag':'Impulse.Layer.Trees','mesh_visible':False})
ue.log('TRAFFIC_LAYOUT '+str(len(placements)))
assert ue.EditorLoadingAndSavingUtils.save_map(worlds.get_editor_world(),prefix+'L_MNPZ_Production')
bridge.TOOLS['ue_level']({'action':'load','path':prefix+'L_MNPZ_Production'})
for label,(transform,tags) in before.items():
    actor=find('Impulse.Unit.'+label[5:])
    assert list(actor.tags)==tags and (actor.get_actor_location()-transform.translation).length()<.01
    assert (actor.get_actor_scale3d()-transform.scale3d).length()<.001
    assert actor.get_component_by_class(ue.StaticMeshComponent).static_mesh.get_name()==models[label]['mesh']
for label,(x,y,z,yaw,distance) in placements.items():
    mover=find('Impulse.Id.'+label)
    assert (mover.get_actor_location()-ue.Vector(x,y,z)).length()<1,label
assert len(actors.get_all_level_actors())==725
ue.log('MNPZ_BOUND 27 units, 38 vehicles, 725 actors')
