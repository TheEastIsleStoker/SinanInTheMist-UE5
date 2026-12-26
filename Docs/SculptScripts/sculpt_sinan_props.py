import bpy
import bmesh
import math
import os
from mathutils import Matrix, Vector

LODESTONE_PATH = r"C:\ProgramD\UEProject\classWork2\ArtAssets\FBX\SM_Lodestone.fbx"
SOCKET_PATH = r"C:\ProgramD\UEProject\classWork2\ArtAssets\FBX\SM_MagnetSocket.fbx"

TAU = math.tau
PI = math.pi


def clear_scene():
    for obj in list(bpy.data.objects):
        bpy.data.objects.remove(obj, do_unlink=True)

    for mesh in list(bpy.data.meshes):
        if mesh.users == 0:
            bpy.data.meshes.remove(mesh)

    for material in list(bpy.data.materials):
        if material.users == 0:
            bpy.data.materials.remove(material)


def set_input(node, names, value):
    if isinstance(names, str):
        names = (names,)
    for name in names:
        socket = node.inputs.get(name)
        if socket is not None:
            socket.default_value = value
            return True
    return False


def principled_material(name, color, metallic, roughness, emission_color=None, emission_strength=0.0):
    material = bpy.data.materials.new(name)
    material.use_nodes = True
    material.diffuse_color = (*color, 1.0)

    nodes = material.node_tree.nodes
    links = material.node_tree.links
    nodes.clear()

    output = nodes.new("ShaderNodeOutputMaterial")
    output.location = (360, 0)

    bsdf = nodes.new("ShaderNodeBsdfPrincipled")
    bsdf.location = (40, 0)

    set_input(bsdf, "Base Color", (*color, 1.0))
    set_input(bsdf, "Metallic", metallic)
    set_input(bsdf, "Roughness", roughness)

    if emission_color is not None:
        set_input(bsdf, ("Emission Color", "Emission"), (*emission_color, 1.0))
        set_input(bsdf, "Emission Strength", emission_strength)

    links.new(bsdf.outputs["BSDF"], output.inputs["Surface"])
    return material


def create_lodestone_core_material():
    material = principled_material(
        "Mat_LodestoneCore",
        (0.012, 0.025, 0.045),
        0.72,
        0.24,
        (0.02, 0.18, 0.75),
        0.35,
    )

    nodes = material.node_tree.nodes
    links = material.node_tree.links
    bsdf = next(node for node in nodes if node.type == "BSDF_PRINCIPLED")

    texcoord = nodes.new("ShaderNodeTexCoord")
    texcoord.location = (-900, 120)

    subtract = nodes.new("ShaderNodeVectorMath")
    subtract.operation = "SUBTRACT"
    subtract.location = (-700, 120)
    subtract.inputs[1].default_value = (0.5, 0.5, 0.5)

    length = nodes.new("ShaderNodeVectorMath")
    length.operation = "LENGTH"
    length.location = (-510, 120)

    core_mask = nodes.new("ShaderNodeMath")
    core_mask.operation = "LESS_THAN"
    core_mask.location = (-320, 120)
    core_mask.inputs[1].default_value = 0.225

    base_mix = nodes.new("ShaderNodeMixRGB")
    base_mix.blend_type = "MIX"
    base_mix.location = (-110, 210)
    base_mix.inputs[1].default_value = (0.008, 0.014, 0.025, 1.0)
    base_mix.inputs[2].default_value = (0.025, 0.28, 0.72, 1.0)

    emission_multiply = nodes.new("ShaderNodeMath")
    emission_multiply.operation = "MULTIPLY"
    emission_multiply.location = (-110, -80)
    emission_multiply.inputs[1].default_value = 4.5

    emission_add = nodes.new("ShaderNodeMath")
    emission_add.operation = "ADD"
    emission_add.location = (80, -80)
    emission_add.inputs[1].default_value = 0.35

    links.new(texcoord.outputs["Generated"], subtract.inputs[0])
    links.new(subtract.outputs["Vector"], length.inputs[0])
    links.new(length.outputs["Value"], core_mask.inputs[0])
    links.new(core_mask.outputs[0], base_mix.inputs[0])
    links.new(base_mix.outputs["Color"], bsdf.inputs["Base Color"])
    links.new(core_mask.outputs[0], emission_multiply.inputs[0])
    links.new(emission_multiply.outputs[0], emission_add.inputs[0])
    links.new(emission_add.outputs[0], bsdf.inputs["Emission Strength"])
    return material


def create_materials():
    lodestone_core = create_lodestone_core_material()
    lodestone_bronze = principled_material(
        "Mat_LodestoneBronze",
        (0.34, 0.16, 0.045),
        0.88,
        0.28,
        (0.08, 0.025, 0.005),
        0.08,
    )

    socket_stone = principled_material(
        "Mat_SocketStone",
        (0.055, 0.09, 0.115),
        0.12,
        0.78,
    )

    socket_bronze = principled_material(
        "Mat_SocketBronze",
        (0.075, 0.21, 0.18),
        0.68,
        0.42,
        (0.015, 0.08, 0.065),
        0.06,
    )

    socket_gold = principled_material(
        "Mat_SocketGold",
        (0.78, 0.48, 0.075),
        0.86,
        0.23,
        (1.0, 0.38, 0.025),
        1.8,
    )

    return (
        [lodestone_core, lodestone_bronze],
        [socket_stone, socket_bronze, socket_gold],
    )


def mesh_object_from_bmesh(name, bm, materials, material_index, smooth=False, collection=None):
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.normal_update()

    mesh = bpy.data.meshes.new(name + "_Mesh")
    bm.to_mesh(mesh)
    bm.free()
    mesh.update(calc_edges=True)

    for material in materials:
        mesh.materials.append(material)

    for polygon in mesh.polygons:
        polygon.material_index = material_index
        polygon.use_smooth = smooth

    obj = bpy.data.objects.new(name, mesh)
    (collection or bpy.context.scene.collection).objects.link(obj)
    return obj


def add_tube(bm, path, radius, sides, normal_hint=None, closed=False):
    points = [Vector(point) for point in path]
    count = len(points)
    rings = []
    previous_normal = None

    for index, point in enumerate(points):
        if closed:
            previous_point = points[(index - 1) % count]
            next_point = points[(index + 1) % count]
        else:
            previous_point = points[max(index - 1, 0)]
            next_point = points[min(index + 1, count - 1)]

        tangent = next_point - previous_point
        if tangent.length_squared < 1.0e-12:
            tangent = Vector((0.0, 0.0, 1.0))
        tangent.normalize()

        if normal_hint is not None:
            normal = Vector(normal_hint)
            normal -= tangent * normal.dot(tangent)
        elif previous_normal is not None:
            normal = previous_normal - tangent * previous_normal.dot(tangent)
        else:
            reference = Vector((0.0, 0.0, 1.0))
            if abs(reference.dot(tangent)) > 0.9:
                reference = Vector((0.0, 1.0, 0.0))
            normal = tangent.cross(reference)

        if normal.length_squared < 1.0e-10:
            reference = Vector((1.0, 0.0, 0.0))
            if abs(reference.dot(tangent)) > 0.9:
                reference = Vector((0.0, 1.0, 0.0))
            normal = tangent.cross(reference)

        normal.normalize()
        binormal = tangent.cross(normal).normalized()
        previous_normal = normal

        ring = []
        for side in range(sides):
            angle = TAU * side / sides
            offset = radius * (normal * math.cos(angle) + binormal * math.sin(angle))
            ring.append(bm.verts.new(point + offset))
        rings.append(ring)

    segment_count = count if closed else count - 1
    for segment in range(segment_count):
        next_segment = (segment + 1) % count
        for side in range(sides):
            next_side = (side + 1) % sides
            bm.faces.new(
                (
                    rings[segment][side],
                    rings[segment][next_side],
                    rings[next_segment][next_side],
                    rings[next_segment][side],
                )
            )

    if not closed:
        bm.faces.new(tuple(reversed(rings[0])))
        bm.faces.new(tuple(rings[-1]))


def add_profile(bm, profile, segments=8, phase=PI / 8.0, closed_profile=False):
    rings = []

    for z, radius in profile:
        ring = []
        for index in range(segments):
            angle = phase + TAU * index / segments
            ring.append(
                bm.verts.new(
                    (
                        radius * math.cos(angle),
                        radius * math.sin(angle),
                        z,
                    )
                )
            )
        rings.append(ring)

    profile_count = len(rings)
    connection_count = profile_count if closed_profile else profile_count - 1

    for index in range(connection_count):
        next_index = (index + 1) % profile_count
        for side in range(segments):
            next_side = (side + 1) % segments
            bm.faces.new(
                (
                    rings[index][side],
                    rings[index][next_side],
                    rings[next_index][next_side],
                    rings[next_index][side],
                )
            )

    if not closed_profile:
        bm.faces.new(tuple(reversed(rings[0])))
        bm.faces.new(tuple(rings[-1]))


def add_box(bm, center, dimensions, axes=None):
    center = Vector(center)
    if axes is None:
        x_axis = Vector((1.0, 0.0, 0.0))
        y_axis = Vector((0.0, 1.0, 0.0))
    else:
        x_axis = Vector(axes[0]).normalized()
        y_axis = Vector(axes[1]).normalized()
    z_axis = x_axis.cross(y_axis).normalized()

    basis = Matrix((x_axis, y_axis, z_axis)).transposed().to_4x4()
    transform = Matrix.Translation(center) @ basis
    half = Vector(dimensions) * 0.5

    local_vertices = (
        (-half.x, -half.y, -half.z),
        (half.x, -half.y, -half.z),
        (half.x, half.y, -half.z),
        (-half.x, half.y, -half.z),
        (-half.x, -half.y, half.z),
        (half.x, -half.y, half.z),
        (half.x, half.y, half.z),
        (-half.x, half.y, half.z),
    )

    vertices = [bm.verts.new(transform @ Vector(vertex)) for vertex in local_vertices]
    for face in (
        (0, 3, 2, 1),
        (4, 5, 6, 7),
        (0, 1, 5, 4),
        (1, 2, 6, 5),
        (2, 3, 7, 6),
        (3, 0, 4, 7),
    ):
        bm.faces.new(tuple(vertices[index] for index in face))


def add_flat_arrow(bm, center, radial, length, width, thickness):
    center = Vector(center)
    radial = Vector(radial).normalized()
    tangent = Vector((-radial.y, radial.x, 0.0))

    base_center = center
    left = base_center + tangent * (width * 0.5)
    right = base_center - tangent * (width * 0.5)
    tip = base_center + radial * length
    half_z = thickness * 0.5

    bottom = (
        bm.verts.new(left + Vector((0.0, 0.0, -half_z))),
        bm.verts.new(right + Vector((0.0, 0.0, -half_z))),
        bm.verts.new(tip + Vector((0.0, 0.0, -half_z))),
    )
    top = (
        bm.verts.new(left + Vector((0.0, 0.0, half_z))),
        bm.verts.new(right + Vector((0.0, 0.0, half_z))),
        bm.verts.new(tip + Vector((0.0, 0.0, half_z))),
    )

    bm.faces.new(tuple(reversed(bottom)))
    bm.faces.new(tuple(top))
    for index in range(3):
        next_index = (index + 1) % 3
        bm.faces.new((bottom[index], bottom[next_index], top[next_index], top[index]))


def add_ellipsoid(bm, center, scale, rotation_z=0.0):
    existing_faces = set(bm.faces)
    result = bmesh.ops.create_uvsphere(
        bm,
        u_segments=12,
        v_segments=6,
        radius=1.0,
    )

    transform = (
        Matrix.Translation(Vector(center))
        @ Matrix.Rotation(rotation_z, 4, "Z")
        @ Matrix.Diagonal(Vector((scale[0], scale[1], scale[2], 1.0)))
    )
    bmesh.ops.transform(bm, matrix=transform, verts=result["verts"])

    for face in bm.faces:
        if face not in existing_faces:
            face.smooth = True


def create_crystal(name, center, length, radius, rotation, materials, material_index, collection):
    bm = bmesh.new()
    sides = 8

    bottom_tip = bm.verts.new((0.0, 0.0, -length * 0.5))
    lower_ring = []
    middle_ring = []
    upper_ring = []
    top_tip = bm.verts.new((0.0, 0.0, length * 0.5))

    for index in range(sides):
        angle = TAU * index / sides
        lower_ring.append(
            bm.verts.new((radius * 0.68 * math.cos(angle), radius * 0.68 * math.sin(angle), -length * 0.28))
        )
        middle_ring.append(
            bm.verts.new((radius * math.cos(angle), radius * math.sin(angle), length * 0.04))
        )
        upper_ring.append(
            bm.verts.new((radius * 0.82 * math.cos(angle), radius * 0.82 * math.sin(angle), length * 0.31))
        )

    for index in range(sides):
        next_index = (index + 1) % sides
        bm.faces.new((bottom_tip, lower_ring[next_index], lower_ring[index]))
        bm.faces.new((lower_ring[index], lower_ring[next_index], middle_ring[next_index], middle_ring[index]))
        bm.faces.new((middle_ring[index], middle_ring[next_index], upper_ring[next_index], upper_ring[index]))
        bm.faces.new((upper_ring[index], upper_ring[next_index], top_tip))

    for face in bm.faces:
        face.material_index = material_index

    bevel_offset = min(radius * 0.055, length * 0.014)
    bmesh.ops.bevel(
        bm,
        geom=list(bm.edges),
        offset=bevel_offset,
        offset_type="OFFSET",
        segments=1,
        profile=0.5,
        affect="EDGES",
        clamp_overlap=True,
    )

    rotation_matrix = (
        Matrix.Rotation(rotation[2], 4, "Z")
        @ Matrix.Rotation(rotation[1], 4, "Y")
        @ Matrix.Rotation(rotation[0], 4, "X")
    )
    transform = Matrix.Translation(Vector(center)) @ rotation_matrix
    bmesh.ops.transform(bm, matrix=transform, verts=list(bm.verts))

    return mesh_object_from_bmesh(
        name,
        bm,
        materials,
        material_index,
        smooth=False,
        collection=collection,
    )


def create_core(name, materials, material_index, collection):
    bm = bmesh.new()
    radius = 0.078
    vertices = (
        bm.verts.new((radius, 0.0, 0.0)),
        bm.verts.new((-radius, 0.0, 0.0)),
        bm.verts.new((0.0, radius, 0.0)),
        bm.verts.new((0.0, -radius, 0.0)),
        bm.verts.new((0.0, 0.0, radius)),
        bm.verts.new((0.0, 0.0, -radius)),
    )
    for face in (
        (0, 2, 4),
        (2, 1, 4),
        (1, 3, 4),
        (3, 0, 4),
        (2, 0, 5),
        (1, 2, 5),
        (3, 1, 5),
        (0, 3, 5),
    ):
        bm.faces.new(tuple(vertices[index] for index in face))
    return mesh_object_from_bmesh(
        name,
        bm,
        materials,
        material_index,
        smooth=False,
        collection=collection,
    )


def create_cage_hoop(name, path, radius, materials, material_index, normal_hint, collection):
    bm = bmesh.new()
    add_tube(
        bm,
        path,
        radius,
        8,
        normal_hint=normal_hint,
        closed=True,
    )
    return mesh_object_from_bmesh(
        name,
        bm,
        materials,
        material_index,
        smooth=True,
        collection=collection,
    )


def create_directional_prongs(materials, material_index, collection):
    bm = bmesh.new()
    for index in range(8):
        angle = TAU * index / 8.0
        radial = Vector((math.cos(angle), math.sin(angle), 0.0))
        center = radial * 0.137 + Vector((0.0, 0.0, -0.002))
        add_flat_arrow(bm, center, radial, 0.040, 0.017, 0.014)
    return mesh_object_from_bmesh(
        "Lodestone_Directional_Prongs",
        bm,
        materials,
        material_index,
        smooth=False,
        collection=collection,
    )


def create_lodestone(materials, collection):
    sources = []

    crystal_specs = (
        ("Crystal_Top", (0.006, 0.012, 0.076), 0.205, 0.074, (0.10, -0.08, 0.18)),
        ("Crystal_Bottom", (-0.035, 0.020, -0.080), 0.195, 0.070, (-0.12, 0.16, -0.12)),
        ("Crystal_Left", (-0.076, 0.018, 0.006), 0.172, 0.062, (0.06, 0.95, 0.32)),
        ("Crystal_Right", (0.074, -0.016, 0.014), 0.180, 0.063, (-0.08, -0.93, -0.24)),
        ("Crystal_Front", (0.010, 0.071, -0.005), 0.153, 0.054, (-0.95, 0.10, 0.47)),
        ("Crystal_Back", (-0.012, -0.071, 0.012), 0.158, 0.055, (0.98, -0.08, -0.39)),
    )

    for name, center, length, radius, rotation in crystal_specs:
        sources.append(
            create_crystal(
                name,
                center,
                length,
                radius,
                rotation,
                materials,
                0,
                collection,
            )
        )

    sources.append(create_core("Lodestone_Glowing_Core", materials, 0, collection))

    horizontal_path = [
        Vector((0.147 * math.cos(TAU * index / 48), 0.147 * math.sin(TAU * index / 48), -0.012))
        for index in range(48)
    ]
    sources.append(
        create_cage_hoop(
            "Lodestone_Bronze_Belt_Lower",
            horizontal_path,
            0.0085,
            materials,
            1,
            (0.0, 0.0, 1.0),
            collection,
        )
    )

    upper_path = [
        Vector((0.141 * math.cos(TAU * index / 48), 0.141 * math.sin(TAU * index / 48), 0.050))
        for index in range(48)
    ]
    sources.append(
        create_cage_hoop(
            "Lodestone_Bronze_Belt_Upper",
            upper_path,
            0.0065,
            materials,
            1,
            (0.0, 0.0, 1.0),
            collection,
        )
    )

    xz_path = [
        Vector((0.140 * math.cos(TAU * index / 48), 0.0, 0.126 * math.sin(TAU * index / 48)))
        for index in range(48)
    ]
    sources.append(
        create_cage_hoop(
            "Lodestone_Bronze_Armillary_XZ",
            xz_path,
            0.0075,
            materials,
            1,
            (0.0, 1.0, 0.0),
            collection,
        )
    )

    yz_path = [
        Vector((0.0, 0.140 * math.cos(TAU * index / 48), 0.126 * math.sin(TAU * index / 48)))
        for index in range(48)
    ]
    sources.append(
        create_cage_hoop(
            "Lodestone_Bronze_Armillary_YZ",
            yz_path,
            0.0075,
            materials,
            1,
            (1.0, 0.0, 0.0),
            collection,
        )
    )

    diagonal_path = []
    for index in range(48):
        angle = TAU * index / 48
        diagonal_path.append(
            Vector(
                (
                    0.137 * math.cos(angle),
                    0.137 * math.sin(angle) * math.cos(PI / 4.0),
                    0.137 * math.sin(angle) * math.sin(PI / 4.0),
                )
            )
        )
    sources.append(
        create_cage_hoop(
            "Lodestone_Bronze_Armillary_Diagonal",
            diagonal_path,
            0.0055,
            materials,
            1,
            (0.0, 0.0, 1.0),
            collection,
        )
    )

    sources.append(create_directional_prongs(materials, 1, collection))
    return join_sources(sources, "SM_Lodestone", materials)


def add_tapered_feet(bm):
    foot_radius = 0.455
    sections = (
        (-0.405, 0.080, 0.064),
        (-0.315, 0.065, 0.052),
        (0.105, 0.049, 0.043),
        (0.225, 0.073, 0.060),
    )

    for index in range(4):
        angle = PI / 4.0 + index * PI / 2.0
        center_x = foot_radius * math.cos(angle)
        center_y = foot_radius * math.sin(angle)
        rotation = Matrix.Rotation(angle, 4, "Z")
        translation = Matrix.Translation(Vector((center_x, center_y, 0.0)))
        transform = translation @ rotation

        rings = []
        for z, half_radial, half_tangent in sections:
            ring = []
            for local_x, local_y in (
                (-half_radial, -half_tangent),
                (half_radial, -half_tangent),
                (half_radial, half_tangent),
                (-half_radial, half_tangent),
            ):
                ring.append(bm.verts.new(transform @ Vector((local_x, local_y, z))))
            rings.append(ring)

        for section in range(len(rings) - 1):
            for side in range(4):
                next_side = (side + 1) % 4
                bm.faces.new(
                    (
                        rings[section][side],
                        rings[section][next_side],
                        rings[section + 1][next_side],
                        rings[section + 1][side],
                    )
                )

        bm.faces.new(tuple(reversed(rings[0])))
        bm.faces.new(tuple(rings[-1]))

        add_box(
            bm,
            (center_x, center_y, -0.414),
            (0.19, 0.17, 0.034),
            (
                (math.cos(angle), math.sin(angle), 0.0),
                (-math.sin(angle), math.cos(angle), 0.0),
            ),
        )


def create_socket_stone(materials, collection):
    bm = bmesh.new()
    profile = (
        (-0.460, 0.425),
        (-0.448, 0.470),
        (-0.414, 0.495),
        (-0.372, 0.492),
        (-0.334, 0.458),
        (-0.265, 0.442),
        (-0.185, 0.426),
        (-0.112, 0.402),
        (-0.042, 0.382),
        (0.040, 0.366),
        (0.105, 0.350),
        (0.174, 0.356),
        (0.240, 0.338),
    )
    add_profile(bm, profile, segments=8, phase=PI / 8.0)
    return mesh_object_from_bmesh(
        "Socket_Carved_Octagonal_Stone",
        bm,
        materials,
        0,
        smooth=False,
        collection=collection,
    )


def create_lotus_petals(materials, collection):
    bm = bmesh.new()
    for index in range(16):
        angle = TAU * index / 16.0 + PI / 16.0
        radius = 0.470
        center = (
            radius * math.cos(angle),
            radius * math.sin(angle),
            -0.371,
        )
        add_ellipsoid(
            bm,
            center,
            (0.080, 0.046, 0.043),
            rotation_z=angle,
        )
    return mesh_object_from_bmesh(
        "Socket_Lotus_Petal_Base",
        bm,
        materials,
        0,
        smooth=True,
        collection=collection,
    )


def create_socket_feet(materials, collection):
    bm = bmesh.new()
    add_tapered_feet(bm)
    return mesh_object_from_bmesh(
        "Socket_Four_Bronze_Feet",
        bm,
        materials,
        1,
        smooth=False,
        collection=collection,
    )


def create_socket_collar(materials, collection):
    bm = bmesh.new()
    collar_profile = (
        (0.205, 0.345),
        (0.205, 0.438),
        (0.235, 0.455),
        (0.285, 0.450),
        (0.325, 0.415),
        (0.325, 0.345),
    )
    add_profile(
        bm,
        collar_profile,
        segments=8,
        phase=PI / 8.0,
        closed_profile=True,
    )
    return mesh_object_from_bmesh(
        "Socket_Bronze_Ritual_Collar",
        bm,
        materials,
        1,
        smooth=False,
        collection=collection,
    )


def create_socket_dish(materials, collection):
    bm = bmesh.new()
    dish_profile = (
        (0.315, 0.365),
        (0.315, 0.205),
        (0.360, 0.205),
        (0.385, 0.225),
        (0.460, 0.265),
        (0.460, 0.385),
        (0.425, 0.405),
        (0.365, 0.405),
    )
    add_profile(
        bm,
        dish_profile,
        segments=8,
        phase=PI / 8.0,
        closed_profile=True,
    )
    return mesh_object_from_bmesh(
        "Socket_Recessed_Octagonal_Dish",
        bm,
        materials,
        1,
        smooth=False,
        collection=collection,
    )


def create_cloud_handles(materials, collection):
    bm = bmesh.new()

    for side in (-1.0, 1.0):
        path = []
        for index in range(72):
            fraction = index / 71.0
            angle = -0.45 + fraction * 2.45 * TAU
            spiral_radius = 0.106 * (1.0 - fraction * 0.70)
            x = side * (0.395 + spiral_radius * math.cos(angle))
            z = 0.126 + spiral_radius * 0.88 * math.sin(angle)
            path.append(Vector((x, 0.0, z)))
        add_tube(
            bm,
            path,
            0.017,
            8,
            normal_hint=(0.0, 1.0, 0.0),
            closed=False,
        )

        add_ellipsoid(
            bm,
            (side * 0.475, 0.0, 0.135),
            (0.058, 0.030, 0.037),
            rotation_z=0.0,
        )
        add_ellipsoid(
            bm,
            (side * 0.455, 0.0, 0.205),
            (0.043, 0.025, 0.025),
            rotation_z=0.0,
        )

    return mesh_object_from_bmesh(
        "Socket_Coiled_Cloud_Handles",
        bm,
        materials,
        1,
        smooth=True,
        collection=collection,
    )


def create_bagua_inlays(materials, collection):
    bm = bmesh.new()
    ring_radius = 0.342
    trigram_patterns = (
        (True, True, True),
        (False, True, False),
        (True, False, True),
        (False, False, False),
        (True, False, False),
        (False, True, True),
        (False, False, True),
        (True, True, False),
    )

    for group_index in range(8):
        angle = TAU * group_index / 8.0
        radial = Vector((math.cos(angle), math.sin(angle), 0.0))
        tangent = Vector((-math.sin(angle), math.cos(angle), 0.0))

        for line_index, solid in enumerate(trigram_patterns[group_index]):
            radial_offset = (line_index - 1) * 0.026
            center = radial * (ring_radius + radial_offset)
            center.z = 0.457

            if solid:
                add_box(
                    bm,
                    center,
                    (0.055, 0.0065, 0.006),
                    (tangent, radial),
                )
            else:
                for sign in (-1.0, 1.0):
                    add_box(
                        bm,
                        center + tangent * (sign * 0.017),
                        (0.020, 0.0065, 0.006),
                        (tangent, radial),
                    )

    for index in range(4):
        angle = index * PI / 2.0
        radial = Vector((math.cos(angle), math.sin(angle), 0.0))
        add_flat_arrow(
            bm,
            radial * 0.390 + Vector((0.0, 0.0, 0.457)),
            radial,
            0.034,
            0.018,
            0.006,
        )

    return mesh_object_from_bmesh(
        "Socket_Gold_Bagua_Compass_Inlays",
        bm,
        materials,
        2,
        smooth=False,
        collection=collection,
    )


def create_gold_conduit(materials, collection):
    bm = bmesh.new()
    path = [
        Vector(
            (
                0.225 * math.cos(TAU * index / 64),
                0.225 * math.sin(TAU * index / 64),
                0.382,
            )
        )
        for index in range(64)
    ]
    add_tube(
        bm,
        path,
        0.011,
        8,
        normal_hint=(0.0, 0.0, 1.0),
        closed=True,
    )
    return mesh_object_from_bmesh(
        "Socket_Glowing_Magnetic_Conduit_Ring",
        bm,
        materials,
        2,
        smooth=True,
        collection=collection,
    )


def create_socket(materials, collection):
    sources = (
        create_socket_stone(materials, collection),
        create_lotus_petals(materials, collection),
        create_socket_feet(materials, collection),
        create_socket_collar(materials, collection),
        create_socket_dish(materials, collection),
        create_cloud_handles(materials, collection),
        create_bagua_inlays(materials, collection),
        create_gold_conduit(materials, collection),
    )
    return join_sources(sources, "SM_MagnetSocket", materials)


def join_sources(sources, name, materials):
    bpy.ops.object.select_all(action="DESELECT")
    for source in sources:
        source.select_set(True)

    bpy.context.view_layer.objects.active = sources[0]
    bpy.ops.object.join()

    obj = bpy.context.view_layer.objects.active
    obj.name = name
    obj.data.name = name + "_Mesh"

    obj.data.materials.clear()
    for material in materials:
        obj.data.materials.append(material)

    for polygon in obj.data.polygons:
        polygon.material_index = max(0, min(polygon.material_index, len(materials) - 1))

    obj.location = (0.0, 0.0, 0.0)
    obj.rotation_euler = (0.0, 0.0, 0.0)
    obj.scale = (1.0, 1.0, 1.0)
    return obj


def recalculate_normals(obj):
    bm = bmesh.new()
    bm.from_mesh(obj.data)
    bmesh.ops.recalc_face_normals(bm, faces=list(bm.faces))
    bm.normal_update()
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.update()


def smart_uv_project(obj):
    if obj.data.uv_layers.get("UVMap") is None:
        obj.data.uv_layers.new(name="UVMap")

    obj.data.uv_layers.active_index = 0
    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.uv.smart_project(
        angle_limit=math.radians(66.0),
        island_margin=0.02,
    )
    bpy.ops.object.mode_set(mode="OBJECT")


def normalize_dimensions(obj, target_dimensions):
    coordinates = [vertex.co.copy() for vertex in obj.data.vertices]
    minimum = Vector(
        (
            min(coordinate.x for coordinate in coordinates),
            min(coordinate.y for coordinate in coordinates),
            min(coordinate.z for coordinate in coordinates),
        )
    )
    maximum = Vector(
        (
            max(coordinate.x for coordinate in coordinates),
            max(coordinate.y for coordinate in coordinates),
            max(coordinate.z for coordinate in coordinates),
        )
    )
    source_dimensions = maximum - minimum
    center = (minimum + maximum) * 0.5
    scale = Vector(
        (
            target_dimensions.x / source_dimensions.x,
            target_dimensions.y / source_dimensions.y,
            target_dimensions.z / source_dimensions.z,
        )
    )

    for vertex in obj.data.vertices:
        vertex.co = (vertex.co - center) * scale

    obj.data.update()
    obj.location = (0.0, 0.0, 0.0)
    obj.rotation_euler = (0.0, 0.0, 0.0)
    obj.scale = (1.0, 1.0, 1.0)
    bpy.context.view_layer.update()


def validate_object(obj, expected_materials, target_dimensions, minimum_z, maximum_z):
    recalculate_normals(obj)
    smart_uv_project(obj)
    recalculate_normals(obj)

    obj.data.calc_loop_triangles()
    triangle_count = len(obj.data.loop_triangles)
    if not 3000 <= triangle_count <= 14000:
        raise RuntimeError(
            f"{obj.name} triangle count {triangle_count} is outside the requested 3,000-14,000 range"
        )

    if len(obj.data.materials) != len(expected_materials):
        raise RuntimeError(f"{obj.name} has an invalid material slot count")

    for index, material in enumerate(expected_materials):
        if obj.data.materials[index] != material:
            raise RuntimeError(f"{obj.name} material slot {index} is incorrect")

    bpy.context.view_layer.update()
    dimensions = obj.dimensions.copy()
    expected = target_dimensions
    tolerance = 0.001
    if any(abs(dimensions[index] - expected[index]) > tolerance for index in range(3)):
        raise RuntimeError(
            f"{obj.name} dimensions {tuple(dimensions)} do not match {tuple(expected)}"
        )

    coordinates = [vertex.co for vertex in obj.data.vertices]
    actual_minimum_z = min(coordinate.z for coordinate in coordinates)
    actual_maximum_z = max(coordinate.z for coordinate in coordinates)
    if abs(actual_minimum_z - minimum_z) > tolerance:
        raise RuntimeError(f"{obj.name} minimum Z is {actual_minimum_z}, expected {minimum_z}")
    if abs(actual_maximum_z - maximum_z) > tolerance:
        raise RuntimeError(f"{obj.name} maximum Z is {actual_maximum_z}, expected {maximum_z}")

    print(
        f"{obj.name}: dimensions={tuple(round(value, 4) for value in dimensions)}, "
        f"triangles={triangle_count}, slots={[material.name for material in obj.data.materials]}"
    )


def export_fbx(obj, filepath):
    os.makedirs(os.path.dirname(filepath), exist_ok=True)

    bpy.ops.object.select_all(action="DESELECT")
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    bpy.context.view_layer.update()

    result = bpy.ops.export_scene.fbx(
        filepath=filepath,
        check_existing=False,
        use_selection=True,
        object_types={"MESH"},
        global_scale=1.0,
        apply_unit_scale=False,
        apply_scale_options="FBX_SCALE_NONE",
        axis_forward="-Y",
        axis_up="Z",
        use_space_transform=True,
        bake_space_transform=True,
        use_mesh_modifiers=True,
        mesh_smooth_type="FACE",
        add_leaf_bones=False,
        path_mode="COPY",
        embed_textures=False,
    )

    if "FINISHED" not in result:
        raise RuntimeError(f"FBX export failed for {filepath}")

    if not os.path.isfile(filepath) or os.path.getsize(filepath) == 0:
        raise RuntimeError(f"FBX export did not create a valid file: {filepath}")

    print(f"Exported {filepath}")


def main():
    clear_scene()

    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = 1.0
    scene.unit_settings.length_unit = "METERS"

    collection = bpy.data.collections.new("SM_Han_Magnetic_Props")
    scene.collection.children.link(collection)

    lodestone_materials, socket_materials = create_materials()

    lodestone = create_lodestone(lodestone_materials, collection)
    normalize_dimensions(lodestone, Vector((0.34, 0.34, 0.38)))
    validate_object(
        lodestone,
        lodestone_materials,
        Vector((0.34, 0.34, 0.38)),
        -0.19,
        0.19,
    )
    export_fbx(lodestone, LODESTONE_PATH)

    bpy.data.objects.remove(lodestone, do_unlink=True)

    socket = create_socket(socket_materials, collection)
    normalize_dimensions(socket, Vector((1.05, 1.05, 0.92)))
    validate_object(
        socket,
        socket_materials,
        Vector((1.05, 1.05, 0.92)),
        -0.46,
        0.46,
    )
    export_fbx(socket, SOCKET_PATH)


if __name__ == "__main__":
    main()
