import bpy
import bmesh
import math
import os
from mathutils import Vector, Matrix

# -----------------------------------------------------------------------------
# Han Dynasty landmark assets for UE5 (Blender 4.x)
#   SM_MistBeacon.fbx    -> 1.10 x 1.10 x 3.40 m  (3 slots)
#   SM_CelestialAltar.fbx-> 3.60 x 3.60 x 2.60 m  (3 slots)
# Run: blender --background --python han_landmarks.py
#       (or Text Editor -> Run Script inside Blender)
# -----------------------------------------------------------------------------

TAU = math.pi * 2.0
D2R = math.radians

FBX_DIR = r"C:\ProgramD\UEProject\classWork2\ArtAssets\FBX"

# ============================== generic helpers ==============================


def rot_x(a):
    return Matrix.Rotation(a, 4, 'X')


def rot_y(a):
    return Matrix.Rotation(a, 4, 'Y')


def rot_z(a):
    return Matrix.Rotation(a, 4, 'Z')


def trs(loc=(0, 0, 0), rot=None, scale=(1, 1, 1)):
    m = Matrix.Translation(Vector(loc))
    if rot is not None:
        m = m @ rot
    m = m @ Matrix.Diagonal((scale[0], scale[1], scale[2], 1.0))
    return m


def align_z_to(direction):
    d = Vector(direction).normalized()
    return Vector((0.0, 0.0, 1.0)).rotation_difference(d).to_matrix().to_4x4()


def _ring_verts(bm, r, z, n, matrix, angle_offset):
    if r <= 1e-7:
        p = Vector((0.0, 0.0, z))
        if matrix is not None:
            p = matrix @ p
        v = bm.verts.new(p)
        return [v] * n
    out = []
    for i in range(n):
        a = angle_offset + TAU * i / n
        p = Vector((r * math.cos(a), r * math.sin(a), z))
        if matrix is not None:
            p = matrix @ p
        out.append(bm.verts.new(p))
    return out


def _profile_dirs(profile, closed):
    m = len(profile)
    dirs = []
    for s in range(m if closed else m - 1):
        a = profile[s]
        b = profile[(s + 1) % m]
        dirs.append(Vector((b[0] - a[0], b[1] - a[1])))
    return dirs


def lathe(bm, profile, n=32, closed=True, mat=0, smooth=None, matrix=None,
          angle_offset=0.0):
    """Surface of revolution around Z.

    profile : list of (radius, z).  Closed profiles give a solid of revolution.
    smooth  : None (auto: flat on horizontal runs, smooth elsewhere), True,
              False or a per-span list of bools.
    Hard creases are produced automatically where the profile turns by >35 deg
    (duplicate ring vertices => split normals, no auto-smooth needed).
    """
    m = len(profile)
    spans = list(range(m)) if closed else list(range(m - 1))
    dirs = _profile_dirs(profile, closed)

    hard = set()
    for j in spans:
        if closed or j > 0:
            din = dirs[(j - 1) % len(dirs)]
            dout = dirs[j]
            if din.length > 1e-9 and dout.length > 1e-9:
                if din.angle(dout) > D2R(35.0):
                    hard.add(j)

    ring_in = [None] * m
    ring_out = [None] * m
    for j in range(m):
        r = _ring_verts(bm, profile[j][0], profile[j][1], n, matrix, angle_offset)
        if j in hard:
            ring_in[j] = _ring_verts(bm, profile[j][0], profile[j][1], n, matrix,
                                     angle_offset)
            ring_out[j] = r
        else:
            ring_in[j] = ring_out[j] = r

    if smooth is None:
        sm = [abs(profile[(s + 1) % m][1] - profile[s][1]) > 1e-9 for s in spans]
    elif isinstance(smooth, (list, tuple)):
        sm = [bool(smooth[s]) for s in spans]
    else:
        sm = [bool(smooth)] * len(spans)

    for si, s in enumerate(spans):
        a = ring_out[s]
        b = ring_in[(s + 1) % m] if closed else ring_in[s + 1]
        if len(a) == 1 and len(b) == 1:
            continue
        for i in range(n):
            j = (i + 1) % n
            if len(a) == 1:
                verts = (a[0], b[i], b[j])
            elif len(b) == 1:
                verts = (a[i], a[j], b[0])
            else:
                verts = (a[i], a[j], b[j], b[i])
            if len(set(verts)) < 3:
                continue
            try:
                f = bm.faces.new(verts)
            except ValueError:
                continue
            f.material_index = mat
            f.smooth = sm[si]
    return bm


def ellipsoid(bm, center, radii, segs=12, rings=7, mat=0, matrix=None,
              smooth=True):
    """Unit sphere lathe scaled by `radii` then transformed by `matrix`."""
    prof = []
    for k in range(rings + 1):
        phi = math.pi * k / rings
        prof.append((math.sin(phi), math.cos(phi)))
    m = trs(center, None, radii)
    if matrix is not None:
        m = matrix @ m
    lathe(bm, prof, n=segs, closed=True, mat=mat, smooth=smooth, matrix=m)
    return bm


def spike(bm, base, direction, length, radius, n=6, mat=0):
    """Tapered cone from `base` towards `direction`."""
    d = Vector(direction).normalized()
    ref = Vector((0.0, 0.0, 1.0)) if abs(d.z) < 0.9 else Vector((1.0, 0.0, 0.0))
    x = d.cross(ref).normalized()
    y = d.cross(x).normalized()
    b = Vector(base)
    ring = []
    for i in range(n):
        a = TAU * i / n
        ring.append(bm.verts.new(b + x * (radius * math.cos(a)) +
                                 y * (radius * math.sin(a))))
    apex = bm.verts.new(b + d * length)
    for i in range(n):
        j = (i + 1) % n
        f = bm.faces.new((ring[i], ring[j], apex))
        f.material_index = mat
        f.smooth = False
    cap = bm.faces.new(tuple(reversed(ring)))
    cap.material_index = mat
    cap.smooth = False
    return bm


def annular_sector(bm, r_in, r_out, a0, a1, z0, z1, mat=0, smooth=False,
                   segs=12):
    """Solid annular sector (used for tier bands and stair steps)."""
    angs = [a0 + (a1 - a0) * i / segs for i in range(segs + 1)]
    ib = [bm.verts.new((r_in * math.cos(a), r_in * math.sin(a), z0)) for a in angs]
    it = [bm.verts.new((r_in * math.cos(a), r_in * math.sin(a), z1)) for a in angs]
    ob = [bm.verts.new((r_out * math.cos(a), r_out * math.sin(a), z0)) for a in angs]
    ot = [bm.verts.new((r_out * math.cos(a), r_out * math.sin(a), z1)) for a in angs]

    def face(vs, sm):
        f = bm.faces.new(vs)
        f.material_index = mat
        f.smooth = sm
        return f

    for i in range(segs):
        face((it[i], ot[i], ot[i + 1], it[i + 1]), smooth)
        face((ib[i + 1], ob[i + 1], ob[i], ib[i]), smooth)
        face((ob[i], ob[i + 1], ot[i + 1], ot[i]), smooth)
        face((it[i], it[i + 1], ib[i + 1], ib[i]), smooth)
    face((ib[0], ob[0], ot[0], it[0]), smooth)
    face((it[segs], ot[segs], ob[segs], ib[segs]), smooth)
    return bm


def prism(bm, poly, z0, z1, mat=0, smooth=False, matrix=None):
    """Extrude a 2D polygon between two heights."""
    def mk(p, z):
        v = Vector((p[0], p[1], z))
        if matrix is not None:
            v = matrix @ v
        return bm.verts.new(v)

    bot = [mk(p, z0) for p in poly]
    top = [mk(p, z1) for p in poly]
    cap_b = bm.faces.new(tuple(reversed(bot)))
    cap_b.material_index = mat
    cap_b.smooth = False
    cap_t = bm.faces.new(tuple(top))
    cap_t.material_index = mat
    cap_t.smooth = False
    n = len(poly)
    for i in range(n):
        j = (i + 1) % n
        f = bm.faces.new((bot[i], bot[j], top[j], top[i]))
        f.material_index = mat
        f.smooth = smooth
    return bm


def hollow_prism(bm, outer, inner, z0, z1, mat=0, smooth=False):
    """Ring shaped prism between two matching polygons."""
    n = len(outer)
    ob = [bm.verts.new((p[0], p[1], z0)) for p in outer]
    ot = [bm.verts.new((p[0], p[1], z1)) for p in outer]
    ib = [bm.verts.new((p[0], p[1], z0)) for p in inner]
    it = [bm.verts.new((p[0], p[1], z1)) for p in inner]

    def face(vs, sm):
        f = bm.faces.new(vs)
        f.material_index = mat
        f.smooth = sm
        return f

    for i in range(n):
        j = (i + 1) % n
        face((ib[i], ob[i], ob[j], ib[j]), smooth)      # bottom ring
        face((it[i], it[j], ot[j], ot[i]), smooth)      # top ring
        face((ob[i], ob[j], ot[j], ot[i]), smooth)      # outer wall
        face((it[i], it[j], ib[j], ib[i]), smooth)      # inner wall
    return bm


def sweep(bm, path, profiles, mat=0, smooth=True, closed=False, up=(0, 0, 1),
          matrix=None, cap_ends=True):
    """Sweep a (per point) 2D profile along a 3D path."""
    n_pts = len(path)
    rings = []
    for i in range(n_pts):
        if closed:
            tang = path[(i + 1) % n_pts] - path[(i - 1) % n_pts]
        elif i == 0:
            tang = path[1] - path[0]
        elif i == n_pts - 1:
            tang = path[-1] - path[-2]
        else:
            tang = path[i + 1] - path[i - 1]
        tang.normalize()
        u = Vector(up)
        nvec = u - tang * u.dot(tang)
        if nvec.length < 1e-6:
            u = Vector((1.0, 0.0, 0.0)) if abs(tang.x) < 0.9 else Vector((0.0, 1.0, 0.0))
            nvec = u - tang * u.dot(tang)
        nvec.normalize()
        bvec = tang.cross(nvec).normalized()
        ring = []
        for (uu, vv) in profiles[i]:
            p = path[i] + nvec * uu + bvec * vv
            if matrix is not None:
                p = matrix @ p
            ring.append(bm.verts.new(p))
        rings.append(ring)

    def face(vs, sm):
        f = bm.faces.new(vs)
        f.material_index = mat
        f.smooth = sm
        return f

    seg_count = n_pts if closed else n_pts - 1
    for s in range(seg_count):
        a = rings[s]
        b = rings[(s + 1) % n_pts]
        k = len(a)
        for i in range(k):
            j = (i + 1) % k
            face((a[i], a[j], b[j], b[i]), smooth)
    if cap_ends and not closed:
        face(tuple(rings[0]), False)
        face(tuple(reversed(rings[-1])), False)
    return bm


def const_profile(prof, count):
    return [list(prof) for _ in range(count)]


def taper_profile(prof, count, s0=1.0, s1=1.0):
    out = []
    for i in range(count):
        t = i / max(1, count - 1)
        s = s0 + (s1 - s0) * t
        out.append([(u * s, v * s) for (u, v) in prof])
    return out


def bezier3(p0, p1, p2, p3, n):
    pts = []
    for i in range(n):
        t = i / (n - 1)
        mt = 1.0 - t
        pts.append(p0 * (mt ** 3) + p1 * (3 * mt * mt * t) +
                   p2 * (3 * mt * t * t) + p3 * (t ** 3))
    return pts


def stud(bm, pos, axis, radius=0.022, height=0.012, n=8, mat=0):
    """Small gilded rivet/graduation stud on a surface."""
    d = Vector(axis).normalized()
    m = Matrix.Translation(Vector(pos)) @ align_z_to(d)
    prof = [(0.0, -0.006), (radius, -0.006), (radius, height), (0.0, height)]
    lathe(bm, prof, n=n, closed=True, mat=mat, smooth=False, matrix=m)
    return bm


def hex_points(r, offset=0.0):
    return [(r * math.cos(offset + TAU * i / 6.0),
             r * math.sin(offset + TAU * i / 6.0)) for i in range(6)]


def make_material(name, base_color, metallic=0.0, roughness=0.6,
                  emission=None, emission_strength=0.0):
    mat = bpy.data.materials.get(name)
    if mat is None:
        mat = bpy.data.materials.new(name)
    mat.use_nodes = True
    bsdf = mat.node_tree.nodes.get("Principled BSDF")
    if bsdf is not None:
        bsdf.inputs["Base Color"].default_value = (base_color[0], base_color[1],
                                                   base_color[2], 1.0)
        bsdf.inputs["Metallic"].default_value = metallic
        bsdf.inputs["Roughness"].default_value = roughness
        if emission is not None:
            if "Emission Color" in bsdf.inputs:
                bsdf.inputs["Emission Color"].default_value = (emission[0],
                                                              emission[1],
                                                              emission[2], 1.0)
            elif "Emission" in bsdf.inputs:
                bsdf.inputs["Emission"].default_value = (emission[0], emission[1],
                                                        emission[2], 1.0)
            if "Emission Strength" in bsdf.inputs:
                bsdf.inputs["Emission Strength"].default_value = emission_strength
    return mat


def finalize(bm, obj):
    """Recalc normals, write to mesh, validate."""
    bmesh.ops.recalc_face_normals(bm, faces=bm.faces[:])
    bm.to_mesh(obj.data)
    bm.free()
    obj.data.validate(verbose=False)
    obj.data.update()


def build_object(name, materials, build_fn):
    for old in (bpy.data.objects.get(name),):
        if old is not None:
            data = old.data
            bpy.data.objects.remove(old, do_unlink=True)
            if data is not None and data.users == 0:
                bpy.data.meshes.remove(data)
    mesh = bpy.data.meshes.new(name)
    obj = bpy.data.objects.new(name, mesh)
    bpy.context.scene.collection.objects.link(obj)
    for m in materials:
        obj.data.materials.append(m)
    bm = bmesh.new()
    build_fn(bm)
    finalize(bm, obj)
    return obj


def export_fbx(obj, path):
    if not os.path.isdir(os.path.dirname(path)):
        try:
            os.makedirs(os.path.dirname(path), exist_ok=True)
        except OSError as exc:
            print("[export] could not create directory:", exc)
    bpy.ops.object.select_all(action='DESELECT')
    obj.select_set(True)
    bpy.context.view_layer.objects.active = obj
    try:
        bpy.ops.export_scene.fbx(
            filepath=path,
            check_existing=False,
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
            path_mode='AUTO',
            use_custom_props=False,
            use_triangles=False,
            add_leaf_bones=False,
        )
    except Exception as exc:  # pragma: no cover
        print("[export] FBX export failed:", exc)
        raise
    print("[export] wrote", path)


def report(obj):
    dims = obj.dimensions
    tris = sum(max(0, len(p.vertices) - 2) for p in obj.data.polygons)
    print("[mesh] %s  dims=%.3f x %.3f x %.3f  tris=%d  slots=%s" %
          (obj.name, dims.x, dims.y, dims.z, tris,
           [m.name for m in obj.data.materials]))


# ============================ SM_MistBeacon =================================
# 1.10 x 1.10 x 3.40 m, base at Z = 0
#   slot 0 Mat_BeaconStone  - octagonal carved column + lotus drum pedestal
#   slot 1 Mat_BeaconBronze - pierced hex brazier cage + sweeping Han pavilion cap
#   slot 2 Mat_BeaconCore   - glowing jade/amber beacon crystal
# -----------------------------------------------------------------------------

STONE, BRONZE, CORE = 0, 1, 2


def build_mist_beacon(bm):
    # ---- lotus drum pedestal + plinth (stone) ----
    lathe(bm, [(0.0, 0.000), (0.55, 0.000), (0.55, 0.060), (0.515, 0.090),
                (0.0, 0.090)], n=8, closed=True, mat=STONE, smooth=False)

    lathe(bm, [(0.0, 0.085), (0.495, 0.085), (0.495, 0.145), (0.455, 0.215),
                (0.435, 0.285), (0.470, 0.345), (0.470, 0.405), (0.0, 0.405)],
          n=8, closed=True, mat=STONE, smooth=False)

    # lotus petal relief, lower (large) and upper (small) rings
    for i in range(16):
        a = TAU * i / 16.0 + D2R(11.25)
        m = trs((0.415 * math.cos(a), 0.415 * math.sin(a), 0.205),
                rot_z(a) @ rot_y(D2R(24.0)), (0.075, 0.038, 0.115))
        ellipsoid(bm, (0, 0, 0), (1.0, 1.0, 1.0), segs=10, rings=5,
                  mat=STONE, matrix=m, smooth=False)
    for i in range(12):
        a = TAU * i / 12.0 + D2R(15.0)
        m = trs((0.415 * math.cos(a), 0.415 * math.sin(a), 0.305),
                rot_z(a) @ rot_y(D2R(20.0)), (0.060, 0.032, 0.090))
        ellipsoid(bm, (0, 0, 0), (1.0, 1.0, 1.0), segs=10, rings=4,
                  mat=STONE, matrix=m, smooth=False)

    # ---- column base collar ----
    lathe(bm, [(0.0, 0.400), (0.455, 0.400), (0.455, 0.440), (0.400, 0.500),
                (0.355, 0.560), (0.0, 0.560)], n=8, closed=True, mat=STONE,
          smooth=False)

    # ---- tiered octagonal carved column (0.56 -> 2.40) ----
    tiers = [(0.555, 0.995, 0.335, 0.305),
             (0.990, 1.480, 0.275, 0.245),
             (1.475, 1.980, 0.215, 0.190),
             (1.975, 2.400, 0.175, 0.155)]
    for (z0, z1, r0, r1) in tiers:
        lathe(bm, [(0.0, z0), (r0, z0), (r0, z1 - 0.045), (r1, z1), (0.0, z1)],
              n=8, closed=True, mat=STONE, smooth=False)

    # carved bands at every joint
    for (zc, r) in ((0.600, 0.345), (0.995, 0.315), (1.480, 0.255),
                    (1.980, 0.200), (2.390, 0.165)):
        lathe(bm, [(r - 0.014, zc - 0.030), (r + 0.014, zc - 0.030),
                    (r + 0.014, zc + 0.030), (r - 0.014, zc + 0.030)],
              n=8, closed=True, mat=STONE, smooth=False)

    # vertical pilaster ribs
    for i in range(8):
        a = TAU * i / 8.0 + D2R(22.5)
        poly = [(-0.022, -0.016), (0.022, -0.016), (0.022, 0.016), (-0.022, 0.016)]
        m = trs((0.278 * math.cos(a), 0.278 * math.sin(a), 1.225),
                rot_z(a), (1.0, 1.0, 1.0))
        prism(bm, poly, -0.180, 0.180, mat=STONE, smooth=False, matrix=m)
    for i in range(8):
        a = TAU * i / 8.0 + D2R(22.5)
        poly = [(-0.018, -0.014), (0.018, -0.014), (0.018, 0.014), (-0.018, 0.014)]
        m = trs((0.218 * math.cos(a), 0.218 * math.sin(a), 1.725),
                rot_z(a), (1.0, 1.0, 1.0))
        prism(bm, poly, -0.140, 0.140, mat=STONE, smooth=False, matrix=m)

    # ---- bronze brazier cage (2.40 -> 3.10) ----
    outer = hex_points(0.395, D2R(30.0))
    inner = hex_points(0.335, D2R(30.0))
    hollow_prism(bm, outer, inner, 2.385, 2.495, mat=BRONZE, smooth=False)
    hollow_prism(bm, hex_points(0.390, D2R(30.0)), hex_points(0.345, D2R(30.0)),
                 2.700, 2.775, mat=BRONZE, smooth=False)
    hollow_prism(bm, hex_points(0.395, D2R(30.0)), hex_points(0.340, D2R(30.0)),
                 2.995, 3.100, mat=BRONZE, smooth=False)

    # pierced cage: 6 corner posts + 6 mid-edge posts
    for i in range(6):
        a = TAU * i / 6.0 + D2R(30.0)
        poly = [(-0.021, -0.021), (0.021, -0.021), (0.021, 0.021), (-0.021, 0.021)]
        m = trs((0.365 * math.cos(a), 0.365 * math.sin(a), 2.745), rot_z(a))
        prism(bm, poly, -0.255, 0.255, mat=BRONZE, smooth=False, matrix=m)
        a2 = a + D2R(30.0)
        poly2 = [(-0.017, -0.017), (0.017, -0.017), (0.017, 0.017), (-0.017, 0.017)]
        m2 = trs((0.342 * math.cos(a2), 0.342 * math.sin(a2), 2.745), rot_z(a2))
        prism(bm, poly2, -0.245, 0.245, mat=BRONZE, smooth=False, matrix=m2)

    # ---- sweeping Han pavilion cap ----
    roof = [(0.00, 3.320), (0.09, 3.290), (0.22, 3.230), (0.38, 3.170),
            (0.50, 3.220), (0.47, 3.130), (0.36, 3.090), (0.22, 3.150),
            (0.09, 3.220), (0.00, 3.260)]
    lathe(bm, roof, n=6, closed=True, mat=BRONZE, smooth=True,
          angle_offset=D2R(30.0))

    # upturned eave horns
    for i in range(6):
        a = TAU * i / 6.0 + D2R(30.0)
        base = Vector((0.495 * math.cos(a), 0.495 * math.sin(a), 3.205))
        d = Vector((0.62 * math.cos(a), 0.62 * math.sin(a), 0.78)).normalized()
        spike(bm, base, d, 0.080, 0.026, n=6, mat=BRONZE)

    # finial
    ellipsoid(bm, (0.0, 0.0, 3.345), (0.045, 0.045, 0.050), segs=10, rings=6,
              mat=BRONZE, smooth=True)

    # ---- glowing beacon crystal suspended in the cage ----
    lathe(bm, [(0.0, 2.520), (0.110, 2.595), (0.155, 2.715), (0.145, 2.855),
                (0.085, 2.940), (0.0, 2.990)], n=8, closed=True, mat=CORE,
          smooth=False)
    ellipsoid(bm, (0.0, 0.0, 2.775), (0.062, 0.062, 0.105), segs=10, rings=6,
              mat=CORE, smooth=True)
    for i in range(4):
        a = TAU * i / 4.0 + D2R(45.0)
        lathe(bm, [(0.0, -0.055), (0.032, 0.0), (0.0, 0.065)], n=4, closed=True,
              mat=CORE, smooth=False,
              matrix=trs((0.245 * math.cos(a), 0.245 * math.sin(a),
                          2.660 + 0.075 * (i % 2)),
                         rot_z(a) @ rot_y(D2R(28.0))))


# =========================== SM_CelestialAltar ==============================
# 3.60 x 3.60 x 2.60 m, base at Z = 0, circular platform top at Z = +0.95
#   slot 0 Mat_AltarStone - 3 tier Sumeru base + 4 cardinal stepped ramps
#   slot 1 Mat_AltarBronze - armillary rings, dragon struts, bronze spoon
#   slot 2 Mat_AltarGold - degree studs, Tianchi rim, constellation plaques
# -----------------------------------------------------------------------------

A_STONE, A_BRONZE, A_GOLD = 0, 1, 2

PLATFORM_Z = 0.95
T1_OUT, T1_TOP = 1.80, 0.30
T2_OUT, T2_TOP = 1.50, 0.62
T3_OUT = 1.20
RAMP_HALF = D2R(13.0)          # gap half angle in the tier bands
RAMP_HALF_S = D2R(13.4)        # stair wedge is slightly wider (no coplanar faces)
STAIR_OUT, STAIR_IN = 1.79, 1.19


def build_celestial_altar(bm):
    # ================= stone: three tier Sumeru base =================
    # tier 1 core disc (r < 1.20) + 4 band segments with cardinal ramps
    lathe(bm, [(0.0, 0.000), (1.200, 0.000), (1.200, T1_TOP), (0.0, T1_TOP)],
          n=48, closed=True, mat=A_STONE, smooth=False)
    for k in range(4):
        a0 = D2R(90.0) * k + RAMP_HALF
        a1 = D2R(90.0) * k + D2R(90.0) - RAMP_HALF
        annular_sector(bm, 1.195, T1_OUT, a0, a1, 0.0, T1_TOP, mat=A_STONE,
                       smooth=False, segs=14)

    # tier 2 core disc + band segments
    lathe(bm, [(0.0, T1_TOP - 0.005), (1.200, T1_TOP - 0.005),
                (1.200, T2_TOP), (0.0, T2_TOP)], n=48, closed=True,
          mat=A_STONE, smooth=False)
    for k in range(4):
        a0 = D2R(90.0) * k + RAMP_HALF
        a1 = D2R(90.0) * k + D2R(90.0) - RAMP_HALF
        annular_sector(bm, 1.195, T2_OUT, a0, a1, T1_TOP - 0.005, T2_TOP,
                       mat=A_STONE, smooth=False, segs=12)

    # tier 3 = flat circular central platform (top at +0.95)
    lathe(bm, [(0.0, T2_TOP - 0.005), (T3_OUT, T2_TOP - 0.005),
                (T3_OUT, PLATFORM_Z), (0.0, PLATFORM_Z)], n=48, closed=True,
          mat=A_STONE, smooth=False)

    # decorative carved drum band around the platform rim
    lathe(bm, [(1.170, PLATFORM_Z - 0.055), (1.205, PLATFORM_Z - 0.055),
                (1.205, PLATFORM_Z - 0.018), (1.170, PLATFORM_Z - 0.018)],
          n=48, closed=True, mat=A_STONE, smooth=False)

    # 8 Han stone blocks on the tier-1 ledge (between the ramps)
    for i in range(8):
        a = D2R(45.0) * i + D2R(22.5)
        poly = [(-0.075, -0.075), (0.075, -0.075), (0.075, 0.075), (-0.075, 0.075)]
        m = trs((1.645 * math.cos(a), 1.645 * math.sin(a), 0.30), rot_z(a))
        prism(bm, poly, -0.005, 0.085, mat=A_STONE, smooth=False, matrix=m)

    # ================= 4 cardinal stepped ramps =================
    steps = 7
    rise = (PLATFORM_Z - 0.005) / steps
    depth = (STAIR_OUT - STAIR_IN) / steps
    for k in range(4):
        ac = D2R(90.0) * k
        for s in range(steps):
            r_out = STAIR_OUT - s * depth
            r_in = r_out - depth
            z_top = (s + 1) * rise
            annular_sector(bm, r_in, r_out, ac - RAMP_HALF_S, ac + RAMP_HALF_S,
                           0.0, z_top, mat=A_STONE, smooth=False, segs=6)

    # ================= bronze: armillary rings =================
    # --- meridian arch A (XZ plane), apex band top at z = 2.60 ---
    arch_a_n = 48
    arch_a_pts = []
    for i in range(arch_a_n + 1):
        t = math.pi * i / arch_a_n
        arch_a_pts.append(Vector((1.12 * math.cos(t), 0.0,
                                  PLATFORM_Z + 1.56 * math.sin(t))))
    band_a = const_profile([(-0.035, -0.085), (0.035, -0.085),
                            (0.035, 0.085), (-0.035, 0.085)], arch_a_n + 1)
    sweep(bm, arch_a_pts, band_a, mat=A_BRONZE, smooth=True, closed=False,
          up=(0, 1, 0), cap_ends=True)

    # --- meridian arch B (rotated 45 deg so it never fights the spoon) ---
    arch_b_n = 44
    arch_b_pts = []
    for i in range(arch_b_n + 1):
        t = math.pi * i / arch_b_n
        arch_b_pts.append(Vector((0.0, 1.12 * math.cos(t),
                                  PLATFORM_Z + 1.50 * math.sin(t))))
    band_b = const_profile([(-0.032, -0.078), (0.032, -0.078),
                            (0.032, 0.078), (-0.032, 0.078)], arch_b_n + 1)
    sweep(bm, arch_b_pts, band_b, mat=A_BRONZE, smooth=True, closed=False,
          up=(1, 0, 0), matrix=rot_z(D2R(45.0)), cap_ends=True)

    # --- equatorial bronze ring (carried by the 4 dragon struts) ---
    eq_n = 64
    eq_pts = [Vector((1.05 * math.cos(TAU * i / eq_n),
                      1.05 * math.sin(TAU * i / eq_n), 1.85)) for i in range(eq_n)]
    band_eq = const_profile([(-0.030, -0.065), (0.030, -0.065),
                             (0.030, 0.065), (-0.030, 0.065)], eq_n)
    sweep(bm, eq_pts, band_eq, mat=A_BRONZE, smooth=True, closed=True,
          up=(0, 0, 1), cap_ends=False)

    # --- tilted ecliptic ring (crosses both meridian arches) ---
    ecl_n = 64
    ecl_local = [Vector((0.92 * math.cos(TAU * i / ecl_n),
                         0.92 * math.sin(TAU * i / ecl_n), 0.0)) for i in range(ecl_n)]
    ecl_m = trs((0.0, 0.0, 1.78), rot_z(D2R(30.0)) @ rot_x(D2R(23.4)))
    band_ecl = const_profile([(-0.028, -0.055), (0.028, -0.055),
                              (0.028, 0.055), (-0.028, 0.055)], ecl_n)
    sweep(bm, ecl_local, band_ecl, mat=A_BRONZE, smooth=True, closed=True,
          up=(0, 0, 1), matrix=ecl_m, cap_ends=False)
    ecl_world = [ecl_m @ p for p in ecl_local]

    # --- 4 curved dragon-bracket struts ---
    strut_az = [D2R(22.5), D2R(112.5), D2R(202.5), D2R(292.5)]
    for az in strut_az:
        b0 = Vector((1.16 * math.cos(az), 1.16 * math.sin(az), 0.940))
        b1 = Vector((1.34 * math.cos(az), 1.34 * math.sin(az), 1.250))
        b2 = Vector((1.28 * math.cos(az), 1.28 * math.sin(az), 1.620))
        b3 = Vector((1.05 * math.cos(az), 1.05 * math.sin(az), 1.850))
        path = bezier3(b0, b1, b2, b3, 16)
        circle = [(0.085 * math.cos(TAU * i / 10), 0.085 * math.sin(TAU * i / 10))
                  for i in range(10)]
        sweep(bm, path, taper_profile(circle, 16, 1.0, 0.58), mat=A_BRONZE,
              smooth=True, closed=False, up=(0, 0, 1), cap_ends=True)
        # dragon head at the bracket tip
        tang = (path[-1] - path[-2]).normalized()
        head_m = (Matrix.Translation(path[-1] + tang * 0.055) @
                  align_z_to(tang))
        ellipsoid(bm, (0.0, 0.0, 0.0), (0.075, 0.062, 0.135), segs=10, rings=6,
                  mat=A_BRONZE, matrix=head_m, smooth=True)
        for s in (-1, 1):
            base = path[-1] + tang * 0.05 + Vector(
                (-tang.y * s * 0.045, tang.x * s * 0.045, 0.055))
            d = (tang * 0.25 + Vector((-tang.y * s, tang.x * s, 0.95))).normalized()
            spike(bm, base, d, 0.085, 0.018, n=5, mat=A_BRONZE)

    # ================= bronze: the great Si-Nan spoon =================
    # pivot boss
    lathe(bm, [(0.0, 0.940), (0.120, 0.940), (0.120, 1.010), (0.0, 1.010)],
          n=16, closed=True, mat=A_BRONZE, smooth=True)
    # oval bowl
    bowl = [(0.0, 0.990), (0.160, 1.000), (0.300, 1.035), (0.400, 1.095),
            (0.455, 1.170), (0.435, 1.170), (0.375, 1.105), (0.280, 1.045),
            (0.145, 1.010), (0.0, 1.002)]
    lathe(bm, bowl, n=24, closed=True, mat=A_BRONZE, smooth=True,
          matrix=Matrix.Diagonal((1.0, 1.18, 1.0, 1.0)))
    # long handle pointing due south, sweeping over the rim
    h0 = Vector((0.0, -0.520, 1.150))
    h1 = Vector((0.0, -0.860, 1.245))
    h2 = Vector((0.0, -1.150, 1.115))
    h3 = Vector((0.0, -1.320, 1.000))
    hpath = bezier3(h0, h1, h2, h3, 16)
    circ = [(0.075 * math.cos(TAU * i / 10), 0.075 * math.sin(TAU * i / 10))
            for i in range(10)]
    sweep(bm, hpath, taper_profile(circ, 16, 1.0, 0.46), mat=A_BRONZE,
          smooth=True, closed=False, up=(0, 0, 1), cap_ends=True)
    # pointer finial
    tipd = (hpath[-1] - hpath[-2]).normalized()
    spike(bm, hpath[-1] + tipd * 0.010, tipd, 0.090, 0.038, n=8, mat=A_BRONZE)
    # twin sockets where the handle meets the bowl
    for s in (-1, 1):
        m = trs((s * 0.075, -0.470, 1.140), rot_z(D2R(90.0)))
        ellipsoid(bm, (0.0, 0.0, 0.0), (0.050, 0.038, 0.070), segs=8, rings=5,
                  mat=A_BRONZE, matrix=m, smooth=True)

    # ================= gold: degree graduations =================
    # studs along meridian arch A
    for i in range(0, arch_a_n + 1, 2):
        p = arch_a_pts[i]
        radial = Vector((p.x, 0.0, p.z - PLATFORM_Z)).normalized()
        pos = p + radial * 0.092
        stud(bm, pos, radial, radius=0.024, height=0.013, n=8, mat=A_GOLD)
    # studs along meridian arch B
    for i in range(0, arch_b_n + 1, 2):
        p = rot_z(D2R(45.0)) @ arch_b_pts[i]
        radial = Vector((p.x, p.y, 0.0)).normalized()
        pos = p + radial * 0.086
        stud(bm, pos, radial, radius=0.022, height=0.012, n=8, mat=A_GOLD)
    # studs along the equatorial ring
    for i in range(0, eq_n, 2):
        p = eq_pts[i]
        radial = Vector((p.x, p.y, 0.0)).normalized()
        pos = p + radial * 0.072
        stud(bm, pos, radial, radius=0.022, height=0.012, n=8, mat=A_GOLD)
    # studs along the tilted ecliptic ring
    for i in range(0, ecl_n, 2):
        p = ecl_world[i]
        radial = (Vector((p.x, p.y, 0.0)).normalized()
                  if abs(p.x) + abs(p.y) > 1e-5 else Vector((1, 0, 0)))
        pos = p + radial * 0.062
        stud(bm, pos, radial, radius=0.019, height=0.011, n=8, mat=A_GOLD)

    # ================= gold: central Tianchi rim =================
    lathe(bm, [(0.600, PLATFORM_Z - 0.006), (0.700, PLATFORM_Z - 0.006),
                (0.700, PLATFORM_Z + 0.030), (0.600, PLATFORM_Z + 0.030)],
          n=48, closed=True, mat=A_GOLD, smooth=False)
    for i in range(24):
        a = TAU * i / 24.0
        poly = [(-0.016, -0.006), (0.016, -0.006), (0.016, 0.006), (-0.016, 0.006)]
        m = trs((0.760 * math.cos(a), 0.760 * math.sin(a), PLATFORM_Z + 0.006),
                rot_z(a))
        prism(bm, poly, -0.030, 0.030, mat=A_GOLD, smooth=False, matrix=m)

    # ================= gold: cardinal constellation plaques =================
    stars = [(0.00, 0.00), (0.09, 0.06), (0.17, -0.03), (0.14, -0.11),
             (0.05, -0.09), (-0.03, -0.02), (-0.08, 0.08)]
    links = [(0, 1), (1, 2), (2, 3), (3, 4), (4, 5), (5, 6), (6, 0)]
    for k in range(4):
        ac = D2R(90.0) * k
        m = trs((0.930 * math.cos(ac), 0.930 * math.sin(ac), PLATFORM_Z),
                rot_z(ac))
        poly = [(-0.170, -0.120), (0.170, -0.120), (0.170, 0.120), (-0.170, 0.120)]
        prism(bm, poly, -0.008, 0.014, mat=A_GOLD, smooth=False, matrix=m)
        # constellation stars
        for (sx, sy) in stars:
            sp = m @ Vector((sx, sy, 0.020))
            stud(bm, sp, Vector((0.0, 0.0, 1.0)), radius=0.014, height=0.010,
                 n=6, mat=A_GOLD)
        # constellation lines
        for (i0, i1) in links:
            p0 = Vector((stars[i0][0], stars[i0][1], 0.018))
            p1 = Vector((stars[i1][0], stars[i1][1], 0.018))
            mid = (p0 + p1) * 0.5
            ln = (p1 - p0).length
            ang = math.atan2(p1.y - p0.y, p1.x - p0.x)
            lm = (Matrix.Translation(mid) @ rot_z(ang) @
                  Matrix.Diagonal((ln, 1.0, 1.0, 1.0))) @ m.inverted()
            poly2 = [(-0.005, -0.004), (0.005, -0.004), (0.005, 0.004), (-0.005, 0.004)]
            prism(bm, poly2, -0.010, 0.010, mat=A_GOLD, smooth=False, matrix=lm)


# ================================== main ====================================


def main():
    scene = bpy.context.scene
    scene.unit_settings.system = 'METRIC'
    scene.unit_settings.scale_length = 1.0
    scene.unit_settings.length_unit = 'METERS'

    stone_b = make_material("Mat_BeaconStone", (0.62, 0.60, 0.55),
                            metallic=0.0, roughness=0.88)
    bronze_b = make_material("Mat_BeaconBronze", (0.36, 0.42, 0.33),
                             metallic=0.90, roughness=0.42)
    core_b = make_material("Mat_BeaconCore", (0.95, 0.62, 0.18),
                           metallic=0.0, roughness=0.25,
                           emission=(1.0, 0.62, 0.22), emission_strength=14.0)

    stone_a = make_material("Mat_AltarStone", (0.60, 0.58, 0.53),
                            metallic=0.0, roughness=0.90)
    bronze_a = make_material("Mat_AltarBronze", (0.34, 0.40, 0.31),
                             metallic=0.90, roughness=0.40)
    gold_a = make_material("Mat_AltarGold", (0.83, 0.66, 0.28),
                           metallic=1.0, roughness=0.26)

    beacon = build_object("SM_MistBeacon",
                          [stone_b, bronze_b, core_b],
                          build_mist_beacon)
    report(beacon)
    export_fbx(beacon, os.path.join(FBX_DIR, "SM_MistBeacon.fbx"))

    altar = build_object("SM_CelestialAltar",
                         [stone_a, bronze_a, gold_a],
                         build_celestial_altar)
    report(altar)
    export_fbx(altar, os.path.join(FBX_DIR, "SM_CelestialAltar.fbx"))

    print("[done] both Han landmark assets exported to", FBX_DIR)


if __name__ == "__main__":
    main()
