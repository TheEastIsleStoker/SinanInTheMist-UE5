import bpy
import bmesh
import math
import os
from mathutils import Vector


PLATE_PATH = r"C:\ProgramD\UEProject\classWork2\ArtAssets\FBX\SM_SinanPlate.fbx"
SPOON_PATH = r"C:\ProgramD\UEProject\classWork2\ArtAssets\FBX\SM_SinanSpoon.fbx"

TAU = math.tau


def clear_scene():
    if bpy.context.object and bpy.context.object.mode != 'OBJECT':
        bpy.ops.object.mode_set(mode='OBJECT')
    bpy.ops.object.select_all(action='SELECT')
    bpy.ops.object.delete(use_global=False)

    for datablocks in (
        bpy.data.meshes,
        bpy.data.curves,
        bpy.data.materials,
        bpy.data.cameras,
        bpy.data.lights,
    ):
        for datablock in list(datablocks):
            if datablock.users == 0:
                datablocks.remove(datablock)


def make_material(name, base_color, metallic, roughness):
    material = bpy.data.materials.new(name=name)
    material.use_nodes = True
    bsdf = material.node_tree.nodes.get("Principled BSDF")
    bsdf.inputs["Base Color"].default_value = (*base_color, 1.0)
    bsdf.inputs["Metallic"].default_value = metallic
    bsdf.inputs["Roughness"].default_value = roughness
    material.diffuse_color = (*base_color, 1.0)
    return material


def recalculate_normals(mesh):
    bm = bmesh.new()
    bm.from_mesh(mesh)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.to_mesh(mesh)
    bm.free()
    mesh.update()


def mesh_object(name, vertices, faces, materials=None, material_indices=None):
    mesh = bpy.data.meshes.new(name + "_Mesh")
    mesh.from_pydata(vertices, [], faces)
    mesh.update()

    if materials:
        for material in materials:
            mesh.materials.append(material)

    if material_indices is not None:
        for polygon, material_index in zip(mesh.polygons, material_indices):
            polygon.material_index = material_index

    recalculate_normals(mesh)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


def ellipsoid_object(name, center, radii, material):
    bm = bmesh.new()
    bmesh.ops.create_uvsphere(
        bm,
        u_segments=24,
        v_segments=12,
        radius=1.0,
    )

    for vertex in bm.verts:
        vertex.co.x = vertex.co.x * radii[0] + center[0]
        vertex.co.y = vertex.co.y * radii[1] + center[1]
        vertex.co.z = vertex.co.z * radii[2] + center[2]

    mesh = bpy.data.meshes.new(name + "_Mesh")
    bm.to_mesh(mesh)
    bm.free()
    mesh.materials.append(material)
    recalculate_normals(mesh)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(obj)
    return obj


def tube_object(name, path, radius, material, sides=8):
    path = [Vector(point) for point in path]
    vertices = []
    faces = []

    for index, point in enumerate(path):
        if index == 0:
            tangent = path[1] - path[0]
        elif index == len(path) - 1:
            tangent = path[-1] - path[-2]
        else:
            tangent = path[index + 1] - path[index - 1]

        tangent.z = 0.0
        tangent.normalize()
        side = Vector((-tangent.y, tangent.x, 0.0)).normalized()
        up = Vector((0.0, 0.0, 1.0))

        for side_index in range(sides):
            angle = TAU * side_index / sides
            offset = (
                side * (math.cos(angle) * radius)
                + up * (math.sin(angle) * radius)
            )
            vertices.append(tuple(point + offset))

    for ring_index in range(len(path) - 1):
        first = ring_index * sides
        second = (ring_index + 1) * sides

        for side_index in range(sides):
            next_side = (side_index + 1) % sides
            faces.append((
                first + side_index,
                first + next_side,
                second + next_side,
                second + side_index,
            ))

    faces.append(tuple(reversed(range(sides))))
    last = (len(path) - 1) * sides
    faces.append(tuple(last + side_index for side_index in range(sides)))
    return mesh_object(name, vertices, faces, [material])


def join_objects(objects, name):
    bpy.ops.object.select_all(action='DESELECT')

    for obj in objects:
        obj.select_set(True)

    bpy.context.view_layer.objects.active = objects[0]
    bpy.ops.object.join()
    result = bpy.context.view_layer.objects.active
    result.name = name
    result.data.name = name + "_Mesh"
    return result


def reorder_material_slots(obj, ordered_materials):
    old_materials = list(obj.data.materials)
    old_indices = [polygon.material_index for polygon in obj.data.polygons]
    old_material_by_index = {
        index: material
        for index, material in enumerate(old_materials)
        if material is not None
    }

    obj.data.materials.clear()

    for material in ordered_materials:
        obj.data.materials.append(material)

    desired_index = {
        material.name: index
        for index, material in enumerate(ordered_materials)
    }

    for polygon, old_index in zip(obj.data.polygons, old_indices):
        material = old_material_by_index.get(old_index)
        polygon.material_index = (
            desired_index.get(material.name, 0)
            if material is not None
            else 0
        )


def set_smooth_by_angle(obj, angle_degrees=50.0):
    mesh = obj.data

    for polygon in mesh.polygons:
        polygon.use_smooth = True

    bm = bmesh.new()
    bm.from_mesh(mesh)
    threshold = math.radians(angle_degrees)

    for edge in bm.edges:
        if len(edge.link_faces) == 2:
            edge.smooth = edge.calc_face_angle(0.0) <= threshold
        else:
            edge.smooth = True

    bm.to_mesh(mesh)
    bm.free()
    mesh.update()


def set_all_smooth(obj):
    for polygon in obj.data.polygons:
        polygon.use_smooth = True


def fallback_uv(obj):
    mesh = obj.data
    uv_layer = mesh.uv_layers.get("UVMap")
    if uv_layer is None:
        uv_layer = mesh.uv_layers.new(name="UVMap")

    minimum = [float("inf")] * 3
    maximum = [float("-inf")] * 3

    for vertex in mesh.vertices:
        for axis in range(3):
            minimum[axis] = min(minimum[axis], vertex.co[axis])
            maximum[axis] = max(maximum[axis], vertex.co[axis])

    span = [
        max(maximum[axis] - minimum[axis], 1.0e-8)
        for axis in range(3)
    ]

    for polygon in mesh.polygons:
        normal = polygon.normal
        axis = max(range(3), key=lambda candidate: abs(normal[candidate]))

        for loop_index in polygon.loop_indices:
            coordinate = mesh.vertices[
                mesh.loops[loop_index].vertex_index
            ].co

            if axis == 0:
                uv = (
                    (coordinate.y - minimum[1]) / span[1],
                    (coordinate.z - minimum[2]) / span[2],
                )
            elif axis == 1:
                uv = (
                    (coordinate.x - minimum[0]) / span[0],
                    (coordinate.z - minimum[2]) / span[2],
                )
            else:
                uv = (
                    (coordinate.x - minimum[0]) / span[0],
                    (coordinate.y - minimum[1]) / span[1],
                )

            uv_layer.data[loop_index].uv = uv


def smart_uv(obj):
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.mode_set(mode='EDIT')
    bpy.ops.mesh.select_all(action='SELECT')

    try:
        bpy.ops.uv.smart_project(
            angle_limit=math.radians(66.0),
            island_margin=0.015,
            area_weight=0.0,
            correct_aspect=True,
            scale_to_bounds=False,
        )
    except RuntimeError:
        fallback_uv(obj)
    finally:
        bpy.ops.object.mode_set(mode='OBJECT')


def apply_dial_planar_uv(obj):
    mesh = obj.data
    uv_layer = mesh.uv_layers.get("UVMap")

    if uv_layer is None:
        uv_layer = mesh.uv_layers.new(name="UVMap")

    for polygon in mesh.polygons:
        if polygon.material_index != 1:
            continue

        for loop_index in polygon.loop_indices:
            vertex = mesh.vertices[
                mesh.loops[loop_index].vertex_index
            ].co
            uv_layer.data[loop_index].uv = (
                (vertex.x / 0.22) + 0.5,
                (vertex.y / 0.22) + 0.5,
            )


def object_bounds(obj):
    points = [
        obj.matrix_world @ vertex.co
        for vertex in obj.data.vertices
    ]
    minimum = Vector(tuple(
        min(point[axis] for point in points)
        for axis in range(3)
    ))
    maximum = Vector(tuple(
        max(point[axis] for point in points)
        for axis in range(3)
    ))
    return minimum, maximum


def prepare_object(obj, name):
    scene = bpy.context.scene
    scene.cursor.location = (0.0, 0.0, 0.0)

    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.origin_set(type='ORIGIN_CURSOR', center='MEDIAN')

    obj.name = name
    obj.data.name = name + "_Mesh"
    bpy.ops.object.transform_apply(
        location=False,
        rotation=True,
        scale=True,
    )


def export_fbx(obj, filepath):
    os.makedirs(os.path.dirname(filepath), exist_ok=True)

    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj

    bpy.ops.export_scene.fbx(
        filepath=filepath,
        use_selection=True,
        object_types={'MESH'},
        global_scale=1.0,
        apply_unit_scale=False,
        apply_scale_options='FBX_SCALE_NONE',
        axis_forward='-Y',
        axis_up='Z',
        mesh_smooth_type='FACE',
        use_mesh_modifiers=True,
        bake_space_transform=True,
        add_leaf_bones=False,
        bake_anim=False,
        use_custom_props=False,
        path_mode='AUTO',
    )


def square_perimeter(half_size, count):
    points = []

    for index in range(count):
        angle = TAU * index / count
        cosine = math.cos(angle)
        sine = math.sin(angle)
        radius = half_size / max(abs(cosine), abs(sine))
        points.append((radius * cosine, radius * sine))

    return points


def plate_body(material_bronze, material_dial):
    count = 160
    vertices = []
    faces = []
    material_indices = []

    outer_bottom = square_perimeter(0.120, count)
    outer_lower = square_perimeter(0.120, count)
    outer_upper = square_perimeter(0.116, count)

    for x, y in outer_bottom:
        vertices.append((x, y, -0.018))

    for x, y in outer_lower:
        vertices.append((x, y, -0.014))

    for x, y in outer_upper:
        vertices.append((x, y, 0.014))

    lip_start = len(vertices)

    for index in range(count):
        angle = TAU * index / count
        vertices.append((
            0.098 * math.cos(angle),
            0.098 * math.sin(angle),
            0.018,
        ))

    floor_start = len(vertices)

    for index in range(count):
        angle = TAU * index / count
        vertices.append((
            0.098 * math.cos(angle),
            0.098 * math.sin(angle),
            0.015,
        ))

    floor_center = len(vertices)
    vertices.append((0.0, 0.0, 0.015))

    bottom_center = len(vertices)
    vertices.append((0.0, 0.0, -0.018))

    def bridge(first, second, material_index=0):
        for index in range(count):
            next_index = (index + 1) % count
            faces.append((
                first + index,
                first + next_index,
                second + next_index,
                second + index,
            ))
            material_indices.append(material_index)

    bridge(0, count)
    bridge(count, count * 2)
    bridge(count * 2, lip_start)
    bridge(lip_start, floor_start)

    for index in range(count):
        next_index = (index + 1) % count

        faces.append((
            floor_start + index,
            floor_start + next_index,
            floor_center,
        ))
        material_indices.append(1)

        faces.append((index, bottom_center, next_index))
        material_indices.append(0)

    return mesh_object(
        "SM_SinanPlate_Body",
        vertices,
        faces,
        [material_bronze, material_dial],
        material_indices,
    )


def append_box(vertices, faces, center, dimensions):
    x, y, z = center
    half_x, half_y, half_z = (
        dimension * 0.5
        for dimension in dimensions
    )
    offset = len(vertices)

    vertices.extend([
        (x - half_x, y - half_y, z - half_z),
        (x + half_x, y - half_y, z - half_z),
        (x + half_x, y + half_y, z - half_z),
        (x - half_x, y + half_y, z - half_z),
        (x - half_x, y - half_y, z + half_z),
        (x + half_x, y - half_y, z + half_z),
        (x + half_x, y + half_y, z + half_z),
        (x - half_x, y + half_y, z + half_z),
    ])

    faces.extend([
        (offset + 0, offset + 3, offset + 2, offset + 1),
        (offset + 4, offset + 5, offset + 6, offset + 7),
        (offset + 0, offset + 1, offset + 5, offset + 4),
        (offset + 1, offset + 2, offset + 6, offset + 5),
        (offset + 2, offset + 3, offset + 7, offset + 6),
        (offset + 3, offset + 0, offset + 4, offset + 7),
    ])


def cut_directional_notches(body):
    vertices = []
    faces = []
    tick_positions = [
        -0.084 + 0.014 * index
        for index in range(13)
    ]

    for position in tick_positions:
        append_box(
            vertices,
            faces,
            (position, 0.11775, 0.01175),
            (0.0015, 0.0105, 0.0030),
        )
        append_box(
            vertices,
            faces,
            (position, -0.11775, 0.01175),
            (0.0015, 0.0105, 0.0030),
        )
        append_box(
            vertices,
            faces,
            (0.11775, position, 0.01175),
            (0.0105, 0.0015, 0.0030),
        )
        append_box(
            vertices,
            faces,
            (-0.11775, position, 0.01175),
            (0.0105, 0.0015, 0.0030),
        )

    cutter = mesh_object(
        "SM_SinanPlate_NotchCutter",
        vertices,
        faces,
    )
    modifier = body.modifiers.new(
        "Carved_Directional_Ticks",
        'BOOLEAN',
    )
    modifier.operation = 'DIFFERENCE'
    modifier.solver = 'EXACT'
    modifier.object = cutter

    bpy.ops.object.select_all(action='DESELECT')
    body.select_set(True)
    bpy.context.view_layer.objects.active = body
    bpy.ops.object.modifier_apply(modifier=modifier.name)

    bpy.data.objects.remove(cutter, do_unlink=True)
    recalculate_normals(body.data)


def gold_ring(material):
    count = 160
    inner_radius = 0.091
    outer_radius = 0.098
    bottom_z = 0.0148
    top_z = 0.018
    vertices = []
    faces = []

    for radius, z in (
        (inner_radius, bottom_z),
        (outer_radius, bottom_z),
        (inner_radius, top_z),
        (outer_radius, top_z),
    ):
        for index in range(count):
            angle = TAU * index / count
            vertices.append((
                radius * math.cos(angle),
                radius * math.sin(angle),
                z,
            ))

    for index in range(count):
        next_index = (index + 1) % count

        faces.append((
            index,
            next_index,
            count + next_index,
            count + index,
        ))
        faces.append((
            count * 2 + index,
            count * 2 + next_index,
            count * 3 + next_index,
            count * 3 + index,
        ))
        faces.append((
            index,
            count * 2 + index,
            count * 2 + next_index,
            next_index,
        ))
        faces.append((
            count + index,
            count + next_index,
            count * 3 + next_index,
            count * 3 + index,
        ))

    return mesh_object(
        "SM_SinanPlate_GoldRim",
        vertices,
        faces,
        [material],
    )


def corner_stud(material, x_sign, y_sign):
    count = 32
    center_x = x_sign * 0.106
    center_y = y_sign * 0.106
    rings = (
        (0.0047, 0.0125),
        (0.0057, 0.0158),
        (0.0047, 0.0180),
    )
    vertices = []
    faces = []

    for radius, z in rings:
        for index in range(count):
            angle = TAU * index / count
            vertices.append((
                center_x + radius * math.cos(angle),
                center_y + radius * math.sin(angle),
                z,
            ))

    for ring_index in range(len(rings) - 1):
        first = ring_index * count
        second = (ring_index + 1) * count

        for index in range(count):
            next_index = (index + 1) % count
            faces.append((
                first + index,
                first + next_index,
                second + next_index,
                second + index,
            ))

    top_center = len(vertices)
    vertices.append((center_x, center_y, 0.018))
    last = (len(rings) - 1) * count

    for index in range(count):
        next_index = (index + 1) % count
        faces.append((
            last + index,
            last + next_index,
            top_center,
        ))

    bottom_center = len(vertices)
    vertices.append((center_x, center_y, 0.0125))

    for index in range(count):
        next_index = (index + 1) % count
        faces.append((index, bottom_center, next_index))

    return mesh_object(
        "SM_SinanPlate_CornerStud",
        vertices,
        faces,
        [material],
    )


def build_plate():
    bronze = make_material(
        "Mat_BronzeBody",
        (0.245, 0.105, 0.032),
        0.78,
        0.48,
    )
    dial = make_material(
        "Mat_SinanDial",
        (0.33, 0.16, 0.045),
        0.72,
        0.42,
    )
    gold = make_material(
        "Mat_GoldInlay",
        (0.86, 0.48, 0.075),
        0.92,
        0.24,
    )

    components = []
    body = plate_body(bronze, dial)
    cut_directional_notches(body)
    components.append(body)
    components.append(gold_ring(gold))

    for x_sign in (-1, 1):
        for y_sign in (-1, 1):
            components.append(ellipsoid_object(
                "SM_SinanPlate_CloudBoss",
                (
                    x_sign * 0.093,
                    y_sign * 0.093,
                    0.0154,
                ),
                (0.0075, 0.0075, 0.0026),
                bronze,
            ))

            path = []

            for point_index in range(24):
                t = point_index / 23.0
                radius = 0.0082 * (1.0 - 0.62 * t)
                angle = math.radians(36.0) + TAU * 1.2 * t
                local_x = radius * math.cos(angle)
                local_y = 0.62 * radius * math.sin(angle)

                path.append((
                    x_sign * 0.093 + x_sign * local_x,
                    y_sign * 0.093 + y_sign * local_y,
                    0.0160,
                ))

            components.append(tube_object(
                "SM_SinanPlate_CloudScroll",
                path,
                0.00155,
                bronze,
                sides=8,
            ))
            components.append(corner_stud(
                gold,
                x_sign,
                y_sign,
            ))

    plate = join_objects(components, "SM_SinanPlate")
    reorder_material_slots(plate, [bronze, dial, gold])
    smart_uv(plate)
    apply_dial_planar_uv(plate)
    set_smooth_by_angle(plate, 43.0)
    prepare_object(plate, "SM_SinanPlate")

    minimum, maximum = object_bounds(plate)
    dimensions = maximum - minimum

    if (
        abs(dimensions.x - 0.24) > 0.001
        or abs(dimensions.y - 0.24) > 0.001
    ):
        raise RuntimeError(
            f"Unexpected plate footprint: {tuple(dimensions)}"
        )

    if abs(dimensions.z - 0.036) > 0.001:
        raise RuntimeError(
            f"Unexpected plate height: {tuple(dimensions)}"
        )

    return plate


def catmull_rom(control_points, steps_per_segment=5):
    result = []
    extended = (
        [control_points[0]]
        + control_points
        + [control_points[-1]]
    )

    for segment in range(len(control_points) - 1):
        p0 = extended[segment]
        p1 = extended[segment + 1]
        p2 = extended[segment + 2]
        p3 = extended[segment + 3]

        for step in range(steps_per_segment):
            t = step / steps_per_segment
            t2 = t * t
            t3 = t2 * t
            value = []

            for axis in range(len(p1)):
                interpolated = 0.5 * (
                    2.0 * p1[axis]
                    + (-p0[axis] + p2[axis]) * t
                    + (
                        2.0 * p0[axis]
                        - 5.0 * p1[axis]
                        + 4.0 * p2[axis]
                        - p3[axis]
                    ) * t2
                    + (
                        -p0[axis]
                        + 3.0 * p1[axis]
                        - 3.0 * p2[axis]
                        + p3[axis]
                    ) * t3
                )
                value.append(interpolated)

            result.append(tuple(value))

    result.append(tuple(control_points[-1]))
    return result


def spoon_bowl(material):
    radial_segments = 64
    radial_rings = 16
    radius_x = 0.0325
    radius_y = 0.0325
    center_z = 0.030
    outer_depth = 0.030
    inner_depth = 0.027
    vertices = []
    faces = []

    outer_center = len(vertices)
    vertices.append((0.0, 0.0, 0.0))
    outer_rings = []

    for ring_index in range(1, radial_rings + 1):
        radius = ring_index / radial_rings
        z = center_z - outer_depth * math.sqrt(
            max(0.0, 1.0 - radius * radius)
        )
        ring_start = len(vertices)
        outer_rings.append(ring_start)

        for segment in range(radial_segments):
            angle = TAU * segment / radial_segments
            vertices.append((
                radius_x * radius * math.cos(angle),
                radius_y * radius * math.sin(angle),
                z,
            ))

    inner_center = len(vertices)
    vertices.append((0.0, 0.0, 0.003))
    inner_rings = []

    for ring_index in range(1, radial_rings + 1):
        radius = ring_index / radial_rings
        z = center_z - inner_depth * math.sqrt(
            max(0.0, 1.0 - radius * radius)
        )
        ring_start = len(vertices)
        inner_rings.append(ring_start)

        for segment in range(radial_segments):
            angle = TAU * segment / radial_segments
            vertices.append((
                radius_x * radius * math.cos(angle),
                radius_y * radius * math.sin(angle),
                z,
            ))

    for segment in range(radial_segments):
        next_segment = (segment + 1) % radial_segments
        faces.append((
            outer_center,
            outer_rings[0] + segment,
            outer_rings[0] + next_segment,
        ))

    for ring_index in range(radial_rings - 1):
        first = outer_rings[ring_index]
        second = outer_rings[ring_index + 1]

        for segment in range(radial_segments):
            next_segment = (segment + 1) % radial_segments
            faces.append((
                first + segment,
                second + segment,
                second + next_segment,
                first + next_segment,
            ))

    for segment in range(radial_segments):
        next_segment = (segment + 1) % radial_segments
        faces.append((
            inner_center,
            inner_rings[0] + next_segment,
            inner_rings[0] + segment,
        ))

    for ring_index in range(radial_rings - 1):
        first = inner_rings[ring_index]
        second = inner_rings[ring_index + 1]

        for segment in range(radial_segments):
            next_segment = (segment + 1) % radial_segments
            faces.append((
                first + segment,
                first + next_segment,
                second + next_segment,
                second + segment,
            ))

    outer_rim = outer_rings[-1]
    inner_rim = inner_rings[-1]

    for segment in range(radial_segments):
        next_segment = (segment + 1) % radial_segments
        faces.append((
            outer_rim + segment,
            outer_rim + next_segment,
            inner_rim + next_segment,
            inner_rim + segment,
        ))

    return mesh_object(
        "SM_SinanSpoon_Bowl",
        vertices,
        faces,
        [material],
    )


def handle_sections():
    controls = [
        (0.0220, 0.0160, 0.0130, 0.0220),
        (0.0340, 0.0150, 0.0105, 0.0270),
        (0.0480, 0.0105, 0.0080, 0.0380),
        (0.0610, 0.0065, 0.0045, 0.0400),
        (0.0750, 0.0055, 0.0045, 0.0365),
        (0.0950, 0.0040, 0.0035, 0.0330),
        (0.1100, 0.0025, 0.0020, 0.0310),
        (0.1274, 0.00012, 0.00010, 0.0305),
    ]
    sections = catmull_rom(
        controls,
        steps_per_segment=6,
    )
    cleaned = []

    for x, radius_y, radius_z, center_z in sections:
        cleaned.append((
            x,
            max(radius_y, 0.0001),
            max(radius_z, 0.00008),
            center_z,
        ))

    cleaned[-1] = controls[-1]
    return cleaned


def handle_frame(sections, index):
    if index == 0:
        tangent = (
            Vector(sections[1]) - Vector(sections[0])
        )
    elif index == len(sections) - 1:
        tangent = (
            Vector(sections[-1]) - Vector(sections[-2])
        )
    else:
        tangent = (
            Vector(sections[index + 1])
            - Vector(sections[index - 1])
        )

    tangent.y = 0.0
    tangent.normalize()
    across = Vector((0.0, 1.0, 0.0))
    upward = Vector((
        -tangent.z,
        0.0,
        tangent.x,
    )).normalized()
    return tangent, across, upward


def handle_object(
    material,
    sections=None,
    radius_offset=0.0,
    name="SM_SinanSpoon_Handle",
):
    if sections is None:
        sections = handle_sections()

    sides = 20
    vertices = []
    faces = []

    for index, (
        x,
        radius_y,
        radius_z,
        center_z,
    ) in enumerate(sections):
        tangent, across, upward = handle_frame(
            sections,
            index,
        )
        center = Vector((x, 0.0, center_z))

        for side_index in range(sides):
            angle = TAU * side_index / sides
            point = (
                center
                + across * (
                    math.cos(angle)
                    * (radius_y + radius_offset)
                )
                + upward * (
                    math.sin(angle)
                    * (radius_z + radius_offset)
                )
            )
            vertices.append(tuple(point))

    for section_index in range(len(sections) - 1):
        first = section_index * sides
        second = (section_index + 1) * sides

        for side_index in range(sides):
            next_side = (side_index + 1) % sides
            faces.append((
                first + side_index,
                first + next_side,
                second + next_side,
                second + side_index,
            ))

    faces.append(tuple(reversed(range(sides))))
    last = (len(sections) - 1) * sides
    faces.append(tuple(
        last + side_index
        for side_index in range(sides)
    ))
    return mesh_object(
        name,
        vertices,
        faces,
        [material],
    ), sections


def gold_collar(material, sections):
    selected = [
        section
        for section in sections
        if 0.0570 <= section[0] <= 0.0640
    ]

    if len(selected) < 2:
        selected = sections[20:26]

    collar_sections = []

    for index, section in enumerate(selected):
        edge_factor = (
            0.25
            if index in (0, len(selected) - 1)
            else 1.0
        )
        x, radius_y, radius_z, center_z = section
        collar_sections.append((
            x,
            radius_y + 0.00085 * edge_factor,
            radius_z + 0.00085 * edge_factor,
            center_z,
        ))

    collar, _ = handle_object(
        material,
        collar_sections,
        radius_offset=0.0,
        name="SM_SinanSpoon_GoldCollar",
    )
    return collar


def pointer_inlay(material, sections):
    selected = [
        section
        for section in sections
        if section[0] >= 0.1020
    ]

    if len(selected) < 2:
        selected = sections[-6:]

    vertices = []
    faces = []

    for section in selected:
        x, radius_y, radius_z, center_z = section
        section_index = sections.index(section)
        tangent, across, upward = handle_frame(
            sections,
            section_index,
        )
        center = Vector((x, 0.0, center_z))
        width = max(radius_y * 0.58, 0.00005)
        sine = math.sqrt(max(
            0.0,
            1.0 - (
                width / max(radius_y, 0.0001)
            ) ** 2,
        ))
        top_center = center + upward * (radius_z * sine)
        left = top_center - across * width
        right = top_center + across * width

        vertices.extend([
            tuple(
                left + Vector((0.0, 0.0, 0.00028))
            ),
            tuple(
                right + Vector((0.0, 0.0, 0.00028))
            ),
            tuple(
                left - Vector((0.0, 0.0, 0.00032))
            ),
            tuple(
                right - Vector((0.0, 0.0, 0.00032))
            ),
        ])

    for index in range(len(selected) - 1):
        first = index * 4
        second = (index + 1) * 4

        faces.extend([
            (first, first + 1, second + 1, second),
            (first + 2, second + 2, second + 3, first + 3),
            (first, second, second + 2, first + 2),
            (first + 1, first + 3, second + 3, second + 1),
        ])

    faces.append((0, 2, 3, 1))
    last = (len(selected) - 1) * 4
    faces.append((
        last,
        last + 1,
        last + 3,
        last + 2,
    ))

    return mesh_object(
        "SM_SinanSpoon_GoldPointer",
        vertices,
        faces,
        [material],
    )


def build_spoon():
    bronze = make_material(
        "Mat_SpoonBronze",
        (0.255, 0.105, 0.030),
        0.76,
        0.43,
    )
    gold = make_material(
        "Mat_SpoonGold",
        (0.90, 0.52, 0.075),
        0.94,
        0.20,
    )

    components = [spoon_bowl(bronze)]
    handle, sections = handle_object(bronze)
    components.append(handle)
    components.append(gold_collar(gold, sections))
    components.append(pointer_inlay(gold, sections))

    spoon = join_objects(components, "SM_SinanSpoon")
    reorder_material_slots(spoon, [bronze, gold])
    smart_uv(spoon)
    set_all_smooth(spoon)
    prepare_object(spoon, "SM_SinanSpoon")

    minimum, maximum = object_bounds(spoon)
    dimensions = maximum - minimum

    if abs(dimensions.x - 0.16) > 0.001:
        raise RuntimeError(
            f"Unexpected spoon length: {tuple(dimensions)}"
        )

    if abs(dimensions.y - 0.065) > 0.001:
        raise RuntimeError(
            f"Unexpected spoon width: {tuple(dimensions)}"
        )

    if abs(dimensions.z - 0.045) > 0.005:
        raise RuntimeError(
            f"Unexpected spoon height: {tuple(dimensions)}"
        )

    if abs(minimum.x + 0.0325) > 0.01:
        raise RuntimeError(
            f"Spoon bowl pivot is not centered on origin: {minimum}"
        )

    if abs(minimum.z) > 0.001:
        raise RuntimeError(
            f"Spoon belly does not rest at Z origin: {minimum}"
        )

    return spoon


def main():
    clear_scene()

    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = 1.0
    scene.unit_settings.length_unit = 'METERS'
    scene.cursor.location = (0.0, 0.0, 0.0)

    plate = build_plate()
    export_fbx(plate, PLATE_PATH)

    spoon = build_spoon()
    export_fbx(spoon, SPOON_PATH)

    print(f"Exported {PLATE_PATH}")
    print(f"Exported {SPOON_PATH}")


if __name__ == "__main__":
    main()
