"""Paint the native capture fitting atlas. All fitted parts share these UVs and three maps."""

from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

import numpy as np
from PIL import Image, ImageDraw, ImageFont
from scipy.ndimage import gaussian_filter

from fit_sled_model import ART, DATA
from build_trolley import CONVERTER


TILES = ("red", "blue", "steel", "dark", "brass", "grip", "rope", "badge")
PALETTES = ((123, 64, 48), (60, 82, 79), (122, 128, 125), (56, 61, 59),
            (134, 115, 78), (43, 44, 40), (124, 115, 94), (117, 119, 105))


def texture_bounds(name):
    if name == "webbing":
        return 776/1024, 464/512, 962/1024, 506/512
    if name == "wire":
        return 977/1024, 464/512, 1016/1024, 506/512
    tile = TILES.index(name if name not in ("retrieval", "handwheel") else "badge")
    x, y = (tile % 4) * 256, (tile // 4) * 256
    if name == "retrieval":
        return (x+8)/1024, (y+16)/512, (x+248)/1024, (y+94)/512
    if name == "handwheel":
        return (x+8)/1024, (y+120)/512, (x+248)/1024, (y+198)/512
    return (x+7)/1024, (y+7)/512, (x+249)/1024, (y+249)/512


def paint_maps():
    rng = np.random.default_rng(48718)
    y, x = np.mgrid[:256, :256].astype(float)
    col = np.zeros((512, 1024, 3))
    height = np.zeros(col.shape[:2])
    spec = np.zeros_like(col)
    spec[..., 0] = 255

    def noise(blur):
        values = gaussian_filter(rng.normal(size=x.shape), blur, mode="wrap")
        return (values-values.mean())/values.std()

    for i, base in enumerate(PALETTES):
        tile = TILES[i]
        grit, grain, blot, age = noise(.33), noise((.8, 12)), noise(3.7), noise(14)
        # U starts and ends at real metal rims. V wraps around the casing.
        edge = np.minimum(abs(x-7), abs(x-249))
        exposed = np.exp(-edge/3.6)
        dye = np.broadcast_to(np.asarray(base, dtype=float), (*x.shape, 3)).copy()
        relief = .09*grit
        luma = 1.35*grit + 2.2*blot + 2.0*age
        shine = np.full(x.shape, (82, 89, 158, 95, 142, 31, 20, 54)[i], dtype=float)
        power = np.full(x.shape, (99, 104, 151, 95, 137, 46, 38, 77)[i], dtype=float)
        if tile in ("red", "blue", "dark"):
            # Isolated edge knocks and fine drag scratches reveal the dark primer first.
            scars = np.zeros(x.shape)
            for _ in range(14):
                xx, yy = rng.uniform(4, 250, 2)
                long = rng.uniform(5, 37)
                angle = rng.uniform(-.72, .72)
                along = (x-xx)*np.cos(angle)+(y-yy)*np.sin(angle)
                across = (y-yy)*np.cos(angle)-(x-xx)*np.sin(angle)
                stroke = np.exp(-(along/long)**4-(across/.70)**2)
                scars = np.maximum(scars, stroke*np.clip(.50+.25*blot, 0, 1))
            chip = np.clip((blot*.72+exposed*2.95+grit*.22-2.35)*1.8, 0, 1)
            metal = np.maximum(np.clip((chip-.50)*1.8, 0, 1), scars*.57)
            primer = np.maximum(chip, scars)
            dye += (np.array((70, 65, 56))-base)*primer[..., None]
            dye += (np.array((137, 139, 128))-(70, 65, 56))*metal[..., None]
            oxide = np.clip((blot+age*.6-1.4)*1.4, 0, 1)*primer*(1-metal)
            dye += oxide[..., None]*[14, -10, -14]
            luma += .95*grain
            relief += .11*blot-.58*primer
            shine += 73*metal-22*oxide
            power += 59*metal-17*oxide
        elif tile in ("steel", "brass"):
            polish = np.clip(.28+.27*age+.26*exposed, 0, 1)
            patina = np.clip((age+.45*blot-.46)*.55, 0, .75)
            swipe = noise((.38, 22))
            if tile == "steel":
                dye += patina[..., None]*[-18, -17, -10]
                luma += 2.4*grain+2.5*swipe+4.8*polish
            else:
                dye += patina[..., None]*[-39, -26, -11]
                luma += 2.5*grain+1.9*swipe+6*polish
            relief += .14*swipe+.14*blot
            shine += 32*polish-44*patina
            power += 30*polish-50*patina
        elif tile == "grip":
            check = (np.cos((x+y*.70)*.52)*np.cos((x-y*.70)*.52))
            groove = np.clip((check-.37)*1.85, 0, 1)
            rub = np.clip(.42+.28*age, 0, 1)
            luma += -6*groove+4*rub
            relief += -.60*groove*(1-.66*rub)
            shine += 21*rub
            power += 17*rub
        elif tile == "rope":
            w = (y+.28*x+.61*np.sin(x/29))*(2*np.pi/14.6)
            valleys = ((1+np.cos(w))*.5)**3.4
            yarn = np.cos(.56*x-.36*y+.50*np.sin(w))
            loose = np.clip((noise((1.1, 4.0))-1.55)*.7, 0, 1)
            luma += -22*valleys+2.8*yarn+7*loose
            relief += -1.32*valleys+.18*yarn+.25*loose
            shine -= 6*valleys
        dye += luma[..., None]
        region = np.s_[i//4*256:(i//4+1)*256, i%4*256:(i%4+1)*256]
        col[region] = dye
        height[region] = relief
        spec[region][..., 1] = shine+1.5*grain
        spec[region][..., 2] = power+2*blot

    # Thin screen-printed maker's plates sit within their original mapped borders.
    ink = Image.new("L", (1024, 512))
    draw = ImageDraw.Draw(ink)
    bold = ImageFont.truetype("C:/Windows/Fonts/arialbd.ttf", 24)
    narrow = ImageFont.truetype("C:/Windows/Fonts/consola.ttf", 15)
    for top, title, line in ((272, "RECOVERY", "TYPE 08   /   SERIES 2"),
                              (376, "HAND WINCH", "M 04   /   No. 0048")):
        region = np.s_[top-4:top+83, 772:1020]
        under = col[region].mean(axis=-1)
        col[region] = np.array((45, 53, 49))+(under-under.mean())[..., None]
        spec[region][..., 1:] = (60, 82)
        draw.rounded_rectangle((780,top+3,1012,top+75),radius=5,outline=169,width=2)
        draw.text((896, top+24), title, font=bold, fill=234, anchor="mm")
        draw.text((896, top+54), line, font=narrow, fill=207, anchor="mm")
    ink = np.asarray(ink)/255
    grain = rng.normal(size=ink.shape)
    ink *= np.clip(.96+.06*grain, .30, 1)
    col += ink[..., None]*[162, 148, 116]
    height += .22*ink
    spec[..., 1] -= ink*15

    # Sub-rects carry generous gutters through the first mip levels.
    for surface, bounds in (("webbing", (770, 459, 969, 512)), ("wire", (972,459,1024,512))):
        left, top, right, bottom = bounds
        yy, xx = np.mgrid[top:bottom,left:right]
        j, k = yy-464, xx-776
        fuzz = rng.normal(size=xx.shape)
        if surface == "webbing":
            diag = np.where((k//17)%2, 1., -1.)
            weave = np.sin(1.5*k+.68*j*diag)*np.cos(j*1.8)
            hem = np.exp(-((j-5)/1.8)**2)+np.exp(-((j-37)/1.8)**2)
            stitch = hem*np.clip(np.cos(k*.60)*2.3+.35, 0, 1)
            tint = np.array((76, 77, 60))+(3*weave+1.6*fuzz)[..., None]
            tint += stitch[..., None]*[30, 27, 20]
            relief = .40*weave+.68*stitch
            reflect = (28, 39)
        else:
            coil = np.cos(.81*j+.11*k)
            oxide = gaussian_filter(fuzz, 3)
            oxide = np.clip((oxide/oxide.std()-.38)*.50, 0, .8)
            tint = np.array((123, 90, 68))+(6*coil+1.8*fuzz)[..., None]
            tint += oxide[..., None]*[-31, -14, -6]
            relief = .42*coil
            reflect = (107, 115)
        region = np.s_[top:bottom, left:right]
        col[region] = tint
        height[region] = relief
        spec[region][..., 1:] = reflect

    dy, dx = np.gradient(gaussian_filter(height, .48))
    normals = np.stack((-dx, dy, np.ones_like(dx)), axis=-1)
    normals /= np.linalg.norm(normals, axis=-1, keepdims=True)
    return {s: Image.fromarray(np.uint8(np.rint(np.clip(a, 0, 255))))
            for s, a in (("co", col), ("nohq", (normals+1)*127.5), ("smdi", spec))}


def paint():
    with TemporaryDirectory() as tmp:
        for suffix, raster in paint_maps().items():
            stem = "capture_hardware_"+suffix
            src = Path(tmp)/(stem+".png")
            raster.save(src)
            if suffix == "co":
                raster.save(ART/(stem+".png"))
            destination = DATA/(stem+".paa")
            subprocess.run([str(CONVERTER), str(src), str(destination)], check=True, capture_output=True)
            assert destination.read_bytes()[2:6] == b"GGAT"


if __name__ == "__main__":
    paint()
