"""Generate the actual in-game rigid character and weapon meshes for Blender inspection."""
from pathlib import Path
import sys
import bpy
root=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(root/'scripts/art'))
import geometry as g
import operator_mesh,armory
target=root/'build/blender'
target.mkdir(exist_ok=True,parents=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=1
operator_mesh.generate()
for k in range(3):armory.carbine(k)
skeleton=bpy.data.armatures.new('Quai 07')
rig=bpy.data.objects.new('Opérateur',skeleton)
scene.collection.objects.link(rig)
bpy.context.view_layer.objects.active=rig
rig.select_set(True)
bpy.ops.object.mode_set(mode='EDIT')
joints=[('Buste',0,.875,1.55,None),('Tête',0,1.55,1.832,0),('Cuisse.G',-.112,.875,.485,0),
        ('Tibia.G',-.112,.485,.053,2),('Cuisse.D',.112,.875,.485,0),('Tibia.D',.112,.485,.053,4)]
for name,x,start,end,parent in joints:
    bone=skeleton.edit_bones.new(name)
    bone.head=(x,0,start)
    bone.tail=(x,0,end)
    if parent is not None:bone.parent=skeleton.edit_bones[joints[parent][0]]
bpy.ops.object.mode_set(mode='OBJECT')
def extract(name,ids,offset):
    mesh=bpy.data.meshes.new(name)
    obj=bpy.data.objects.new(name,mesh)
    scene.collection.objects.link(obj)
    obj.location=(offset,0,0)
    vertices=[]
    spans=[]
    for mid in ids:
        first=len(vertices)
        for (m,material),batch in g.parts.items():
            if m==mid:vertices.extend(batch)
        spans.append((first,len(vertices)))
    xyz=[(v[0],v[2],v[1]) for v in vertices]
    mesh.from_pydata(xyz,[],[(k,k+2,k+1) for k in range(0,len(xyz),3)])
    uv=mesh.uv_layers.new(name='UVMap')
    col=mesh.color_attributes.new(name='COLOR_0',type='FLOAT_COLOR',domain='POINT')
    for i,v in enumerate(vertices):col.data[i].color=(*[min(1,x)**2.2 for x in v[3:6]],1.)
    for i,loop in enumerate(mesh.loops):
        u,v=vertices[loop.vertex_index][6:8]
        uv.data[i].uv=(u,1-v)
    if offset==0:
        obj.modifiers.new('Squelette','ARMATURE').object=rig
        for (first,end),joint in zip(spans,joints):
            obj.vertex_groups.new(name=joint[0]).add(list(range(first,end)),1.,'REPLACE')
        obj.parent=rig
    mesh.update()
    print(name,len(mesh.polygons),'triangles')
extract('Sentinelle',range(30,36),0)
for k,(name,model) in enumerate([('Fracture 06',2),('Silex 9',20),('Isobar 12',21)]):
    extract(name,[model,3,4],1+k*.6)
assert len(skeleton.bones)==6
bpy.ops.wm.save_as_mainfile(filepath=str(target/'Quai07.blend'),compress=True)
bpy.ops.export_scene.gltf(filepath=str(target/'Quai07.glb'),export_format='GLB',export_skins=True)
