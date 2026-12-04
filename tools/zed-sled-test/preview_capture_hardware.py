"""Blender background preview of the capture models; takes an output directory after --."""

from pathlib import Path
from math import radians
import re
import struct
import sys

import bpy
from mathutils import Vector

sys.path.insert(0, str(Path(__file__).resolve().parent))
from fit_sled_model import read_model

ROOT=Path(__file__).resolve().parents[2]
ART=ROOT/"outputs/MT_ZedSled/art-source"
arguments = sys.argv[sys.argv.index("--") + 1:]
OUT = Path(arguments[0])
OUT.mkdir(exist_ok=True,parents=True)
DATA = Path(arguments[arguments.index("--model-dir") + 1]) if "--model-dir" in arguments else ROOT / "MT_ZedSled/data"
POLISH = "--polish" in arguments


def cstr(stream):
    s=bytearray()
    while (c:=stream.read(1))!=b"\0":
        if not c:raise EOFError
        s.extend(c)
    return s.decode("ascii")


def memory_point(model, name, fallback):
    _, lods = read_model(DATA / (model + ".p3d"))
    for header, points, _, _, tags, resolution in lods:
        if abs(resolution / 1e15 - 1) > .001:
            continue
        for _, tag, weights in tags:
            if tag.decode("ascii") == name:
                vertices = list(struct.iter_unpack("<3fI", points))
                return vertices[weights[:header[2]].index(1)][:3]
    return fallback


def image_for(name):
    stem = name.rsplit("\\", 1)[-1].rsplit(".", 1)[0]
    for path in (OUT / (stem + ".tga"), OUT / (stem + ".png"), ART / (stem + ".png")):
        if path.is_file():
            return bpy.data.images.load(str(path), check_existing=True)
    return None


def material_config(path):
    filename = path.rsplit("\\", 1)[-1]
    for directory in (DATA, ROOT / "MT_ShoppingTrolley/data"):
        material_path = directory / filename
        if material_path.is_file():
            return material_path.read_text(encoding="ascii", errors="ignore")
    return ""


def texture_stage(config, stage):
    match = re.search(rf'class\s+Stage{stage}\s*\{{[^}}]*texture\s*=\s*"([^"]+\.paa)"', config, re.IGNORECASE)
    return image_for(match.group(1)) if match else None


def material(texture,rvmat):
    name=texture+"|"+rvmat
    if name in mats:return mats[name]
    m=bpy.data.materials.new(rvmat.rsplit("\\",1)[-1] or "Sled")
    m.use_nodes=True
    nodes=m.node_tree.nodes;links=m.node_tree.links
    shader=nodes.get("Principled BSDF")
    shader.inputs["Roughness"].default_value=.57 if POLISH else .48
    if texture.startswith("#"):
        v=tuple(map(float,re.search(r"color\(([^,]+),([^,]+),([^,]+)",texture).groups()))
        shader.inputs["Base Color"].default_value=(*v,1)
        if "holiday_" in rvmat and "_off" in rvmat:
            c={"red":(.77,.016,.008),"green":(.01,.40,.035),"blue":(.018,.11,.72),"yellow":(.90,.36,.025)}
            col=next(value for k,value in c.items() if k in rvmat)
            shader.inputs["Base Color"].default_value=(*col,1)
            shader.inputs["Emission Color"].default_value=(*col,1)
            shader.inputs["Emission Strength"].default_value=.55 if POLISH else 1.8
            shader.inputs["Roughness"].default_value=.25
    else:
        img=nodes.new("ShaderNodeTexImage");img.image=image_for(texture)
        if not img.image:
            raise FileNotFoundError(texture)
        links.new(img.outputs["Color"],shader.inputs["Base Color"])
        if "capture_hardware" in texture:
            shader.inputs["Metallic"].default_value=.42
        config = material_config(rvmat)
        normal = texture_stage(config, 1)
        if normal:
            nm = nodes.new("ShaderNodeTexImage")
            nm.image = normal
            nm.image.colorspace_settings.name = "Non-Color"
            n = nodes.new("ShaderNodeNormalMap")
            n.inputs["Strength"].default_value = .48
            links.new(nm.outputs["Color"], n.inputs["Color"])
            links.new(n.outputs["Normal"], shader.inputs["Normal"])
        gloss = texture_stage(config, 5)
        if gloss and POLISH:
            tex = nodes.new("ShaderNodeTexImage")
            tex.image = gloss
            tex.image.colorspace_settings.name = "Non-Color"
            rgb = nodes.new("ShaderNodeSeparateColor")
            response = nodes.new("ShaderNodeMapRange")
            response.inputs["To Min"].default_value = .84
            response.inputs["To Max"].default_value = .27
            links.new(tex.outputs["Color"], rgb.inputs["Color"])
            links.new(rgb.outputs["Blue"], response.inputs["Value"])
            links.new(response.outputs["Result"], shader.inputs["Roughness"])
            if "capture_hardware" in texture:
                reflect = nodes.new("ShaderNodeMapRange")
                reflect.inputs["From Min"].default_value = .20
                reflect.inputs["From Max"].default_value = .76
                reflect.inputs["To Max"].default_value = .76
                links.new(rgb.outputs["Green"], reflect.inputs["Value"])
                links.new(reflect.outputs["Result"], shader.inputs["Metallic"])
    mats[name]=m;return m


def native(name,translation=(0,0,0)):
    with (DATA/(name+".p3d")).open("rb") as s:
        assert s.read(4)==b"MLOD";s.read(8);assert s.read(4)==b"P3DM"
        _,_,nv,nn,nf,_=struct.unpack("<6I",s.read(24)); v=[]
        for _ in range(nv):
            x,y,z,_=struct.unpack("<3fI",s.read(16));v.append((x,z,y))
        normals=[struct.unpack("<3f",s.read(12)) for _ in range(nn)]
        fs=[];uvs=[];ns=[];mi=[]
        for _ in range(nf):
            k=struct.unpack("<I",s.read(4))[0]
            row=[struct.unpack("<IIff",s.read(16)) for _ in range(4)][:k];s.read(4)
            tx,mat=cstr(s),cstr(s)
            if not tx:continue
            mi.append(material(tx,mat));fs.append([p[0] for p in row]);uvs.extend((u,1-v) for _,_,u,v in row)
            ns.extend((-normals[i][0],-normals[i][2],-normals[i][1]) for _,i,_,_ in row)
    mesh=bpy.data.meshes.new(name);mesh.from_pydata(v,[],fs);mesh.update()
    obj=bpy.data.objects.new(name,mesh);bpy.context.collection.objects.link(obj)
    for m in dict.fromkeys(mi):mesh.materials.append(m)
    indices={m:i for i,m in enumerate(mesh.materials)}
    uv=mesh.uv_layers.new().data
    for i,p in enumerate(mesh.polygons):
        p.material_index=indices[mi[i]]
        p.use_smooth=True
    for i,v in enumerate(uvs):uv[i].uv=v
    mesh.normals_split_custom_set(ns)
    obj.location=(translation[0],translation[2],translation[1])
    return obj


def area(name,pos,energy,size,color):
    data=bpy.data.lights.new(name,"AREA");data.energy=energy;data.shape="DISK";data.size=size;data.color=color
    obj=bpy.data.objects.new(name,data);bpy.context.collection.objects.link(obj)
    obj.location=pos;obj.rotation_euler=(Vector((0,0,.45))-obj.location).to_track_quat("-Z","Y").to_euler()


def shot(file,position,target,scale,w,h):
    camera.location=position;camera.rotation_euler=(Vector(target)-camera.location).to_track_quat("-Z","Y").to_euler()
    camera.data.ortho_scale=scale
    scene.render.resolution_x=w;scene.render.resolution_y=h;scene.render.filepath=str(OUT/(file+".png"))
    bpy.ops.render.render(write_still=True)


bpy.ops.wm.read_factory_settings(use_empty=True)
mats={}
chassis=native("zed_sled_capture")
lever=native("capture_lever", memory_point("zed_sled_capture", "capture_lever_pivot", (.325,.85,-.71)))
native("capture_drum",(.24,.74,-.68))
latch=native("capture_tow_latch",(0,.173,.682))
string=native("sled_xmas_strand")
bpy.ops.mesh.primitive_plane_add(size=1000 if POLISH else 150,location=(0,0,-.012))
floor=bpy.context.object;mat=bpy.data.materials.new("Warm grey studio");mat.diffuse_color=(.145,.158,.151,1);floor.data.materials.append(mat)
if POLISH:
    mat.use_nodes = True
    nodes = mat.node_tree.nodes
    bsdf = nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (.12,.13,.124,1)
    bsdf.inputs["Roughness"].default_value = .82
    grit = nodes.new("ShaderNodeTexNoise")
    grit.inputs["Scale"].default_value = 95
    grit.inputs["Detail"].default_value = 2
    uv = nodes.new("ShaderNodeTexCoord")
    bump = nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = .14
    bump.inputs["Distance"].default_value = .018
    mat.node_tree.links.new(uv.outputs["Object"], grit.inputs["Vector"])
    mat.node_tree.links.new(grit.outputs["Fac"], bump.inputs["Height"])
    mat.node_tree.links.new(bump.outputs["Normal"], bsdf.inputs["Normal"])
area("Soft daylight",(-2.1,1.65,3.8),205,3.4,(1,.94,.85) if POLISH else (1,.90,.77))
area("Side fill",(2.6,-.7,2.6),112,2.4,(.83,.91,1) if POLISH else (.76,.87,1))
area("Rear edge",(-1.7,-2.7,2.9),210,2.5,(1,.88,.73) if POLISH else (1,.81,.62))
scene=bpy.context.scene;scene.world=bpy.data.worlds.new("Workshop softbox");scene.world.color=(.42,.42,.42)
scene.render.engine="CYCLES";scene.cycles.samples=16 if POLISH else 9;scene.cycles.use_denoising=True;scene.render.resolution_percentage=100
bpy.ops.object.camera_add();camera=bpy.context.object;camera.data.type="ORTHO";scene.camera=camera
if "--latch" in sys.argv:
    from mathutils.bvhtree import BVHTree

    static_mesh=chassis.data
    fixed=BVHTree.FromPolygons([v.co for v in static_mesh.vertices],
                               [p.vertices[:] for p in static_mesh.polygons])
    contacts=[]
    for angle in range(0,101,2):
        # Native Y/Z are interchanged for Blender, reversing rotation about X.
        latch.rotation_euler.x=radians(angle)
        bpy.context.view_layer.update()
        moving=BVHTree.FromPolygons([latch.matrix_world @ v.co for v in latch.data.vertices],
                                    [p.vertices[:] for p in latch.data.polygons])
        for fi,mi in fixed.overlap(moving):
            static_center=static_mesh.polygons[fi].center
            moving_center=latch.data.polygons[mi].center
            # The portion of the moving hub that encircles the fixed pin is intentional.
            if (moving_center.y**2+moving_center.z**2)**.5>.020:
                contacts.append((angle,tuple(round(x,3) for x in static_center),tuple(round(x,3) for x in moving_center)))
    print("LATCH SWEEP",len(contacts),"non-hub overlapping face pairs",contacts[0:10],flush=True)
    for name,angle in (("open",100),("closed",0)):
        latch.rotation_euler.x=radians(angle)
        shot("latch-"+name,(.285,1.15,.319),(0,.696,.166),.260,760,540)
elif "--alignment" in arguments:
    shot("assembly", (2.12, 2.46, 1.41), (0, -.065, .39), 2.33, 1040, 800)
    shot("lever-parked", (.83, -1.48, 1.12), (.30, -.69, .805), .57, 680, 425)
    lever.rotation_euler.x = radians(35)
    shot("lever-pulled", (.83, -1.48, 1.12), (.30, -.69, .805), .57, 680, 425)
    lever.rotation_euler.x = 0
    shot("lower-lights", (1.25, 1.28, .42), (.02, .014, .20), 1.72, 680, 425)
elif POLISH:
    camera.data.type = "PERSP"
    camera.data.lens = 49
    shot("assembly", (2.12, 2.46, 1.41), (0, -.065, .39), 2.5, 1040, 820)
    string.hide_render = True
    shot("ski-and-chair", (1.31, 1.06, .72), (.13, .11, .29), 1.1, 680, 425)
    shot("winch", (1.37, -1.52, 1.34), (.272, -.632, .73), .77, 680, 425)
else:
    shot("assembly",(2.8,3.2,1.83),(0,.07,.49),2.37,1040,840)
    string.hide_render=True
    shot("nose",(1.49,1.97,1.12),(0,.60,.395),1.03,680,435)
    shot("winch",(1.81,-1.62,1.13),(.315,-.625,.755),.77,680,435)
