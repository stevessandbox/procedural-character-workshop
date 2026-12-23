"""Author the Justiciar hybrid breastplate in Blender.

The mesh is built in PCW bind-pose coordinates:
metres, +X right, +Y up, +Z forward, origin at the world origin.

Blender is used as the external modelling tool. The exported GLB keeps those
axes by disabling the usual Y-up conversion.
"""

import math
import os

import bmesh
import bpy
from mathutils import Vector


OUTPUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "justiciar_breastplate.glb")

# Landmark stations reconstructed from the Knight Templar front and side views,
# scaled to the Justiciar bind-pose body. Values are approximate targets.
STATIONS = [
    # y, half_width, front_z, side_z, ridge
    # side_z reaches toward the existing backplate so the assembled torso closes.
    (1.574, 0.178, 0.196, 0.018, 0.006),
    (1.548, 0.204, 0.228, 0.024, 0.008),
    (1.512, 0.218, 0.256, 0.030, 0.011),
    (1.468, 0.224, 0.278, 0.034, 0.013),
    (1.428, 0.222, 0.286, 0.034, 0.014),
    (1.378, 0.214, 0.268, 0.030, 0.012),
    (1.318, 0.198, 0.232, 0.024, 0.010),
    (1.258, 0.180, 0.194, 0.018, 0.008),
    (1.208, 0.172, 0.176, 0.014, 0.007),
    (1.162, 0.178, 0.168, 0.012, 0.006),
]

ROWS = 33
COLS = 41
THICKNESS = 0.010
RIM = 0.007


def lerp(a, b, t):
    return a + (b - a) * t


def sample_station(y):
    if y >= STATIONS[0][0]:
        return STATIONS[0]
    if y <= STATIONS[-1][0]:
        return STATIONS[-1]
    for i in range(len(STATIONS) - 1):
        y0 = STATIONS[i][0]
        y1 = STATIONS[i + 1][0]
        if y0 >= y >= y1:
            t = 0.0 if y0 == y1 else (y0 - y) / (y0 - y1)
            return tuple(lerp(STATIONS[i][k], STATIONS[i + 1][k], t) for k in range(5))
    return STATIONS[-1]


def smoothstep(edge0, edge1, x):
    t = max(0.0, min(1.0, (x - edge0) / (edge1 - edge0)))
    return t * t * (3.0 - 2.0 * t)


def outer_point(row, col):
    t = row / float(ROWS - 1)
    u = (col / float(COLS - 1)) * 2.0 - 1.0
    y_top = STATIONS[0][0]
    y_hem = STATIONS[-1][0]
    y = lerp(y_top, y_hem, t)

    # Neck scoop and shaped hem.
    centre = 1.0 - abs(u)
    y -= 0.010 * centre * (1.0 - smoothstep(0.0, 0.18, t))
    y -= 0.030 * (centre ** 1.35) * smoothstep(0.78, 1.0, t)

    _y, half_width, front_z, side_z, ridge = sample_station(y)

    # Arm openings occupy only the upper plate, beside the shoulders.
    arm = (1.0 - smoothstep(0.06, 0.24, t)) * smoothstep(0.62, 1.0, abs(u))
    half_width *= 1.0 - 0.18 * arm
    side_z -= 0.022 * arm

    x = half_width * u
    frontness = 1.0 - abs(u) ** 1.35
    z = side_z + (front_z - side_z) * frontness
    z += ridge * math.exp(-((u / 0.15) ** 2))

    # Rolled outer rim: lift the border slightly so the edge reads as plate.
    edge = smoothstep(0.86, 1.0, abs(u))
    z += 0.004 * edge
    if t < 0.06 or t > 0.94:
        z += 0.003

    return Vector((x, y, z)), u, t, frontness


def inward_offset(point, u, frontness):
    offset = Vector((
        -THICKNESS * 0.28 * u,
        0.0,
        -THICKNESS * (0.42 + 0.58 * frontness),
    ))
    return point + offset


def ensure_material(name, color, metallic, roughness):
    material = bpy.data.materials.get(name)
    if material is None:
        material = bpy.data.materials.new(name)
    material.use_nodes = True
    principled = material.node_tree.nodes.get("Principled BSDF")
    if principled is not None:
        principled.inputs["Base Color"].default_value = (color[0], color[1], color[2], 1.0)
        principled.inputs["Metallic"].default_value = metallic
        principled.inputs["Roughness"].default_value = roughness
    return material


def add_grid_surface(bm, points, flip=False):
    verts = [[bm.verts.new(point) for point in row] for row in points]
    bm.verts.ensure_lookup_table()
    for row in range(len(points) - 1):
        for col in range(len(points[row]) - 1):
            v00 = verts[row][col]
            v10 = verts[row][col + 1]
            v01 = verts[row + 1][col]
            v11 = verts[row + 1][col + 1]
            if flip:
                bm.faces.new((v00, v01, v11, v10))
            else:
                bm.faces.new((v00, v10, v11, v01))
    return verts


def stitch_loop(bm, outer, inner, reverse=False):
    count = len(outer)
    for i in range(count):
        j = (i + 1) % count
        if reverse:
            bm.faces.new((outer[i], inner[i], inner[j], outer[j]))
        else:
            bm.faces.new((outer[i], outer[j], inner[j], inner[i]))


def boundary_loop(verts):
    rows = len(verts)
    cols = len(verts[0])
    loop = []
    for col in range(cols):
        loop.append(verts[0][col])
    for row in range(1, rows):
        loop.append(verts[row][cols - 1])
    for col in range(cols - 2, -1, -1):
        loop.append(verts[rows - 1][col])
    for row in range(rows - 2, 0, -1):
        loop.append(verts[row][0])
    return loop


def build_breastplate():
    bm = bmesh.new()
    outer_pts = []
    inner_pts = []
    meta = []
    for row in range(ROWS):
        outer_row = []
        inner_row = []
        meta_row = []
        for col in range(COLS):
            point, u, t, frontness = outer_point(row, col)
            outer_row.append(point)
            inner_row.append(inward_offset(point, u, frontness))
            meta_row.append((u, t, frontness))
        outer_pts.append(outer_row)
        inner_pts.append(inner_row)
        meta.append(meta_row)

    outer_verts = add_grid_surface(bm, outer_pts, flip=False)
    inner_verts = add_grid_surface(bm, inner_pts, flip=True)
    stitch_loop(bm, boundary_loop(outer_verts), boundary_loop(inner_verts), reverse=False)

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new("breastplate")
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()

    uv = mesh.uv_layers.new(name="UVMap")
    for poly in mesh.polygons:
        for loop_index in poly.loop_indices:
            vert = mesh.vertices[mesh.loops[loop_index].vertex_index]
            u = 0.5 + vert.co.x / 0.50
            v = (vert.co.y - STATIONS[-1][0]) / (STATIONS[0][0] - STATIONS[-1][0] + 0.04)
            uv.data[loop_index].uv = (u, v)

    obj = bpy.data.objects.new("breastplate", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(ensure_material("steel_blackened", (0.12, 0.12, 0.13), 0.78, 0.54))
    return obj, outer_pts, meta


def build_trim(outer_pts):
    bm = bmesh.new()
    rows = len(outer_pts)
    cols = len(outer_pts[0])
    rim_outer = []
    rim_inner = []

    def push(point, u, t, outward):
        direction = Vector((u, 0.0, 0.35 + 0.65 * (1.0 - abs(u))))
        if t < 0.08:
            direction = Vector((u * 0.4, 0.28, 0.42))
        elif t > 0.92:
            direction = Vector((u * 0.4, -0.40, 0.38))
        if direction.length < 1.0e-6:
            direction = Vector((0.0, 0.0, 1.0))
        direction.normalize()
        lifted = point + Vector((0.0, 0.0, 0.004))
        return lifted + direction * ((RIM + 0.006) if outward else 0.0015)

    # Front border strip following the plate edge.
    border = []
    for col in range(cols):
        point, u, t, _frontness = outer_point(0, col)
        border.append((point, u, t))
    for row in range(1, rows):
        point, u, t, _frontness = outer_point(row, cols - 1)
        border.append((point, u, t))
    for col in range(cols - 2, -1, -1):
        point, u, t, _frontness = outer_point(rows - 1, col)
        border.append((point, u, t))
    for row in range(rows - 2, 0, -1):
        point, u, t, _frontness = outer_point(row, 0)
        border.append((point, u, t))

    for point, u, t in border:
        rim_outer.append(bm.verts.new(push(point, u, t, True)))
        rim_inner.append(bm.verts.new(push(point, u, t, False)))
    bm.verts.ensure_lookup_table()
    count = len(border)
    for i in range(count):
        j = (i + 1) % count
        bm.faces.new((rim_inner[i], rim_inner[j], rim_outer[j], rim_outer[i]))

    # Medial ridge strip, kept as gold trim to match the current Justiciar kit.
    ridge_left = []
    ridge_right = []
    for row in range(rows):
        centre, _u, t, _f = outer_point(row, cols // 2)
        left = centre + Vector((-0.0055, 0.0, 0.0035))
        right = centre + Vector((0.0055, 0.0, 0.0035))
        ridge_left.append(bm.verts.new(left))
        ridge_right.append(bm.verts.new(right))
    for row in range(rows - 1):
        bm.faces.new((ridge_left[row], ridge_right[row], ridge_right[row + 1], ridge_left[row + 1]))

    bmesh.ops.recalc_face_normals(bm, faces=bm.faces)
    mesh = bpy.data.meshes.new("breastplate_trim")
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()
    uv = mesh.uv_layers.new(name="UVMap")
    for poly in mesh.polygons:
        for loop_index in poly.loop_indices:
            vert = mesh.vertices[mesh.loops[loop_index].vertex_index]
            uv.data[loop_index].uv = (0.5 + vert.co.x / 0.50, (vert.co.y - 1.14) / 0.46)

    obj = bpy.data.objects.new("breastplate_trim", mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(ensure_material("gold_worn", (0.62, 0.48, 0.22), 0.86, 0.40))
    return obj


def clear_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for block in (bpy.data.meshes, bpy.data.materials, bpy.data.curves):
        for item in list(block):
            block.remove(item)


def export_glb(path):
    bpy.ops.export_scene.gltf(
        filepath=path,
        export_format="GLB",
        export_yup=False,
        export_normals=True,
        export_texcoords=True,
        export_materials="EXPORT",
        export_apply=True,
        use_selection=False,
    )


def main():
    clear_scene()
    _plate, outer_pts, _meta = build_breastplate()
    build_trim(outer_pts)
    export_glb(OUTPUT)
    print("Wrote", OUTPUT)


if __name__ == "__main__":
    main()
