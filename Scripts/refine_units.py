"""Use the original UE envelope and pivot. Add details only to existing detected forms."""
import bpy,bmesh,json,math,sys
from pathlib import Path
from math import sin,cos,tau
from mathutils import Vector
root=Path(__file__).resolve().parents[1]
folder=root/'Art/Blender/MNPZ'
out=folder/'Detailed'
out.mkdir(parents=True,exist_ok=True)
meta=json.loads((folder/'Original/units.json').read_text())

bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
mats={}
for key in ('steel','alu','alu2','aluD','pipe','rail','conc','furn','stR','stW'):
    m=bpy.data.materials.new('Plant_'+key)
    m.diffuse_color=(.42,.44,.46,1.)
    m.use_nodes=True
    bs=m.node_tree.nodes.get('Principled BSDF')
    bs.inputs['Base Color'].default_value=m.diffuse_color
    bs.inputs['Metallic'].default_value=.12
    bs.inputs['Roughness'].default_value=.42
    mats[key]=m
def parts(bm):
    left=set(bm.verts)
    while left:
        stack=[left.pop()]
        obj=[]
        while stack:
            v=stack.pop()
            obj.append(v)
            for e in v.link_edges:
                w=e.other_vert(v)
                if w in left:left.remove(w);stack.append(w)
        yield obj

def material(key):return list(mats).index(key)
def beam(a,b,r,key='rail',n=6):
    a,b=Vector(a),Vector(b)
    axis=(b-a).normalized()
    u=axis.orthogonal().normalized()
    w=axis.cross(u)
    i=len(verts)
    for pt in [a,b]:
        for j in range(n):
            t=tau*j/n
            verts.append(tuple(pt+(u*cos(t)+w*sin(t))*r))
    for j in range(n):
        k=(j+1)%n
        polys.append([i+j,i+k,i+k+n,i+j+n])
    polys.extend([list(range(i,i+n))[::-1],list(range(i+n,i+2*n))])
    ids.extend([material(key)]*(n+2))
def hoop(x,y,z,r,t,key):
    i=len(verts)
    n=32
    for j in range(n):
        a=tau*j/n
        for k in range(6):
            b=tau*k/6
            verts.append((x+(r+t*cos(b))*cos(a),y+(r+t*cos(b))*sin(a),z+t*sin(b)))
    for j in range(n):
        for k in range(6):
            polys.append([i+(a%n)*6+b%6 for a,b in [(j,k),(j+1,k),(j+1,k+1),(j,k+1)]])
            ids.append(material(key))
def deck(x,y,z,r):
    i=len(verts)
    n=32
    for j in range(n):
        a=tau*j/n
        for radius,h in [(r*.52,-.002),(r,-.002),(r,0),(r*.52,0)]:
            verts.append((x+radius*cos(a),y+radius*sin(a),z+h))
    for j in range(n):
        for k in range(4):
            polys.append([i+(a%n)*4+b%4 for a,b in [(j,k),(j,k+1),(j+1,k+1),(j+1,k)]])
            ids.append(material('steel'))
def bounds(points):
    return [Vector([func(v.co[i] for v in points) for i in range(3)]) for func in (min,max)]
report={}
for label,info in meta.items():
    bpy.ops.object.select_all(action='DESELECT')
    bpy.ops.import_scene.fbx(filepath=str(folder/'Original'/(info['mesh']+'.fbx')),use_custom_normals=True)
    obj=next(o for o in bpy.context.selected_objects if o.type=='MESH')
    bpy.context.view_layer.objects.active=obj
    bpy.ops.object.transform_apply(location=True,rotation=True,scale=True)
    name='SM_'+label[5:]+'_Refined'
    obj.name=name
    obj.data.name=name
    base=obj.data
    bm=bmesh.new()
    bm.from_mesh(base)
    bmesh.ops.remove_doubles(bm,verts=bm.verts[:],dist=.000001)
    bmesh.ops.dissolve_degenerate(bm,edges=bm.edges[:],dist=.0000001)
    bm.normal_update()
    # The FBX source can include geometry below the cooked base. Cut at the
    # original ground plane, preserving all above-ground distances and pivot.
    if min(v.co.z for v in bm.verts)<-0.00001:
        bmesh.ops.bisect_plane(bm,geom=bm.verts[:]+bm.edges[:]+bm.faces[:],
                              plane_co=(0,0,0),plane_no=(0,0,1),clear_inner=True,dist=1e-7)
    low,high=bounds(bm.verts)
    size=high-low
    verts,polys,ids=[],[],[]
    towers=0
    groups=list(parts(bm))
    groups.sort(key=lambda g:tuple(bounds(g)[0]))
    for group in groups:
        lo,hi=bounds(group)
        center=(lo+hi)/2
        dx,dy,dz=hi-lo
        w=max(dx,dy)
        tower=dz>.11 and w>.024 and dz>1.65*w and min(dx,dy)>.79*w and len(group)>60
        pipe=min(dx,dy)<.018 and max(dz,w)>.05
        for face in {f for v in group for f in v.link_faces}:
            z=face.calc_center_median().z-low.z
            if z<.018:key='conc'
            elif pipe:key='pipe'
            elif tower:key='alu2' if int(z/.042)%2 else 'alu'
            elif abs(face.normal.z)>.87:key='aluD' if z>.05 else 'steel'
            elif face.material_index==0:key='steel'
            else:key='furn'
            face.material_index=material(key)
        if not tower:continue
        towers+=1
        x,y=center.x,center.y
        radius=min(w*.493,x-low.x,high.x-x,y-low.y,high.y-y)-.002
        if radius<.01:continue
        count=max(2,round(dz/.075))
        for j in range(1,count):
            z=lo.z+j*dz/count
            deck(x,y,z,radius)
            hoop(x,y,z,radius,.0011,'steel')
            hoop(x,y,z+.009,radius,.00065,'rail')
            for k in range(12):
                a=tau*k/12
                xx,yy=x+radius*cos(a),y+radius*sin(a)
                beam((xx,yy,z),(xx,yy,z+.009),.00056)
        for a in [-.3,.18]:
            xx,yy=x+radius*cos(a),y+radius*sin(a)
            beam((xx,yy,lo.z+.004),(xx,yy,z),.00155,'pipe',10)
    # Keep the inherited shape, repairing only simple open boundaries.
    boundaries=[e for e in bm.edges if e.is_boundary]
    if boundaries:
        bmesh.ops.holes_fill(bm,edges=boundaries,sides=32)
    bmesh.ops.recalc_face_normals(bm,faces=bm.faces[:])
    bm.normal_update()
    base.materials.clear()
    for m in mats.values():base.materials.append(m)
    inherited=sum(not e.is_manifold for e in bm.edges)
    bm.to_mesh(base)
    bm.free()
    base.update()
    if verts:
        detail=bpy.data.meshes.new('Fittings')
        detail.from_pydata(verts,[],polys)
        for m in mats.values():detail.materials.append(m)
        detail.polygons.foreach_set('material_index',ids)
        detail.update()
        test=bmesh.new()
        test.from_mesh(detail)
        assert all(e.is_manifold and e.is_contiguous for e in test.edges)
        assert all(f.calc_area()>1e-12 for f in test.faces)
        test.free()
        child=bpy.data.objects.new('Fittings',detail)
        scene.collection.objects.link(child)
        child.select_set(True)
        bpy.ops.object.join()
    bpy.context.view_layer.update()
    assert max(abs(a-b) for a,b in zip(obj.dimensions,size))<.0001,(label,obj.dimensions,size)
    obj['source_mesh']=info['mesh']
    obj['editor_label']=label
    obj['status']='Legacy silhouette / illustrative detailing'
    report[label]=dict(source=info['mesh'],mesh=name,towers=towers,parts=len(groups),inheritedNonManifold=inherited,size=list(obj.dimensions))
    bpy.ops.export_scene.fbx(filepath=str(out/(name+'.fbx')),use_selection=True,object_types={'MESH'},bake_anim=False,add_leaf_bones=False)
    obj.hide_render=label!='Unit_AVT6'
    obj.hide_set(label!='Unit_AVT6')
    print('REFINED',label,towers,len(groups),inherited)
(out/'manifest.json').write_text(json.dumps(report,indent=2))
scene.world=bpy.data.worlds.new('Studio')
scene.world.color=(.25,.31,.4)
scene.world.use_nodes=True
scene.world.node_tree.nodes.get('Background').inputs[0].default_value=(.34,.39,.47,1)
def look(o):
    o.rotation_euler=(Vector((0,0,.32))-o.location).to_track_quat('-Z','Y').to_euler()
bpy.ops.object.camera_add(location=(-1.35,-1.8,1.25))
cam=bpy.context.object
cam.data.type='ORTHO'
cam.data.ortho_scale=1.76
cam.data.clip_start=.005
look(cam)
scene.camera=cam
bpy.ops.object.light_add(type='SUN',location=(-2,-1,4))
sun=bpy.context.object
sun.data.energy=3
sun.data.angle=.15
look(sun)
scene.render.engine='CYCLES'
scene.cycles.samples=8
scene.cycles.use_denoising=True
scene.render.resolution_x=1200
scene.render.resolution_y=900
scene.render.resolution_percentage=100
scene.render.threads_mode='FIXED'
scene.render.threads=5
for area in bpy.context.screen.areas:
    if area.type=='VIEW_3D':
        space=area.spaces.active
        space.region_3d.view_perspective='CAMERA'
        space.shading.color_type='MATERIAL'
        space.overlay.show_overlays=False
        space.clip_start=.001
bpy.context.preferences.filepaths.save_version=0
bpy.ops.object.select_all(action='DESELECT')
bpy.ops.wm.save_as_mainfile(filepath=str(out/'MNPZ_Units.blend'))
