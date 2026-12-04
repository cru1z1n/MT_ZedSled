"""Background Blender worker: round the editable sled's injection-moulded edges."""

import json
import sys
from pathlib import Path

import bmesh


def round_shell(source):
    mesh = bmesh.new()
    points = [mesh.verts.new(point) for point in source["points"]]
    for indices, material in source["faces"]:
        # The P3D surface winding is opposite to Blender's right-handed geometry.
        face = mesh.faces.new([points[i] for i in reversed(indices)])
        face.material_index = material
    mesh.normal_update()
    bmesh.ops.dissolve_limit(mesh, angle_limit=.0005, use_dissolve_boundaries=False,
                             verts=list(mesh.verts), edges=list(mesh.edges), delimit={"MATERIAL"})
    mesh.normal_update()
    edges = [edge for edge in mesh.edges if edge.is_manifold and edge.calc_face_angle() > .29]
    bmesh.ops.bevel(mesh, geom=edges, offset=.0048, segments=source["segments"],
                    affect="EDGES", profile=.5, clamp_overlap=True, loop_slide=True)
    bmesh.ops.triangulate(mesh, faces=[face for face in mesh.faces if len(face.verts) > 4])
    mesh.normal_update()
    mesh.verts.index_update()
    # Flat broad panels blend into small bevel facets at their shared vertices.
    result = {"points": [list(v.co) for v in mesh.verts], "faces": []}
    for face in mesh.faces:
        small = face.calc_area() < .0015
        vertices = list(reversed(list(face.verts)))
        normals = [list(-(v.normal if small else face.normal)) for v in vertices]
        result["faces"].append(([v.index for v in vertices], normals, face.material_index))
    mesh.free()
    return result


if __name__ == "__main__":
    source, target = map(Path, sys.argv[sys.argv.index("--")+1:])
    target.write_text(json.dumps([round_shell(item) for item in json.loads(source.read_text())]))
