"""Cargo carriers, front lamp, parking shoe, and recoverable sled parts."""

import math
import struct

from fit_sled_model import ANCHORS, Lod, STAGES, merge_visual, write_model


def rack_fixtures(lod, sides):
    # The right pannier sits forward of the brake, on the opposite side to
    # the capture arm's complete swing. The bag lies lengthwise beside the ski.
    for z in (-.226,.235):
        lod.lead([(.248,.058,z),(.297,.062,z),(.354,.080,z),(.484,.080,z),
                  (.549,.104,z),(.573,.139,z)],.009,"blue",sides)
        lod.lead([(.250,.036,z),(.302,.040,z),(.394,.071,z)],.006,"steel",sides)
    for x,y in ((.390,.081),(.491,.085),(.570,.140)):
        lod.tube((x,y,-.283),(x,y,.346),.007,"steel",sides)
    lod.socket_proxy("drybag",(.475,.238,-.295),up=(0,0,1),forward=(-1,0,0))

    # A shallow open front basket has a flat recess for a protector case and a
    # separate neck retainer common to all three spare canisters.
    for z in (.019,.466):
        lod.tube((-.258,.073,z),(.258,.073,z),.009,"blue",sides)
        for x in (-.257,.257):
            lod.box((x-.015,.033,z-.014),(x+.015,.074,z+.014),"steel")
    for x in (-.165,-.084,0,.099,.157):
        lod.tube((x,.083,.019),(x,.083,.465),.005,"steel",sides)
    for x in (-.165,.157):
        lod.lead([(x,.082,.019),(x,.107,.019),(x,.115,.032),(x,.115,.452),(x,.108,.465),(x,.082,.465)],
                 .006,"blue",sides)
    for z in (.022,.316):
        lod.tube((-.163,.105,z),(.155,.105,z),.004,"steel",sides)
    lod.socket_proxy("toolcase",(-.021,.150,.160),up=(0,0,1),forward=(0,-1,0))

    x,y,z=.069,.287,.402
    lod.lead([(.152,.092,z),(.152,.258,z),(.142,y+.004,z),(x+.018,y+.004,z)],.005,"blue",sides)
    collar=[(x+.017*math.cos(i*math.tau/12),y+.003,z+.017*math.sin(i*math.tau/12))
            for i in range(13)]
    lod.lead(collar,.0035,"brass",7)
    lod.socket_proxy("sparegas",(x,y,z))

    # The flashlight's native beam points along its own +X axis. The dynamic
    # proxy and the named beam markers use the same four-degree depression.
    angle=math.radians(4)
    aim=(0,-math.sin(angle),math.cos(angle))
    up=(0,math.cos(angle),math.sin(angle))
    lens=ANCHORS["sled_headlight_start"]
    bx,by,bz=.129556,-.009470,-.012584
    origin=(lens[0]+bz,lens[1]-aim[1]*bx-up[1]*by,lens[2]-aim[2]*bx-up[2]*by)
    lod.socket_proxy("headlight",origin,up=up,forward=(1,0,0))
    lod.lead([(.258,.048,.601),(.261,.093,.657),(.248,.189,.699),(.239,.211,.701)],
             .010,"blue",sides)
    for depth in (.090,.154):
        cx,cy,cz=(lens[i]-depth*aim[i] for i in range(3))
        profile=[(cx+.024*math.cos(a),cy+.024*math.sin(a)*up[1],cz+.024*math.sin(a)*up[2])
                 for a in [math.radians(155+i*23) for i in range(11)]]
        lod.lead(profile,.004,"steel",sides)
        lod.box((cx-.007,cy-.033,cz-.008),(cx+.009,cy-.024,cz+.008),"grip")
    lod.tube((.239,.210,.686),(.239,.205,.763),.006,"blue",sides)

    # Right ski bracket. The moving shoe lives in its own rigid local helper.
    lod.box((.256,.032,-.452),(.309,.048,-.397),"blue")
    lod.plate_x(.297,.305,[(.044,-.449),(.115,-.440),(.129,-.427),(.121,-.411),
                           (.046,-.399)],"steel")
    lod.tube((.295,.115,-.425),(.325,.115,-.425),.009,"brass",sides)


def brake(lod,sides):
    lod.plate_x(.011,.019,[(.009,.005),(.012,-.023),(.003,-.095),(.007,-.115),
                           (-.002,-.122),(-.007,-.094),(-.009,.006)],"blue")
    lod.tube((-.006,0,0),(.027,0,0),.012,"steel",sides)
    lod.box((.007,-.005,-.118),(.030,.006,-.100),"red")
    for x in (.010,.020,.028):
        lod.plate_x(x-.002,x+.002,[(.005,-.105),(.004,-.118),(0,-.127),(-.004,-.120),(-.004,-.106)],"steel")


def corners(record):
    return [struct.unpack_from("<II",record,4+16*i) for i in range(record[0])]


def stage_faces(lod,name):
    weights=next((data for _,tag,data in lod[4] if tag==name.encode()),b"")
    return {i for i,w in enumerate(weights[lod[0][2]:]) if w}


def mesh_slice(lod,indices,origin):
    points={}
    normals={}
    positions=[]
    vectors=[]
    records=[]
    for index in sorted(indices):
        source,texture,material=lod[3][index]
        if not texture and not material:
            continue
        face=bytearray(source)
        for side,(p,n) in enumerate(corners(source)):
            if p not in points:
                points[p]=len(points)
                x,y,z,flags=struct.unpack_from("<3fI",lod[1],16*p)
                positions.append(struct.pack("<3fI",x-origin[0],y-origin[1],z-origin[2],flags))
            if n not in normals:
                normals[n]=len(normals)
                vectors.append(lod[2][12*n:12*n+12])
            struct.pack_into("<II",face,4+16*side,points[p],normals[n])
        records.append((bytes(face),texture,material))
    properties=[tag for tag in lod[4] if tag[1] in (b"#Property#",b"#EndOfFile#")]
    return (28,256,len(points),len(normals),len(records),0),b"".join(positions),b"".join(vectors),records,properties,lod[-1]


def bounds(lod):
    positions=list(struct.iter_unpack("<3fI",lod[1]))
    return [[f(p[n] for p in positions) for n in range(3)] for f in (min,max)]


def build_collectibles(output,version,host):
    from build_capture_model import drum,encode,front_cover,lever,part_lod
    from build_sled_chassis import SURFACE, TILES, SIZE
    first=host[0]
    def pick(name,lod):
        if name=="skis":
            hidden=set().union(*(stage_faces(lod,stage) for stage in STAGES))
            return set(range(len(lod[3])))-hidden
        if name=="plastic_chair":
            plastics=set()
            for index in stage_faces(lod,"build_chair"):
                raw,tex,mat=lod[3][index]
                if (tex,mat)!=SURFACE:
                    continue
                u,v=struct.unpack_from("<ff",raw,12)
                if any(l<=u*SIZE<=r and t<=v*SIZE<=b for l,t,r,b in [TILES["shell"],TILES["pan"]]):
                    plastics.add(index)
            return plastics
        return stage_faces(lod,"build_winch")
    for name,mass in (("skis",2.2),("plastic_chair",2.3),("winch_kit",3.1),("harpoon_kit",3.3)):
        raw=[]
        for lod in [first,host[1]]:
            res=lod[-1]
            if name=="harpoon_kit":
                mesh=part_lod(res,front_cover)
            else:
                mesh=mesh_slice(lod,pick(name,lod),(0,0,0))
                if name=="winch_kit":
                    for moving in (drum,lever):
                        mesh=merge_visual(mesh,part_lod(res,moving))
            raw.append(mesh)
        lo,hi=bounds(raw[0])
        origin=((lo[0]+hi[0])/2,lo[1],(lo[2]+hi[2])/2)
        visuals=[mesh_slice(m,range(len(m[3])),origin) for m in raw]
        lo,hi=bounds(visuals[0])
        geometry=Lod(1e13)
        geometry.mass=mass
        if name=="skis":
            for side in (-1,1):
                xs=[p[0] for p in struct.iter_unpack("<3fI",visuals[0][1]) if side*p[0]>0]
                geometry.box((min(xs),0,lo[2]),(max(xs),.054,hi[2]),group="Component%02d"%(1 if side<0 else 2))
        else:
            geometry.box(lo,hi,group="Component01")
        contact=Lod(2e15)
        for x in (lo[0],hi[0]):
            for z in (lo[2],hi[2]):
                contact.geometry([(x,0,z)],[])
        write_model(output/("sled_"+name+".p3d"),version,[*visuals,encode(geometry),encode(contact)])
    memory=Lod(1e15)
    for name,pos in (("mount",(0,0,0)),("tip",(.020,0,-.127))):
        memory.geometry([pos],[],group=name)
    write_model(output/"parking_brake.p3d",version,[
        *(part_lod(res,brake) for res in (1,5,1100)),encode(memory)])
