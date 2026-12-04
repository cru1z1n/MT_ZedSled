"""Derive the sled's visual LODs from its original editable chassis."""

import json
import math
from pathlib import Path
import shutil
import struct
import subprocess
from tempfile import TemporaryDirectory

import numpy as np

from fit_sled_model import PREFIX
from paint_sled_chassis import SIZE, TILES


SURFACE = (PREFIX + r"\sled_chassis_co.paa").encode(), (PREFIX + r"\sled_chassis.rvmat").encode()
# Original hand-painted 4x4 material swatches identify the original mesh parts.
ORIGINAL = {(0,0):"shell", (1,0):"pan", (2,0):"deck", (3,0):"base",
            (0,1):"wood", (2,1):"cord", (3,1):"binding", (0,2):"ski_gold"}
SHELL = ("shell","pan")


def vertices(face):
    return [struct.unpack_from("<IIff",face,4+16*i) for i in range(face[0])]


def decode(lod):
    points = np.array([row[:3] for row in struct.iter_unpack("<3fI",lod[1])])
    normals = np.array(list(struct.iter_unpack("<3f",lod[2])))
    records=[]
    for raw, _, _ in lod[3]:
        corners = vertices(raw)
        uv = np.mean([corner[2:] for corner in corners],axis=0)
        kind = ORIGINAL[tuple((uv*4).astype(int))]
        records.append((kind,corners))
    return points,normals,records


def plastic_input(decoded,segments):
    points,_,records=decoded
    groups={}
    def root(i):
        groups.setdefault(i,i)
        while groups[i]!=i:
            groups[i]=groups[groups[i]]
            i=groups[i]
        return i
    for kind,corners in records:
        if kind in SHELL:
            a=root(corners[0][0])
            for row in corners[1:]:
                groups[root(row[0])]=a
    parts={}
    for i in groups:
        parts.setdefault(root(i),[]).append(i)
    replaced=set()
    for members in parts.values():
        cloud=points[members]
        # These three simple horizontal blocks are rebuilt as interpolated,
        # crowned armrests and a dished one-piece seat with through-drainage.
        if np.ptp(cloud[:,2])>.44 and np.ptp(cloud[:,1])<.10:
            replaced.update(members)
    remap={}
    faces=[]
    for kind,corners in records:
        if kind not in SHELL or corners[0][0] in replaced:
            continue
        indices=[remap.setdefault(row[0],len(remap)) for row in corners]
        faces.append((indices,SHELL.index(kind)))
    return {"points":points[list(remap)].tolist(),"faces":faces,"segments":segments}


def rounded_plastics(decoded):
    blender=shutil.which("blender") or next(iter(sorted(
        Path("C:/Program Files/Blender Foundation").glob("Blender */blender.exe"),reverse=True)),None)
    if not blender:
        raise RuntimeError("Install Blender or put its executable on PATH to round the chair.")
    with TemporaryDirectory() as folder:
        source=Path(folder)/"source.json"
        result=Path(folder)/"rounded.json"
        source.write_text(json.dumps([plastic_input(item,seg) for item,seg in zip(decoded,(3,1))]))
        script=Path(__file__).with_name("bevel_sled_shell.py")
        run=subprocess.run([str(blender),"--background","--factory-startup","--python-exit-code","1",
                            "--python",str(script),"--",str(source),str(result)],capture_output=True,text=True)
        if run.returncode or not result.exists():
            raise RuntimeError(f"Chair bevel failed: {run.stdout}\n{run.stderr}")
        return json.loads(result.read_text())


def uv_for(kind,p,n,center=None):
    x,y,z = p
    if kind in ("shell","pan"):
        face_axis=int(np.argmax(np.abs(n)))
        if face_axis==0:
            u,v=(z+.69)/.76,(1.03-y)/.96
        elif face_axis==1:
            u,v=(x+.36)/.72,(z+.69)/.76
        else:
            u,v=(x+.36)/.72,(1.03-y)/.96
    elif kind in ("base","deck","ski_gold"):
        u=.5+(x-math.copysign(.257,x))/.116
        v=(z+.91)/1.95
    elif kind in ("laminate","edge"):
        # Native ski thickness varies around the upturned nose. Normalize locally
        # so the seven laminated plies follow the curve from tail to tip.
        u=center if center is not None else .5
        v=(z+.91)/1.95
    elif kind in ("wood","end"):
        zc=min((-.59,.025,.64),key=lambda value:abs(value-z))
        if kind=="end":
            u,v=(z-zc+.04)/.08,(y-.029)/.053
        else:
            u=(x+.312)/.624
            v=(z-zc+.04)/.08 if abs(n[1])>abs(n[2]) else (y-.029)/.053
    else:
        u,v=center if center is not None else (.5,.5)
    l,t,r,b=TILES[kind]
    return (l+3+np.clip(u,0,1)*(r-l-6))/SIZE,(t+3+np.clip(v,0,1)*(b-t-6))/SIZE


class Visual:
    def __init__(self):
        self.points=[]
        self.normals=[]
        self.normal_ids={}
        self.faces=[]
        self.stage=None
        self.stage_faces={}

    def point(self,p):
        self.points.append(p)
        return len(self.points)-1

    def face(self,ids,kind,normal=None,local_uv=None):
        p=np.array([self.points[i] for i in ids])
        N=np.cross(p[1]-p[0],p[2]-p[0])
        length=np.linalg.norm(N)
        if length<1e-12:
            raise ValueError("Degenerate source face")
        N=N/length
        normals=normal if normal is not None else [N for i in ids]
        raw=bytearray(72)
        struct.pack_into("<I",raw,0,len(ids))
        for k,(index,n) in enumerate(zip(ids,normals)):
            u,v=uv_for(kind,p[k],N,local_uv[k] if local_uv is not None else None)
            packed=struct.pack("<3f",*n)
            if packed not in self.normal_ids:
                self.normal_ids[packed]=len(self.normals)
                self.normals.append(packed)
            struct.pack_into("<IIff",raw,4+16*k,index,self.normal_ids[packed],u,v)
        if self.stage:
            self.stage_faces.setdefault(self.stage,[]).append(len(self.faces))
        self.faces.append((bytes(raw),*SURFACE))

    def finish(self,lod):
        h,_,_,_,tags,res=lod
        assert all(name.startswith(b"#") for _,name,_ in tags)
        header=(*h[:2],len(self.points),len(self.normals),len(self.faces),h[-1])
        points=b"".join(struct.pack("<3fI",*p,0) for p in self.points)
        normals=b"".join(self.normals)
        from fit_sled_model import tag_stage
        result=(header,points,normals,self.faces,tags,res)
        for stage,indices in self.stage_faces.items():
            result=tag_stage(result,stage,indices)
        return result


def unrounded_parts(vis,decoded):
    points,normals,records=decoded
    used={}
    for kind,corners in records:
        if kind in SHELL:
            continue
        idx=[row[0] for row in corners]
        # The four foot lashings are rebuilt against the actual leg sections.
        # The separate tan eye on the nose still uses the original geometry.
        if kind=="binding" or (kind=="cord" and np.abs(points[idx,0]).min()>.15):
            continue
        ns=[normals[row[1]] for row in corners]
        local_uv=None
        if kind in ("base","deck") and abs(ns[0][1])<.55:
            kind="laminate" if kind=="base" else "edge"
            # Upper and lower corners of each strip share Z; linear interpolation
            # keeps laminate levels on the same line across adjoining mesh faces.
            heights=points[idx,1]
            if abs(ns[0][2])>.85:
                local_uv=((heights-heights.min())/max(.001,np.ptp(heights))).tolist()
            else:
                local_uv=[float(y>np.mean(heights[np.abs(points[idx,2]-z)<.00001]))
                          for y,z in points[idx,1:]]
        elif kind=="wood" and abs(ns[0][0])>.75:
            kind="end"
        elif kind in ("cord","binding"):
            # Retain the winding-specific UV direction from the original, with the
            # 4x4 tile converted back to its local coordinates.
            local_uv=[((row[2]*4)%1,(row[3]*4)%1) for row in corners]
        ids=[]
        for index in idx:
            if index not in used:
                used[index]=vis.point(points[index])
            ids.append(used[index])
        vis.stage="build_frame" if kind in ("wood","end","cord","binding","iron") else None
        vis.face(ids,kind,ns,local_uv)


def leg_outline(decoded,side,zc,y,corner_steps):
    """Slice the source leg and offset its convex perimeter by the cord radius."""
    from scipy.spatial import ConvexHull
    points,_,records=decoded
    cut=[]
    for kind,corners in records:
        if kind not in SHELL:
            continue
        p=points[[c[0] for c in corners]]
        if min(p[:,0]*side)<.15 or abs(p[:,2].mean()-zc)>.26:
            continue
        for a,b in zip(p,np.roll(p,1,axis=0)):
            if (a[1]-y)*(b[1]-y)<0:
                v=a+(b-a)*((y-a[1])/(b[1]-a[1]))
                cut.append((side*v[0],v[2]))
    cut=np.unique(np.round(cut,7),axis=0)
    outline=cut[ConvexHull(cut).vertices]
    edge=np.roll(outline,-1,axis=0)-outline
    normal=np.column_stack((edge[:,1],-edge[:,0]))
    normal/=np.linalg.norm(normal,axis=1)[:,None]
    first=np.argmin(normal[:,0])
    last=(first+1)%len(outline)
    start=.5*(outline[first]+outline[last])+.00675*normal[first]
    ring=[start]
    for n in range(len(outline)):
        i=(last+n)%len(outline)
        if not corner_steps:
            bisector=normal[i-1]+normal[i]
            ring.append(outline[i]+.00675*bisector/np.dot(bisector,normal[i]))
            continue
        for t in np.linspace(0,1,corner_steps+1):
            v=normal[i-1]*(1-t)+normal[i]*t
            ring.append(outline[i]+.00675*v/np.linalg.norm(v))
    return np.array([*ring,start])


def lay_cord(vis,path,near):
    """Sweep one capped rope with continuous tangent and repeating braid UVs."""
    path=np.array(path)
    lengths=np.linalg.norm(np.diff(path,axis=0),axis=1)
    dist=np.r_[0.,np.cumsum(lengths)]
    # Add a section at each atlas repeat to avoid smearing between tile edges.
    repeat_length=.073 if near else .145
    s=np.unique(np.r_[dist,np.arange(repeat_length,dist[-1],repeat_length)])
    count=8 if near else 4
    rings=[]; normals={}
    u=np.array((0.,1.,0.))
    frames=[]
    for i,p in enumerate(path):
        t=path[min(i+1,len(path)-1)]-path[max(0,i-1)]
        t/=np.linalg.norm(t)
        u=u-t*np.dot(t,u)
        u/=np.linalg.norm(u)
        v=np.cross(t,u)
        frames.append([u*math.cos(math.tau*j/count)+v*math.sin(math.tau*j/count) for j in range(count)])
    frames=np.array(frames)
    for station in s:
        j=min(np.searchsorted(dist,station,side="right")-1,len(path)-2)
        t=(station-dist[j])/lengths[j]
        p=(1-t)*path[j]+t*path[j+1]
        ring=[]
        for n in (1-t)*frames[j]+t*frames[j+1]:
            k=vis.point(p+.0049*n)
            ring.append(k);normals[k]=-n/np.linalg.norm(n)
        rings.append(ring)
    for i,(a,b) in enumerate(zip(rings,rings[1:])):
        tile=math.floor((s[i]+s[i+1])/(2*repeat_length))
        v0=s[i]/repeat_length-tile;v1=s[i+1]/repeat_length-tile
        for j in range(count):
            k=(j+1)%count
            ids=[a[j],b[j],b[k],a[k]]
            u0=j/count;u1=(j+1)/count
            vis.face(ids,"cord",[normals[q] for q in ids],[(u0,v0),(u0,v1),(u1,v1),(u1,v0)])
    for i,end in ((0,False),(-1,True)):
        c=vis.point(path[i])
        for j in range(count):
            ids=[c,rings[i][j],rings[i][(j+1)%count]]
            vis.face(ids[::-1] if end else ids,"binding",local_uv=[(.5,.5),(0,0),(1,0)])


def leg_lashings(vis,decoded,near):
    for side in (-1,1):
        for z in (-.59,.025):
            # Two turns pass under the exposed bearer, inside the ski edge.
            # Their bends follow the timber's 80 x 53 mm section.
            def timber_turn(x):
                yz=[(.0885,.011),(.0885,-.040),(.087,-.0448),(.082,-.0465),
                    (.029,-.0465),(.0242,-.0448),(.0225,-.040),(.0225,.040),
                    (.0242,.0448),(.029,.0465),(.082,.0465),(.087,.0448),(.0885,.040)]
                if z<0:
                    # Leave room over the strand's twin lead where it crosses
                    # the front face of the aft bearer. Both timber lips stay snug.
                    yz[10:12]=[(.048,.0465),(.059,.054),(.066,.0575),
                               (.077,.0575),(.084,.053),(.088,.046)]
                return [(x,y,z+dz) for y,dz in yz]
            # The front-leg downlead leaves the chair below the first turn.
            low=.098 if z<0 else .111
            high=low+.037
            lo=leg_outline(decoded,side,z,low,2 if near else 0)
            hi=leg_outline(decoded,side,z,high,2 if near else 0)
            assert len(lo)==len(hi)
            path=timber_turn(.166)
            path.extend([(.173,.090,z+.027),(.191,.097,z+.017)])
            for i in range(3*(len(lo)-1)+1):
                phase=i/(3*(len(lo)-1))
                k=i%(len(lo)-1)
                x,zz=lo[k]+phase*(hi[k]-lo[k])
                path.append((x,low+phase*(high-low),zz))
            path.extend([(.207,high-.003,z-.021),(.197,high-.020,z-.035),(.188,.096,z-.0455)])
            second=timber_turn(.185)
            path.extend(second[3:])
            path.extend([(.193,.0885,z+.033),(.201,.089,z+.030)])
            lay_cord(vis,[(side*x,y,zz) for x,y,zz in path],near)


def fastener(vis,x,y,z,r,sides,kind):
    # A slightly chamfered top reads as a real pressed washer or bolt head.
    rings=[]
    for radius,height in ((r,0),(r,.0017),(r*.83,.0029)):
        rings.append([vis.point((x+math.cos(a*math.tau/sides)*radius,y+height,
                                 z+math.sin(a*math.tau/sides)*radius)) for a in range(sides)])
    for low,high in zip(rings,rings[1:]):
        for j in range(sides):
            k=(j+1)%sides
            vis.face([low[j],high[j],high[k],low[k]][::-1],kind,local_uv=[(0,0),(0,1),(1,1),(1,0)])
    center=vis.point((x,y+.0029,z))
    for j in range(sides):
        vis.face([center,rings[-1][j],rings[-1][(j+1)%sides]],kind,
                 local_uv=[(.5,.5),(.9,.2),(.2,.1)])


def joints(vis,near):
    # Fitted through-bolts sit on the exposed middle and front bearers. At the
    # back the lashing remains the primary connection.
    for z in (-.59,.025,.64):
        for side in (-1,1):
            x=side*(.252 if z>.5 else .273)
            bolt_z=z+(.026 if z<.5 else 0)
            fastener(vis,x,.0816,bolt_z,.014,12 if near else 6,"iron")
            if near:
                fastener(vis,x,.0844,bolt_z,.0084,6,"iron")


def armrests(vis,near):
    # Profile stations follow the source chair and the rider's measured grip.
    # Both ends taper to a pill-shaped, rolled moulding.
    from scipy.interpolate import PchipInterpolator
    sections=np.array([(-.511,.262,.680,.030,.012),(-.506,.262,.679,.038,.018),
        (-.42,.277,.679,.038,.018),(-.33,.2925,.676,.0365,.016),
        (-.20,.303,.675,.0375,.017),(-.089,.3135,.666,.0405,.016),
        (0,.304,.652,.032,.016),(.019,.300,.648,.025,.015),(.025,.300,.648,.015,.009)])
    spline=PchipInterpolator(sections[:,0],sections[:,1:],axis=0)
    zs=np.unique(np.append(np.linspace(-.511,.025,19 if near else 7),sections[:,0]))
    sides=16 if near else 8
    for side in (-1,1):
        rings=[]
        fitted_normals={}
        for z,(cx,cy,rx,ry) in zip(zs,spline(zs)):
            ring=[]
            for k in range(sides):
                t=math.tau*k/sides
                a,b=math.cos(t),math.sin(t)
                dx=math.copysign(abs(a)**.65,a)
                dy=math.copysign(abs(b)**.65,b)
                point=vis.point((side*cx+rx*dx,cy+ry*dy,z))
                n=np.array((math.copysign(abs(dx)**2,dx)/rx,
                            math.copysign(abs(dy)**2,dy)/ry,0))
                n[2]=-np.dot(n[:2],spline.derivative()(z)[:2]*[side,1])
                fitted_normals[point]=-n/np.linalg.norm(n)
                ring.append(point)
            rings.append(ring)
        for a,b in zip(rings,rings[1:]):
            for k in range(sides):
                j=(k+1)%sides
                ids=[a[k],b[k],b[j],a[j]]
                vis.face(ids,"shell",[fitted_normals[i] for i in ids])
        for z,ring,flip in ((zs[0],rings[0],False),(zs[-1],rings[-1],True)):
            cx,cy,_,_=spline(z)
            c=vis.point((cx*side,cy,z))
            for k in range(sides):
                ids=[c,ring[k],ring[(k+1)%sides]]
                vis.face(ids[::-1] if flip else ids,"shell")


def dished_pan(vis,near):
    count=20 if near else 10
    width,depth=.251,.245
    def xy(i,j,w,d):
        # Rounded rectangle in the horizontal plane, including the original
        # clipped corner extents on both front and back.
        z=(2*j/count-1)*d
        r=.054
        end=max(0,abs(z)-d+r)
        x=(2*i/count-1)*(w-r+math.sqrt(max(0,r*r-end*end)))
        return x,z-.240
    def top_y(i,j):
        u,v=2*i/count-1,2*j/count-1
        dish=(1-u*u)*(1-v*v)
        return .49-.012*dish*(1-.21*v)
    top,under={},{}
    for j in range(count+1):
        for i in range(count+1):
            x,z=xy(i,j,width,depth)
            y=top_y(i,j)
            top[i,j]=vis.point((x,y,z))
            under[i,j]=vis.point((x,y-.012,z))
    slots={(i,j) for i in (count//4,count-1-count//4)
           for j in (count//3,count//3+1)}
    for j in range(count):
        for i in range(count):
            if (i,j) in slots:
                continue
            cell=[(i,j),(i+1,j),(i+1,j+1),(i,j+1)]
            vis.face([top[k] for k in cell],"shell")
            vis.face([under[k] for k in cell[::-1]],"pan")
            for k,neighbor in enumerate(((i,j-1),(i+1,j),(i,j+1),(i-1,j))):
                if neighbor in slots:
                    a,b=cell[k],cell[(k+1)%4]
                    vis.face([top[b],top[a],under[a],under[b]],"pan")
    path=([(i,0) for i in range(count)] + [(count,j) for j in range(count)]
          + [(i,count) for i in range(count,0,-1)] + [(0,j) for j in range(count,0,-1)])
    rings=[[top[k] for k in path]]
    for w,d,y in ((.258,.251,.488),(.266,.258,.481),(.271,.2625,.459),
                  (.269,.260,.447),(.248,.240,.411),(.242,.234,.408)):
        ring=[]
        for i,j in path:
            x,z=xy(i,j,w,d)
            ring.append(vis.point((x,y,z)))
        rings.append(ring)
    rings.append([under[k] for k in path])
    edge_faces=[]
    accumulated={i:np.zeros(3) for ring in rings for i in ring}
    for idx,(a,b) in enumerate(zip(rings,rings[1:])):
        for k in range(len(path)):
            j=(k+1)%len(path)
            ids=[a[j],a[k],b[k],b[j]]
            points=np.array([vis.points[i] for i in ids])
            normal=np.cross(points[1]-points[0],points[2]-points[0])
            normal/=np.linalg.norm(normal)
            for i in ids:
                accumulated[i]+=normal
            edge_faces.append((ids,"shell" if idx<5 else "pan"))
    for i in rings[0]:
        accumulated[i]+=np.array((0,-2,0))
    for ids,kind in edge_faces:
        vis.face(ids,kind,[accumulated[i]/np.linalg.norm(accumulated[i]) for i in ids])


def build_visuals(original):
    decoded=[decode(lod) for lod in original]
    plastics=rounded_plastics(decoded)
    result=[]
    for i,(lod,source,plastic) in enumerate(zip(original,decoded,plastics)):
        vis=Visual()
        unrounded_parts(vis,source)
        vis.stage="build_chair"
        start=len(vis.points)
        vis.points.extend(plastic["points"])
        for ids,ns,mat in plastic["faces"]:
            vis.face([j+start for j in ids],SHELL[mat],ns)
        armrests(vis,i==0)
        dished_pan(vis,i==0)
        vis.stage="build_frame"
        joints(vis,i==0)
        vis.stage="build_chair"
        leg_lashings(vis,source,i==0)
        result.append(vis.finish(lod))
    return result
