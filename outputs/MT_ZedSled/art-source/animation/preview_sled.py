"""Render authored survivor clips against the sled's current native model in Blender."""
from pathlib import Path
import sys
import types

import bpy
from mathutils import Matrix

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[3]
OUT=Path(sys.argv[sys.argv.index("--")+1]) if "--" in sys.argv else HERE/"preview"
OUT.mkdir(parents=True,exist_ok=True)
sys.path.insert(0,str(ROOT/"outputs/MT_ShoppingTrolley/art-source"))
from preview_trolley import load_mesh,aim
sys.path.append(str(Path.home()/"AppData/Roaming/Blender Foundation/Blender/4.2/scripts/addons"))
import DayzAnimationTools.Import.ImportTxa as imp
import DayzAnimationTools.Types.Txa as txa
imp.SURVIVOR_IK_ANIM_BONES=txa.SURVIVOR_IK_ANIM_BONES_L+txa.SURVIVOR_IK_ANIM_BONES_R
arm=next(o for o in bpy.data.objects if o.type=="ARMATURE" and o.pose.bones.get("Pelvis"))
arm.name="_DayZ_Character";bpy.context.view_layer.objects.active=arm;arm.select_set(True)
body=bpy.data.objects["Male_body"]
takes=[]
for label,sample,index,shift in (("Push","push_walk",8,-1.015),("Skis","ski_hop",18,-1.015),("Chair","chair_loop",0,-.08)):
    if arm.animation_data:arm.animation_data_clear()
    for bone in arm.pose.bones:
        for c in bone.constraints:c.mute=True
        bone.matrix_basis=Matrix.Identity(4)
    src=HERE/("mt_zedsled_"+sample+".txa")
    imp.load(types.SimpleNamespace(filepath=str(src),files=[types.SimpleNamespace(name=src.name)]),bpy.context,txa.TxaImportSettings())
    bpy.context.scene.frame_set(index);bpy.context.view_layer.update()
    obj=body.evaluated_get(bpy.context.evaluated_depsgraph_get());mesh=obj.to_mesh()
    verts=[tuple(obj.matrix_world@v.co) for v in mesh.vertices]
    faces=[tuple(poly.vertices) for poly in mesh.polygons]
    obj.to_mesh_clear()
    takes.append((label,verts,faces,shift))
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
def surf(name,color,rough=.56):
    m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True
    bs=m.node_tree.nodes["Principled BSDF"];bs.inputs["Base Color"].default_value=(*color,1);bs.inputs["Roughness"].default_value=rough
    return m
mats=[surf("Survivor study",(.20,.265,.28))]
actors=[]
for label,verts,faces,shift in takes:
    mesh=bpy.data.meshes.new(label);mesh.from_pydata(verts,[],faces);mesh.update()
    obj=bpy.data.objects.new(label,mesh);sc.collection.objects.link(obj);obj.location.y=shift
    for m in mats:obj.data.materials.append(m)
    for p in mesh.polygons:p.use_smooth=True
    actors.append(obj)
atlas=HERE.parent/"zed_sled_co.png"
load_mesh(ROOT/"MT_ZedSled/data/zed_sled.p3d",atlas,include_holiday=True)
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.004));bpy.context.object.data.materials.append(surf("Studio",(.13,.15,.147),.8))
w=bpy.data.worlds.new("North window");w.use_nodes=True;w.node_tree.nodes["Background"].inputs[0].default_value=(.68,.77,.82,1);w.node_tree.nodes["Background"].inputs[1].default_value=.70;sc.world=w
for name,pos,pow,size in (("Key",(-2.2,-2,3.6),260,2.3),("Window",(1.8,1.8,2.8),200,2)):
    d=bpy.data.lights.new(name,"AREA");d.energy=pow;d.size=size
    ob=bpy.data.objects.new(name,d);sc.collection.objects.link(ob);ob.location=pos;aim(ob,(0,-.3,.7))
bpy.ops.object.camera_add();cam=bpy.context.object;sc.camera=cam;cam.data.type="ORTHO"
sc.render.engine="CYCLES";sc.cycles.samples=10;sc.cycles.use_denoising=True;sc.render.threads_mode="FIXED";sc.render.threads=8
sc.render.resolution_x=610;sc.render.resolution_y=625;sc.render.resolution_percentage=100
sc.view_settings.view_transform="AgX";sc.render.image_settings.file_format="JPEG";sc.render.image_settings.quality=94
for i,(label,_,_,shift) in enumerate(takes):
    for j,ob in enumerate(actors):ob.hide_render=(i!=j)
    cam.location=((-3.1,-.95,1.55),(-2.95,-1.65,1.42),(-2.9,1.74,1.57))[i]
    aim(cam,(0,-.17 if i<2 else .01,.79 if i<2 else .63));cam.data.ortho_scale=2.51 if i<2 else 2.20
    sc.render.filepath=str(OUT/(label+".jpg"));bpy.ops.render.render(write_still=True)
