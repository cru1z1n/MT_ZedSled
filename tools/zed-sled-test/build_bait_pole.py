"""Build the fixed branch, sliding extension and hanging bait as separate MLODs.

Requires NumPy, SciPy, Pillow and DayZ Tools ImageToPAA, like the cart authoring tools.
Shafts use DayZ +Z forward. The hanging bait is modelled vertically in world +Y up.
"""

from io import BytesIO
from pathlib import Path
import math
import struct
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

from fit_sled_model import ART, DATA, PREFIX, Lod, read_lod, read_model, write_model
from build_trolley import CONVERTER


def paint_textures(folder):
    """Bark, exposed growth rings and wound fibres share a single unwrap."""
    height, width = 1024, 512
    y, x = np.mgrid[:height, :width]
    rng = np.random.default_rng(6941)
    fine = rng.normal(size=(height, width))

    def grain(ys, xs):
        field = gaussian_filter(rng.normal(size=(height, width)), (ys, xs), mode="wrap")
        return field / max(field.std(), .001)

    grain_wide = grain(31, 8)
    fibre = grain(16, 1)
    ridges = x + 3.4 * np.sin(y / 73 + x / 54) + 1.8 * np.sin(y / 31 - x / 41)
    clefts = np.maximum(0, np.cos(ridges * .55 + grain(18, 3))) ** 7
    splits = clefts * np.clip(.62 + grain(28, 1) * .58, 0, 1)
    broad_clefts = np.maximum(0, np.cos(ridges * .17 + .75 * grain(40, 6))) ** 4
    broken_channel = broad_clefts * np.clip(.65 + grain(34, 3) * .45, 0, 1)
    bark = 5.1 * grain_wide + 4.5 * fibre + 1.7 * fine - 20 * splits - 21 * broken_channel
    tone = np.array([88, 86, 75]) + bark[..., None] * [1.05, 1, .90]
    # Warm exposed patches are elongated, with a thin darker lip at the edge.
    scars = grain(32, 5)
    peel = np.clip((scars - 1.18) * 1.8, 0, 1)
    tone += peel[..., None] * [39, 28, 16]
    relief = .30 * fibre + .56 * grain_wide - 3.4 * splits - 3.0 * broken_channel - .88 * peel
    # Lenticels cluster locally; they run across the longitudinal bark cracks.
    pores = (grain(.45, 4.0) > 1.85) & (scars < 1.1)
    tone += pores[..., None] * [21, 19, 17]
    relief += .47 * pores
    # Corky rims form around pruned shoots. A rubbed grip and sporadic pale
    # lichen sit above the grain without turning the bark uniformly orange.
    for cx, cy, rw, rh in ((68, 373, 10, 18), (233, 586, 12, 27), (148, 806, 7, 17)):
        nx, ny = (x-cx)/rw, (y-cy)/rh
        r = np.sqrt((nx+.18*ny)**2+ny**2)
        rim = np.exp(-((r-.91)/.18)**2)
        center = np.exp(-(r/.64)**2)
        tone += rim[..., None]*[16, 14, 9]-center[..., None]*[26, 24, 18]
        relief += 1.1*rim-.80*center
    palm = np.exp(-((y-90)/57)**2)*np.clip(.64+.23*grain_wide, 0, 1)
    lichen = np.clip((grain(4, 4)+.66*grain_wide-2.17)*.74, 0, .8)
    tone += palm[..., None]*[13, 9, 4]+lichen[..., None]*[22, 25, 19]
    relief *= 1-.30*palm
    relief += .56*lichen

    cx, cy = 452, 129
    dx, dy = (x - cx) / 53, (y - cy) / 57
    radius = np.sqrt(dx**2 + dy**2)
    angle = np.arctan2(dy, dx)
    ringline = np.maximum(0, np.cos(radius * 61 + 1.1 * np.sin(angle * 4)
                                    + 5 * dx - 2.2 * dy + .23 * fibre)) ** 3
    rings = 8 * np.sin(radius * 29 + 3 * dx) - 29 * ringline
    for theta, extent in ((.72, .49), (-2.21, .34), (2.43, .26)):
        slit = np.abs(np.sin(angle - theta)) * radius < .011
        rings -= 47 * (slit & (np.cos(angle - theta) > 0) & (radius > 1 - extent))
    end = (x >= 391) & (y < 255)
    cut_color = np.array([162, 142, 112]) + (rings + 2 * fine + 2.6*fibre)[..., None]
    tone[end] = cut_color[end]
    relief[end] = (-.63 * ringline + .12 * fine)[end]

    twist = np.cos((x - .41 * y) * .49 + .4 * np.sin(y * .09))
    lint = twist * 14 + 5 * np.sin((x * .91 + y) * .38) + fine * 3
    cord = (x >= 391) & (y >= 255)
    cord_color = np.array([128, 118, 97]) + lint[..., None]*[.85,.81,.74]
    tone[cord] = cord_color[cord]
    relief[cord] = (1.45 * twist + .12 * fine)[cord]

    dy, dx = np.gradient(gaussian_filter(relief, .58))
    normal = np.stack((-dx * .64, dy * .64, np.ones_like(dx)), axis=-1)
    normal /= np.linalg.norm(normal, axis=-1, keepdims=True)
    for key, color in (("co", tone), ("nohq", (normal + 1) * 127.5)):
        name = f"bait_branch_{key}"
        image = folder / (name + ".png")
        Image.fromarray(np.uint8(np.clip(color, 0, 255))).save(image)
        paa = DATA / (name + ".paa")
        subprocess.run([str(CONVERTER), str(image), str(paa)], check=True, capture_output=True)
        assert paa.read_bytes()[2:6] == b"GGAT"


class PoleLod(Lod):
    def surface_uvs(self, surface):
        return (0, 0, 1, 1)

    def surface_files(self, surface):
        if surface == "bark":
            return r"dz\gear\crafting\data\wooden_stick_co.paa", r"dz\gear\crafting\data\wooden_stick.rvmat"
        return PREFIX + r"\bait_branch_co.paa", PREFIX + r"\bait_branch.rvmat"


def sweep(lod, centers, radii, count, material, v_span=(.01, .99), phase=0, socket_radius=None):
    """Elliptical loft with continuous per-corner UVs and flat cut faces."""
    centers = np.array(centers, dtype=float)
    radials, points = [], []
    u = None
    for k, (center, radius) in enumerate(zip(centers, radii)):
        direction = centers[min(k + 1, len(centers) - 1)] - centers[max(0, k - 1)]
        direction /= np.linalg.norm(direction)
        if u is None:
            u = np.array([1., 0., 0.]) if abs(direction[0]) < .8 else np.array([0., 1., 0.])
        # Parallel transport keeps the winding aligned through every turn in a binding.
        u = u - direction * np.dot(u, direction)
        u /= np.linalg.norm(u)
        v = np.cross(direction, u)
        for j in range(count):
            t = math.tau * j / count
            oval = .045 * math.sin(3 * t + phase + k * .043) if material == "bark" else 0
            radial = u * math.cos(t) + v * math.sin(t)
            points.append(tuple(center + radius * (1 + oval) * radial))
            radials.append(tuple(-radial))
    indices = []
    offsets = np.linalg.norm(np.diff(centers, axis=0), axis=1).cumsum()
    levels = np.r_[0., offsets / offsets[-1]]
    for k in range(len(centers) - 1):
        for i in range(count):
            j = (i + 1) % count
            ids = (k*count+i, (k+1)*count+i, (k+1)*count+j, k*count+j)
            face = len(lod.faces) + len(indices)
            indices.append(ids)
            lo, hi = (.094, .978) if material == "bark" else (.785, .985)
            a, b = lo + (hi-lo)*i/count, lo + (hi-lo)*(i+1)/count
            c, d = [v_span[0] + (v_span[1] - v_span[0]) * levels[n] for n in (k, k+1)]
            lod.corner_uvs[face] = ((a,c), (a,d), (b,d), (b,c))
            lod.corner_normals[face] = tuple(radials[n] for n in ids)
    lod.geometry(points, indices, material)
    first = len(lod.points) - len(points)
    for k, start in ((0, True), (len(centers) - 1, False)):
        if not start and socket_radius is not None:
            # Cut end grain around an open bore. The last two rings are coaxial.
            bore = []
            for j in range(count):
                radial = -np.asarray(radials[k*count+j])
                bore.append(tuple(centers[k] + radial*socket_radius))
            throat = len(lod.points)
            lod.points.extend(bore)
            lod.points.extend((x,y,z-.14) for x,y,z in bore)
            for j in range(count):
                i = (j+1) % count
                outer = first+k*count
                end_uv = []
                for index, radius in ((j,radii[k]),(j,socket_radius),(i,socket_radius),(i,radii[k])):
                    angle = math.tau * index / count
                    fraction = radius / radii[k]
                    end_uv.append((.117+.073*fraction*math.cos(angle),
                                   .026+.018*fraction*math.sin(angle)))
                lod.corner_uvs[len(lod.faces)] = end_uv
                lod.faces.append(((outer+j,throat+j,throat+i,outer+i),material,""))
                lod.corner_uvs[len(lod.faces)] = ((.246,.55),(.250,.59),(.254,.59),(.251,.55))
                lod.faces.append(((throat+j,throat+count+j,throat+count+i,throat+i),material,""))
            continue
        mid = len(lod.points)
        lod.points.append(tuple(centers[k]))
        for j in range(count):
            a, b = j, (j+1) % count
            if not start:
                a, b = b, a
            face = len(lod.faces)
            lod.faces.append(((mid,first+k*count+a,first+k*count+b),material,""))
            uv = lambda n: (.117 + .073 * math.cos(math.tau*n/count),
                            .026 + .018 * math.sin(math.tau*n/count))
            if material == "bark":
                lod.corner_uvs[face] = ((.117,.026),uv(a),uv(b))
            else:
                lod.corner_uvs[face] = ((.87,.61),(.866,.615),(.874,.615))


# Columns: axial distance, two cross-section offsets, radius; all in metres.
# The outer bark remains irregular around a straight, unobstructed sliding axis.
FIXED = np.array([
    (0,0,0,.032), (.065,0,0,.032), (.13,.001,0,.031), (.35,-.003,.001,.030),
    (.62,-.004,.002,.028), (.72,-.006,.002,.030), (.79,-.003,.003,.027),
    (1.0,.002,.003,.026), (1.27,.004,-.001,.0265), (1.34,.002,-.002,.025),
    (1.57,-.001,-.003,.024), (1.78,-.003,0,.025), (1.85,-.002,0,.023),
    (2.08,.002,.002,.0215), (2.28,.002,.001,.021), (2.43,0,0,.0205),
    (2.53,0,0,.0202), (2.57,0,0,.0205), (2.60,0,0,.020),
])
# Separate, gently crooked saplings lie side by side at the splice. The butt
# retains the original handhold diameter and the sliding tip retains its bore.
BUTT = np.array([
    (0,0,0,.032),(.065,0,0,.032),(.13,.001,0,.031),(.34,-.004,.001,.030),
    (.52,-.008,.003,.028),(.70,-.010,.005,.027),(.79,-.007,.005,.028),
    (.86,-.004,.003,.026),(.97,.010,.001,.024),(1.075,.021,0,.0225),
    (1.18,.023,-.001,.021),(1.29,.023,-.002,.020),(1.41,.020,-.001,.0185),
    (1.473,.022,.001,.016),(1.485,.022,.002,.0155)])
UPPER = np.array([
    (.987,-.022,.004,.020),(1.005,-.023,.004,.021),(1.08,-.023,.003,.022),
    (1.18,-.021,.003,.022),(1.29,-.020,.002,.0215),(1.41,-.020,.002,.0205),
    (1.50,-.019,.003,.022),(1.61,-.015,.006,.0215),(1.74,-.006,.006,.021),
    (1.90,.004,.004,.021),(2.06,.009,0,.021),(2.20,.008,-.003,.0205),
    (2.32,.004,-.002,.020),(2.43,0,0,.0205),(2.53,0,0,.0202),
    (2.57,0,0,.0205),(2.60,0,0,.020)])
EXTENSION = np.array([
    (0,0,0,.0115), (.042,0,0,.0115), (.36,-.0005,.0004,.0112),
    (.73,.0007,0,.0108), (1.16,.0006,-.0004,.0103), (1.53,-.0004,0,.0098),
    (1.95,.0006,.0002,.0094), (2.25,.0003,0,.0087), (2.43,0,0,.0086),
    (2.49,0,0,.0088), (2.52,0,0,.0083),
])
BORE_RADIUS = .0155
BAIT_MOUNT = np.float32((0,.33,3.3))


def station(profile, z):
    x,y,r = [np.interp(z, profile[:, 0], profile[:, col]) for col in (1,2,3)]
    return np.array((x,y,z)), r


def binding(lod, profile, z0, z1, turns, sides, samples):
    wrap, size = [], []
    for f in np.linspace(0, 1, samples):
        center, radius = station(profile,z0+(z1-z0)*f)
        angle = math.tau * (f * turns + .24)
        cord_radius = min(.0028, radius * .10)
        wrap.append(center + (radius + cord_radius*.52) * np.array((math.cos(angle), math.sin(angle), 0)))
        size.append(cord_radius)
    sweep(lod, wrap, size, sides, "cord", (.31,.96))


def lap_point(z, turn, cord):
    """Centreline of rope around the two actual, locally unequal wood sections."""
    a,ra=station(BUTT,z)
    b,rb=station(UPPER,z)
    d=b[:2]-a[:2]
    span=np.linalg.norm(d)
    along=d/span
    across=np.array([-along[1],along[0]])
    beta=math.acos(np.clip((ra-rb)/span,-1.,1.))
    ra+=cord*.66
    rb+=cord*.66
    radial=lambda angle: along*math.cos(angle)+across*math.sin(angle)
    top, bottom=radial(beta),radial(-beta)
    tangent=np.linalg.norm((b[:2]+rb*top)-(a[:2]+ra*top))
    aarc=ra*(math.tau-2*beta)
    barc=rb*2*beta
    pos=(turn%1)*(2*tangent+aarc+barc)
    if pos<tangent:
        t=pos/tangent
        xy=(a[:2]+ra*top)*(1-t)+(b[:2]+rb*top)*t
    elif pos<tangent+barc:
        xy=b[:2]+rb*radial(beta-(pos-tangent)/rb)
    elif pos<2*tangent+barc:
        t=(pos-tangent-barc)/tangent
        xy=(b[:2]+rb*bottom)*(1-t)+(a[:2]+ra*bottom)*t
    else:
        xy=a[:2]+ra*radial(-beta-(pos-2*tangent-barc)/ra)
    return np.array([xy[0],xy[1],z])


def lap_lashing(lod,z,coarse):
    cord=.0053
    turns=4.25
    samples=43 if coarse else 81
    height=.050
    path=[lap_point(z+height*t,.14+turns*t,cord) for t in np.linspace(0,1,samples)]
    sweep(lod,path,[cord]*samples,5 if coarse else 7,"cord",(.33,.95))
    # Two near-crossing rope ends slip under the last wraps. Their knot bulge
    # and short tucked tail sit beyond the edge of the individual stick.
    last=path[-1]
    radial=last[:2]/np.linalg.norm(last[:2])
    tangent=np.array([-radial[1],radial[0]])
    def at(out,side,axial):
        xy=last[:2]+radial*out+tangent*side
        return (*xy,last[2]+axial)
    knot=[last,at(.004,.004,-.003),at(.009,.008,.001),at(.013,.002,.006),
          at(.010,-.005,.004),at(.005,-.006,-.003),at(.007,.004,-.013),
          at(.012,.009,-.022)]
    sweep(lod,knot,[.0050,.0053,.0055,.0055,.0053,.0050,.0046,.0035],5 if coarse else 7,"cord",(.50,.82))


def branch(lod,coarse,profile,vspan,socket=None):
    stations=profile
    if coarse:
        stations=profile[np.unique([0,1,*range(2,len(profile)-2,2),len(profile)-2,len(profile)-1])]
    sweep(lod,stations[:,[1,2,0]],stations[:,3],8 if coarse else 12,"bark",vspan,socket_radius=socket)


def butt_stick(lod,coarse):
    branch(lod,coarse,BUTT,(.20,.934))
    base,_=station(BUTT,.713)
    direction=np.array((-.044,.026,.058))
    sweep(lod,[base,base+direction*.63,base+direction],[.015,.014,.009],
          6 if coarse else 9,"bark",(.48,.63))
    binding(lod,BUTT,.085,.125,5.25,4 if coarse else 5,30 if coarse else 57)


def shaft(lod, coarse, profile):
    if profile is EXTENSION:
        branch(lod,coarse,profile,(.18,.94))
        # The slim, bound eye at the tip stays narrow enough to retract into the bore.
        tip = profile[-1, 0]
        binding(lod, profile,tip-.041,tip-.009,5,4 if coarse else 5,26 if coarse else 50)
        return
    butt_stick(lod,coarse)
    branch(lod,coarse,UPPER,(.918,.166),BORE_RADIUS)
    base,_=station(UPPER,1.872)
    offset=np.array((.036,.020,.056))
    sweep(lod,[base,base+offset*.62,base+offset],[.012,.010,.0065],
          6 if coarse else 9,"bark",(.71,.82))
    for z in (1.065,1.358):
        lap_lashing(lod,z,coarse)
    binding(lod,UPPER,2.538,2.584,6,4 if coarse else 5,33 if coarse else 63)


def hanging_bait(archive):
    """Move the original cord, meat and fat together from its upper knot to local zero."""
    _, points, normals, faces, _, _ = archive
    xyz = list(struct.iter_unpack("<3fI",points))
    vectors = list(struct.iter_unpack("<3f",normals))
    # The original wood and tip whipping occupy rows .47 with u<.75.
    # The dark hanging line is in the fourth column; meat is below that row.
    kept = []
    for raw, texture, material in faces:
        u,v = struct.unpack_from("<ff", raw, 12)
        if v > .50 or u > .75:
            kept.append((raw,texture,material))
    assert len(kept) == 61
    records = []
    vertex_map, normal_map = {}, {}
    for raw, texture, material in kept:
        raw = bytearray(raw)
        count, = struct.unpack_from("<I",raw)
        for corner in range(count):
            index = 4 + 16*corner
            vi,ni = struct.unpack_from("<II",raw,index)
            vnew = vertex_map.setdefault(vi,len(vertex_map))
            nnew = normal_map.setdefault(ni,len(normal_map))
            struct.pack_into("<II",raw,index,vnew,nnew)
        records.append((bytes(raw), texture, material))
    points = b"".join(struct.pack("<3fI",*(xyz[i][:3] - BAIT_MOUNT),xyz[i][3]) for i in vertex_map)
    normals = b"".join(struct.pack("<3f",*vectors[i]) for i in normal_map)
    return (28,256,len(vertex_map),len(normal_map),len(records),0), points, normals, records, archive[4], 1


def encode(lod):
    stream = BytesIO()
    lod.write(stream)
    return read_lod(BytesIO(stream.getvalue()))


def sockets(length=None):
    memory = Lod(1e15)
    memory.geometry([(0,0,0)], [], group="mount")
    if length is not None:
        memory.geometry([(0,0,length)], [], group="tip")
    return encode(memory)


def loose_item(starter):
    """Centre the drop model in X/Z and rest the tied wood on its real underside."""
    visuals=[]
    origin=None
    for distance,coarse in ((1,False),(4,True)):
        lod=PoleLod(distance)
        if starter:
            butt_stick(lod,coarse)
            # Prepared rope is visibly coiled around the first stick. Its
            # short, loose end is taken up when the second stick is fitted.
            binding(lod,BUTT,1.15,1.237,9,4 if coarse else 6,53 if coarse else 102)
            c,r=station(BUTT,1.237)
            tail=[c+(0,r,0),c+(.008,r+.003,.012),c+(.015,r-.001,.023),
                  c+(.022,r-.013,.031),c+(.024,r-.028,.038)]
            sweep(lod,tail,[.0036,.0036,.0035,.0031,.0025],5,"cord",(.48,.76))
        else:
            shaft(lod,coarse,FIXED)
        if origin is None:
            cloud=np.asarray(lod.points)
            minimum,maximum=cloud.min(0),cloud.max(0)
            origin=(minimum+maximum)/2
            origin[1]=minimum[1]
        lod.points=[tuple(p) for p in np.asarray(lod.points)-origin]
        visuals.append(encode(lod))
    plan=PoleLod(1e13)
    plan.mass=.7 if starter else 1.4
    length=BUTT[-1,0] if starter else FIXED[-1,0]
    plan.box((-.024,0,-length*.5),(.024,.049,length*.5),group="Component01")
    ground=PoleLod(2e15)
    for z in (-length*.42,length*.42):
        for x in (-.015,.015):
            ground.geometry([(x,0,z)],[])
    return [*visuals,encode(plan),encode(ground)]


def build_bait_pole(repaint=False):
    version, [archive] = read_model(ART / "bait_pole_base.p3d")
    if repaint or any(not (DATA / f"bait_branch_{key}.paa").is_file() for key in ("co","nohq")):
        with TemporaryDirectory() as tmp:
            paint_textures(Path(tmp))
    for name, profile in (("bait_pole",FIXED),("bait_extension",EXTENSION)):
        lods = []
        for distance, coarse in ((1, False), (4, True)):
            lod = PoleLod(distance)
            shaft(lod, coarse, profile)
            lods.append(encode(lod))
        lods.append(sockets(profile[-1,0]))
        write_model(DATA / (name + ".p3d"), version, lods)
    bait = hanging_bait(archive)
    write_model(DATA / "bait_meat.p3d", version, [bait, (*bait[:-1],4), sockets()])
    for name,starter in (("bait_pole_starter",True),("bait_pole_kit",False)):
        write_model(DATA/(name+".p3d"),version,loose_item(starter))


if __name__ == "__main__":
    build_bait_pole()
