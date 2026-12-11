from pathlib import Path
import unreal as u,json
root=Path(__file__).resolve().parents[1]
out=root/'Art/Blender/MNPZ/Original'
out.mkdir(parents=True,exist_ok=True)
data={}
assert u.get_editor_subsystem(u.LevelEditorSubsystem).load_level('/Game/ImpulsAI/CDS/Maps/L_CDS_MNPZ')
for a in u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors():
    if 'Impulse.Unit' not in [str(t) for t in a.tags]:continue
    c=a.get_component_by_class(u.StaticMeshComponent)
    mesh=c.static_mesh
    name=mesh.get_name()
    target=out/(name+'.fbx')
    if not target.exists():
        task=u.AssetExportTask()
        task.object=mesh
        task.filename=str(target)
        task.automated=True
        task.prompt=False
        task.replace_identical=True
        task.exporter=u.StaticMeshExporterFBX()
        options=u.FbxExportOption()
        options.set_editor_property('collision',False)
        options.set_editor_property('level_of_detail',False)
        task.options=options
        assert u.Exporter.run_asset_export_task(task),name
    box=mesh.get_bounding_box()
    data[a.get_actor_label()]={'mesh':name,'min':[box.min.x,box.min.y,box.min.z],'max':[box.max.x,box.max.y,box.max.z],'materials':[str(c.get_material(i).get_name()) if c.get_material(i) else None for i in range(c.get_num_materials())]}
    (out/'units.json').write_text(json.dumps(data,indent=2))
u.log('EXPORT_OK '+str(len(data)))
