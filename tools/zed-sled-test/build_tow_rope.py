"""Build the visual-only Zed Sled hemp towline. Coordinates are metres, +Z toward the harness.

Run with Python, NumPy, Pillow and the shipped DayZ ImageToPAA tool.
"""

from argparse import ArgumentParser
from io import BytesIO
from pathlib import Path
import math
import struct
import subprocess
import tempfile

import numpy as np
from PIL import Image
from scipy.ndimage import gaussian_filter

from fit_sled_model import Lod

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "MT_ZedSled/data"
PREFIX = r"AMTMods\MT_ZedSled\data"
DEFAULT_CONVERTER = Path(r"D:\games\steamapps\common\DayZ Tools\Bin\ImageToPAA\ImageToPAA.exe")
RADIUS = .00505
TURNS = 12
TAU = math.tau


class HempLod(Lod):
    def surface_files(self, surface):
        return PREFIX + r"\tow_hemp_co.paa", PREFIX + r"\tow_hemp.rvmat"

    def surface_uvs(self, surface):
        return 0, 0, 1, 1


def sweep(lod, centers, radius, sides, uv_band, *, twists=0, laid=False):
    """Sweep a capped clockwise skin with smooth normals and a continuous UV seam."""
    centers = np.asarray(centers)
    count = len(centers)
    tangent = np.gradient(centers, axis=0)
    tangent /= np.linalg.norm(tangent, axis=1)[:, None]
    # A fixed normal to a curved path's plane avoids changes of roll along an eye.
    reference = np.array((0., 1., 0.))
    if np.max(np.abs(tangent @ reference)) > .92:
        reference = np.array((1., 0., 0.))
    transverse = np.cross(reference, tangent)
    transverse /= np.linalg.norm(transverse, axis=1)[:, None]
    vertical = np.cross(tangent, transverse)
    t = np.linspace(0, 1, count)
    around = np.arange(sides) / sides
    theta = TAU * (around[None, :] + twists * t[:, None])
    # Three large plies produce a gently scalloped silhouette at close range.
    section = np.full(sides, radius)
    if laid:
        section *= .91 + .09 * np.cos(TAU * 3 * around)
    radial = transverse[:, None, :] * np.cos(theta)[:, :, None] + vertical[:, None, :] * np.sin(theta)[:, :, None]
    points = centers[:, None, :] + section[None, :, None] * radial
    normals = -radial
    faces = []
    first = len(lod.faces)
    for i in range(count - 1):
        v0, v1 = [uv_band[0] + (uv_band[1] - uv_band[0]) * k for k in (t[i], t[i + 1])]
        for j in range(sides):
            k = (j + 1) % sides
            face = (i*sides+j, (i+1)*sides+j, (i+1)*sides+k, i*sides+k)
            face_id = first + len(faces)
            faces.append(face)
            corners = ((i,j), (i+1,j), (i+1,k), (i,k))
            lod.corner_normals[face_id] = tuple(tuple(normals[a,b]) for a,b in corners)
            u = j / sides
            width = 1 / sides
            a, b = u + twists*t[i], u + twists*t[i+1]
            lod.corner_uvs[face_id] = ((a,v0), (b,v1), (b+width,v1), (a+width,v0))
    flat = list(map(tuple, points.reshape(-1, 3)))
    flat.extend((tuple(centers[0]), tuple(centers[-1])))
    for j in range(sides):
        k = (j+1) % sides
        for indices in ((count*sides,j,k), (count*sides+1,(count-1)*sides+k,(count-1)*sides+j)):
            lod.corner_uvs[first+len(faces)] = ((.33,uv_band[0]), (.62,uv_band[0]+.001), (.56,uv_band[0]+.002))
            faces.append(indices)
    lod.geometry(flat, faces, "hemp")


def termination(lod, end, detail):
    """A spliced eye with a whipped throat, tucked tail and short worn yarns."""
    angle = (.20, 1.44)[end]
    axis = np.array((math.cos(angle), math.sin(angle), 0))
    normal = np.array((-axis[1], axis[0], 0))
    sign = 1 if end == 0 else -1

    def at(z, x=0, y=0):
        return np.array((0.,0.,end+sign*z)) + axis*x + normal*y

    t = np.linspace(0, 1, (0, 9, 15)[detail])
    eye = [at(.0038 + .0385 * math.cos(math.pi*s)**2,
              .0103 * math.sin(TAU*s) * (.65 + .35*math.sin(math.pi*s))) for s in t]
    # This outer arc touches the physical tow attachment at z=0 / z=1.
    sweep(lod, eye, .0038, (0,4,6)[detail], (.05,.29))
    neck = [at(.035), at(.0385), at(.058), at(.061)]
    sweep(lod, neck, .00555, (0,5,7)[detail], (.762,.975))
    if detail == 1:
        return
    # An actual spiralling seizing thread crosses the collar. Its laid end
    # returns into the standing part instead of projecting a long loose spike.
    t = np.linspace(0, 1, 22)
    wraps = [at(.038 + .020*s, .00545*math.cos(TAU*3.25*s), .00545*math.sin(TAU*3.25*s)) for s in t]
    sweep(lod, wraps, .00079, 3, (.78,.96))
    tail = [at(.057,-.002,.004), at(.064,-.003,.006), at(.074,-.004,.0055), at(.082,-.0036,.003)]
    sweep(lod, tail, .0018, 4, (.06,.15))
    for f in (-1, 1):
        yarn = [at(.066,-.004,.005), at(.073+.001*f,-.006+.001*f,.007), at(.079+.002*f,-.006+.0021*f,.007+.001*f)]
        sweep(lod, yarn, .0005, 3, (.23,.31))


def visual(detail):
    lod = HempLod((10.,4.,1.)[detail])
    if detail == 0:
        sweep(lod, ((0.,0.,0.), (0.,0.,1.)), RADIUS, 6, (.02,.70))
        return lod
    samples = (0, 3, 85)[detail]
    z = np.linspace(.037, .963, samples)
    centers = [(0.,0.,s) for s in z]
    sweep(lod, centers, RADIUS, (0,7,9)[detail], (.02,.70),
          twists=TURNS if detail == 2 else 0, laid=detail == 2)
    for end in (0,1):
        termination(lod, end, detail)
    return lod


def build_rope():
    memory = Lod(1e15)
    memory.geometry([(0.,0.,0.)], [], group="mount")
    memory.geometry([(0.,0.,1.)], [], group="tip")
    models = (visual(2), visual(1), visual(0), memory)
    stream = BytesIO()
    stream.write(b"MLOD" + struct.pack("<2I", 257, len(models)))
    for lod in models:
        lod.write(stream)
    return stream.getvalue()


def maps():
    rng = np.random.default_rng(25613)
    h,w = 1024,128
    yy,xx = np.mgrid[0:h,0:w]
    u,v = (xx+.5)/w,(yy+.5)/h
    # Keep UVs periodic around the circumference. Individual yarns twist in
    # the opposite direction to the three-ply lay, the characteristic hemp S/Z lay.
    z=(v-.02)/.68
    ply=u-TURNS*z
    groove=(1-np.cos(TAU*3*ply))*.5
    valley=groove**3.7
    ripple=.12*np.sin(TAU*(6*ply + .95*z)) + .055*np.sin(TAU*(12*ply-1.5*z))
    yarn=np.cos(TAU*(29*ply + z*22 + ripple))
    light_fiber=np.maximum(0,np.cos(TAU*(51*ply+35*z+.13*np.sin(TAU*6*ply))))**5
    stain=.52*np.sin(TAU*(3*u+3*z))+.31*np.sin(TAU*(7*u-1.6*z))+.17*np.sin(TAU*(2*u+12*z))
    dust=rng.normal(0,1,(h,w))
    irregular=gaussian_filter(dust,(10,2),mode="wrap")
    irregular/=irregular.std()
    # Dirt collects in the twist and beneath the whipping; worn crowns bleach grey.
    end_rub=np.exp(-((z-.045)/.042)**2)+np.exp(-((z-.954)/.046)**2)
    grime=np.clip(.45*irregular+.44*end_rub+.55*valley-.48,0,1)
    bloom=np.clip(.31*irregular+.68*(1-valley)-.60,0,1)
    tone=-25*valley+4*yarn+8*light_fiber+4.5*stain+2.3*dust-10*grime
    color=np.array((139,127,104))[None,None,:]+tone[:,:,None]*np.array((1,.96,.84))
    color+=bloom[:,:,None]*[13,14,15]-end_rub[:,:,None]*[8,7,7]
    height=.60*(1-valley)+.102*yarn+.070*light_fiber+.018*dust
    binding=v>.738
    wraps=np.cos(TAU*(4*(v-.762)/.213+.15*np.sin(TAU*u)))
    binding_tone=12*wraps+5*np.sin(TAU*(19*u+7*v)) + 3*dust
    color[binding]=np.array((95,82,63))+binding_tone[binding,None]*np.array((.91,.82,.70))
    height[binding]=(.25*wraps+.065*np.sin(TAU*(19*u+7*v))+.012*dust)[binding]
    du=(np.roll(height,-1,axis=1)-np.roll(height,1,axis=1))*.85
    dv=np.gradient(height,axis=0)*.61
    normal=np.stack((-du,dv,np.ones_like(dv)),axis=-1)
    normal/=np.linalg.norm(normal,axis=2,keepdims=True)
    return (Image.fromarray(np.uint8(np.clip(color,0,255))),Image.fromarray(np.uint8(np.rint((normal*.5+.5)*255))))


MATERIAL = r'''ambient[]={1,1,1,1};
diffuse[]={1,1,1,1};
forcedDiffuse[]={0,0,0,0};
emmisive[]={0,0,0,1};
specular[]={0.056,0.046,0.032,1};
specularPower=12;
PixelShaderID="Super";
VertexShaderID="Super";
class Stage1 { texture="AMTMods\MT_ZedSled\data\tow_hemp_nohq.paa"; uvSource="tex"; };
class Stage2 { texture="#(argb,8,8,3)color(0.5,0.5,0.5,0.5,DT)"; uvSource="tex"; };
class Stage3 { texture="#(argb,8,8,3)color(0,0,0,0,MC)"; uvSource="tex"; };
class Stage4 { texture="#(argb,8,8,3)color(1,1,1,1,AS)"; uvSource="tex"; };
class Stage5 { texture="#(argb,8,8,3)color(1,0.06,0.15,1,SMDI)"; uvSource="tex"; };
class Stage6 { texture="#(ai,32,128,1)fresnel(1.32,0.11)"; uvSource="none"; };
class Stage7 { texture="dz\data\data\env_land_co.paa"; uvSource="tex"; };
'''


def main():
    parser=ArgumentParser(description=__doc__)
    parser.add_argument("--converter",type=Path, default=DEFAULT_CONVERTER)
    options=parser.parse_args()
    with tempfile.TemporaryDirectory() as scratch:
        for label,image in zip(("co","nohq"),maps()):
            stem="tow_hemp_"+label
            source=Path(scratch)/(stem+".tga")
            target=Path(scratch)/(stem+".paa")
            image.save(source)
            subprocess.run([str(options.converter),str(source),str(target)],check=True)
            (DATA/target.name).write_bytes(target.read_bytes())
    (DATA/"tow_rope.p3d").write_bytes(build_rope())
    (DATA/"tow_hemp.rvmat").write_text(MATERIAL,encoding="ascii")
    for detail in (2,1,0):
        lod=visual(detail)
        print(f"LOD {lod.resolution:g}: {sum(len(f[0])-2 for f in lod.faces)} triangles")


if __name__=="__main__":
    main()
