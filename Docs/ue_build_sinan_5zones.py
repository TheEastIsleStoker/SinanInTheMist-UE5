import os
import math
import unreal

ROOT_DIR   = r"C:\ProgramD\UEProject\classWork2\ArtAssets"
FBX_DIR    = os.path.join(ROOT_DIR, "FBX")
TEX_DIR    = os.path.join(ROOT_DIR, "Textures")
AUDIO_DIR  = os.path.join(ROOT_DIR, "Audio")

BASE_PKG   = "/Game/SinanMist"
MESH_DEST  = f"{BASE_PKG}/Meshes"
TEX_DEST   = f"{BASE_PKG}/Textures"
MAT_DEST   = f"{BASE_PKG}/Materials"
AUDIO_DEST = f"{BASE_PKG}/Audio"
VFX_DEST   = f"{BASE_PKG}/VFX"
MAP_PATH   = f"{BASE_PKG}/Maps/L_SinanMist"

CUBE_PATH     = "/Engine/BasicShapes/Cube.Cube"
CYLINDER_PATH = "/Engine/BasicShapes/Cylinder.Cylinder"


def ensure_dir(path: str):
    if not unreal.EditorAssetLibrary.does_directory_exist(path):
        unreal.EditorAssetLibrary.make_directory(path)


def import_all_assets():
    for d in (BASE_PKG, MESH_DEST, TEX_DEST, MAT_DEST, AUDIO_DEST, VFX_DEST, f"{BASE_PKG}/Maps"):
        ensure_dir(d)

    tasks = []
    # 1. FBX meshes (exported 1:1 cm from Blender)
    for fname in sorted(os.listdir(FBX_DIR)):
        if not fname.lower().endswith(".fbx"):
            continue
        t = unreal.AssetImportTask()
        t.filename = os.path.join(FBX_DIR, fname)
        t.destination_path = MESH_DEST
        t.destination_name = os.path.splitext(fname)[0]
        t.replace_existing = True
        t.automated = True
        t.save = True
        opts = unreal.FbxImportUI()
        opts.import_mesh = True
        opts.import_textures = False
        opts.import_materials = False
        opts.import_as_skeletal = False
        opts.static_mesh_import_data.combine_meshes = True
        opts.static_mesh_import_data.auto_generate_collision = True
        opts.static_mesh_import_data.convert_scene = True
        opts.static_mesh_import_data.import_uniform_scale = 1.0
        t.options = opts
        tasks.append(t)

    # 2. Textures
    for fname in sorted(os.listdir(TEX_DIR)):
        if not fname.lower().endswith(".png"):
            continue
        t = unreal.AssetImportTask()
        t.filename = os.path.join(TEX_DIR, fname)
        t.destination_path = TEX_DEST
        t.destination_name = os.path.splitext(fname)[0]
        t.replace_existing = True
        t.automated = True
        t.save = True
        tasks.append(t)

    # 3. Audio WAVs
    for fname in sorted(os.listdir(AUDIO_DIR)):
        if not fname.lower().endswith(".wav"):
            continue
        t = unreal.AssetImportTask()
        t.filename = os.path.join(AUDIO_DIR, fname)
        t.destination_path = AUDIO_DEST
        t.destination_name = os.path.splitext(fname)[0]
        t.replace_existing = True
        t.automated = True
        t.save = True
        tasks.append(t)

    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks(tasks)

    # Force-save meshes + ComplexAsSimple on walkable/detailed meshes
    complex_set = {"SM_RotBridge", "SM_MagnetSocket", "SM_CelestialAltar", "SM_BronzeGate"}
    for fname in sorted(os.listdir(FBX_DIR)):
        if not fname.lower().endswith(".fbx"):
            continue
        name = os.path.splitext(fname)[0]
        m = unreal.EditorAssetLibrary.load_asset(f"{MESH_DEST}/{name}")
        if m:
            if name in complex_set and m.get_editor_property("body_setup"):
                m.get_editor_property("body_setup").set_editor_property(
                    "collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
                )
            unreal.EditorAssetLibrary.save_loaded_asset(m, only_if_is_dirty=False)
            bb = m.get_bounding_box()
            ext = bb.max - bb.min
            print(f"SINAN_MESH {name}: {ext.x:.1f} x {ext.y:.1f} x {ext.z:.1f} cm | slots={len(m.get_editor_property('static_materials'))}")

    # Normal map settings
    for nname in ("T_ValleyFloor_N", "T_CliffRock_N"):
        tex = unreal.EditorAssetLibrary.load_asset(f"{TEX_DEST}/{nname}")
        if tex:
            tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
            tex.set_editor_property("srgb", False)
            unreal.EditorAssetLibrary.save_loaded_asset(tex, only_if_is_dirty=False)

    # Looping BGM
    bgm = unreal.EditorAssetLibrary.load_asset(f"{AUDIO_DEST}/BGM_MistValley")
    if bgm:
        bgm.set_editor_property("looping", True)
        unreal.EditorAssetLibrary.save_loaded_asset(bgm, only_if_is_dirty=False)

    print("SINAN_ASSETS_IMPORTED")


def recreate_mat(name: str):
    path = f"{MAT_DEST}/{name}"
    if unreal.EditorAssetLibrary.does_asset_exist(path):
        m = unreal.EditorAssetLibrary.load_asset(path)
        unreal.MaterialEditingLibrary.delete_all_material_expressions(m)
        return m
    return unreal.AssetToolsHelpers.get_asset_tools().create_asset(
        name, MAT_DEST, unreal.Material, unreal.MaterialFactoryNew()
    )


def make_pbr_mat(name, rgb, metallic=0.0, roughness=0.5, emissive=None):
    mel = unreal.MaterialEditingLibrary
    m = recreate_mat(name)
    c = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, -100)
    c.constant = unreal.LinearColor(rgb[0], rgb[1], rgb[2], 1.0)
    mel.connect_material_property(c, "", unreal.MaterialProperty.MP_BASE_COLOR)
    mt = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 40)
    mt.r = metallic
    mel.connect_material_property(mt, "", unreal.MaterialProperty.MP_METALLIC)
    rg = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -300, 140)
    rg.r = roughness
    mel.connect_material_property(rg, "", unreal.MaterialProperty.MP_ROUGHNESS)
    if emissive:
        em = mel.create_material_expression(m, unreal.MaterialExpressionConstant3Vector, -300, 260)
        em.constant = unreal.LinearColor(emissive[0], emissive[1], emissive[2], 1.0)
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    mel.recompile_material(m)
    unreal.EditorAssetLibrary.save_loaded_asset(m, only_if_is_dirty=False)
    return m


def build_materials():
    mel = unreal.MaterialEditingLibrary
    mats = {}
    # Patinated Han Bronze & Gold palette
    mats["bronze"]      = make_pbr_mat("M_Sinan_Bronze",     (0.16, 0.28, 0.24), metallic=0.72, roughness=0.40)
    mats["bronze_dark"] = make_pbr_mat("M_Sinan_BronzeDark", (0.11, 0.16, 0.16), metallic=0.78, roughness=0.32)
    mats["gold"]        = make_pbr_mat("M_Sinan_Gold",       (0.76, 0.58, 0.24), metallic=0.86, roughness=0.28)
    mats["gold_glow"]   = make_pbr_mat("M_Sinan_GoldGlow",   (0.88, 0.70, 0.30), metallic=0.75, roughness=0.26, emissive=(0.55, 0.38, 0.12))
    mats["beacon_core"] = make_pbr_mat("M_Sinan_BeaconCore", (0.96, 0.78, 0.38), metallic=0.1,  roughness=0.20, emissive=(1.35, 0.85, 0.26))
    mats["ore_dark"]    = make_pbr_mat("M_Sinan_OreDark",    (0.18, 0.08, 0.15), metallic=0.60, roughness=0.38, emissive=(0.65, 0.12, 0.24))

    # Translucent golden beacon pillar
    m_pil = recreate_mat("M_Sinan_LightPillar")
    m_pil.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    m_pil.set_editor_property("two_sided", True)
    pc = mel.create_material_expression(m_pil, unreal.MaterialExpressionConstant3Vector, -300, 0)
    pc.constant = unreal.LinearColor(1.15, 0.80, 0.26, 1.0)
    mel.connect_material_property(pc, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    po = mel.create_material_expression(m_pil, unreal.MaterialExpressionConstant, -300, 160)
    po.r = 0.18
    mel.connect_material_property(po, "", unreal.MaterialProperty.MP_OPACITY)
    mel.recompile_material(m_pil)
    unreal.EditorAssetLibrary.save_loaded_asset(m_pil, only_if_is_dirty=False)
    mats["pillar"] = m_pil

    # Han 24-Mountain Dial material (BaseColor + Emissive Mask)
    m_dial = recreate_mat("M_Sinan_Dial")
    td = mel.create_material_expression(m_dial, unreal.MaterialExpressionTextureSample, -420, -100)
    td.texture = unreal.EditorAssetLibrary.load_asset(f"{TEX_DEST}/T_SinanDial_D")
    mel.connect_material_property(td, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
    tm = mel.create_material_expression(m_dial, unreal.MaterialExpressionTextureSample, -420, 140)
    tm.texture = unreal.EditorAssetLibrary.load_asset(f"{TEX_DEST}/T_SinanDial_M")
    gc = mel.create_material_expression(m_dial, unreal.MaterialExpressionConstant3Vector, -420, 340)
    gc.constant = unreal.LinearColor(0.55, 0.40, 0.14, 1.0)
    me = mel.create_material_expression(m_dial, unreal.MaterialExpressionMultiply, -180, 200)
    mel.connect_material_expressions(tm, "R", me, "A")
    mel.connect_material_expressions(gc, "", me, "B")
    mel.connect_material_property(me, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    dr = mel.create_material_expression(m_dial, unreal.MaterialExpressionConstant, -180, 20)
    dr.r = 0.34
    mel.connect_material_property(dr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    dm = mel.create_material_expression(m_dial, unreal.MaterialExpressionConstant, -180, -60)
    dm.r = 0.72
    mel.connect_material_property(dm, "", unreal.MaterialProperty.MP_METALLIC)
    mel.recompile_material(m_dial)
    unreal.EditorAssetLibrary.save_loaded_asset(m_dial, only_if_is_dirty=False)
    mats["dial"] = m_dial

    # Lodestone dynamic PolarityColor material (driven by ASinanLodestone::RefreshVisuals!)
    m_lode = recreate_mat("M_Sinan_LodestoneCore")
    pcol = mel.create_material_expression(m_lode, unreal.MaterialExpressionVectorParameter, -420, 0)
    pcol.set_editor_property("parameter_name", "PolarityColor")
    pcol.set_editor_property("default_value", unreal.LinearColor(0.92, 0.32, 0.18, 1.0))
    mel.connect_material_property(pcol, "", unreal.MaterialProperty.MP_BASE_COLOR)
    pmul = mel.create_material_expression(m_lode, unreal.MaterialExpressionMultiply, -180, 140)
    pmul.set_editor_property("const_b", 0.85)
    mel.connect_material_expressions(pcol, "", pmul, "A")
    mel.connect_material_property(pmul, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lr = mel.create_material_expression(m_lode, unreal.MaterialExpressionConstant, -180, -80)
    lr.r = 0.22
    mel.connect_material_property(lr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    mel.recompile_material(m_lode)
    unreal.EditorAssetLibrary.save_loaded_asset(m_lode, only_if_is_dirty=False)
    mats["lodestone"] = m_lode

    # World-aligned Valley Floor & Cliff Rock
    def make_world_tiled(name, diff_name, norm_name, scale_div, rough_val, is_wall=False):
        m = recreate_mat(name)
        wp = mel.create_material_expression(m, unreal.MaterialExpressionWorldPosition, -860, 0)
        if not is_wall:
            mxy = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -640, 0)
            mxy.set_editor_property("r", True); mxy.set_editor_property("g", True); mxy.set_editor_property("b", False)
            mel.connect_material_expressions(wp, "", mxy, "")
            uv_src = mxy
        else:
            mx = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -680, -100)
            mx.set_editor_property("r", True); mx.set_editor_property("g", False); mx.set_editor_property("b", False)
            my = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -680, 0)
            my.set_editor_property("r", False); my.set_editor_property("g", True); my.set_editor_property("b", False)
            mz = mel.create_material_expression(m, unreal.MaterialExpressionComponentMask, -680, 100)
            mz.set_editor_property("r", False); mz.set_editor_property("g", False); mz.set_editor_property("b", True)
            mel.connect_material_expressions(wp, "", mx, "")
            mel.connect_material_expressions(wp, "", my, "")
            mel.connect_material_expressions(wp, "", mz, "")
            add_xy = mel.create_material_expression(m, unreal.MaterialExpressionAdd, -520, -40)
            mel.connect_material_expressions(mx, "", add_xy, "A")
            mel.connect_material_expressions(my, "", add_xy, "B")
            app = mel.create_material_expression(m, unreal.MaterialExpressionAppendVector, -380, 20)
            mel.connect_material_expressions(add_xy, "", app, "A")
            mel.connect_material_expressions(mz, "", app, "B")
            uv_src = app
        dv = mel.create_material_expression(m, unreal.MaterialExpressionDivide, -240, 20)
        dv.set_editor_property("const_b", scale_div)
        mel.connect_material_expressions(uv_src, "", dv, "A")
        td = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -40, -100)
        td.texture = unreal.EditorAssetLibrary.load_asset(f"{TEX_DEST}/{diff_name}")
        mel.connect_material_expressions(dv, "", td, "UVs")
        mel.connect_material_property(td, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        tn = mel.create_material_expression(m, unreal.MaterialExpressionTextureSample, -40, 120)
        tn.texture = unreal.EditorAssetLibrary.load_asset(f"{TEX_DEST}/{norm_name}")
        tn.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        mel.connect_material_expressions(dv, "", tn, "UVs")
        mel.connect_material_property(tn, "RGB", unreal.MaterialProperty.MP_NORMAL)
        rg = mel.create_material_expression(m, unreal.MaterialExpressionConstant, -40, 320)
        rg.r = rough_val
        mel.connect_material_property(rg, "", unreal.MaterialProperty.MP_ROUGHNESS)
        mel.recompile_material(m)
        unreal.EditorAssetLibrary.save_loaded_asset(m, only_if_is_dirty=False)
        return m

    mats["floor"] = make_world_tiled("M_Sinan_ValleyFloor", "T_ValleyFloor_D", "T_ValleyFloor_N", 260.0, 0.72, False)
    mats["cliff"] = make_world_tiled("M_Sinan_CliffRock",   "T_CliffRock_D",   "T_CliffRock_N",   320.0, 0.86, True)

    # 5 Zone Stone Steles
    mats["steles"] = {}
    for k in ("Z1", "Z2", "Z3", "Z4", "Z5"):
        ms = recreate_mat(f"M_Sinan_Stele_{k}")
        ts = mel.create_material_expression(ms, unreal.MaterialExpressionTextureSample, -380, 0)
        ts.texture = unreal.EditorAssetLibrary.load_asset(f"{TEX_DEST}/T_SinanStele_{k}_D")
        mel.connect_material_property(ts, "RGB", unreal.MaterialProperty.MP_BASE_COLOR)
        em = mel.create_material_expression(ms, unreal.MaterialExpressionMultiply, -120, 140)
        em.set_editor_property("const_b", 0.28)
        mel.connect_material_expressions(ts, "RGB", em, "A")
        mel.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        mel.recompile_material(ms)
        unreal.EditorAssetLibrary.save_loaded_asset(ms, only_if_is_dirty=False)
        mats["steles"][k] = ms

    print("SINAN_MATERIALS_BUILT")
    return mats


def build_level(mats):
    les = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    if unreal.EditorAssetLibrary.does_asset_exist(MAP_PATH):
        les.load_level(MAP_PATH)
    else:
        les.new_level(MAP_PATH)

    eas = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    keep = {"WorldSettings", "Brush", "DefaultPhysicsVolume", "GameplayDebuggerCategoryReplicator"}
    for a in list(eas.get_all_level_actors()):
        if a and a.get_class().get_name() not in keep:
            eas.destroy_actor(a)

    world = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
    gm_cls = unreal.load_class(None, "/Script/classWork2.SinanGameMode")
    if gm_cls:
        world.get_world_settings().set_editor_property("default_game_mode", gm_cls)

    pol_enum = getattr(unreal, "SinanPolarity", None) or getattr(unreal, "ESinanPolarity")

    def lm(n): return unreal.EditorAssetLibrary.load_asset(f"{MESH_DEST}/{n}")
    sm_lode   = lm("SM_Lodestone")
    sm_sock   = lm("SM_MagnetSocket")
    sm_bridge = lm("SM_RotBridge")
    sm_gate   = lm("SM_BronzeGate")
    sm_beacon = lm("SM_MistBeacon")
    sm_altar  = lm("SM_CelestialAltar")
    sm_spoon  = lm("SM_SinanSpoon")
    sm_cube   = unreal.load_asset(CUBE_PATH)

    sfx_pulse  = unreal.EditorAssetLibrary.load_asset(f"{AUDIO_DEST}/SFX_MagneticPulse")
    sfx_flip   = unreal.EditorAssetLibrary.load_asset(f"{AUDIO_DEST}/SFX_PolarityFlip")
    sfx_place  = unreal.EditorAssetLibrary.load_asset(f"{AUDIO_DEST}/SFX_SocketPlace")
    sfx_rot    = unreal.EditorAssetLibrary.load_asset(f"{AUDIO_DEST}/SFX_BridgeRotate")
    sfx_bell   = unreal.EditorAssetLibrary.load_asset(f"{AUDIO_DEST}/SFX_BeaconBell")
    bgm_mist   = unreal.EditorAssetLibrary.load_asset(f"{AUDIO_DEST}/BGM_MistValley")
    ns_pulse   = unreal.EditorAssetLibrary.load_asset(f"{VFX_DEST}/NS_PulseBurst")
    ns_beacon  = unreal.EditorAssetLibrary.load_asset(f"{VFX_DEST}/NS_BeaconBurst")
    dust_ps    = unreal.EditorAssetLibrary.load_asset("/Game/StarterContent/Particles/P_Ambient_Dust")

    def box(label, loc, scale, mat, yaw=0.0, collision=True):
        a = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(*loc), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
        a.set_actor_label(label)
        a.static_mesh_component.set_static_mesh(sm_cube)
        a.set_actor_scale3d(unreal.Vector(*scale))
        if mat:
            a.static_mesh_component.set_material(0, mat)
        if not collision:
            a.static_mesh_component.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        return a

    def spawn_cpp(cls_name, label, loc, yaw=0.0):
        cls = unreal.load_class(None, f"/Script/classWork2.{cls_name}")
        a = eas.spawn_actor_from_class(cls, unreal.Vector(*loc), unreal.Rotator(roll=0, pitch=0, yaw=yaw))
        a.set_actor_label(label)
        return a

    def add_stele(key, loc, yaw):
        box(f"SteleBase_{key}", (loc[0], loc[1], loc[2] - 85), (0.35, 2.7, 0.55), mats["cliff"], yaw)
        box(f"Stele_{key}", loc, (0.14, 2.5, 1.25), mats["steles"][key], yaw, collision=False)
        pt = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(loc[0], loc[1], loc[2] + 55), unreal.Rotator(0, 0, 0))
        pt.set_actor_label(f"SteleLight_{key}")
        pt.point_light_component.set_use_inverse_squared_falloff(False)
        pt.point_light_component.set_light_falloff_exponent(2.5)
        pt.point_light_component.set_intensity(3.2)
        pt.point_light_component.set_attenuation_radius(480.0)
        pt.point_light_component.set_volumetric_scattering_intensity(0.15)
        pt.point_light_component.set_cast_shadows(False)
        pt.point_light_component.set_light_color(unreal.LinearColor(0.92, 0.88, 0.78, 1.0))

    def add_lamp(name, x, y, z, intensity=6.0, radius=1150.0):
        la = eas.spawn_actor_from_class(unreal.StaticMeshActor, unreal.Vector(x, y, z), unreal.Rotator(0, 0, 0))
        la.set_actor_label(f"MistLamp_{name}")
        la.static_mesh_component.set_static_mesh(sm_beacon)
        la.set_actor_scale3d(unreal.Vector(0.72, 0.72, 0.72))
        la.static_mesh_component.set_material(0, mats["cliff"])
        la.static_mesh_component.set_material(1, mats["bronze"])
        la.static_mesh_component.set_material(2, mats["gold_glow"])
        pt = eas.spawn_actor_from_class(unreal.PointLight, unreal.Vector(x, y, z + 215), unreal.Rotator(0, 0, 0))
        pt.set_actor_label(f"MistLampLight_{name}")
        pt.point_light_component.set_use_inverse_squared_falloff(False)
        pt.point_light_component.set_light_falloff_exponent(2.2)
        pt.point_light_component.set_intensity(intensity)
        pt.point_light_component.set_attenuation_radius(radius)
        pt.point_light_component.set_volumetric_scattering_intensity(0.30)
        pt.point_light_component.set_cast_shadows(False)
        pt.point_light_component.set_light_color(unreal.LinearColor(0.98, 0.80, 0.50, 1.0))

    def make_lodestone(label, loc, pol, zone_idx):
        box(f"{label}_Pedestal", (loc[0], loc[1], loc[2] - 42), (0.75, 0.75, 0.45), mats["bronze_dark"])
        s = spawn_cpp("SinanLodestone", label, loc)
        s.set_editor_property("polarity", pol)
        s.set_editor_property("zone_index", zone_idx)
        if sfx_place: s.set_editor_property("pickup_sound", sfx_place)
        if sfx_flip:  s.set_editor_property("flip_sound", sfx_flip)
        s.stone_mesh.set_static_mesh(sm_lode)
        s.stone_mesh.set_relative_scale3d(unreal.Vector(1, 1, 1))
        s.stone_mesh.set_material(0, mats["lodestone"])
        s.stone_mesh.set_material(1, mats["bronze"])
        return s

    def make_socket(label, loc, yaw, display_name, req_pol):
        sk = spawn_cpp("SinanMagnetSocket", label, loc, yaw)
        sk.set_editor_property("socket_name", unreal.Text(display_name))
        sk.set_editor_property("required_polarity", req_pol)
        if ns_pulse:  sk.set_editor_property("place_vfx", ns_pulse)
        if sfx_place: sk.set_editor_property("place_sound", sfx_place)
        if sfx_flip:  sk.set_editor_property("remove_sound", sfx_flip)
        sk.socket_mesh.set_static_mesh(sm_sock)
        sk.socket_mesh.set_relative_scale3d(unreal.Vector(1, 1, 1))
        sk.socket_mesh.set_material(0, mats["bronze"])
        sk.socket_mesh.set_material(1, mats["gold"])
        sk.socket_mesh.set_material(2, mats["gold"])
        sk.stone_snap_point.set_relative_location(unreal.Vector(0, 0, 62), False, False)
        return sk

    def make_rot_bridge(label, loc, socket_actor, neutral_yaw, yang_yaw, yin_yaw):
        br = spawn_cpp("SinanRotBridge", label, loc)
        br.set_editor_property("control_socket", socket_actor)
        br.set_editor_property("neutral_yaw", neutral_yaw)
        br.set_editor_property("yang_yaw", yang_yaw)
        br.set_editor_property("yin_yaw", yin_yaw)
        if sfx_rot: br.set_editor_property("rotate_sound", sfx_rot)
        br.bridge_mesh.set_static_mesh(sm_bridge)
        br.bridge_mesh.set_relative_location(unreal.Vector(0, 0, 0), False, False)
        br.bridge_mesh.set_relative_scale3d(unreal.Vector(1.06, 1.0, 1.0))
        br.bridge_mesh.set_material(0, mats["floor"])
        br.bridge_mesh.set_material(1, mats["bronze"])
        br.bridge_mesh.set_material(2, mats["gold"])
        return br

    def make_gate(label, loc, req_sockets, req_beacon=None):
        gt = spawn_cpp("SinanMagnetGate", label, loc)
        gt.set_editor_property("required_sockets", req_sockets)
        if req_beacon: gt.set_editor_property("required_beacon", req_beacon)
        if sfx_rot: gt.set_editor_property("open_sound", sfx_rot)
        gt.left_door_mesh.set_static_mesh(sm_gate)
        gt.left_door_mesh.set_relative_scale3d(unreal.Vector(1, 1, 1))
        gt.left_door_mesh.set_relative_location(unreal.Vector(0, -83, 190), False, False)
        gt.left_door_mesh.set_material(0, mats["bronze"])
        gt.left_door_mesh.set_material(1, mats["gold"])
        gt.right_door_mesh.set_static_mesh(sm_gate)
        gt.right_door_mesh.set_relative_scale3d(unreal.Vector(1, 1, 1))
        gt.right_door_mesh.set_relative_location(unreal.Vector(0, 83, 190), False, False)
        gt.right_door_mesh.set_material(0, mats["bronze"])
        gt.right_door_mesh.set_material(1, mats["gold"])
        gt.frame_mesh.set_material(0, mats["bronze_dark"])
        gt.frame_mesh.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
        return gt

    def make_beacon(label, loc, zone_idx):
        bc = spawn_cpp("SinanMistBeacon", label, loc)
        bc.set_editor_property("zone_index", zone_idx)
        bc.set_editor_property("pillar_material", mats["pillar"])
        if ns_beacon: bc.set_editor_property("ignite_vfx", ns_beacon)
        if sfx_bell:
            bc.set_editor_property("ignite_sound", sfx_bell)
            bc.set_editor_property("ping_sound", sfx_pulse or sfx_bell)
        bc.beacon_mesh.set_static_mesh(sm_beacon)
        bc.beacon_mesh.set_relative_location(unreal.Vector(0, 0, 0), False, False)
        bc.beacon_mesh.set_relative_scale3d(unreal.Vector(1, 1, 1))
        bc.beacon_mesh.set_material(0, mats["cliff"])
        bc.beacon_mesh.set_material(1, mats["bronze"])
        bc.beacon_mesh.set_material(2, mats["beacon_core"])
        return bc

    def make_zone(label, loc, extent, zone_idx, respawn=None, kill=False):
        zv = spawn_cpp("SinanZoneVolume", label, loc)
        zv.set_editor_property("zone_index", zone_idx)
        zv.set_editor_property("is_kill_zone", kill)
        zv.volume_box.set_box_extent(unreal.Vector(*extent))
        if respawn:
            zv.respawn_point.set_world_location(unreal.Vector(*respawn), False, False)
        return zv

    # =========================================================================
    # BALANCED TWILIGHT MISTY VALLEY ATMOSPHERE (Soft Moonlight + Even Fill)
    # =========================================================================
    moon = eas.spawn_actor_from_class(unreal.DirectionalLight, unreal.Vector(0, 0, 1800), unreal.Rotator(roll=0, pitch=-42, yaw=-30))
    moon.set_actor_label("Moon_DirectionalLight")
    moon.light_component.set_intensity(1.55)
    moon.light_component.set_light_color(unreal.LinearColor(0.78, 0.86, 0.98, 1.0))

    sky = eas.spawn_actor_from_class(unreal.SkyLight, unreal.Vector(0, 0, 1400), unreal.Rotator(0, 0, 0))
    sky.set_actor_label("Mist_SkyLight")
    sky.light_component.set_editor_property("real_time_capture", True)
    sky.light_component.set_intensity(1.65)
    sky.light_component.set_light_color(unreal.LinearColor(0.72, 0.82, 0.92, 1.0))

    eas.spawn_actor_from_class(unreal.SkyAtmosphere, unreal.Vector(0, 0, 0), unreal.Rotator(0, 0, 0)).set_actor_label("SkyAtmosphere")

    fog = eas.spawn_actor_from_class(unreal.ExponentialHeightFog, unreal.Vector(0, 0, 260), unreal.Rotator(0, 0, 0))
    fog.set_actor_label("Sinan_VolumetricMist")
    fog.component.set_fog_density(0.026)
    fog.component.set_fog_height_falloff(0.16)
    fog.component.set_volumetric_fog(True)
    fog.component.set_volumetric_fog_scattering_distribution(0.22)
    fog.component.set_fog_inscattering_color(unreal.LinearColor(0.18, 0.27, 0.34, 1.0))

    pp = eas.spawn_actor_from_class(unreal.PostProcessVolume, unreal.Vector(6000, 0, 200), unreal.Rotator(0, 0, 0))
    pp.set_actor_label("PP_SinanMistAtmosphere")
    pp.set_editor_property("unbound", True)
    pps = pp.get_editor_property("settings")
    pps.set_editor_property("override_bloom_intensity", True); pps.set_editor_property("bloom_intensity", 0.32)
    pps.set_editor_property("override_vignette_intensity", True); pps.set_editor_property("vignette_intensity", 0.22)
    pps.set_editor_property("override_auto_exposure_min_brightness", True); pps.set_editor_property("auto_exposure_min_brightness", 0.0)
    pps.set_editor_property("override_auto_exposure_max_brightness", True); pps.set_editor_property("auto_exposure_max_brightness", 0.0)
    pps.set_editor_property("override_auto_exposure_bias", True); pps.set_editor_property("auto_exposure_bias", 0.15)
    pp.set_editor_property("settings", pps)

    if bgm_mist:
        ba = eas.spawn_actor_from_class(unreal.AmbientSound, unreal.Vector(5000, 0, 300), unreal.Rotator(0, 0, 0))
        ba.set_actor_label("Sinan_MistBGM")
        ba.audio_component.set_sound(bgm_mist)
        ba.audio_component.set_volume_multiplier(0.36)
        ba.audio_component.set_editor_property("auto_activate", True)
        ba.audio_component.set_ui_sound(True)

    if dust_ps:
        for idx, loc in enumerate([(1100, 0, 180), (3320, 0, 180), (5900, 0, 180), (8300, 0, 180), (11650, 0, 220)], start=1):
            em = eas.spawn_actor_from_class(unreal.Emitter, unreal.Vector(*loc), unreal.Rotator(0, 0, 0))
            em.set_actor_label(f"MistDust_{idx}")
            em.particle_system_component.set_template(dust_ps)
            em.set_actor_scale3d(unreal.Vector(3.2, 3.2, 2.0))

    # =========================================================================
    # ZONE 1: 迷雾辨向 (X: 0 .. 2200, Y: -900 .. 900)
    # =========================================================================
    box("Z1_Floor", (1100, 0, -10), (22.0, 18.0, 0.2), mats["floor"])
    box("Z1_Cliff_Back", (-20, 0, 280), (0.6, 18.6, 5.8), mats["cliff"])
    box("Z1_Cliff_L", (1100, -910, 280), (22.6, 0.6, 5.8), mats["cliff"])
    box("Z1_Cliff_R", (1100,  910, 280), (22.6, 0.6, 5.8), mats["cliff"])
    # Misty monolith obstacles forcing player to trust Sinan & Q pulse
    for i, (mx, my, mz, sx, sy, sz) in enumerate([
        (680, -120, 180, 1.8, 3.2, 3.6),
        (920,  340, 200, 2.2, 2.4, 4.0),
        (1180, -420, 210, 2.4, 2.6, 4.2),
        (1260, 120, 170, 1.8, 2.8, 3.4),
        (1650, -280, 200, 2.2, 2.2, 4.0),
    ], start=1):
        box(f"Z1_Monolith_{i}", (mx, my, mz), (sx, sy, sz), mats["cliff"])

    # Gate wall Z1 -> Z2 (doorway Y = -165..+165 at X = 2200)
    box("Z1_GateWall_L", (2200, -540, 280), (0.6, 7.5, 5.8), mats["cliff"])
    box("Z1_GateWall_R", (2200,  540, 280), (0.6, 7.5, 5.8), mats["cliff"])
    box("Z1_GateWall_T", (2200,    0, 480), (0.6, 3.6, 2.0), mats["cliff"])

    ps = eas.spawn_actor_from_class(unreal.PlayerStart, unreal.Vector(180, 0, 105), unreal.Rotator(0, 0, 0))
    ps.set_actor_label("Sinan_PlayerStart")
    make_zone("Z1_Zone", (300, 0, 150), (280, 820, 200), 1, (180, 0, 105), False)
    add_stele("Z1", (430, -420, 150), 90)
    add_lamp("Z1_Start", 320, 460, 0)
    add_lamp("Z1_Mid", 1040, -180, 0)
    add_lamp("Z1_Gate", 1980, -340, 0)

    z1_beacon = make_beacon("Z1_Beacon", (1620, 420, 0), 1)
    make_gate("Z1_Gate", (2200, 0, 0), [], z1_beacon)

    # =========================================================================
    # ZONE 2: 磁石旋桥 (X: 2200 .. 4600, Y: -950 .. 950)
    # =========================================================================
    box("Z2_Floor_West", (2615, 0, -10), (8.3, 19.0, 0.2), mats["floor"])
    box("Z2_Floor_East", (4115, 0, -10), (9.7, 19.0, 0.2), mats["floor"])
    box("Z2_Cliff_L", (3400, -960, 280), (24.6, 0.6, 5.8), mats["cliff"])
    box("Z2_Cliff_R", (3400,  960, 280), (24.6, 0.6, 5.8), mats["cliff"])
    box("Z2_GateWall_L", (4600, -565, 280), (0.6, 8.0, 5.8), mats["cliff"])
    box("Z2_GateWall_R", (4600,  565, 280), (0.6, 8.0, 5.8), mats["cliff"])
    box("Z2_GateWall_T", (4600,    0, 480), (0.6, 3.6, 2.0), mats["cliff"])

    make_zone("Z2_Zone", (2450, 0, 150), (240, 860, 200), 2, (2420, 0, 105), False)
    make_zone("Z2_KillZone", (3330, 0, -240), (310, 920, 80), 2, None, True)
    add_stele("Z2", (2540, 620, 150), -90)
    add_lamp("Z2_W", 2880, -480, 0)
    add_lamp("Z2_W2", 2860, 520, 0)
    add_lamp("Z2_E", 3840, 480, 0)
    add_lamp("Z2_Gate", 4380, -360, 0)

    # Lodestone starts SouthYin; player flips to NorthYang (R) -> swings bridge from 90° to 0°!
    make_lodestone("Z2_Lodestone", (2580, -320, 64), pol_enum.SOUTH_YIN, 2)
    z2_sock = make_socket("Z2_BridgeSocket", (2860, 220, 46), 180, "旋桥磁座", pol_enum.NORTH_YANG)
    make_rot_bridge("Z2_RotBridge", (3330, 0, -2), z2_sock, 90.0, 0.0, 90.0)

    z2_beacon = make_beacon("Z2_Beacon", (4160, -260, 0), 2)
    make_gate("Z2_Gate", (4600, 0, 0), [], z2_beacon)

    # =========================================================================
    # ZONE 3: 磁矿扰针 (X: 4600 .. 7200, Y: -1000 .. 1000)
    # =========================================================================
    box("Z3_Floor", (5900, 0, -10), (26.0, 20.0, 0.2), mats["floor"])
    box("Z3_Cliff_L", (5900, -1010, 280), (26.6, 0.6, 5.8), mats["cliff"])
    box("Z3_Cliff_R", (5900,  1010, 280), (26.6, 0.6, 5.8), mats["cliff"])
    box("Z3_GateWall_L", (7200, -590, 280), (0.6, 8.5, 5.8), mats["cliff"])
    box("Z3_GateWall_R", (7200,  590, 280), (0.6, 8.5, 5.8), mats["cliff"])
    box("Z3_GateWall_T", (7200,    0, 480), (0.6, 3.6, 2.0), mats["cliff"])

    make_zone("Z3_Zone", (4850, 0, 150), (240, 900, 200), 3, (4820, 0, 105), False)
    add_stele("Z3", (4960, -680, 150), 90)
    add_lamp("Z3_1", 5200, 620, 0)
    add_lamp("Z3_Mid", 5850, 460, 0)
    add_lamp("Z3_2", 6500, -620, 0)
    add_lamp("Z3_Gate", 6980, 380, 0)

    # Strong Interference Ore + Neutralization Socket (requires SouthYin)
    make_lodestone("Z3_Lodestone", (5120, 380, 64), pol_enum.NORTH_YANG, 3)
    z3_neut_sock = make_socket("Z3_NeutralizeSocket", (5680, -240, 46), 90, "反相屏蔽座", pol_enum.SOUTH_YIN)
    z3_ore = spawn_cpp("SinanInterferenceOre", "Z3_InterferenceOre", (5950, -440, 72))
    z3_ore.set_editor_property("neutralize_socket", z3_neut_sock)
    z3_ore.set_editor_property("interference_radius", 1600.0)
    z3_ore.ore_mesh.set_static_mesh(sm_lode)
    z3_ore.ore_mesh.set_relative_location(unreal.Vector(0, 0, 0), False, False)
    z3_ore.ore_mesh.set_relative_scale3d(unreal.Vector(3.4, 3.4, 3.8))
    z3_ore.ore_mesh.set_material(0, mats["ore_dark"])
    z3_ore.ore_mesh.set_material(1, mats["bronze_dark"])

    z3_beacon = make_beacon("Z3_Beacon", (6640, 280, 0), 3)
    make_gate("Z3_Gate", (7200, 0, 0), [z3_neut_sock], z3_beacon)

    # =========================================================================
    # ZONE 4: 双极连环 (X: 7200 .. 10100, Y: -1150 .. 1150)
    # Dual-Direction Turntable Bridge (Yin -> North Island for Stone2, Yang -> East Gate!)
    # =========================================================================
    # West Entry Platform (X: 7200..8010, Y: -420..+900)
    box("Z4_Floor_West", (7605, 240, -10), (8.1, 13.2, 0.2), mats["floor"])
    # South Control Peninsula (X: 8000..8620, Y: +290..+900) connected seamlessly to West Entry!
    box("Z4_Floor_SouthPeninsula", (8310, 595, -10), (6.2, 6.1, 0.2), mats["floor"])
    # North Treasure Island (X: 7960..8640, Y: -960..-290) reached when Bridge is Yaw=90° (Yin)!
    box("Z4_Floor_NorthIsland", (8300, -625, -10), (6.8, 6.7, 0.2), mats["floor"])
    # East Gate Platform (X: 8590..10100, Y: -950..+950) reached when Bridge is Yaw=0° (Yang)!
    box("Z4_Floor_East", (9345, 0, -10), (15.1, 19.0, 0.2), mats["floor"])

    box("Z4_Cliff_L", (8650, -1060, 280), (29.6, 0.6, 5.8), mats["cliff"])
    box("Z4_Cliff_R", (8650,  1060, 280), (29.6, 0.6, 5.8), mats["cliff"])
    box("Z4_GateWall_L", (10100, -615, 280), (0.6, 9.0, 5.8), mats["cliff"])
    box("Z4_GateWall_R", (10100,  615, 280), (0.6, 9.0, 5.8), mats["cliff"])
    box("Z4_GateWall_T", (10100,    0, 480), (0.6, 3.6, 2.0), mats["cliff"])

    make_zone("Z4_Zone", (7450, 120, 150), (240, 720, 200), 4, (7420, 120, 105), False)
    make_zone("Z4_KillZone", (8300, 0, -240), (310, 960, 80), 4, None, True)
    add_stele("Z4", (7520, 820, 150), -90)
    add_lamp("Z4_W", 7620, -280, 0)
    add_lamp("Z4_S", 8300, 780, 0)
    add_lamp("Z4_N", 8300, -820, 0)
    add_lamp("Z4_E1", 9680, -480, 0)
    add_lamp("Z4_E2", 9680,  480, 0)

    # Stone 1 on South Peninsula controls Dual-Direction Bridge!
    make_lodestone("Z4_Stone_Control", (7780, 540, 64), pol_enum.NORTH_YANG, 4)
    z4_br_sock = make_socket("Z4_BridgeSocket", (8300, 470, 46), -90, "阴阳旋桥座", pol_enum.NEUTRAL)
    # Neutral = 45° diagonal, Yang = 0° (West-East), Yin = 90° (South-North to Treasure Island!)
    make_rot_bridge("Z4_RotBridge", (8300, 0, -2), z4_br_sock, 45.0, 0.0, 90.0)

    # Stone 2 on North Treasure Island!
    make_lodestone("Z4_Stone_Treasure", (8300, -660, 64), pol_enum.SOUTH_YIN, 4)
    # Stone 3 on East Platform so player pairs Stone 2 + Stone 3 into Twin-Polarity Gate!
    make_lodestone("Z4_Stone_East", (9120, -420, 64), pol_enum.NORTH_YANG, 4)
    z4_gs_yang = make_socket("Z4_GateSocket_Yang", (9760, -240, 46), 180, "左阳磁门座", pol_enum.NORTH_YANG)
    z4_gs_yin  = make_socket("Z4_GateSocket_Yin",  (9760,  240, 46), 180, "右阴磁门座", pol_enum.SOUTH_YIN)
    z4_beacon  = make_beacon("Z4_Beacon", (9350, 460, 0), 4)
    make_gate("Z4_Gate", (10100, 0, 0), [z4_gs_yang, z4_gs_yin], z4_beacon)

    # =========================================================================
    # ZONE 5: 天枢定极 (X: 10100 .. 13100, Y: -1200 .. 1200)
    # Grand Han Celestial Sinan Observatory + 4 Cardinal Polarity Sockets!
    # =========================================================================
    box("Z5_Floor", (11600, 0, -10), (30.0, 24.0, 0.2), mats["floor"])
    box("Z5_Cliff_L", (11600, -1210, 320), (30.6, 0.6, 6.6), mats["cliff"])
    box("Z5_Cliff_R", (11600,  1210, 320), (30.6, 0.6, 6.6), mats["cliff"])
    box("Z5_Cliff_Back", (13110, 0, 320), (0.6, 24.6, 6.6), mats["cliff"])

    make_zone("Z5_Zone", (10400, 0, 150), (260, 1080, 200), 5, (10360, 0, 105), False)
    add_stele("Z5", (10560, -820, 150), 90)
    for idx, (lx, ly) in enumerate([(10850, -780), (10850, 780), (12450, -780), (12450, 780)], start=1):
        add_lamp(f"Z5_{idx}", lx, ly, 0)

    # 4 Cardinal Sockets around the Central Celestial Altar at (11650, 0, 0)
    s_east  = make_socket("Z5_Socket_East",  (12150,    0, 46), 180, "东青龙磁座", pol_enum.NORTH_YANG)
    s_west  = make_socket("Z5_Socket_West",  (11150,    0, 46),   0, "西白虎磁座", pol_enum.SOUTH_YIN)
    s_south = make_socket("Z5_Socket_South", (11650,  500, 46), -90, "南朱雀磁座", pol_enum.NORTH_YANG)
    s_north = make_socket("Z5_Socket_North", (11650, -500, 46),  90, "北玄武磁座", pol_enum.SOUTH_YIN)

    # 4 Lodestones placed symmetrically at the 4 diagonal corners (mixed initial polarities!)
    make_lodestone("Z5_Stone_1", (11050, -580, 64), pol_enum.SOUTH_YIN, 5)
    make_lodestone("Z5_Stone_2", (11050,  580, 64), pol_enum.NORTH_YANG, 5)
    make_lodestone("Z5_Stone_3", (12250, -580, 64), pol_enum.NORTH_YANG, 5)
    make_lodestone("Z5_Stone_4", (12250,  580, 64), pol_enum.SOUTH_YIN, 5)

    # Grand Celestial Sinan Altar centerpiece!
    altar = spawn_cpp("SinanFinalAltar", "Z5_FinalAltar", (11650, 0, 0))
    altar.set_editor_property("cardinal_sockets", [s_east, s_west, s_south, s_north])
    if ns_beacon: altar.set_editor_property("victory_vfx", ns_beacon)
    if sfx_bell:  altar.set_editor_property("victory_sound", sfx_bell)
    altar.altar_base_mesh.set_static_mesh(sm_altar)
    altar.altar_base_mesh.set_relative_location(unreal.Vector(0, 0, 0), False, False)
    altar.altar_base_mesh.set_relative_scale3d(unreal.Vector(1, 1, 1))
    altar.altar_base_mesh.set_material(0, mats["cliff"])
    altar.altar_base_mesh.set_material(1, mats["bronze"])
    altar.altar_base_mesh.set_material(2, mats["gold"])

    altar.giant_spoon_mesh.set_static_mesh(sm_spoon)
    altar.giant_spoon_mesh.set_relative_location(unreal.Vector(0, 0, 102), False, False)
    altar.giant_spoon_mesh.set_relative_scale3d(unreal.Vector(9.5, 9.5, 9.5))
    altar.giant_spoon_mesh.set_material(0, mats["bronze_dark"])
    altar.giant_spoon_mesh.set_material(1, mats["gold_glow"])

    les.save_current_level()
    print("SINAN_5ZONE_MIST_VALLEY_BUILT_AND_SAVED")


def main():
    import_all_assets()
    mats = build_materials()
    build_level(mats)


if __name__ == "__main__":
    main()
