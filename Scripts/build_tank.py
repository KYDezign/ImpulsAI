"""Build a centered, metric tank with a 1 m envelope for dimension-driven scaling in UE."""
from pathlib import Path
import bpy
import math
root = Path(__file__).resolve().parents[1] / 'Art' / 'Blender' / 'Storage'
root.mkdir(parents=True, exist_ok=True)
if bpy.data.filepath:
    raise RuntimeError("Use a new factory session")
bpy.ops.object.select_all(action='SELECT')
bpy.ops.object.delete(use_global=False)
bpy.context.scene.unit_settings.system = 'METRIC'
segments = 96
profile = [(0.5,-0.5),(0.5,-0.478),(0.489,-0.478),(0.489,0.39),
           (0.5,0.39),(0.5,0.412),(0.485,0.412),(0.075,0.476),
           (0.075,0.5)]
verts = [(r*math.cos(math.tau*i/segments),r*math.sin(math.tau*i/segments),z)
         for r,z in profile for i in range(segments)]
faces = [tuple(reversed(range(segments)))]
for row in range(len(profile)-1):
    for i in range(segments):
        a=row*segments+i
        b=row*segments+(i+1)%segments
        faces.append((a,b,b+segments,a+segments))
faces.append(tuple(range(len(verts)-segments,len(verts))))
mesh = bpy.data.meshes.new('TankShell')
mesh.from_pydata(verts,[],faces)
mesh.update()
tank = bpy.data.objects.new('SM_Tank',mesh)
bpy.context.collection.objects.link(tank)
tank.select_set(True)
bpy.context.view_layer.objects.active=tank
mat=bpy.data.materials.new('Graphite')
mat.diffuse_color=(0.33,0.38,0.43,1)
tank.data.materials.append(mat)
bpy.context.view_layer.update()
assert all(abs(v-1)<0.00001 for v in tank.dimensions)
bpy.context.preferences.filepaths.save_version=0
bpy.ops.wm.save_as_mainfile(filepath=str(root/'SM_Tank.blend'))
bpy.ops.export_scene.fbx(filepath=str(root/'SM_Tank.fbx'),use_selection=True,object_types={'MESH'},bake_anim=False,add_leaf_bones=False)
print("TANK_OK",tuple(tank.dimensions))
