"""Model the artist Justiciar breastplate in Blender.

This is a cage-modelling workflow, not a station loft:
a low-poly control mesh is shaped with edge loops, mirrored, subdivided,
solidified, and bevelled. The .blend keeps the editable cage.

Coordinates match PCW bind space: metres, +X right, +Y up, +Z forward.
"""

import os

import bmesh
import bpy
from mathutils import Vector


ROOT = os.path.dirname(os.path.abspath(__file__))
BLEND_PATH = os.path.join(ROOT, "justiciar_breastplate_artist.blend")
GLB_PATH = os.path.join(ROOT, "justiciar_breastplate_artist.glb")

# Right-half control cage. Column 0 is the centre ridge; the last column is the
# side edge. Vertices are placed individually for silhouette and volume.
CAGE = [
    # neck edge with centre scoop and open arm corners
    [
        (0.000, 1.544, 0.206),
        (0.018, 1.550, 0.198),
        (0.046, 1.560, 0.186),
        (0.082, 1.570, 0.164),
        (0.118, 1.574, 0.132),
        (0.146, 1.570, 0.092),
        (0.160, 1.556, 0.040),
        (0.166, 1.536, -0.008),
    ],
    # upper chest and arm opening
    [
        (0.000, 1.508, 0.256),
        (0.018, 1.510, 0.244),
        (0.050, 1.514, 0.230),
        (0.092, 1.518, 0.204),
        (0.132, 1.516, 0.160),
        (0.164, 1.500, 0.104),
        (0.184, 1.474, 0.038),
        (0.194, 1.440, -0.018),
    ],
    # fullest chest
    [
        (0.000, 1.436, 0.300),
        (0.018, 1.436, 0.286),
        (0.052, 1.436, 0.270),
        (0.098, 1.434, 0.244),
        (0.146, 1.430, 0.192),
        (0.190, 1.424, 0.128),
        (0.218, 1.414, 0.052),
        (0.232, 1.398, -0.028),
    ],
    # lower chest
    [
        (0.000, 1.348, 0.282),
        (0.018, 1.348, 0.268),
        (0.050, 1.346, 0.252),
        (0.092, 1.344, 0.224),
        (0.136, 1.340, 0.176),
        (0.176, 1.334, 0.116),
        (0.198, 1.326, 0.042),
        (0.208, 1.314, -0.022),
    ],
    # waist taper
    [
        (0.000, 1.256, 0.210),
        (0.016, 1.256, 0.198),
        (0.042, 1.254, 0.186),
        (0.074, 1.252, 0.164),
        (0.106, 1.250, 0.128),
        (0.134, 1.246, 0.082),
        (0.150, 1.242, 0.028),
        (0.160, 1.234, -0.016),
    ],
    # upper hem
    [
        (0.000, 1.186, 0.184),
        (0.016, 1.188, 0.174),
        (0.040, 1.190, 0.164),
        (0.070, 1.192, 0.146),
        (0.102, 1.192, 0.114),
        (0.128, 1.190, 0.072),
        (0.144, 1.186, 0.022),
        (0.154, 1.180, -0.012),
    ],
    # lower hem with centre drop
    [
        (0.000, 1.126, 0.172),
        (0.016, 1.134, 0.162),
        (0.040, 1.142, 0.152),
        (0.070, 1.148, 0.134),
        (0.102, 1.150, 0.104),
        (0.128, 1.148, 0.064),
        (0.144, 1.144, 0.018),
        (0.154, 1.138, -0.014),
    ],
]


def clear_scene():
    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)
    for block in (bpy.data.meshes, bpy.data.materials, bpy.data.curves):
        for item in list(block):
            block.remove(item)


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
    material.diffuse_color = (color[0], color[1], color[2], 1.0)
    return material


def new_collection(name):
    collection = bpy.data.collections.new(name)
    bpy.context.scene.collection.children.link(collection)
    return collection


def link_object(obj, collection):
    collection.objects.link(obj)
    if obj.name in bpy.context.scene.collection.objects:
        bpy.context.scene.collection.objects.unlink(obj)


def build_cage_mesh():
    rows = len(CAGE)
    cols = len(CAGE[0])
    verts = [coord for row in CAGE for coord in row]
    faces = []
    for r in range(rows - 1):
        for c in range(cols - 1):
            i00 = r * cols + c
            i10 = r * cols + c + 1
            i01 = (r + 1) * cols + c
            i11 = (r + 1) * cols + c + 1
            faces.append((i00, i10, i11, i01))
    mesh = bpy.data.meshes.new("breastplate_cage")
    mesh.from_pydata(verts, [], faces)
    mesh.update()
    return mesh


def set_cage_creases(obj):
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.mode_set(mode="EDIT")
    bm = bmesh.from_edit_mesh(obj.data)
    crease_layer = bm.edges.layers.float.get("crease_edge")
    if crease_layer is None:
        crease_layer = bm.edges.layers.float.new("crease_edge")
    for edge in bm.edges:
        if edge.is_boundary:
            edge[crease_layer] = 0.72
        else:
            xs = [abs(v.co.x) for v in edge.verts]
            if max(xs) < 0.020:
                edge[crease_layer] = 0.62
            elif max(xs) > 0.200:
                edge[crease_layer] = 0.18
    bmesh.update_edit_mesh(obj.data)
    bpy.ops.object.mode_set(mode="OBJECT")


def add_mod(obj, name, mod_type):
    return obj.modifiers.new(name=name, type=mod_type)


def make_normals_forward(obj):
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.normals_make_consistent(inside=False)
    bpy.ops.object.mode_set(mode="OBJECT")
    obj.select_set(False)

    # The open shell must face +Z so thickness grows backward and the trim
    # stays on the visible chest.
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bm.faces.ensure_lookup_table()
    forward = 0
    backward = 0
    for face in bm.faces:
        if face.normal.z >= 0.0:
            forward += 1
        else:
            backward += 1
    bm.free()
    if backward > forward:
        bpy.context.view_layer.objects.active = obj
        obj.select_set(True)
        bpy.ops.object.mode_set(mode="EDIT")
        bpy.ops.mesh.select_all(action="SELECT")
        bpy.ops.mesh.flip_normals()
        bpy.ops.object.mode_set(mode="OBJECT")
        obj.select_set(False)


def apply_modifiers(obj):
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    for modifier in list(obj.modifiers):
        bpy.ops.object.modifier_apply(modifier=modifier.name)
    obj.select_set(False)


def shade_smooth(obj):
    for poly in obj.data.polygons:
        poly.use_smooth = True


def unwrap(obj):
    bpy.context.view_layer.objects.active = obj
    obj.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(angle_limit=1.15192, island_margin=0.02)
    bpy.ops.object.mode_set(mode="OBJECT")
    obj.select_set(False)


def duplicate_object(obj, name, collection):
    copy = obj.copy()
    copy.data = obj.data.copy()
    copy.name = name
    copy.data.name = name
    link_object(copy, collection)
    return copy


def ordered_boundary_verts(bm):
    bm.edges.ensure_lookup_table()
    unused = {edge.index for edge in bm.edges if edge.is_boundary}
    if not unused:
        return []
    start = unused.pop()
    edge = bm.edges[start]
    loop = [edge.verts[0], edge.verts[1]]
    guard = 0
    while unused and guard < 20000:
        guard += 1
        found = False
        for candidate in list(unused):
            other = bm.edges[candidate]
            if loop[-1] in other.verts:
                loop.append(other.other_vert(loop[-1]))
                unused.remove(candidate)
                found = True
                break
        if not found:
            break
    if loop and loop[0] == loop[-1]:
        loop = loop[:-1]
    return loop


def make_trim(shell, collection, material):
    src = bmesh.new()
    src.from_mesh(shell.data)
    src.verts.ensure_lookup_table()
    src.edges.ensure_lookup_table()
    src.normal_update()
    loop = ordered_boundary_verts(src)
    if len(loop) < 12:
        src.free()
        raise RuntimeError("breastplate boundary is too small to trim")

    bm = bmesh.new()
    outer = []
    inner = []
    back = []
    normals = []
    for vert in loop:
        normal = vert.normal.normalized() if vert.normal.length > 1.0e-8 else Vector((0.0, 0.0, 1.0))
        inward = Vector((0.0, 0.0, 0.0))
        for edge in vert.link_edges:
            if edge.is_boundary:
                continue
            inward += edge.other_vert(vert).co - vert.co
        if inward.length < 1.0e-8:
            inward = Vector((-vert.co.x, 1.35 - vert.co.y, 0.0))
        inward = inward - normal * inward.dot(normal)
        if inward.length < 1.0e-8:
            inward = Vector((-vert.co.x, 0.0, 0.0))
        inward.normalize()
        outward = -inward
        outer.append(bm.verts.new(vert.co + normal * 0.0012 + outward * 0.0007))
        inner.append(bm.verts.new(vert.co + inward * 0.0046 + normal * 0.0014))
        back.append(bm.verts.new(vert.co - normal * 0.0096 + outward * 0.0007))
        normals.append(normal)

    bm.verts.ensure_lookup_table()
    count = len(loop)
    for i in range(count):
        j = (i + 1) % count
        band = bm.faces.new((outer[i], inner[i], inner[j], outer[j]))
        lip = bm.faces.new((outer[i], outer[j], back[j], back[i]))
        expected = (normals[i] + normals[j]).normalized()
        if band.normal.dot(expected) < 0.0:
            band.normal_flip()
        outward = expected.copy()
        if lip.normal.dot(outward) < 0.0:
            lip.normal_flip()
    src.free()

    mesh = bpy.data.meshes.new("breastplate_trim")
    bm.to_mesh(mesh)
    bm.free()
    obj = bpy.data.objects.new("breastplate_trim", mesh)
    link_object(obj, collection)
    obj.data.materials.append(material)
    shade_smooth(obj)
    unwrap(obj)
    return obj


def configure_scene():
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    scene.render.engine = "BLENDER_EEVEE_NEXT"


def export_glb(path):
    bpy.ops.object.select_all(action="DESELECT")
    for name in ("breastplate", "breastplate_trim"):
        obj = bpy.data.objects.get(name)
        if obj is not None:
            obj.hide_set(False)
            obj.hide_render = False
            obj.select_set(True)
    bpy.ops.export_scene.gltf(
        filepath=path,
        export_format="GLB",
        use_selection=True,
        export_yup=False,
        export_normals=True,
        export_texcoords=True,
        export_materials="EXPORT",
        export_apply=True,
    )


def main():
    clear_scene()
    configure_scene()
    collection = new_collection("JusticiarBreastplateArtist")

    steel = ensure_material("steel_blackened", (0.12, 0.12, 0.13), 0.78, 0.54)
    gold = ensure_material("gold_worn", (0.62, 0.48, 0.22), 0.86, 0.40)

    cage = bpy.data.objects.new("breastplate_cage", build_cage_mesh())
    link_object(cage, collection)
    set_cage_creases(cage)

    mirror = add_mod(cage, "Mirror", "MIRROR")
    mirror.use_axis[0] = True
    mirror.use_clip = True
    mirror.merge_threshold = 0.0005

    subsurf = add_mod(cage, "Subdivision", "SUBSURF")
    subsurf.levels = 3
    subsurf.render_levels = 3
    subsurf.quality = 3

    finished = duplicate_object(cage, "breastplate", collection)
    apply_modifiers(finished)
    make_normals_forward(finished)
    make_trim(finished, collection, gold)

    solidify = add_mod(finished, "Thickness", "SOLIDIFY")
    solidify.thickness = 0.010
    solidify.offset = -1.0
    solidify.use_rim = True
    solidify.use_even_offset = True

    bevel = add_mod(finished, "EdgeBevel", "BEVEL")
    bevel.width = 0.0022
    bevel.segments = 3
    bevel.limit_method = "ANGLE"
    bevel.angle_limit = 0.610865
    bevel.harden_normals = True
    apply_modifiers(finished)

    finished.data.materials.append(steel)
    shade_smooth(finished)
    unwrap(finished)

    weighted = add_mod(finished, "WeightedNormal", "WEIGHTED_NORMAL")
    weighted.keep_sharp = True
    apply_modifiers(finished)

    cage.hide_render = True
    cage.display_type = "WIRE"

    bpy.ops.wm.save_as_mainfile(filepath=BLEND_PATH)
    export_glb(GLB_PATH)
    print("Wrote", BLEND_PATH)
    print("Wrote", GLB_PATH)


if __name__ == "__main__":
    main()
