"""Paint the fixed UV atlas of the salvaged skis, wood and moulded sled chair."""

import argparse
from pathlib import Path
import subprocess

import numpy as np
from PIL import Image, ImageDraw
from scipy.ndimage import gaussian_filter

from fit_sled_model import ART, DATA
from build_trolley import CONVERTER


# Gutter is inside each swatch. The long ski and sidewall strips run tail to tip.
SIZE = 1024
TILES = {
    "shell": (0, 0, 512, 512), "pan": (0, 512, 512, 768),
    "wood": (0, 768, 512, 896), "end": (0, 896, 128, 1024),
    "iron": (128, 896, 256, 1024), "cord": (256, 896, 384, 1024),
    "binding": (384, 896, 512, 1024), "deck": (512, 0, 704, 1024),
    "laminate": (704, 0, 768, 1024), "base": (768, 0, 896, 1024),
    "edge": (896, 0, 960, 1024), "ski_gold": (960, 0, 1024, 1024),
}


def paint(output, art):
    rng = np.random.default_rng(63019)
    output.mkdir(parents=True, exist_ok=True)
    art.mkdir(parents=True, exist_ok=True)
    maps = [np.zeros((SIZE, SIZE, 3), dtype=np.uint8) for _ in range(3)]
    for surface, (left, top, right, bottom) in TILES.items():
        h, w = bottom-top, right-left
        py, px = np.mgrid[:h, :w]
        u, v = px/(w-1), py/(h-1)
        noise = rng.normal(size=(h, w))
        def filtered(sigma):
            layer = gaussian_filter(noise, sigma, mode="wrap")
            return layer / max(.0001, layer.std())

        mottle, grain = filtered(7), filtered((.65, 5))
        broad = filtered(24)
        relief = noise*.13 + mottle*.21
        shade = noise*2.5 + mottle*2 + broad*1.5
        color = np.zeros((h, w, 3), dtype=float)
        spec, gloss = 40, 64
        if surface in ("shell", "pan"):
            # A chalky, weathered garden-chair ivory with dirt caught in coarse stipple.
            color[:] = (189,182,151) if surface == "shell" else (170,162,135)
            grime = np.clip((mottle*.55+broad*.69-.72)*.6, 0, 1)
            color -= grime[...,None]*[20,23,22]
            relief += .11*filtered(.75)
            shade += 2.2*grain
            spec, gloss = 67-grime*12, 100-grime*18
        elif surface == "deck":
            # A pair of worn oxblood touring skis with ochre pinstripes and matching chevrons.
            color[:] = (106,43,35)
            radius = np.minimum(u,1-u)
            color[radius < .12] = (52,63,59)
            color[(radius>.108)&(radius<.125)] = (205,177,115)
            chevron = v + np.abs(u-.5)*.075
            for begin, end, swatch in ((.416,.430,(192,157,88)),(.432,.447,(58,74,66)),
                    (.695,.714,(195,159,96)),(.720,.765,(58,77,70)),(.766,.773,(212,178,112)),
                    (.832,.847,(198,167,105)),(.856,.865,(194,160,99))):
                color[(chevron>begin)&(chevron<end)&(radius>.09)] = swatch
            wear = np.maximum(0, (.07-radius)*12 + filtered((5,.6))*.48-.62)
            color += np.clip(wear,0,1)[...,None]*([160,139,100]-color)
            spec, gloss = 67, 99
        elif surface == "laminate":
            # Six plies with a narrow dark glue line and a continuous steel running edge.
            layer = np.floor(u*7).astype(int).clip(0,6)
            color[:] = np.array([(117,111,94),(64,60,51),(143,112,69),(90,66,45),
                                (177,143,91),(111,85,56),(57,55,49)])[layer]
            shade += filtered((11,.6))*4
        elif surface == "wood" or surface == "end":
            if surface == "wood":
                center_u, center_v = u-.37, v-.53
                knot = np.exp(-(center_u/.095)**2-(center_v/.4)**2)
                grainline = np.sin(6.283*(v*18 + np.sin(u*9)*.7 + knot*2.7 + broad*.16))
                annual = np.clip((grainline+.07)*2,0,1)
            else:
                annual = np.sin(np.sqrt((u+.36)**2+(v-.21)**2)*68+broad*.4)
            color[:] = (132,103,70)
            shade += annual*9+grain*4
            relief += annual*.55+grain*.23
            spec, gloss = 26, 34
        elif surface in ("cord","binding"):
            strands = np.sin(px*.39 + py*.82 + .48*np.sin(px*.26-py*.3))
            picks = np.sin(px*.42 - py*.63)
            color[:] = (141,117,77) if surface == "cord" else (92,88,64)
            shade += strands*11 + picks*5
            relief += strands*.95 + picks*.45
            spec, gloss = 20, 29
        elif surface in ("edge","iron"):
            color[:] = (107,112,108)
            rust = np.clip((mottle + broad*.55 - .83)*.64,0,1)
            color += rust[...,None]*([95,68,46]-color)
            shade += grain*4
            spec, gloss = 127, 113
        elif surface == "base":
            color[:] = (43,46,43)
            shade += filtered((11,.68))*4
            relief += filtered((8,.6))*.39
            spec, gloss = 53, 78
        else:
            color[:] = (174,145,88)
            spec, gloss = 65, 85

        if surface in ("shell", "pan", "deck", "base", "wood", "iron", "edge"):
            scratches = Image.new("L",(w,h))
            draw = ImageDraw.Draw(scratches)
            for _ in range(max(12,w*h//980)):
                sx, sy = rng.integers(0,w), rng.integers(0,h)
                long = rng.uniform(.013,.091)
                if surface in ("deck", "base", "edge"):
                    dx,dy=rng.normal(0,1.8),h*long
                else:
                    dx,dy=w*long,rng.normal(0,3.3)
                draw.line((sx,sy,int(sx+dx),int(sy+dy)),fill=int(rng.integers(25,155)))
            cut = np.asarray(scratches)/255
            color += cut[...,None]*(33 if surface!="wood" else -26)
            relief -= cut*1.8
        color += shade[...,None]
        dy,dx=np.gradient(gaussian_filter(relief,.63))
        norm=np.stack((-dx,dy,np.ones_like(dx)),axis=-1)
        norm/=np.linalg.norm(norm,axis=-1,keepdims=True)
        part=np.s_[top:bottom,left:right]
        maps[0][part]=np.clip(color,0,255)
        maps[1][part]=np.clip((norm+1)*127.5,0,255)
        maps[2][part]=np.stack((np.full_like(px,255),np.clip(spec+grain*4,0,255),
                                np.clip(gloss+mottle*5,0,255)),axis=-1)
    for array,suffix in zip(maps,("co","nohq","smdi")):
        name="sled_chassis_"+suffix
        png=art/(name+".png")
        Image.fromarray(array).save(png)
        paa=output/(name+".paa")
        subprocess.run([str(CONVERTER),str(png),str(paa)],check=True,capture_output=True)
        if paa.read_bytes()[2:6]!=b"GGAT":
            raise ValueError(f"Texture converter produced an invalid PAA: {paa}")


if __name__ == "__main__":
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir",type=Path,default=DATA)
    parser.add_argument("--art-dir",type=Path,default=ART)
    args=parser.parse_args()
    paint(args.output_dir,args.art_dir)
