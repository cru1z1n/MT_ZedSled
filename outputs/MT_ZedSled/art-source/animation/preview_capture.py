"""Render skinned Tommy-rig captures with the physical controls at the sampled phase."""
from pathlib import Path
import math
import sys
import types

import bpy
from mathutils import Matrix, Vector

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
OUT=Path(sys.argv[sys.argv.index("--")+1])
OUT.mkdir(exist_ok=True,parents=True)
sys.path.insert(0,str(ROOT/"outputs/MT_ShoppingTrolley/art-source"))
sys.path.insert(0,str(ROOT/"tools/zed-sled-test"))
from fit_sled_model import read_model
from preview_trolley import load_mesh,aim
sys.path.append(str(Path.home()/"AppData/Roaming/Blender Foundation/Blender/4.2/scripts/addons"))
import DayzAnimationTools.Import.ImportTxa as imp
import DayzAnimationTools.Types.Txa as txa

imp.SURVIVOR_IK_ANIM_BONES=txa.SURVIVOR_IK_ANIM_BONES_L+txa.SURVIVOR_IK_ANIM_BONES_R
arm=next(o for o in bpy.data.objects if o.type=="ARMATURE" and o.pose.bones.get("Pelvis"))
arm.name="_DayZ_Character"
bpy.context.view_layer.objects.active=arm
arm.select_set(True)
body=bpy.data.objects["Male_body"]
offset=Vector((.54,-1.075,0.))
shots=[("Operator","fire",15,b"capture_lever",(.325,-.71,.85),-35),
       ("Lever","fire",15,b"capture_lever",(.325,-.71,.85),-35),
       ("Winch","reel_loop",15,b"capture_drum",(.43,-.68,.74),180)]
actor_meshes=[]
for label,clip,sample,*_ in shots:
    if arm.animation_data:
        arm.animation_data_clear()
    for bone in arm.pose.bones:
        for constraint in bone.constraints:
            constraint.mute=True
        bone.matrix_basis=Matrix.Identity(4)
    src=HERE/("mt_zedsled_capture_"+clip+".txa")
    imp.load(types.SimpleNamespace(filepath=str(src),files=[types.SimpleNamespace(name=src.name)]),
             bpy.context,txa.TxaImportSettings())
    bpy.context.scene.frame_set(sample)
    bpy.context.view_layer.update()
    obj=body.evaluated_get(bpy.context.evaluated_depsgraph_get())
    mesh=obj.to_mesh()
    actor_meshes.append(([tuple(offset+obj.matrix_world@v.co) for v in mesh.vertices],
                         [tuple(p.vertices) for p in mesh.polygons]))
    obj.to_mesh_clear()
    for joint in ("LeftHandMiddle1","RightHandMiddle1","LeftFoot","RightFoot"):
        native=offset+arm.matrix_world@arm.pose.bones[joint].head
        print("CAPTURE",label,joint,tuple(round(v,5) for v in (native.x,native.z,native.y)),flush=True)

bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
def mat(name,color,rough):
    m=bpy.data.materials.new(name)
    m.diffuse_color=(*color,1)
    m.use_nodes=True
    bs=m.node_tree.nodes["Principled BSDF"]
    bs.inputs["Base Color"].default_value=(*color,1)
    bs.inputs["Roughness"].default_value=rough
    return m

actors=[]
clay=mat("Survivor",(.25,.36,.40),.67)
for (label,*_), (pts,faces) in zip(shots,actor_meshes):
    mesh=bpy.data.meshes.new(label)
    mesh.from_pydata(pts,[],faces)
    mesh.update()
    obj=bpy.data.objects.new(label,mesh)
    sc.collection.objects.link(obj)
    mesh.materials.append(clay)
    for poly in mesh.polygons:
        poly.use_smooth=True
    actors.append(obj)
args=sys.argv[sys.argv.index("--")+1:]
model=Path(args[1]) if len(args)>1 else ROOT/"MT_ZedSled/data/zed_sled_capture.p3d"
hardware=load_mesh(model,HERE.parent/"zed_sled_co.png",include_holiday=True)
verts=hardware.data.vertices
base=[v.co.copy() for v in verts]
_,lods=read_model(model)
groups={n:buf for _,n,buf in lods[0][4]}
bpy.ops.mesh.primitive_plane_add(size=100,location=(0,0,-.006))
bpy.context.object.data.materials.append(mat("Studio floor",(.115,.13,.14),.75))
world=bpy.data.worlds.new("Workshop sky")
world.use_nodes=True
world.node_tree.nodes["Background"].inputs[0].default_value=(.72,.78,.82,1)
world.node_tree.nodes["Background"].inputs[1].default_value=.75
sc.world=world
for pos,power,size in (((1.8,-2.1,3.7),390,2.4),((-1.7,.75,2.6),145,1.4)):
    light=bpy.data.lights.new("Softbox","AREA")
    light.energy=power
    light.shape="DISK"
    light.size=size
    obj=bpy.data.objects.new(light.name,light)
    sc.collection.objects.link(obj)
    obj.location=pos
    aim(obj,(.22,-.45,.8))
bpy.ops.object.camera_add()
camera=bpy.context.object
camera.data.type="ORTHO"
sc.camera=camera
sc.render.engine="CYCLES"
sc.cycles.samples=12
sc.cycles.use_denoising=True
sc.render.threads_mode="FIXED"
sc.render.threads=4
sc.render.resolution_x=800
sc.render.resolution_y=650
sc.render.resolution_percentage=100
sc.render.image_settings.file_format="PNG"
for index,(label,_,_,group,pivot,deg) in enumerate(shots):
    for i,obj in enumerate(actors):
        obj.hide_render=i!=index
    rotation=Matrix.Rotation(math.radians(-deg),3,"X")
    origin=Vector(pivot)
    for i,v in enumerate(verts):
        v.co=origin+rotation@(base[i]-origin) if groups[group][i] else base[i]
    hardware.data.update()
    if label=="Operator":
        camera.location=(2.01,1.36,1.68)
        aim(camera,(.21,-.25,.80))
        camera.data.ortho_scale=3.06
    else:
        camera.location=(1.95,.14,1.67) if label=="Lever" else (2.2,-.25,1.47)
        aim(camera,(.374,-.702,.902) if label=="Lever" else (.382,-.702,.855))
        camera.data.ortho_scale=.76 if label=="Lever" else .92
    sc.render.filepath=str(OUT/(label+".png"))
    bpy.ops.render.render(write_still=True)
