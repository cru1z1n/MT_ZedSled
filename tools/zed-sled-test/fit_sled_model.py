"""Fit the sled's visual chassis, ski treads, pose targets and first-person LOD."""

from io import BytesIO
from pathlib import Path
from shutil import copyfile
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "outputs/MT_ShoppingTrolley/art-source"))
from build_trolley import Lod

ART = ROOT / "outputs/MT_ZedSled/art-source"
DATA = ROOT / "MT_ZedSled/data"
PREFIX = r"AMTMods\MT_ZedSled\data"
COUNTS = struct.Struct("<6I")
TAG_LENGTH = struct.Struct("<I")
ANCHORS = {
    "grip_left": (-.186, .998, -.646),
    "grip_right": (.186, .998, -.646),
    "ski_tread_left": (-.257, .057, -.760),
    "ski_tread_right": (.257, .057, -.760),
    "ski_ground_tail": (0, 0, -.60),
    "ski_ground_nose": (0, 0, .69),
    "sled_headlight_start": (.239, .235, .845),
    "sled_headlight_end": (.239, .214073, 1.144269),
    "sled_brake_pivot": (.310, .115, -.425),
}

STAGES = ("build_frame", "build_chair", "build_winch", "build_harpoon")


def tag_stage(lod, stage, indices):
    header, points, normals, faces, tags, resolution = lod
    nv, nf = header[2], header[4]
    weights = bytearray(nv + nf)
    for index in indices:
        raw = faces[index][0]
        weights[nv + index] = 1
        for corner in range(TAG_LENGTH.unpack_from(raw)[0]):
            weights[TAG_LENGTH.unpack_from(raw, 4 + 16 * corner)[0]] = 1
    return header, points, normals, faces, tags[:-1] + [(b"\1", stage.encode(), bytes(weights))] + tags[-1:], resolution


def cstring(stream):
    value = bytearray()
    while (c := stream.read(1)) != b"\0":
        if not c:
            raise ValueError("Truncated MLOD string")
        value += c
    return bytes(value)


def read_lod(stream):
    if stream.read(4) != b"P3DM":
        raise ValueError("Expected a P3DM LOD")
    major, minor, vertices, normals, faces, flags = COUNTS.unpack(stream.read(COUNTS.size))
    points = stream.read(16 * vertices)
    vectors = stream.read(12 * normals)
    records = [(stream.read(72), cstring(stream), cstring(stream)) for _ in range(faces)]
    if stream.read(4) != b"TAGG":
        raise ValueError("Expected MLOD tags")
    tags = []
    while True:
        active = stream.read(1)
        name = cstring(stream)
        size, = TAG_LENGTH.unpack(stream.read(4))
        tags.append((active, name, stream.read(size)))
        if name == b"#EndOfFile#":
            break
    resolution, = struct.unpack("<f", stream.read(4))
    header = (major, minor, vertices, normals, faces, flags)
    return header, points, vectors, records, tags, resolution


def write_lod(stream, lod, resolution=None):
    header, points, normals, faces, tags, original = lod
    stream.write(b"P3DM" + COUNTS.pack(*header) + points + normals)
    for record, texture, material in faces:
        stream.write(record + texture + b"\0" + material + b"\0")
    stream.write(b"TAGG")
    for active, name, data in tags:
        stream.write(active + name + b"\0" + TAG_LENGTH.pack(len(data)) + data)
    stream.write(struct.pack("<f", original if resolution is None else resolution))


class TreadLod(Lod):
    def surface_uvs(self, surface):
        return (0, 0, 1, 1)

    def surface_files(self, surface):
        if surface == "rib":
            return "#(argb,8,8,3)color(0.15,0.16,0.15,1,CO)", PREFIX + "\\ski_tread.rvmat"
        return "#(argb,8,8,3)color(0.09,0.10,0.09,1,CO)", PREFIX + "\\ski_tread.rvmat"


def treads(resolution):
    lod = TreadLod(resolution)
    for x in (-.257, .257):
        lod.box((x-.043,.035,-.877),(x+.043,.050,-.646),"pad")
        for z in (-.848,-.816,-.784,-.752,-.720,-.688,-.656):
            lod.box((x-.035,.050,z-.007),(x+.035,.057,z+.007),"rib")
    temp = BytesIO()
    lod.write(temp)
    return read_lod(BytesIO(temp.getvalue()))


def merge_visual(lod, addition):
    header, points, normals, base_faces, tags, resolution = lod
    major, minor, nv, nn, nf, flags = header
    added_header, added_points, added_normals, added_faces, _, _ = addition
    faces = base_faces.copy()
    for raw, texture, material in added_faces:
        face = bytearray(raw)
        count, = TAG_LENGTH.unpack_from(face)
        for corner in range(count):
            offset = 4 + 16 * corner
            vertex, normal = struct.unpack_from("<2I", face, offset)
            struct.pack_into("<2I", face, offset, vertex + nv, normal + nn)
        faces.append((bytes(face), texture, material))
    _, _, av, an, af, _ = added_header
    added_tags = []
    for active, name, content in tags[:-1]:
        if not name.startswith(b"#"):
            assert len(content) == nv + nf
            content = content[:nv] + bytes(av) + content[nv:] + bytes(af)
        added_tags.append((active,name,content))
    for active, name, content in addition[4]:
        if not name.startswith(b"#"):
            assert len(content) == av + af
            weights = bytes(nv) + content[:av] + bytes(nf) + content[av:]
            existing = next((i for i, item in enumerate(added_tags) if item[1] == name), None)
            if existing is None:
                added_tags.append((active, name, weights))
            else:
                assert name.decode() in STAGES
                weights = bytes(a | b for a, b in zip(added_tags[existing][2], weights))
                added_tags[existing] = (active, name, weights)
    return (major, minor, nv+av, nn+an, nf+af, flags), points+added_points, normals+added_normals, faces, added_tags+tags[-1:], resolution


def add_anchors(lod, anchors=ANCHORS):
    return add_memory_selections(lod, {name: (point,) for name, point in anchors.items()})


def add_memory_selections(lod, selections):
    header, points, normals, faces, tags, resolution = lod
    major, minor, nv, nn, nf, flags = header
    count = sum(len(positions) for positions in selections.values())
    assert nf == 0
    updated = [(active, name, data if name.startswith(b"#") else data + bytes(count))
               for active, name, data in tags[:-1]]
    index = nv
    for name, positions in selections.items():
        weights = bytearray(nv + count)
        for position in positions:
            points += struct.pack("<3fI", *position, 0)
            weights[index] = 1
            index += 1
        updated.append((b"\1", name.encode(), bytes(weights)))
    return (major, minor, nv+count, nn, nf, flags), points, normals, faces, updated+tags[-1:], resolution


def read_model(path):
    stream = BytesIO(path.read_bytes())
    if stream.read(4) != b"MLOD":
        raise ValueError(f"Expected an editable MLOD at {path}")
    version, count = struct.unpack("<2I", stream.read(8))
    lods = [read_lod(stream) for _ in range(count)]
    assert not stream.read()
    return version, lods


def write_model(path, version, lods):
    model = BytesIO()
    model.write(b"MLOD" + struct.pack("<2I", version, len(lods)))
    for lod in lods:
        write_lod(model, lod)
    path.write_bytes(model.getvalue())


def fit_chair(output_dir=DATA):
    from build_capture_model import storage, part_lod
    from build_sled_chassis import build_visuals
    output_dir=Path(output_dir)
    output_dir.mkdir(parents=True,exist_ok=True)
    version, lods = read_model(ART / "zed_sled_base.p3d")
    assert all(x[-1] != 1100 for x in lods)
    lods[:2]=build_visuals(lods[:2])
    for i in (0,1):
        lods[i] = merge_visual(lods[i], treads(lods[i][-1]))
        lods[i] = merge_visual(lods[i], part_lod(lods[i][-1],storage))
    blank = ROOT/"MT_ShoppingTrolley/data/proxies/mt_trolley_battery.p3d"
    for name in ("mt_zedsled_battery","mt_zedsled_gas","mt_zedsled_headlight",
                 "mt_zedsled_drybag","mt_zedsled_toolcase","mt_zedsled_sparegas"):
        copyfile(blank,output_dir/(name+".p3d"))
    memory = next(i for i, x in enumerate(lods) if abs(x[-1] / 1e15 - 1) < .001)
    lods[memory] = add_anchors(lods[memory])
    shadow = next(i for i, x in enumerate(lods) if x[-1] == 10000)
    # The original shadow has two skis, a seat pan and a seat back. Retain its
    # closed volumes, and hide just the latter two with the chair during assembly.
    shadow_lod = lods[shadow]
    chair_faces = {i for _, name, data in shadow_lod[4]
                  if name in (b"component03", b"component04")
                  for i, value in enumerate(data[shadow_lod[0][2]:]) if value}
    assert len(chair_faces) == 24
    lods[shadow] = tag_stage(shadow_lod, "build_chair", chair_faces)
    pilot = (*lods[0][:-1], 1100)
    lods.insert(2, pilot)
    write_model(output_dir / "zed_sled.p3d", version, lods)


if __name__ == "__main__":
    import argparse
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--output-dir",type=Path,default=DATA)
    fit_chair(parser.parse_args().output_dir)
