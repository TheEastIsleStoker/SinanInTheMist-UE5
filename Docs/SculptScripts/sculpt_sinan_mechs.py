import math
import os

import bmesh
import bpy
from mathutils import Vector


OUTPUT_DIRECTORY = r"C:\ProgramD\UEProject\classWork2\ArtAssets\FBX"
BRIDGE_PATH = os.path.join(OUTPUT_DIRECTORY, "SM_RotBridge.fbx")
GATE_PATH = os.path.join(OUTPUT_DIRECTORY, "SM_BronzeGate.fbx")


def reset_scene():
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")

    bpy.ops.object.select_all(action="SELECT")
    bpy.ops.object.delete(use_global=False)

    for mesh in list(bpy.data.meshes):
        if mesh.users == 0:
            bpy.data.meshes.remove(mesh)

    for material in list(bpy.data.materials):
        if material.users == 0:
            bpy.data.materials.remove(material)

    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    scene.unit_settings.length_unit = "METERS"


def make_material(name, color, metallic, roughness):
    material = bpy.data.materials.get(name)
    if material is None:
        material = bpy.data.materials.new(name)

    material.use_nodes = True
    material.diffuse_color = (*color, 1.0)

    bsdf = material.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*color, 1.0)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    return material


def deselect_all():
    if bpy.context.object and bpy.context.object.mode != "OBJECT":
        bpy.ops.object.mode_set(mode="OBJECT")
    for obj in bpy.context.selected_objects:
        obj.select_set(False)


def apply_bevel(obj, width, segments=2):
    if width <= 0.0:
        return
    modifier = obj.modifiers.new("ArchitecturalEdgeBreak", "BEVEL")
    modifier.width = width
    modifier.segments = segments
    modifier.limit_method = "ANGLE"
    modifier.angle_limit = math.radians(30.0)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.modifier_apply(modifier=modifier.name)


def box(name, center, dimensions, material, bevel=0.0, rotation=None):
    deselect_all()
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=center)
    obj = bpy.context.object
    obj.name = name
    obj.scale = dimensions
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)

    if rotation is not None:
        obj.rotation_euler = rotation

    if material is not None:
        obj.data.materials.append(material)

    apply_bevel(obj, bevel)
    return obj


def cylinder(
    name,
    center,
    radius,
    depth,
    material,
    vertices=32,
    rotation=(0.0, 0.0, 0.0),
    bevel=0.0,
    smooth_sides=True,
):
    deselect_all()
    bpy.ops.mesh.primitive_cylinder_add(
        vertices=vertices,
        radius=radius,
        depth=depth,
        end_fill_type="NGON",
        location=center,
        rotation=rotation,
    )
    obj = bpy.context.object
    obj.name = name

    if material is not None:
        obj.data.materials.append(material)

    for polygon in obj.data.polygons:
        polygon.use_smooth = smooth_sides and len(polygon.vertices) == 4

    apply_bevel(obj, bevel)
    return obj


def torus(name, center, major_radius, minor_radius, material, axis="Z"):
    rotation = (0.0, 0.0, 0.0)
    if axis == "X":
        rotation = (0.0, math.pi * 0.5, 0.0)
    elif axis == "Y":
        rotation = (math.pi * 0.5, 0.0, 0.0)

    deselect_all()
    bpy.ops.mesh.primitive_torus_add(
        major_segments=48,
        minor_segments=8,
        major_radius=major_radius,
        minor_radius=minor_radius,
        location=center,
        rotation=rotation,
    )
    obj = bpy.context.object
    obj.name = name
    obj.data.materials.append(material)

    for polygon in obj.data.polygons:
        polygon.use_smooth = True
    return obj


def ellipsoid(name, center, scale, material, segments=24, rings=12):
    deselect_all()
    bpy.ops.mesh.primitive_uv_sphere_add(
        segments=segments,
        ring_count=rings,
        radius=1.0,
        location=center,
    )
    obj = bpy.context.object
    obj.name = name
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(material)

    for polygon in obj.data.polygons:
        polygon.use_smooth = True
    return obj


def ico_boss(name, center, scale, material):
    deselect_all()
    bpy.ops.mesh.primitive_ico_sphere_add(
        subdivisions=1,
        radius=1.0,
        location=center,
    )
    obj = bpy.context.object
    obj.name = name
    obj.scale = scale
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.data.materials.append(material)
    return obj


def beam_between(name, start, end, width, height, material, bevel=0.006):
    start = Vector(start)
    end = Vector(end)
    direction = end - start
    midpoint = (start + end) * 0.5

    deselect_all()
    bpy.ops.mesh.primitive_cube_add(size=1.0, location=midpoint)
    obj = bpy.context.object
    obj.name = name
    obj.scale = (width, height, direction.length)
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    obj.rotation_mode = "QUATERNION"
    obj.rotation_quaternion = direction.to_track_quat("Z", "Y")
    obj.data.materials.append(material)
    apply_bevel(obj, bevel)
    return obj


def ribbon_prism(name, points, width, thickness, material, normal):
    points = [Vector(point) for point in points]
    normal = Vector(normal).normalized()
    half_width = width * 0.5
    half_thickness = thickness * 0.5
    side_vectors = []

    for index in range(len(points)):
        if index == 0:
            tangent = points[1] - points[0]
        elif index == len(points) - 1:
            tangent = points[-1] - points[-2]
        else:
            tangent = points[index + 1] - points[index - 1]

        if tangent.length < 1.0e-8:
            tangent = Vector((1.0, 0.0, 0.0))
        tangent.normalize()

        side = normal.cross(tangent)
        if side.length < 1.0e-8:
            side = normal.cross(Vector((0.0, 1.0, 0.0)))
        side.normalize()
        side_vectors.append(side)

    vertices = []
    for index, point in enumerate(points):
        if index == 0:
            miter = side_vectors[0]
            denominator = 1.0
        elif index == len(points) - 1:
            miter = side_vectors[-1]
            denominator = 1.0
        else:
            miter = side_vectors[index - 1] + side_vectors[index]
            if miter.length < 1.0e-8:
                miter = side_vectors[index]
            else:
                miter.normalize()
            denominator = max(0.25, abs(miter.dot(side_vectors[index])))

        offset = miter * (half_width / denominator)
        left = point + offset
        right = point - offset

        vertices.extend(
            [
                tuple(left + normal * half_thickness),
                tuple(right + normal * half_thickness),
                tuple(left - normal * half_thickness),
                tuple(right - normal * half_thickness),
            ]
        )

    faces = []
    for index in range(len(points) - 1):
        a = index * 4
        b = (index + 1) * 4
        faces.extend(
            [
                (a, a + 1, b + 1, b),
                (a + 2, b + 2, b + 3, a + 3),
                (a, b, b + 2, a + 2),
                (a + 1, a + 3, b + 3, b + 1),
            ]
        )

    faces.append((0, 2, 3, 1))
    last = (len(points) - 1) * 4
    faces.append((last, last + 1, last + 3, last + 2))

    mesh = bpy.data.meshes.new(name + "_Mesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()

    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(material)
    return obj


def prism_yz(name, polygon_yz, x_center, thickness, material):
    half_thickness = thickness * 0.5
    count = len(polygon_yz)
    vertices = []

    for x in (x_center - half_thickness, x_center + half_thickness):
        for y, z in polygon_yz:
            vertices.append((x, y, z))

    faces = [
        tuple(reversed(range(count))),
        tuple(range(count, count * 2)),
    ]

    for index in range(count):
        next_index = (index + 1) % count
        faces.append((index, next_index, next_index + count, index + count))

    mesh = bpy.data.meshes.new(name + "_Mesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()

    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()

    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    obj.data.materials.append(material)
    return obj


def boolean_difference(target, cutter):
    modifier = target.modifiers.new("ArchitecturalRecess", "BOOLEAN")
    modifier.operation = "DIFFERENCE"
    modifier.solver = "EXACT"
    modifier.object = cutter

    deselect_all()
    target.select_set(True)
    bpy.context.view_layer.objects.active = target
    bpy.ops.object.modifier_apply(modifier=modifier.name)

    cutter_mesh = cutter.data if cutter.type == "MESH" else None
    bpy.data.objects.remove(cutter, do_unlink=True)
    if cutter_mesh is not None and cutter_mesh.users == 0:
        bpy.data.meshes.remove(cutter_mesh)


def cut_octagonal_center(target, radius, depth, material, z_center=-0.08):
    cutter = cylinder(
        "OctagonalTurntableCutter",
        (0.0, 0.0, z_center),
        radius,
        depth,
        material,
        vertices=8,
        rotation=(0.0, 0.0, math.pi / 8.0),
    )
    boolean_difference(target, cutter)


def join_mesh(parts, object_name, material_order):
    if not parts:
        raise RuntimeError("No mesh parts were supplied for " + object_name)

    deselect_all()
    for obj in parts:
        obj.select_set(True)

    bpy.context.view_layer.objects.active = parts[0]
    bpy.ops.object.join()
    obj = bpy.context.object
    obj.name = object_name

    existing_materials = list(obj.data.materials)
    polygon_material_names = []

    for polygon in obj.data.polygons:
        material_index = polygon.material_index
        if material_index < len(existing_materials):
            material = existing_materials[material_index]
            polygon_material_names.append(material.name if material else material_order[0].name)
        else:
            polygon_material_names.append(material_order[0].name)

    obj.data.materials.clear()
    for material in material_order:
        obj.data.materials.append(material)

    material_indices = {
        material.name: index for index, material in enumerate(material_order)
    }
    for polygon, material_name in zip(obj.data.polygons, polygon_material_names):
        polygon.material_index = material_indices.get(
            material_name, material_indices[material_order[0].name]
        )

    return obj


def clean_and_smart_uv(obj):
    mesh = obj.data
    mesh.validate(verbose=False, clean_customdata=False)
    mesh.update()

    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()

    scene = bpy.context.scene
    scene.cursor.location = (0.0, 0.0, 0.0)
    deselect_all()
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.origin_set(type="ORIGIN_CURSOR")

    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(
        angle_limit=math.radians(66.0),
        island_margin=0.02,
    )
    bpy.ops.object.mode_set(mode="OBJECT")

    obj.data.update()


def world_bounds(obj):
    corners = [obj.matrix_world @ Vector(corner) for corner in obj.bound_box]
    minimum = Vector(
        (
            min(corner.x for corner in corners),
            min(corner.y for corner in corners),
            min(corner.z for corner in corners),
        )
    )
    maximum = Vector(
        (
            max(corner.x for corner in corners),
            max(corner.y for corner in corners),
            max(corner.z for corner in corners),
        )
    )
    return minimum, maximum


def validate_bounds(obj, expected_minimum, expected_maximum, label):
    minimum, maximum = world_bounds(obj)
    tolerance = 0.01

    for idx, (axis, expected) in enumerate(zip("xyz", expected_minimum)):
        if abs(minimum[idx] - expected) > tolerance:
            raise RuntimeError(
                f"{label} minimum {axis} is {minimum[idx]:.6f}, expected {expected:.6f}"
            )

    for idx, (axis, expected) in enumerate(zip("xyz", expected_maximum)):
        if abs(maximum[idx] - expected) > tolerance:
            raise RuntimeError(
                f"{label} maximum {axis} is {maximum[idx]:.6f}, expected {expected:.6f}"
            )


def triangle_count(obj):
    obj.data.calc_loop_triangles()
    return len(obj.data.loop_triangles)


def export_fbx(obj, filepath):
    os.makedirs(os.path.dirname(filepath), exist_ok=True)

    deselect_all()
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj

    bpy.ops.export_scene.fbx(
        filepath=filepath,
        check_existing=False,
        use_selection=True,
        object_types={"MESH"},
        global_scale=1.0,
        apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE",
        bake_space_transform=True,
        use_mesh_modifiers=True,
        mesh_smooth_type="FACE",
        use_custom_props=False,
        add_leaf_bones=False,
        use_tspace=False,
        path_mode="AUTO",
        axis_forward="-Y",
        axis_up="Z",
    )


def build_rotating_bridge():
    stone = make_material(
        "Mat_BridgeStone",
        (0.105, 0.145, 0.175),
        metallic=0.0,
        roughness=0.76,
    )
    bronze = make_material(
        "Mat_BridgeBronze",
        (0.105, 0.255, 0.205),
        metallic=0.82,
        roughness=0.43,
    )
    gold = make_material(
        "Mat_BridgeGold",
        (0.74, 0.39, 0.075),
        metallic=1.0,
        roughness=0.24,
    )

    parts = []

    parts.append(
        box(
            "BridgeStructuralDeck",
            (0.0, 0.0, -0.10),
            (6.0, 2.30, 0.12),
            stone,
            bevel=0.018,
        )
    )

    for x_index in range(6):
        x_center = -2.5 + x_index
        for y_center in (-0.575, 0.575):
            slab = box(
                f"BluestonePaving_{x_index}_{y_center:+.3f}",
                (x_center, y_center, -0.02),
                (0.992, 1.142, 0.04),
                stone,
                bevel=0.007,
            )
            cut_octagonal_center(slab, 0.790, 0.50, stone)
            parts.append(slab)

    cut_octagonal_center(parts[0], 0.790, 0.50, stone)

    drum = cylinder(
        "CarvedOctagonalTurntableDrum",
        (0.0, 0.0, -0.08),
        0.785,
        0.16,
        stone,
        vertices=8,
        rotation=(0.0, 0.0, math.pi / 8.0),
        bevel=0.008,
        smooth_sides=False,
    )
    parts.append(drum)

    for radius in (0.575, 0.690):
        groove = torus(
            "DrumIncisedRingCutter",
            (0.0, 0.0, -0.001),
            radius,
            0.008,
            stone,
            axis="Z",
        )
        boolean_difference(drum, groove)

    medallion_recess = cylinder(
        "MedallionRecessCutter",
        (0.0, 0.0, -0.020),
        0.315,
        0.050,
        stone,
        vertices=64,
    )
    boolean_difference(drum, medallion_recess)

    medallion = cylinder(
        "FlushGildedCompassMedallion",
        (0.0, 0.0, -0.017),
        0.314,
        0.034,
        gold,
        vertices=64,
    )
    parts.append(medallion)

    for index in range(8):
        angle = index * math.pi / 4.0
        compass_cut = box(
            "CompassIncisionCutter",
            (0.0, 0.0, -0.002),
            (0.50, 0.017, 0.006),
            gold,
            rotation=(0.0, 0.0, angle),
        )
        boolean_difference(medallion, compass_cut)

    parts.append(
        cylinder(
            "BronzeTurntableHub",
            (0.0, 0.0, -0.48),
            0.64,
            0.64,
            bronze,
            vertices=24,
            bevel=0.018,
        )
    )

    for z_center in (-0.285, -0.700):
        parts.append(
            cylinder(
                "BronzeHubRegisterCollar",
                (0.0, 0.0, z_center),
                0.675,
                0.060,
                bronze,
                vertices=24,
                bevel=0.008,
            )
        )

    for index in range(8):
        angle = index * math.pi / 4.0
        cosine = math.cos(angle)
        sine = math.sin(angle)
        start = (0.48 * cosine, 0.48 * sine, -0.60)
        end = (2.68 * cosine, 0.94 * sine, -0.235)
        parts.append(
            beam_between(
                f"CantileveredBronzeTrussArm_{index:02d}",
                start,
                end,
                0.075,
                0.070,
                bronze,
                bevel=0.007,
            )
        )

    for y_center in (-0.62, 0.62):
        parts.append(
            beam_between(
                "LongitudinalBronzeTrussSpine",
                (-2.72, y_center, -0.255),
                (2.72, y_center, -0.255),
                0.075,
                0.075,
                bronze,
                bevel=0.006,
            )
        )

    for side in (-1, 1):
        for segment in range(6):
            x_center = -2.5 + segment
            parts.append(
                box(
                    f"SteppedStoneSideCurb_{side}_{segment}",
                    (x_center, side * 1.02, 0.07),
                    (0.988, 0.26, 0.14),
                    stone,
                    bevel=0.018,
                )
            )

        parts.append(
            box(
                "BronzeParapetLowerRail",
                (0.0, side * 1.02, 0.185),
                (5.82, 0.13, 0.085),
                bronze,
                bevel=0.009,
            )
        )

        post_positions = (-2.75, -1.83, -0.92, 0.0, 0.92, 1.83, 2.75)
        for post_index, x_center in enumerate(post_positions):
            parts.append(
                box(
                    f"BronzeParapetPost_{side}_{post_index}",
                    (x_center, side * 1.02, 0.45),
                    (0.105, 0.16, 0.56),
                    bronze,
                    bevel=0.010,
                )
            )

        parts.append(
            box(
                "BronzeParapetUpperRail",
                (0.0, side * 1.02, 0.77),
                (6.0, 0.16, 0.12),
                bronze,
                bevel=0.012,
            )
        )

        for panel_index in range(len(post_positions) - 1):
            left = post_positions[panel_index] + 0.16
            right = post_positions[panel_index + 1] - 0.16
            path = [
                (left, side * 1.02, 0.245),
                (left + 0.115, side * 1.02, 0.245),
                (left + 0.115, side * 1.02, 0.455),
                (left + 0.275, side * 1.02, 0.455),
                (left + 0.275, side * 1.02, 0.350),
                (left + 0.185, side * 1.02, 0.350),
                (left + 0.185, side * 1.02, 0.595),
                (left + 0.375, side * 1.02, 0.595),
                (left + 0.375, side * 1.02, 0.285),
                (right, side * 1.02, 0.285),
            ]
            parts.append(
                ribbon_prism(
                    f"HanCloudFretBalustrade_{side}_{panel_index}",
                    path,
                    0.050,
                    0.105,
                    bronze,
                    (0.0, float(side), 0.0),
                )
            )

        for x_center in (-2.75, 2.75):
            parts.append(
                ellipsoid(
                    "GildedEndPostFinial",
                    (x_center, side * 1.02, 0.81),
                    (0.045, 0.045, 0.040),
                    gold,
                    segments=20,
                    rings=10,
                )
            )

    bridge = join_mesh(
        parts,
        "SM_RotBridge",
        (stone, bronze, gold),
    )
    clean_and_smart_uv(bridge)
    validate_bounds(
        bridge,
        (-3.0, -1.15, -0.80),
        (3.0, 1.15, 0.85),
        "SM_RotBridge",
    )
    export_fbx(bridge, BRIDGE_PATH)
    print(
        "SM_RotBridge exported:",
        BRIDGE_PATH,
        "triangles=",
        triangle_count(bridge),
    )


def build_bronze_gate():
    bronze = make_material(
        "Mat_GateBronze",
        (0.105, 0.235, 0.185),
        metallic=0.84,
        roughness=0.46,
    )
    gold = make_material(
        "Mat_GateGold",
        (0.78, 0.43, 0.085),
        metallic=1.0,
        roughness=0.23,
    )

    parts = []

    slab = box(
        "HeavyPatinatedBronzeDoorSlab",
        (0.0, 0.0, 0.0),
        (0.290, 1.650, 3.800),
        bronze,
        bevel=0.024,
    )
    parts.append(slab)

    coffer_y_positions = (-0.515, 0.0, 0.515)
    coffer_z_positions = (-0.820, 0.820)

    for side in (-1, 1):
        for y_center in coffer_y_positions:
            for z_center in coffer_z_positions:
                cutter = box(
                    "DeepCoffRecessCutter",
                    (side * 0.150, y_center, z_center),
                    (0.110, 0.430, 0.950),
                    bronze,
                    bevel=0.037,
                )
                boolean_difference(slab, cutter)

    for side in (-1, 1):
        for y_center in coffer_y_positions:
            for z_center in coffer_z_positions:
                path = [
                    (side * 0.108, y_center - 0.120, z_center - 0.380),
                    (side * 0.108, y_center - 0.120, z_center + 0.300),
                    (side * 0.108, y_center + 0.080, z_center + 0.300),
                    (side * 0.108, y_center + 0.080, z_center + 0.155),
                    (side * 0.108, y_center - 0.020, z_center + 0.155),
                    (side * 0.108, y_center - 0.020, z_center + 0.235),
                    (side * 0.108, y_center + 0.160, z_center + 0.235),
                    (side * 0.108, y_center + 0.160, z_center - 0.345),
                    (side * 0.108, y_center + 0.020, z_center - 0.345),
                    (side * 0.108, y_center + 0.020, z_center - 0.115),
                ]
                parts.append(
                    ribbon_prism(
                        f"ArchaicCloudScrollRelief_{side}_{y_center:+.3f}_{z_center:+.3f}",
                        path,
                        0.037,
                        0.018,
                        bronze,
                        (float(side), 0.0, 0.0),
                    )
                )

        for z_center in (-1.790, 1.790):
            parts.append(
                box(
                    "GildedHorizontalBorderBar",
                    (side * 0.155, 0.0, z_center),
                    (0.020, 1.500, 0.075),
                    gold,
                    bevel=0.006,
                )
            )

        for z_center in (-1.480, -1.350, 1.350, 1.480):
            for y_center in (-0.630, -0.315, 0.0, 0.315, 0.630):
                parts.append(
                    ico_boss(
                        "ArchaicBronzeStud",
                        (side * 0.156, y_center, z_center),
                        (0.014, 0.036, 0.036),
                        bronze,
                    )
                )

        for y_center in (-0.765, 0.765):
            parts.append(
                box(
                    "GildedVerticalBorderBar",
                    (side * 0.155, y_center, 0.0),
                    (0.020, 0.050, 3.410),
                    gold,
                    bevel=0.005,
                )
            )

        parts.append(
            torus(
                "GildedMagneticLockRing",
                (side * 0.155, 0.0, 0.0),
                0.170,
                0.015,
                gold,
                axis="X",
            )
        )

        parts.append(
            ellipsoid(
                "GildedTaotieMaskBoss",
                (side * 0.151, 0.0, 0.0),
                (0.016, 0.165, 0.120),
                gold,
                segments=24,
                rings=12,
            )
        )

        left_horn = [
            (-0.095, 0.025),
            (-0.255, 0.225),
            (-0.215, 0.055),
            (-0.130, 0.100),
        ]
        right_horn = [(-y, z) for y, z in left_horn]

        parts.append(
            prism_yz(
                "TaotieLeftHorn",
                left_horn,
                side * 0.153,
                0.020,
                gold,
            )
        )
        parts.append(
            prism_yz(
                "TaotieRightHorn",
                right_horn,
                side * 0.153,
                0.020,
                gold,
            )
        )

        for eye_center in (-0.076, 0.076):
            parts.append(
                ellipsoid(
                    "TaotieBronzeEye",
                    (side * 0.166, eye_center, 0.045),
                    (0.0035, 0.035, 0.022),
                    bronze,
                    segments=16,
                    rings=8,
                )
            )

        parts.append(
            box(
                "TaotieBronzeNose",
                (side * 0.168, 0.0, -0.012),
                (0.004, 0.028, 0.090),
                bronze,
                bevel=0.0015,
            )
        )
        parts.append(
            box(
                "TaotieBronzeMouth",
                (side * 0.167, 0.0, -0.074),
                (0.006, 0.115, 0.018),
                bronze,
                bevel=0.002,
            )
        )

        for angle in (0.0, math.pi * 0.5, math.pi, math.pi * 1.5):
            radius = 0.205
            y_center = radius * math.cos(angle)
            z_center = radius * math.sin(angle)
            parts.append(
                box(
                    "GildedLockRingRegister",
                    (side * 0.153, y_center, z_center),
                    (0.018, 0.042, 0.042),
                    gold,
                    bevel=0.004,
                    rotation=(angle, 0.0, 0.0),
                )
            )

    gate = join_mesh(
        parts,
        "SM_BronzeGate",
        (bronze, gold),
    )
    clean_and_smart_uv(gate)
    validate_bounds(
        gate,
        (-0.170, -0.825, -1.900),
        (0.170, 0.825, 1.900),
        "SM_BronzeGate",
    )
    export_fbx(gate, GATE_PATH)
    print(
        "SM_BronzeGate exported:",
        GATE_PATH,
        "triangles=",
        triangle_count(gate),
    )


def main():
    reset_scene()
    build_rotating_bridge()
    build_bronze_gate()


if __name__ == "__main__":
    main()
