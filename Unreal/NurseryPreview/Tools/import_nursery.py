"""Run inside Unreal Editor Python. Imports Subnautica-2 grade PBR textures, Nanite reef meshes, creatures, and shaders."""

from pathlib import Path

import unreal


ROOT = Path(__file__).resolve().parents[3]
FISH = ROOT / "ArtSource/ImportedSources/Creatures/amphiprion_ocellaris"
CORAL_HIND = ROOT / "ArtSource/ImportedSources/Creatures/cephalopholis_miniata"
CORAL_HIND_SKEL = ROOT / "ArtSource/Creatures/cephalopholis_miniata/export/cephalopholis_miniata_skeletal.fbx"
REEF = ROOT / "ArtSource/ImportedSources/ReefKit"
UI_DIR = Path(__file__).resolve().parent / "UI"
TEX_DIR = Path(__file__).resolve().parent / "Textures"
MESH_DIR = Path(__file__).resolve().parent / "Meshes"
MATERIALS = "/Game/Imported/Materials"
REEF_TEX = "/Game/Imported/Reef/Textures"
ASSETS = unreal.EditorAssetLibrary
EDITOR = unreal.MaterialEditingLibrary
TOOLS = unreal.AssetToolsHelpers.get_asset_tools()


def source_file(path):
    if not path.is_file():
        raise FileNotFoundError(path)
    with path.open("rb") as stream:
        if stream.read(42).startswith(b"version https://git-lfs.github.com/spec"):
            raise RuntimeError(f"{path.name} is an LFS pointer. Run git lfs pull.")
    return str(path)


def import_asset(path, destination, options=None, replace=False):
    package = f"{destination}/{path.stem}"
    if not replace and ASSETS.does_asset_exist(package):
        return ASSETS.load_asset(package)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", source_file(path))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("automated", True)
    task.set_editor_property("replace_existing", True)
    task.set_editor_property("save", True)
    if options:
        task.set_editor_property("options", options)
        task.set_editor_property("factory", unreal.FbxFactory())
    TOOLS.import_asset_tasks([task])
    asset = ASSETS.load_asset(package)
    if not asset:
        raise RuntimeError(f"Import did not create {package}")
    return asset


def import_ui_texture(filename):
    path = UI_DIR / filename
    tex = import_asset(path, "/Game/Imported/UI", replace=True)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_EDITOR_ICON)
    tex.set_editor_property("lod_group", unreal.TextureGroup.TEXTUREGROUP_UI)
    tex.set_editor_property("srgb", True)
    tex.set_editor_property("never_stream", True)
    ASSETS.save_loaded_asset(tex)
    return tex


def import_albedo_texture(path, destination, replace=True):
    tex = import_asset(path, destination, replace=replace)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_DEFAULT)
    tex.set_editor_property("srgb", True)
    ASSETS.save_loaded_asset(tex)
    return tex


def import_linear_texture(path, destination, replace=True):
    tex = import_asset(path, destination, replace=replace)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_MASKS)
    tex.set_editor_property("srgb", False)
    ASSETS.save_loaded_asset(tex)
    return tex


def import_normal_texture(path, destination, flip_green=False, replace=False):
    tex = import_asset(path, destination, replace=replace)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("flip_green_channel", flip_green)
    ASSETS.save_loaded_asset(tex)
    return tex


def import_static(path, destination, nanite, replace=False, complex_concave=False):
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    settings = options.get_editor_property("static_mesh_import_data")
    settings.set_editor_property("combine_meshes", True)
    settings.set_editor_property("auto_generate_collision", not complex_concave)
    settings.set_editor_property("build_nanite", False if complex_concave else nanite)
    mesh = import_asset(path, destination, options, replace=replace)
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError(f"Expected a static mesh for {path.name}")
    if complex_concave:
        # Remove any generated convex hull so concave arches stay 100% swim-through hollow with exact per-poly pillars!
        sm_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        if sm_sub is not None:
            sm_sub.remove_collisions(mesh)
        body = mesh.get_editor_property("body_setup")
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    elif nanite:
        body = mesh.get_editor_property("body_setup")
        body.set_editor_property("collision_trace_flag", unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    ASSETS.save_loaded_asset(mesh)
    return mesh


def new_material(name):
    package = f"{MATERIALS}/{name}"
    if ASSETS.does_asset_exist(package):
        return ASSETS.load_asset(package)
    return TOOLS.create_asset(name, MATERIALS, unreal.Material, unreal.MaterialFactoryNew())


def wire(material, kind, property_name, **properties):
    expression = EDITOR.create_material_expression(material, kind)
    for name, value in properties.items():
        expression.set_editor_property(name, value)
    if not EDITOR.connect_material_property(expression, "", property_name):
        raise RuntimeError(f"Could not connect {property_name} on {material.get_name()}")
    return expression


def finish(material):
    EDITOR.recompile_material(material)
    ASSETS.save_loaded_asset(material)
    return material


def make_custom(material, code, out_type, input_connections):
    """Creates a MaterialExpressionCustom and wires each (name, expr, output_pin) tuple cleanly."""
    node = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    node.set_editor_property("code", code)
    node.set_editor_property("output_type", out_type)
    inputs = []
    for name, _, _ in input_connections:
        inp = unreal.CustomInput()
        inp.set_editor_property("input_name", name)
        inputs.append(inp)
    node.set_editor_property("inputs", inputs)
    for name, expr, out_pin in input_connections:
        if not EDITOR.connect_material_expressions(expr, out_pin, node, name):
            raise RuntimeError(f"Could not connect custom input {name} on {material.get_name()}")
    return node


def sample_tex(material, texture, uv_expr=None, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_COLOR):
    node = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureSample)
    node.set_editor_property("texture", texture)
    node.set_editor_property("sampler_type", sampler_type)
    if uv_expr is not None:
        if not (
            EDITOR.connect_material_expressions(uv_expr, "", node, "UVs")
            or EDITOR.connect_material_expressions(uv_expr, "", node, "Coordinates")
        ):
            raise RuntimeError(f"Could not connect UV to {texture.get_name()} on {material.get_name()}")
    return node


def find_material_property(*names):
    for name in names:
        prop = getattr(unreal.MaterialProperty, name, None)
        if prop is not None:
            return prop
    return None


def surface(name, color, roughness, nanite=True):
    material = new_material(name)
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("two_sided", False)
    material.set_editor_property("used_with_nanite", nanite)
    wire(material, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(*color, 1))
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=roughness)
    return finish(material)


def local_body_coords(material):
    """Computes normalized (along 0..1, height 0..1, lateral -1..1) in the Vertex Shader via VertexInterpolator."""
    pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedPosition)
    bounds = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedLocalBounds)
    vs_custom = make_custom(
        material,
        """
            float len = max(BoundsMax.y - BoundsMin.y, 0.001);
            float hgt = max(BoundsMax.z - BoundsMin.z, 0.001);
            float wid = max(BoundsMax.x - BoundsMin.x, 0.001);
            float along = saturate((LocalPos.y - BoundsMin.y) / len);
            float height = saturate((LocalPos.z - BoundsMin.z) / hgt);
            float lateral = ((LocalPos.x - BoundsMin.x) / wid) * 2.0 - 1.0;
            return float3(along, height, lateral);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("LocalPos", pos, ""), ("BoundsMin", bounds, "Min"), ("BoundsMax", bounds, "Max")],
    )
    interp = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexInterpolator)
    if not EDITOR.connect_material_expressions(vs_custom, "", interp, ""):
        raise RuntimeError(f"Could not connect VertexInterpolator on {material.get_name()}")
    return interp


def uv_pattern(material, property_name, code, animated=False):
    uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
    conns = [("UV", uv, "")]
    if animated:
        conns.append(("PhaseTime", EDITOR.create_material_expression(material, unreal.MaterialExpressionTime), ""))
    node = make_custom(material, code, unreal.CustomMaterialOutputType.CMOT_FLOAT3, conns)
    if not EDITOR.connect_material_property(node, "", property_name):
        raise RuntimeError(f"Could not connect {property_name} on {material.get_name()}")


def create_environment_mpc():
    """Creates global MaterialParameterCollection for real-time Day/Dusk/Night, Gerstner Waves, Camera-Eye, Beer-Lambert PP, Caustics & Bioluminescence."""
    package = f"{MATERIALS}/MPC_NurseryEnvironment"
    if ASSETS.does_asset_exist(package):
        mpc = ASSETS.load_asset(package)
    else:
        mpc = TOOLS.create_asset("MPC_NurseryEnvironment", MATERIALS,
                                 unreal.MaterialParameterCollection, unreal.MaterialParameterCollectionFactoryNew())

    specs = [
        ("NightFactor", 0.0),
        ("SunElevation", 1.0),
        ("CausticBoost", 1.0),
        ("BiolumBoost", 0.18),
        # Phase 3 (#165-#168): Dual-Domain Ocean, CameraEyeZ, Adaptive Beer-Lambert PP, Wet Lens & 4-Biome Weather
        ("WaveTime", 0.0),
        ("CameraAboveWater", 0.0),
        ("WetLensAlpha", 0.0),
        ("DepthMeters", 3.5),
        ("BiomeId", 0.0),
        ("DuskFactor", 0.0),
        ("StormFactor", 0.0),
        # Phase 5 (#174-#175): Niagara GPU Fluid VFX & 2,048+ GPU Plankton Field
        ("PlayerScaleFactor", 1.0),
        ("PlayerPosX", 0.0),
        ("PlayerPosY", 0.0),
        ("PlayerPosZ", -300.0),
    ]
    params = []
    for pname, default_val in specs:
        p = unreal.CollectionScalarParameter()
        p.set_editor_property("parameter_name", pname)
        p.set_editor_property("default_value", float(default_val))
        params.append(p)
    mpc.set_editor_property("scalar_parameters", params)
    ASSETS.save_loaded_asset(mpc)
    return mpc


def mpc_scalar(material, env_mpc, param_name):
    node = EDITOR.create_material_expression(material, unreal.MaterialExpressionCollectionParameter)
    node.set_editor_property("collection", env_mpc)
    node.set_editor_property("parameter_name", param_name)
    return node


def build_voronoi_caustics_expr(material, caustics_tex, strength=0.45, scale=0.00145,
                                extra_emissive_expr=None, env_mpc=None):
    """Dual cross-scrolling optical Voronoi water caustics modulated dynamically by Day/Night & Quality MPC."""
    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    uv1 = make_custom(
        material,
        f"""
            float2 p = WorldPos.xy * {scale:.6f};
            float2 drift = float2(PhaseTime * 0.034, PhaseTime * 0.022);
            float2 warp = float2(sin(p.y * 5.2 + PhaseTime * 0.95), cos(p.x * 5.2 - PhaseTime * 0.82)) * 0.028;
            return p + drift + warp;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        [("WorldPos", wp, ""), ("PhaseTime", tm, "")],
    )
    uv2 = make_custom(
        material,
        f"""
            float2 p = float2(WorldPos.x * 0.82 - WorldPos.y * 0.57, WorldPos.x * 0.57 + WorldPos.y * 0.82) * {scale * 1.48:.6f};
            float2 drift = float2(-PhaseTime * 0.029, PhaseTime * 0.039);
            float2 warp = float2(cos(p.y * 4.8 - PhaseTime * 1.05), sin(p.x * 4.8 + PhaseTime * 0.78)) * 0.024;
            return p + drift + warp;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        [("WorldPos", wp, ""), ("PhaseTime", tm, "")],
    )
    c1 = sample_tex(material, caustics_tex, uv1, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    c2 = sample_tex(material, caustics_tex, uv2, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

    conns = [("C1", c1, ""), ("C2", c2, ""), ("WorldPos", wp, ""), ("WorldNormal", wn, "")]
    if env_mpc is not None:
        conns.append(("NightF", mpc_scalar(material, env_mpc, "NightFactor"), ""))
        conns.append(("CaustB", mpc_scalar(material, env_mpc, "CausticBoost"), ""))
        mod_code = """
            float3 dayTint = float3(0.42, 0.94, 1.00);
            float3 moonTint = float3(0.22, 0.52, 0.95);
            float3 tint = lerp(dayTint, moonTint, saturate(NightF));
            float timeScale = lerp(1.0, 0.24, saturate(NightF)) * max(0.0, CaustB);
        """
    else:
        mod_code = """
            float3 tint = float3(0.42, 0.92, 1.00);
            float timeScale = 1.0;
        """

    if extra_emissive_expr is not None:
        conns.append(("Extra", extra_emissive_expr, ""))
        extra_add = " + Extra"
    else:
        extra_add = ""

    return make_custom(
        material,
        f"""
            float3 web = (C1 + C2) * 0.42 + (C1 * C2) * 1.85;
            float belowSurf = 1.0 - smoothstep(78.0, 108.0, WorldPos.z);
            float shallow = smoothstep(-1320.0, -210.0, WorldPos.z) * belowSurf;
            float topMask = smoothstep(-0.08, 0.78, WorldNormal.z);
            {mod_code}
            // Phase 3 (#167): Primary caustics now come from real shadowed DirectionalLight LightFunction;
            // keep subtle ambient scatter bounce here so caves/arches/shipwreck shadows stay authentically deep!
            return web * tint * shallow * topMask * ({strength * 0.24:.4f} * timeScale){extra_add};
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        conns,
    )


def wire_clear_coat(material, coat_strength=0.90, coat_roughness=0.07):
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    prop0 = find_material_property("MP_CUSTOM_DATA_0", "MP_CUSTOM_DATA0", "MP_CLEAR_COAT")
    prop1 = find_material_property("MP_CUSTOM_DATA_1", "MP_CUSTOM_DATA1", "MP_CLEAR_COAT_ROUGHNESS")
    if prop0 is not None:
        wire(material, unreal.MaterialExpressionConstant, prop0, r=coat_strength)
    if prop1 is not None:
        wire(material, unreal.MaterialExpressionConstant, prop1, r=coat_roughness)


def add_underwater_fish_sheen(material, rim_rgb, caustics_tex=None, caustic_strength=0.22,
                              connect_emissive=True):
    rr, rg, rb = rim_rgb
    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS)
    cam = EDITOR.create_material_expression(material, unreal.MaterialExpressionCameraVectorWS)
    rim = make_custom(
        material,
        f"""
            float shallow = smoothstep(-1150.0, -200.0, WorldPos.z);
            float ndotv = saturate(dot(normalize(WorldNormal), normalize(CameraVec)));
            float fresnel = pow(1.0 - ndotv, 3.0);
            return float3({rr:.4f}, {rg:.4f}, {rb:.4f}) * fresnel * (0.14 + 0.18 * shallow);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("WorldPos", wp, ""), ("WorldNormal", wn, ""), ("CameraVec", cam, "")],
    )
    if caustics_tex is not None:
        final_emissive = build_voronoi_caustics_expr(
            material, caustics_tex, strength=caustic_strength, scale=0.0022, extra_emissive_expr=rim
        )
    else:
        final_emissive = rim
    if connect_emissive:
        EDITOR.connect_material_property(final_emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return final_emissive


def wire_evolution_mutation_overlay(material, base_color_expr, base_emissive_expr):
    """Wires Maneater-style live cosmetic Evolution Mutations (#148) via GPU scalar params (MutationBio, MutationBone, MutationShadow)."""
    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS)
    cam = EDITOR.create_material_expression(material, unreal.MaterialExpressionCameraVectorWS)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    p_bio = EDITOR.create_material_expression(material, unreal.MaterialExpressionScalarParameter)
    p_bio.set_editor_property("parameter_name", "MutationBio")
    p_bio.set_editor_property("default_value", 0.0)

    p_bone = EDITOR.create_material_expression(material, unreal.MaterialExpressionScalarParameter)
    p_bone.set_editor_property("parameter_name", "MutationBone")
    p_bone.set_editor_property("default_value", 0.0)

    p_shadow = EDITOR.create_material_expression(material, unreal.MaterialExpressionScalarParameter)
    p_shadow.set_editor_property("parameter_name", "MutationShadow")
    p_shadow.set_editor_property("default_value", 0.0)

    mut_base = make_custom(
        material,
        """
            float3 c = BaseCol;
            float bio = saturate(MBio);
            float bone = saturate(MBone);
            float shd = saturate(MShadow);

            // 1. Bio-Luminous: deep electric cobalt-teal skin with vivid glowing neural pattern
            float3 bioCol = lerp(c * float3(0.32, 0.72, 1.15), float3(0.05, 0.24, 0.42), 0.48);
            c = lerp(c, bioCol, bio);

            // 2. Armored Coral-Bone: calcified ivory carapace + burnished gold dermal bone plates
            float plates = smoothstep(0.15, 0.85, 0.5 + 0.5 * sin(WorldPos.x * 0.14 + WorldPos.y * 0.11 + WorldPos.z * 0.18));
            float3 boneCol = lerp(float3(0.76, 0.72, 0.62), float3(0.95, 0.80, 0.42), plates * 0.62);
            c = lerp(c, lerp(c * 0.45, boneCol, 0.78), bone);

            // 3. Abyssal Shadow: midnight obsidian-indigo stealth scales with dark violet sheen
            float3 shdCol = c * float3(0.10, 0.06, 0.18) + float3(0.025, 0.012, 0.055);
            c = lerp(c, shdCol, shd);
            return c;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BaseCol", base_color_expr, ""), ("WorldPos", wp, ""),
         ("MBio", p_bio, ""), ("MBone", p_bone, ""), ("MShadow", p_shadow, "")],
    )
    EDITOR.connect_material_property(mut_base, "", unreal.MaterialProperty.MP_BASE_COLOR)

    mut_em = make_custom(
        material,
        """
            float bio = saturate(MBio);
            float bone = saturate(MBone);
            float shd = saturate(MShadow);
            float ndotv = saturate(dot(normalize(WorldNormal), normalize(CameraVec)));
            float fres = pow(1.0 - ndotv, 2.2);

            // Bio-Luminous: pulsing electric cyan-aqua neural veins + strong rim charge
            float vein = pow(saturate(0.5 + 0.5 * sin(WorldPos.x * 0.12 - PhaseTime * 4.2 + sin(WorldPos.z * 0.16) * 2.0)), 6.0);
            float pulse = 0.75 + 0.25 * sin(PhaseTime * 3.8);
            float3 bioGlow = (float3(0.08, 0.96, 1.00) * (vein * 1.85 + fres * 1.45) + float3(0.92, 0.98, 0.42) * vein * 0.45) * pulse * bio;

            // Armored Bone: warm sovereign amber-gold armor edge highlights
            float3 boneGlow = float3(1.00, 0.76, 0.28) * (fres * 0.52) * bone;

            // Abyssal Shadow: haunting crimson-violet spectral aura along fins & spine
            float wisp = 0.68 + 0.32 * sin(PhaseTime * 3.2 + WorldPos.z * 0.08);
            float3 shdGlow = lerp(float3(0.62, 0.08, 0.98), float3(1.00, 0.12, 0.38), fres) * (fres * 1.65 * wisp) * shd;

            return BaseEm + bioGlow + boneGlow + shdGlow;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BaseEm", base_emissive_expr, ""), ("WorldPos", wp, ""), ("WorldNormal", wn, ""),
         ("CameraVec", cam, ""), ("PhaseTime", tm, ""),
         ("MBio", p_bio, ""), ("MBone", p_bone, ""), ("MShadow", p_shadow, "")],
    )
    EDITOR.connect_material_property(mut_em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)


# ============================================================================
# Subnautica-2 Underwater Surface (Snell's Window + TIR), God Rays, Bubbles, VFX
# ============================================================================

def build_snells_window_water(water_wave_normal, caustics_tex, env_mpc=None):
    """Phase 3 (#165): Dual-Sided 3-Wave Gerstner Ocean Surface (550m radial grid) — Snell's Window from below & Schlick Fresnel + Beer-Lambert + Sun Glitter + Shoreline Contact Foam from above!"""
    material = new_material("M_NurseryWaterReef")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_nanite", False)

    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    cam = EDITOR.create_material_expression(material, unreal.MaterialExpressionCameraVectorWS)
    cam_pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionCameraPositionWS)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    wave_time_expr = mpc_scalar(material, env_mpc, "WaveTime") if env_mpc is not None else tm

    # Vertex Shader WPO: exact 1:1 mathematical sync with NurseryOcean::SampleWaterSurfaceZ(X, Y, T)!
    gerstner_wpo = make_custom(
        material,
        """
            float t = WaveT;
            float r = length(WorldPos.xy);
            float horizonDamp = 1.0 - smoothstep(14500.0, 49000.0, r);
            float p1 =  WorldPos.x * 0.0022 + WorldPos.y * 0.0014 + t * 1.15;
            float p2 = -WorldPos.x * 0.0031 + WorldPos.y * 0.0028 + t * 1.62 + 1.1;
            float p3 =  WorldPos.x * 0.0054 - WorldPos.y * 0.0049 + t * 2.35 + 2.4;
            float zOff = (11.5 * sin(p1) + 6.8 * sin(p2) + 3.4 * sin(p3)) * horizonDamp;
            float xOff = (3.8 * cos(p1) - 2.3 * cos(p2) + 1.1 * cos(p3)) * horizonDamp;
            float yOff = (2.4 * cos(p1) + 2.1 * cos(p2) - 1.0 * cos(p3)) * horizonDamp;
            return float3(xOff, yOff, zOff);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("WorldPos", wp, ""), ("WaveT", wave_time_expr, "")],
    )
    EDITOR.connect_material_property(gerstner_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    uv_swell = make_custom(
        material,
        "return WorldPos.xy * 0.00052 + float2(WaveT * 0.024, -WaveT * 0.016);",
        unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        [("WorldPos", wp, ""), ("WaveT", wave_time_expr, "")],
    )
    uv_cap = make_custom(
        material,
        "return float2(WorldPos.x * 0.80 - WorldPos.y * 0.60, WorldPos.x * 0.60 + WorldPos.y * 0.80) * 0.00165 + float2(-WaveT * 0.038, WaveT * 0.029);",
        unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        [("WorldPos", wp, ""), ("WaveT", wave_time_expr, "")],
    )
    uv_caust = make_custom(
        material,
        "return WorldPos.xy * 0.00105 + float2(WaveT * 0.028, WaveT * 0.021);",
        unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        [("WorldPos", wp, ""), ("WaveT", wave_time_expr, "")],
    )

    n_swell = sample_tex(material, water_wave_normal, uv_swell, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    n_cap = sample_tex(material, water_wave_normal, uv_cap, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    c_glint = sample_tex(material, caustics_tex, uv_caust, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

    # DepthFade for translucent Beer-Lambert water column depth & crisp white shoreline contact foam!
    df_shallow = EDITOR.create_material_expression(material, unreal.MaterialExpressionDepthFade)
    df_shallow.set_editor_property("opacity_default", 1.0)
    df_shallow.set_editor_property("fade_distance_default", 420.0)

    df_foam = EDITOR.create_material_expression(material, unreal.MaterialExpressionDepthFade)
    df_foam.set_editor_property("opacity_default", 1.0)
    df_foam.set_editor_property("fade_distance_default", 72.0)

    conns = [
        ("NSwell", n_swell, ""),
        ("NCap", n_cap, ""),
        ("Caust", c_glint, ""),
        ("CameraVec", cam, ""),
        ("CameraPos", cam_pos, ""),
        ("WorldPos", wp, ""),
        ("WaveT", wave_time_expr, ""),
        ("DepthShallow", df_shallow, ""),
        ("DepthFoam", df_foam, ""),
    ]
    if env_mpc is not None:
        conns.append(("NightF", mpc_scalar(material, env_mpc, "NightFactor"), ""))
        conns.append(("DuskF", mpc_scalar(material, env_mpc, "DuskFactor"), ""))
        conns.append(("SunEl", mpc_scalar(material, env_mpc, "SunElevation"), ""))
        conns.append(("BiomeId", mpc_scalar(material, env_mpc, "BiomeId"), ""))
        time_vars = "float nf = saturate(NightF); float dusk = saturate(DuskF); float bId = BiomeId;"
    else:
        time_vars = "float nf = 0.0; float dusk = 0.0; float bId = 0.0;"

    col = make_custom(
        material,
        f"""
            {time_vars}
            float3 V = normalize(CameraVec);
            float rad = length(WorldPos.xy);
            float horizonDamp = 1.0 - smoothstep(14500.0, 49000.0, rad);

            // Analytical 3-Wave Gerstner surface normal + dual scrolling capillary normal maps!
            float p1 =  WorldPos.x * 0.0022 + WorldPos.y * 0.0014 + WaveT * 1.15;
            float p2 = -WorldPos.x * 0.0031 + WorldPos.y * 0.0028 + WaveT * 1.62 + 1.1;
            float p3 =  WorldPos.x * 0.0054 - WorldPos.y * 0.0049 + WaveT * 2.35 + 2.4;
            float dZdX = (11.5 * 0.0022 * cos(p1) - 6.8 * 0.0031 * cos(p2) + 3.4 * 0.0054 * cos(p3)) * horizonDamp;
            float dZdY = (11.5 * 0.0014 * cos(p1) + 6.8 * 0.0028 * cos(p2) - 3.4 * 0.0049 * cos(p3)) * horizonDamp;
            float waveH = (11.5 * sin(p1) + 6.8 * sin(p2) + 3.4 * sin(p3)) * horizonDamp;

            float3 nMicro = normalize(float3(NSwell.xy * 0.58 + NCap.xy * 0.52, 1.0));
            float3 nUp = normalize(float3(-dZdX * 3.8 + nMicro.x * 0.42, -dZdY * 3.8 + nMicro.y * 0.42, 1.0));
            float3 nDown = normalize(float3(nMicro.x, nMicro.y, -1.0));

            float3 sunDir = normalize(float3(0.56, -0.34, lerp(lerp(0.76, 0.28, dusk), 0.62, nf)));
            bool bAbove = (CameraPos.z > WorldPos.z);

            if (bAbove)
            {{
                // === ABOVE-WATER OCEAN (Subnautica 2 x Andaman Tropical Sea) ===
                float ndotv = saturate(dot(nUp, V));
                float fresnel = 0.028 + 0.972 * pow(1.0 - ndotv, 4.6);

                // Biome-authentic Beer-Lambert shallow emerald -> mid turquoise -> deep Andaman sapphire!
                float isAbyss = smoothstep(0.5, 1.0, bId) * (1.0 - smoothstep(1.5, 2.0, bId));
                float isWreck = smoothstep(1.5, 2.0, bId) * (1.0 - smoothstep(2.5, 3.0, bId));
                float isMang  = smoothstep(2.5, 3.0, bId);

                float3 shallowDay = float3(0.055, 0.64, 0.62);
                shallowDay = lerp(shallowDay, float3(0.035, 0.30, 0.54), isAbyss);
                shallowDay = lerp(shallowDay, float3(0.045, 0.34, 0.36), isWreck);
                shallowDay = lerp(shallowDay, float3(0.085, 0.56, 0.40), isMang);

                float3 deepDay = float3(0.012, 0.16, 0.36);
                deepDay = lerp(deepDay, float3(0.008, 0.08, 0.24), isAbyss);
                deepDay = lerp(deepDay, float3(0.014, 0.14, 0.20), isWreck);
                deepDay = lerp(deepDay, float3(0.024, 0.24, 0.24), isMang);

                float3 bodyDay = lerp(shallowDay, deepDay, saturate(DepthShallow * 0.72 + smoothstep(4500.0, 22000.0, rad) * 0.58));
                float3 bodyDusk = bodyDay * float3(1.15, 0.72, 0.68) + float3(0.06, 0.03, 0.04);
                float3 bodyNight = bodyDay * float3(0.18, 0.32, 0.58);
                float3 waterBody = lerp(lerp(bodyDay, bodyDusk, dusk), bodyNight, nf);

                // Subsurface backlit emerald-turquoise wave-crest glow!
                float crestMask = smoothstep(4.5, 17.5, waveH);
                float sssDot = pow(saturate(dot(V, -sunDir + nUp * 0.35)), 2.5);
                float3 sssDay = lerp(float3(0.06, 0.84, 0.78), float3(0.95, 0.52, 0.24), dusk * 0.55);
                waterBody += sssDay * (crestMask * (0.28 + 0.58 * sssDot) * (1.0 - nf * 0.85));

                // Sky Fresnel reflection (vivid Andaman tropical azure / Golden Dusk coral-gold / Biolum starlit indigo)
                float3 skyReflDay = lerp(float3(0.32, 0.78, 0.98), float3(0.08, 0.42, 0.88), saturate(ndotv * 1.35));
                skyReflDay = lerp(skyReflDay, float3(0.22, 0.34, 0.52), isAbyss * 0.45);
                skyReflDay = lerp(skyReflDay, float3(0.30, 0.48, 0.54), isWreck * 0.45);
                float3 skyReflDusk = lerp(float3(1.18, 0.56, 0.28), float3(0.36, 0.24, 0.52), saturate(ndotv * 1.2));
                float3 skyReflNight = lerp(float3(0.018, 0.055, 0.16), float3(0.05, 0.13, 0.30), saturate(1.0 - ndotv));
                float3 skyRefl = lerp(lerp(skyReflDay, skyReflDusk, dusk), skyReflNight, nf);

                float3 surfaceCol = lerp(waterBody, skyRefl, saturate(fresnel * 0.90));

                // Sparkling animated Sun / Moon glitter path across capillary wave facets
                float3 H = normalize(sunDir + V);
                float ndoth = saturate(dot(nUp, H));
                float broadGlint = pow(ndoth, 48.0) * 1.45;
                float crispGlint = pow(ndoth, 280.0) * 8.5;
                float3 glintTint = lerp(lerp(float3(1.55, 1.44, 1.16), float3(2.05, 0.86, 0.36), dusk), float3(0.55, 0.82, 1.35), nf);
                surfaceCol += glintTint * (broadGlint + crispGlint) * lerp(1.0, 0.45, nf);

                // Shoreline Contact Foam (DepthFade + Noise) + subtle wind-whipped Gerstner whitecaps!
                float contactFoam = (1.0 - saturate(DepthFoam)) * smoothstep(0.22, 0.76, Caust.g * 1.35 + (1.0 - DepthFoam) * 0.45);
                float whitecap = smoothstep(13.5, 20.5, waveH) * smoothstep(0.36, 0.82, Caust.r * 1.25 + length(nMicro.xy)) * 0.52;
                float foamAmt = saturate(contactFoam * 1.15 + whitecap);
                float3 foamTint = lerp(lerp(float3(0.95, 0.99, 1.00), float3(1.00, 0.82, 0.68), dusk), float3(0.28, 0.46, 0.72), nf);
                surfaceCol = lerp(surfaceCol, foamTint, foamAmt);

                // Seamless 550m horizon atmospheric aerial-perspective blend
                float horizonFog = smoothstep(16000.0, 52000.0, rad);
                float3 horCol = lerp(lerp(float3(0.38, 0.74, 0.94), float3(0.96, 0.54, 0.32), dusk), float3(0.015, 0.042, 0.12), nf);
                return lerp(surfaceCol, horCol, horizonFog * 0.88);
            }}
            else
            {{
                // === UNDERWATER SNELL'S WINDOW + TOTAL INTERNAL REFLECTION ===
                float cosTheta = saturate(dot(V, nDown));
                float snell = smoothstep(0.46, 0.74, cosTheta);
                float rimHalo = smoothstep(0.32, 0.58, cosTheta) * (1.0 - smoothstep(0.68, 0.86, cosTheta));

                float3 refractedRay = normalize(float3(-V.x, -V.y, abs(V.z)) + float3(nMicro.x, nMicro.y, 0.0) * 1.45);
                float sunDot = saturate(dot(refractedRay, sunDir));
                float sunBloom = pow(sunDot, 12.0) * 2.2 + pow(sunDot, 64.0) * 8.5;

                float facetSpec = pow(saturate(dot(normalize(float3(nMicro.x, nMicro.y, 0.85)), sunDir)), 24.0) * 3.8;
                float crestFoam = saturate(length(nMicro.xy) * 1.65);

                float3 skyDay = lerp(float3(0.18, 0.92, 1.15), float3(1.15, 1.55, 1.72), pow(cosTheta, 1.35));
                float3 skyDusk = lerp(float3(0.52, 0.24, 0.38), float3(1.45, 0.68, 0.32), pow(cosTheta, 1.15));
                float3 skyNight = lerp(float3(0.02, 0.09, 0.22), float3(0.14, 0.36, 0.62), pow(cosTheta, 1.4));
                float3 skyInner = lerp(lerp(skyDay, skyDusk, dusk), skyNight, nf);

                float3 glintCol = lerp(lerp(float3(1.85, 1.72, 1.35), float3(2.2, 0.92, 0.40), dusk), float3(0.52, 0.82, 1.35), nf);
                skyInner += glintCol * (sunBloom * lerp(1.0, 0.38, nf) + facetSpec * lerp(0.65, 0.28, nf)) * snell;
                skyInner += Caust * lerp(float3(0.35, 0.85, 0.98), float3(0.12, 0.44, 0.72), nf) * 0.55;

                float3 tirDeep = lerp(float3(0.035, 0.22, 0.34), float3(0.008, 0.035, 0.095), nf);
                float3 tirBright = lerp(lerp(float3(0.18, 0.72, 0.86), float3(0.45, 0.28, 0.34), dusk), float3(0.05, 0.22, 0.40), nf);
                float3 tirCol = lerp(tirDeep, tirBright, saturate(crestFoam * 0.75 + Caust.g * 0.45));
                tirCol += lerp(float3(0.55, 1.10, 1.25), float3(0.18, 0.55, 0.88), nf) * facetSpec * 0.40
                    + lerp(float3(0.30, 0.95, 1.10), float3(0.14, 0.48, 0.84), nf) * rimHalo * 0.55;

                return lerp(tirCol, skyInner, snell);
            }}
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        conns,
    )
    op = make_custom(
        material,
        """
            float3 V = normalize(CameraVec);
            float upCos = saturate(abs(V.z));
            float rad = length(WorldPos.xy);
            if (CameraPos.z > WorldPos.z)
            {
                // Crystal-clear turquoise view into shallow reef straight down -> rich reflective ocean toward horizon!
                float fres = pow(1.0 - upCos, 3.2);
                float distOpaque = smoothstep(3200.0, 16500.0, rad);
                float shallowEdge = smoothstep(0.0, 0.25, DepthShallow);
                float foamOp = (1.0 - saturate(DepthFoam)) * 0.90;
                float baseOp = lerp(0.44, 0.96, saturate(fres * 0.82 + distOpaque * 0.65 + DepthShallow * 0.26));
                return saturate(max(baseOp * lerp(0.55, 1.0, shallowEdge), foamOp));
            }
            else
            {
                float edgeFade = 1.0 - smoothstep(22000.0, 52000.0, rad);
                return saturate(lerp(0.08, 0.96, smoothstep(0.05, 0.50, upCos)) * edgeFade);
            }
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("CameraVec", cam, ""), ("CameraPos", cam_pos, ""), ("WorldPos", wp, ""),
         ("DepthShallow", df_shallow, ""), ("DepthFoam", df_foam, "")],
    )
    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDITOR.connect_material_property(op, "", unreal.MaterialProperty.MP_OPACITY)
    return finish(material)


def build_caustics_light_function(caustics_tex, env_mpc=None):
    """Phase 3 (#167): Real Shadowed DirectionalLight Chromatic RGB Caustics Light Function (vanishes cleanly in caves/shipwreck shadows & dry above-water air!)."""
    material = new_material("M_CausticsLightFunction")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_LIGHT_FUNCTION)

    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)
    wave_t = mpc_scalar(material, env_mpc, "WaveTime") if env_mpc is not None else tm

    # Cross-scrolling dual Voronoi UVs with subtle RGB chromatic dispersion offsets!
    uv_r = make_custom(
        material,
        """
            float2 p = WorldPos.xy * 0.00145 + float2(WaveT * 0.036, WaveT * 0.024);
            float2 warp = float2(sin(p.y * 5.2 + WaveT * 0.95), cos(p.x * 5.2 - WaveT * 0.82)) * 0.026;
            return p + warp + float2(0.007, 0.004);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        [("WorldPos", wp, ""), ("WaveT", wave_t, "")],
    )
    uv_g = make_custom(
        material,
        """
            float2 p = WorldPos.xy * 0.00145 + float2(WaveT * 0.036, WaveT * 0.024);
            float2 warp = float2(sin(p.y * 5.2 + WaveT * 0.95), cos(p.x * 5.2 - WaveT * 0.82)) * 0.026;
            return p + warp;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        [("WorldPos", wp, ""), ("WaveT", wave_t, "")],
    )
    uv_b = make_custom(
        material,
        """
            float2 p = float2(WorldPos.x * 0.82 - WorldPos.y * 0.57, WorldPos.x * 0.57 + WorldPos.y * 0.82) * 0.00210;
            float2 drift = float2(-WaveT * 0.030, WaveT * 0.041);
            float2 warp = float2(cos(p.y * 4.8 - WaveT * 1.05), sin(p.x * 4.8 + WaveT * 0.78)) * 0.022;
            return p + drift + warp - float2(0.007, 0.005);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT2,
        [("WorldPos", wp, ""), ("WaveT", wave_t, "")],
    )

    c_r = sample_tex(material, caustics_tex, uv_r, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    c_g = sample_tex(material, caustics_tex, uv_g, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    c_b = sample_tex(material, caustics_tex, uv_b, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

    conns = [("CR", c_r, ""), ("CG", c_g, ""), ("CB", c_b, ""), ("WorldPos", wp, "")]
    if env_mpc is not None:
        conns.append(("CaustB", mpc_scalar(material, env_mpc, "CausticBoost"), ""))
        conns.append(("NightF", mpc_scalar(material, env_mpc, "NightFactor"), ""))
        boost_code = "float strength = saturate(CaustB) * lerp(1.0, 0.35, saturate(NightF));"
    else:
        boost_code = "float strength = 1.0;"

    lf_col = make_custom(
        material,
        f"""
            {boost_code}
            // Pure unmodulated sunlight (1,1,1) above water surface -> shimmering RGB chromatic caustics underwater!
            float belowWater = 1.0 - smoothstep(80.0, 114.0, WorldPos.z);
            float depthAtten = smoothstep(-2100.0, -240.0, WorldPos.z);
            float mask = belowWater * depthAtten * strength;

            float3 web = float3(
                CR.r * 0.55 + CR.r * CB.r * 1.65,
                CG.g * 0.55 + CG.g * CB.g * 1.80,
                CB.b * 0.55 + CG.b * CB.b * 1.95
            );
            float3 modulated = clamp(float3(0.68, 0.74, 0.78) + web * float3(0.74, 0.96, 1.05), 0.55, 1.85);
            return lerp(float3(1.0, 1.0, 1.0), modulated, mask);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        conns,
    )
    EDITOR.connect_material_property(lf_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return finish(material)


def build_underwater_post_process(env_mpc):
    """Phase 3 (#167): Adaptive-Clarity Beer-Lambert Underwater Post-Process + Wet Lens Droplet Refraction driven live by MPC_NurseryEnvironment."""
    material = new_material("M_UnderwaterPostProcess")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_POST_PROCESS)
    bl_after_dof = getattr(unreal.BlendableLocation, "BL_SCENE_COLOR_AFTER_DOF", None)
    if bl_after_dof is not None:
        material.set_editor_property("blendable_location", bl_after_dof)

    st_col = EDITOR.create_material_expression(material, unreal.MaterialExpressionSceneTexture)
    st_col.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_POST_PROCESS_INPUT0)

    st_depth = EDITOR.create_material_expression(material, unreal.MaterialExpressionSceneTexture)
    st_depth.set_editor_property("scene_texture_id", unreal.SceneTextureId.PPI_SCENE_DEPTH)

    scr_pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionScreenPosition)

    conns = [
        ("SceneCol", st_col, "Color"),
        ("SceneDepthRaw", st_depth, "Color"),
        ("ViewportUV", scr_pos, "ViewportUV"),
        ("CamAbove", mpc_scalar(material, env_mpc, "CameraAboveWater"), ""),
        ("WetA", mpc_scalar(material, env_mpc, "WetLensAlpha"), ""),
        ("DepthM", mpc_scalar(material, env_mpc, "DepthMeters"), ""),
        ("BiomeId", mpc_scalar(material, env_mpc, "BiomeId"), ""),
        ("NightF", mpc_scalar(material, env_mpc, "NightFactor"), ""),
        ("DuskF", mpc_scalar(material, env_mpc, "DuskFactor"), ""),
        ("WaveT", mpc_scalar(material, env_mpc, "WaveTime"), ""),
    ]

    pp_out = make_custom(
        material,
        """
            float3 col = SceneCol.rgb;
            float depthCm = SceneDepthRaw.r;
            float above = saturate(CamAbove);
            float wet = saturate(WetA);
            float nf = saturate(NightF);
            float dusk = saturate(DuskF);
            float bId = BiomeId;

            // === 1. Wet Lens Droplet Refraction (0.68s burst when camera breaks surface!) ===
            if (wet > 0.003)
            {
                float2 centered = ViewportUV - 0.5;
                float edgeMask = smoothstep(0.16, 0.58, length(centered));
                float2 grid1 = float2(ViewportUV.x * 16.0, ViewportUV.y * 9.0 - WaveT * 1.15);
                float2 cell1 = floor(grid1);
                float2 f1 = frac(grid1) - 0.5;
                float h1 = frac(sin(dot(cell1, float2(127.1, 311.7))) * 43758.5453);
                float2 dropCenter1 = (float2(h1, frac(h1 * 17.3)) - 0.5) * 0.42;
                float2 d1 = f1 - dropCenter1;
                float r1 = length(d1 * float2(1.0, 0.72));
                float dropMask1 = (1.0 - smoothstep(0.14, 0.28, r1)) * smoothstep(0.32, 0.72, h1);

                float2 grid2 = float2(ViewportUV.x * 28.0 + 3.7, ViewportUV.y * 16.0 - WaveT * 0.72);
                float2 cell2 = floor(grid2);
                float2 f2 = frac(grid2) - 0.5;
                float h2 = frac(sin(dot(cell2, float2(269.5, 183.3))) * 43758.5453);
                float2 d2 = f2 - (float2(h2, frac(h2 * 23.1)) - 0.5) * 0.38;
                float r2 = length(d2 * float2(1.0, 0.78));
                float dropMask2 = (1.0 - smoothstep(0.12, 0.24, r2)) * smoothstep(0.45, 0.85, h2);

                float totalDrop = saturate((dropMask1 + dropMask2 * 0.75) * (0.45 + 0.55 * edgeMask));
                float2 refractDir = (d1 * dropMask1 + d2 * dropMask2 * 0.65);
                float2 warpedVP = clamp(ViewportUV - refractDir * (0.048 * wet), 0.002, 0.998);
                float2 warpedST = ViewportUVToSceneTextureUV(warpedVP, 14);
                float3 refrCol = SceneTextureLookup(warpedST, 14, true).rgb;
                col = lerp(col, refrCol * 1.06, totalDrop * wet * 0.92);

                // Crisp sunlit droplet rim highlight + delicate top-down water sheet sheen
                float rim = smoothstep(0.10, 0.24, r1) * dropMask1 + smoothstep(0.08, 0.20, r2) * dropMask2 * 0.6;
                float3 sheenTint = lerp(float3(0.75, 0.96, 1.00), float3(1.00, 0.84, 0.62), dusk);
                col += sheenTint * (rim * 0.28 * wet * lerp(1.0, 0.35, nf));
            }

            // === 2. Adaptive-Clarity Physical Beer-Lambert Underwater Optical Absorption ===
            float underMask = 1.0 - above;
            if (underMask > 0.003 && depthCm < 46000.0)
            {
                float distM = max(0.0, (depthCm - 120.0) * 0.01);
                float isAbyss = smoothstep(0.5, 1.0, bId) * (1.0 - smoothstep(1.5, 2.0, bId));
                float isWreck = smoothstep(1.5, 2.0, bId) * (1.0 - smoothstep(2.5, 3.0, bId));
                float isMang  = smoothstep(2.5, 3.0, bId);

                // Lagoon & Mangrove: crystal-clear tropical visibility (~38-45m)
                // Abyss & Shipwreck: rich moody optical density (~20-26m)
                float clarityScale = lerp(1.0, 1.72, saturate(isAbyss + isWreck));
                clarityScale = lerp(clarityScale, 1.08, isMang);
                float depthBoost = 1.0 + saturate(DepthM / 22.0) * 0.32;

                // Physical RGB Beer-Lambert extinction coefficients (red attenuates fastest, blue travels farthest!)
                float3 sigma = float3(0.040, 0.014, 0.0082) * clarityScale * depthBoost;
                float3 transmittance = exp(-sigma * distM);

                // Subtle distance-weighted physical color absorption (keeps close-up hero fish 100% vivid!)
                float absorbWeight = smoothstep(2.5, 28.0, distM) * 0.62;
                float3 absorbed = lerp(col, col * lerp(float3(1.0, 1.0, 1.0), transmittance, 0.85), absorbWeight);

                // Biome-authentic volumetric water column inscatter
                float3 inscDay = float3(0.028, 0.21, 0.30);
                inscDay = lerp(inscDay, float3(0.010, 0.075, 0.19), isAbyss);
                inscDay = lerp(inscDay, float3(0.012, 0.11, 0.135), isWreck);
                inscDay = lerp(inscDay, float3(0.042, 0.23, 0.175), isMang);

                float3 inscDusk = inscDay * float3(1.25, 0.82, 0.78) + float3(0.025, 0.012, 0.018);
                float3 inscNight = float3(0.005, 0.025, 0.068);
                float3 inscatter = lerp(lerp(inscDay, inscDusk, dusk * 0.55), inscNight, nf);

                float scatterFactor = (1.0 - exp(-0.018 * clarityScale * distM)) * 0.42;
                float3 underCol = lerp(absorbed, inscatter, saturate(scatterFactor));
                col = lerp(col, underCol, underMask);
            }

            return col;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        conns,
    )
    EDITOR.connect_material_property(pp_out, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return finish(material)


def build_volumetric_cloud_material(env_mpc):
    """Phase 3 (#166): 4-Biome Procedural Volumetric Cloud Material (Lagoon tropical cumulus, Abyss stormheads + distant lightning, Shipwreck sea-mist, Mangrove warm wisps)."""
    material = new_material("M_NurseryVolumetricCloud")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("material_domain", unreal.MaterialDomain.MD_VOLUME)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    try:
        material.set_editor_property("used_with_volumetric_cloud", True)
    except Exception:
        pass

    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    wave_t = mpc_scalar(material, env_mpc, "WaveTime")
    biome_id = mpc_scalar(material, env_mpc, "BiomeId")
    night_f = mpc_scalar(material, env_mpc, "NightFactor")
    dusk_f = mpc_scalar(material, env_mpc, "DuskFactor")
    storm_f = mpc_scalar(material, env_mpc, "StormFactor")

    # Extinction density (wired to MP_SUBSURFACE_COLOR for MD_Volume!)
    # Sculpted broad horizontal tropical cumulus banks (altitude 1.4km -> 2.8km -> clearly visible behind Koh Phi Phi peaks!)
    extinction = make_custom(
        material,
        """
            float h = saturate((WorldPos.z - 140000.0) / 140000.0);
            float heightGrad = smoothstep(0.0, 0.18, h) * (1.0 - smoothstep(0.45, 0.96, h));

            float2 wind = float2(WaveT * 240.0, WaveT * 90.0);
            float2 p = (WorldPos.xy + wind) * 0.0000022;
            float m1 = 0.5 + 0.5 * sin(p.x * 2.1 + cos(p.y * 1.9) * 1.3) * cos(p.y * 2.3 - sin(p.x * 1.7) * 1.2);
            float m2 = 0.5 + 0.5 * sin(p.x * 5.2 - p.y * 4.4 + h * 1.6) * cos(p.x * 4.1 + p.y * 5.6);
            float m3 = 0.5 + 0.5 * sin(p.x * 11.4 + p.y * 9.8 - h * 2.2);
            float fbm = m1 * 0.62 + m2 * 0.26 + m3 * 0.12;

            float isAbyss = smoothstep(0.5, 1.0, BiomeId) * (1.0 - smoothstep(1.5, 2.0, BiomeId));
            float isWreck = smoothstep(1.5, 2.0, BiomeId) * (1.0 - smoothstep(2.5, 3.0, BiomeId));
            float isMang  = smoothstep(2.5, 3.0, BiomeId);

            // Fluffy white Andaman cumulus clouds scattered across vivid tropical blue sky!
            float threshold = 0.58;
            threshold = lerp(threshold, 0.44, isAbyss);
            threshold = lerp(threshold, 0.50, isWreck);
            threshold = lerp(threshold, 0.62, isMang);
            threshold -= saturate(StormF) * 0.05;

            float density = smoothstep(threshold, threshold + 0.22, fbm) * heightGrad;
            float ext = density * lerp(0.0062, 0.0125, isAbyss);
            return float3(ext, ext, ext);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("WorldPos", wp, ""), ("WaveT", wave_t, ""), ("BiomeId", biome_id, ""), ("StormF", storm_f, "")],
    )

    albedo = make_custom(
        material,
        """
            float isAbyss = smoothstep(0.5, 1.0, BiomeId) * (1.0 - smoothstep(1.5, 2.0, BiomeId));
            float isWreck = smoothstep(1.5, 2.0, BiomeId) * (1.0 - smoothstep(2.5, 3.0, BiomeId));
            float isMang  = smoothstep(2.5, 3.0, BiomeId);
            float3 col = float3(0.99, 0.99, 1.00);
            col = lerp(col, float3(0.52, 0.58, 0.68), isAbyss);
            col = lerp(col, float3(0.80, 0.86, 0.90), isWreck);
            col = lerp(col, float3(1.00, 0.96, 0.88), isMang);
            return col;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BiomeId", biome_id, "")],
    )

    # CRITICAL for UE5 MD_Volume: Emissive is integrated per-cm along raymarch distance -> MUST be multiplied by
    # Extinction.r (ZERO in empty sky air!) and tiny physical scale so Dusk/Night skies NEVER blow out white!
    emissive = make_custom(
        material,
        """
            float dens = saturate(Extinction.r * 160.0);
            if (dens < 0.001) return float3(0.0, 0.0, 0.0);
            float isAbyss = smoothstep(0.5, 1.0, BiomeId) * (1.0 - smoothstep(1.5, 2.0, BiomeId));
            float dusk = saturate(DuskF);
            // Delicate physical warm sunset glow strictly inside cloud voxels + distant Abyss storm sheet-lightning!
            float3 duskEm = float3(0.000018, 0.000007, 0.000003) * dusk * dens;
            float pulse = pow(saturate(sin(WaveT * 0.65) * sin(WaveT * 2.9 + 1.2)), 18.0);
            float cell = smoothstep(0.72, 0.96, sin(WorldPos.x * 0.000015 + floor(WaveT * 0.4)) * cos(WorldPos.y * 0.000015));
            float3 lightning = float3(0.00022, 0.00030, 0.00052) * (pulse * cell * isAbyss * dens);
            return duskEm + lightning;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("WorldPos", wp, ""), ("WaveT", wave_t, ""), ("BiomeId", biome_id, ""),
         ("DuskF", dusk_f, ""), ("Extinction", extinction, "")],
    )

    EDITOR.connect_material_property(albedo, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    ext_prop = find_material_property("MP_SUBSURFACE_COLOR")
    if ext_prop is not None:
        EDITOR.connect_material_property(extinction, "", ext_prop)
    return finish(material)


def build_god_ray_material(env_mpc=None):
    """Silky volumetric crepuscular sunbeams / moonbeams descending through tropical reef water."""
    material = new_material("M_NurseryGodRay")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_ADDITIVE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_nanite", False)

    uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
    wn = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS)
    cam = EDITOR.create_material_expression(material, unreal.MaterialExpressionCameraVectorWS)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    conns = [("UV", uv, ""), ("WorldNormal", wn, ""), ("CameraVec", cam, ""), ("PhaseTime", tm, "")]
    if env_mpc is not None:
        conns.append(("NightF", mpc_scalar(material, env_mpc, "NightFactor"), ""))
        conns.append(("CaustB", mpc_scalar(material, env_mpc, "CausticBoost"), ""))
        ray_tint = """
            float nf = saturate(NightF);
            float dusk = saturate(1.0 - abs(nf - 0.5) * 2.5);
            float3 cDay = float3(0.38, 0.92, 1.00);
            float3 cDusk = float3(0.96, 0.62, 0.34);
            float3 cMoon = float3(0.22, 0.56, 0.98);
            float3 rayCol = lerp(lerp(cDay, cDusk, dusk * 0.65), cMoon, nf);
            float power = lerp(0.23, 0.10, nf) * max(0.0, CaustB);
        """
    else:
        ray_tint = "float3 rayCol = float3(0.36, 0.90, 1.00); float power = 0.21;"

    beam = make_custom(
        material,
        f"""
            float ndotv = abs(dot(normalize(WorldNormal), normalize(CameraVec)));
            float edgeSoft = pow(saturate(ndotv), 2.0);
            float vertFade = smoothstep(0.0, 0.16, UV.y) * (1.0 - smoothstep(0.45, 1.0, UV.y));
            float streaks = 0.52 + 0.48 * sin(UV.x * 18.85 + PhaseTime * 0.55) * cos(UV.x * 12.56 - PhaseTime * 0.38);
            float shimmer = 0.78 + 0.22 * sin(PhaseTime * 0.85 + UV.x * 6.28);
            {ray_tint}
            return rayCol * (edgeSoft * vertFade * streaks * shimmer * power);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        conns,
    )
    EDITOR.connect_material_property(beam, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return finish(material)


def build_translucent_vfx_materials(env_mpc=None):
    """Glassy Fresnel water bubbles, diffusing crimson blood ink, sparkling bioluminescent plankton & night-glowing marine snow."""
    # 1. Real Glassy Translucent Water Bubbles
    bubble = new_material("M_NurseryBubble")
    EDITOR.delete_all_material_expressions(bubble)
    bubble.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    bubble.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    bubble.set_editor_property("used_with_nanite", False)
    bubble.set_editor_property("used_with_instanced_static_meshes", True)
    wn = EDITOR.create_material_expression(bubble, unreal.MaterialExpressionVertexNormalWS)
    cam = EDITOR.create_material_expression(bubble, unreal.MaterialExpressionCameraVectorWS)
    b_col = make_custom(
        bubble,
        """
            float ndotv = saturate(dot(normalize(WorldNormal), normalize(CameraVec)));
            float fresnel = pow(1.0 - ndotv, 2.2);
            float spec = pow(saturate(dot(normalize(WorldNormal), normalize(float3(0.45, -0.30, 0.84)))), 14.0);
            return float3(0.76, 0.96, 1.00) * (0.28 + 0.85 * fresnel) + float3(1.0, 1.0, 1.0) * spec * 1.4;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("WorldNormal", wn, ""), ("CameraVec", cam, "")],
    )
    b_op = make_custom(
        bubble,
        """
            float ndotv = saturate(dot(normalize(WorldNormal), normalize(CameraVec)));
            float fresnel = pow(1.0 - ndotv, 1.8);
            return saturate(0.10 + 0.72 * fresnel);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("WorldNormal", wn, ""), ("CameraVec", cam, "")],
    )
    EDITOR.connect_material_property(b_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDITOR.connect_material_property(b_op, "", unreal.MaterialProperty.MP_OPACITY)
    finish(bubble)

    # 2. Soft Translucent Crimson Blood Ink Cloud
    blood = new_material("M_NurseryBloodMist")
    EDITOR.delete_all_material_expressions(blood)
    blood.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    blood.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    blood.set_editor_property("used_with_nanite", False)
    bwn = EDITOR.create_material_expression(blood, unreal.MaterialExpressionVertexNormalWS)
    bcam = EDITOR.create_material_expression(blood, unreal.MaterialExpressionCameraVectorWS)
    wire(blood, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(0.38, 0.025, 0.035, 1))
    bl_op = make_custom(
        blood,
        """
            float ndotv = saturate(dot(normalize(WorldNormal), normalize(CameraVec)));
            return pow(ndotv, 1.85) * 0.58;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("WorldNormal", bwn, ""), ("CameraVec", bcam, "")],
    )
    EDITOR.connect_material_property(bl_op, "", unreal.MaterialProperty.MP_OPACITY)
    finish(blood)

    # 3. Delicate Sparkling Bioluminescent Zooplankton Swarm (ignites brightly at Night!)
    plankton = new_material("M_NurseryPlankton")
    EDITOR.delete_all_material_expressions(plankton)
    plankton.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    plankton.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    plankton.set_editor_property("used_with_nanite", False)
    plankton.set_editor_property("used_with_instanced_static_meshes", True)
    pwp = EDITOR.create_material_expression(plankton, unreal.MaterialExpressionWorldPosition)
    ptm = EDITOR.create_material_expression(plankton, unreal.MaterialExpressionTime)
    p_conns = [("WorldPos", pwp, ""), ("PhaseTime", ptm, "")]
    if env_mpc is not None:
        p_conns.append(("BioB", mpc_scalar(plankton, env_mpc, "BiolumBoost"), ""))
        p_boost = "(0.85 + BioB * 0.95)"
    else:
        p_boost = "0.95"
    p_col = make_custom(
        plankton,
        f"""
            float twinkle = 0.65 + 0.35 * sin(PhaseTime * 3.8 + WorldPos.x * 0.25 + WorldPos.y * 0.21);
            float3 aqua = float3(0.24, 1.00, 0.92);
            float3 gold = float3(0.98, 0.92, 0.54);
            float mixv = 0.5 + 0.5 * sin(WorldPos.z * 0.3 + WorldPos.x * 0.17);
            return lerp(aqua, gold, mixv * 0.35) * ({p_boost} * twinkle);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        p_conns,
    )
    wire(plankton, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_OPACITY, r=0.80)
    EDITOR.connect_material_property(p_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(plankton)

    # 4. Ocean Marine Snow & Bioluminescent Plankton — 2,048+ GPU Camera-Facing Soft Bokeh Sprite Cards (ZERO spheres!)
    snow = new_material("M_NurseryMarineSnow")
    EDITOR.delete_all_material_expressions(snow)
    snow.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
    snow.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    snow.set_editor_property("two_sided", True)
    snow.set_editor_property("used_with_nanite", False)
    snow.set_editor_property("used_with_instanced_static_meshes", True)
    swp = EDITOR.create_material_expression(snow, unreal.MaterialExpressionWorldPosition)
    sop = EDITOR.create_material_expression(snow, unreal.MaterialExpressionObjectPositionWS)
    spr = EDITOR.create_material_expression(snow, unreal.MaterialExpressionPerInstanceRandom)
    suv = EDITOR.create_material_expression(snow, unreal.MaterialExpressionTextureCoordinate)
    stm = EDITOR.create_material_expression(snow, unreal.MaterialExpressionTime)
    scam = EDITOR.create_material_expression(snow, unreal.MaterialExpressionCameraPositionWS)

    def make_view_axis_ws(mat, vec_rgb):
        c = EDITOR.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector)
        c.set_editor_property("constant", unreal.LinearColor(vec_rgb[0], vec_rgb[1], vec_rgb[2], 1.0))
        tr = EDITOR.create_material_expression(mat, unreal.MaterialExpressionTransform)
        tr.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_VIEW)
        tr.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        EDITOR.connect_material_expressions(c, "", tr, "")
        return tr

    s_right = make_view_axis_ws(snow, (1.0, 0.0, 0.0))
    s_up = make_view_axis_ws(snow, (0.0, 1.0, 0.0))

    if env_mpc is not None:
        s_px = mpc_scalar(snow, env_mpc, "PlayerPosX")
        s_py = mpc_scalar(snow, env_mpc, "PlayerPosY")
        s_pz = mpc_scalar(snow, env_mpc, "PlayerPosZ")
        s_wpo = make_custom(
            snow,
            """
                float3 playerPos = float3(PX, PY, PZ);
                float3 boxSize = float3(1100.0, 1100.0, 520.0);
                // Reconstruct true per-instance world center (ObjectPositionWS is component-wide on ISM, while WorldPos includes each instance offset!)
                float3 localVert = float3(UV.x - 0.5, 0.5 - UV.y, 0.0);
                float3 instCenter = WorldPos - localVert;
                float3 localOff = instCenter - playerPos;
                float phase = Rnd * 62.8318;
                float3 drift = float3(
                    PhaseTime * (10.0 + Rnd * 12.0) + sin(PhaseTime * 0.65 + phase) * 26.0,
                    cos(PhaseTime * 0.58 + phase * 1.3) * 28.0 + PhaseTime * 3.5,
                    -PhaseTime * (3.0 + Rnd * 4.0) + sin(PhaseTime * 0.85 + phase * 0.7) * 14.0
                );
                float3 wrapOff = (frac((localOff + drift - playerPos) / boxSize + 0.5) - 0.5) * boxSize;
                float3 targetCenter = playerPos + wrapOff;
                float cardSize = lerp(4.6, 10.8, Rnd);
                float3 rightW = normalize(CamRight);
                float3 upW = normalize(CamUp);
                float3 bill = rightW * ((UV.x - 0.5) * cardSize) + upW * ((0.5 - UV.y) * cardSize);
                return (targetCenter - WorldPos) + bill;
            """,
            unreal.CustomMaterialOutputType.CMOT_FLOAT3,
            [
                ("WorldPos", swp, ""), ("Rnd", spr, ""),
                ("UV", suv, ""), ("PhaseTime", stm, ""),
                ("CamRight", s_right, ""), ("CamUp", s_up, ""),
                ("PX", s_px, ""), ("PY", s_py, ""), ("PZ", s_pz, ""),
            ],
        )
        EDITOR.connect_material_property(s_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)

    s_conns = [("WorldPos", swp, ""), ("PhaseTime", stm, ""), ("Rnd", spr, "")]
    if env_mpc is not None:
        s_conns.append(("NightF", mpc_scalar(snow, env_mpc, "NightFactor"), ""))
        s_conns.append(("DuskF", mpc_scalar(snow, env_mpc, "DuskFactor"), ""))
        s_conns.append(("BioB", mpc_scalar(snow, env_mpc, "BiolumBoost"), ""))
        s_code = """
            float tw = 0.65 + 0.35 * sin(PhaseTime * (2.2 + Rnd * 2.4) + Rnd * 41.0 + WorldPos.x * 0.015);
            float3 dayMote = lerp(float3(0.76, 0.98, 1.04), float3(1.15, 1.04, 0.82), smoothstep(0.55, 0.96, Rnd));
            float3 duskMote = lerp(float3(1.00, 0.88, 0.72), float3(1.25, 0.98, 0.64), Rnd);
            float3 nightBio = lerp(float3(0.16, 1.12, 1.25), float3(0.48, 0.88, 1.35), frac(Rnd * 3.7));
            float3 nightGold = float3(1.15, 0.96, 0.45);
            nightBio = lerp(nightBio, nightGold, smoothstep(0.84, 0.98, Rnd));
            float3 baseCol = lerp(dayMote, duskMote, saturate(DuskF));
            return lerp(baseCol * 1.15, nightBio * (2.25 + BioB * 0.65), saturate(NightF)) * tw;
        """
    else:
        s_code = "return float3(0.62, 0.90, 0.96);"
    s_col = make_custom(snow, s_code, unreal.CustomMaterialOutputType.CMOT_FLOAT3, s_conns)
    s_op = make_custom(
        snow,
        """
            float r = length(UV - 0.5) * 2.0;
            float bokeh = pow(saturate(1.0 - r), 1.45) * (0.72 + 0.45 * smoothstep(0.45, 0.08, r));
            float underWater = smoothstep(96.0, 68.0, WorldPos.z);
            float distCam = length(WorldPos - CamPos);
            float nearFade = smoothstep(32.0, 95.0, distCam);
            float farFade = 1.0 - smoothstep(460.0, 680.0, distCam);
            float tw = 0.72 + 0.28 * sin(PhaseTime * 2.5 + Rnd * 37.0);
            return saturate(bokeh * underWater * nearFade * farFade * tw * 0.88);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("UV", suv, ""), ("WorldPos", swp, ""), ("CamPos", scam, ""), ("PhaseTime", stm, ""), ("Rnd", spr, "")],
    )
    EDITOR.connect_material_property(s_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDITOR.connect_material_property(s_op, "", unreal.MaterialProperty.MP_OPACITY)
    finish(snow)


def build_phase5_niagara_vfx_suite(env_mpc=None):
    """Phase 5 (#174-#175): 6 Custom GPU Fluid Sprite Shaders + 6 Stateless Lightweight UE 5.8 UNiagaraSystem assets in /Game/Imported/VFX/."""
    vfx_dir = "/Game/Imported/VFX"

    def make_niagara_mat(name):
        m = new_material(name)
        EDITOR.delete_all_material_expressions(m)
        m.set_editor_property("blend_mode", unreal.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
        m.set_editor_property("two_sided", True)
        m.set_editor_property("used_with_nanite", False)
        m.set_editor_property("used_with_niagara_sprites", True)
        return m

    def view_axis_ws(mat, vec_rgb):
        c = EDITOR.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector)
        c.set_editor_property("constant", unreal.LinearColor(vec_rgb[0], vec_rgb[1], vec_rgb[2], 1.0))
        tr = EDITOR.create_material_expression(mat, unreal.MaterialExpressionTransform)
        tr.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_VIEW)
        tr.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
        EDITOR.connect_material_expressions(c, "", tr, "")
        return tr

    # 1. M_VfxBreachSpray — Sunlit White-Turquoise Water Spray & Foaming Breach Cone
    m_breach = make_niagara_mat("M_VfxBreachSpray")
    uv = EDITOR.create_material_expression(m_breach, unreal.MaterialExpressionTextureCoordinate)
    pc = EDITOR.create_material_expression(m_breach, unreal.MaterialExpressionParticleColor)
    pr = EDITOR.create_material_expression(m_breach, unreal.MaterialExpressionParticleRandom)
    wp = EDITOR.create_material_expression(m_breach, unreal.MaterialExpressionWorldPosition)
    tm = EDITOR.create_material_expression(m_breach, unreal.MaterialExpressionTime)
    cr = view_axis_ws(m_breach, (1.0, 0.0, 0.0))
    cu = view_axis_ws(m_breach, (0.0, 1.0, 0.0))
    sc = mpc_scalar(m_breach, env_mpc, "PlayerScaleFactor")
    nf = mpc_scalar(m_breach, env_mpc, "NightFactor")
    df = mpc_scalar(m_breach, env_mpc, "DuskFactor")
    b_wpo = make_custom(
        m_breach,
        """
            float lifeT = saturate(1.0 - AlphaIn);
            float scaleF = clamp(ScaleF, 0.75, 4.5);
            float expand = lerp(22.0, 58.0, lifeT) * scaleF * lerp(0.75, 1.35, Rnd);
            float stretch = lerp(1.35, 2.0, 1.0 - lifeT);
            // Match UE sprite top-down UV (UV.y=0 is +CamUp!) and hold plume lushly near waterline!
            float ang = Rnd * 6.28318;
            float radFlare = lerp(12.0, 82.0, sqrt(lifeT)) * scaleF;
            float3 plumeHold = float3(cos(ang) * radFlare, sin(ang) * radFlare, -lifeT * 185.0);
            float3 bill = normalize(CamRight) * ((UV.x - 0.5) * expand)
                        + normalize(CamUp)    * ((0.5 - UV.y) * expand * stretch);
            return plumeHold + bill;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("Rnd", pr, ""), ("ScaleF", sc, ""), ("CamRight", cr, ""), ("CamUp", cu, "")],
    )
    b_col = make_custom(
        m_breach,
        """
            float r = length((UV - 0.5) * float2(1.4, 1.0)) * 2.0;
            float core = smoothstep(0.95, 0.12, r);
            float3 dayFoam = lerp(float3(0.68, 0.94, 0.98), float3(1.05, 1.08, 1.12), core);
            float3 duskFoam = lerp(float3(0.88, 0.80, 0.72), float3(1.15, 0.96, 0.76), core);
            float3 nightFoam = lerp(float3(0.18, 0.72, 0.92), float3(0.58, 0.96, 1.08), core);
            return lerp(lerp(dayFoam, duskFoam, saturate(DuskF)), nightFoam, saturate(NightF));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("NightF", nf, ""), ("DuskF", df, "")],
    )
    b_op = make_custom(
        m_breach,
        """
            float2 d = (UV - 0.5) * float2(1.45, 1.0);
            float r = length(d) * 2.0;
            float wisp = 0.72 + 0.28 * sin(UV.x * 16.0 + Rnd * 22.0 + PhaseTime * 4.0) * cos(UV.y * 14.0 - Rnd * 17.0);
            float mask = pow(saturate(1.0 - r), 1.85) * wisp;
            float lifeFade = smoothstep(0.0, 0.18, AlphaIn) * saturate(AlphaIn * 1.15);
            return saturate(mask * lifeFade * 0.86);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("Rnd", pr, ""), ("PhaseTime", tm, "")],
    )
    EDITOR.connect_material_property(b_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    EDITOR.connect_material_property(b_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDITOR.connect_material_property(b_op, "", unreal.MaterialProperty.MP_OPACITY)
    finish(m_breach)

    # 2. M_VfxAirDroplet — Sparkling Silver-White Airborne Droplet Trail shed off breaching fish
    m_drop = make_niagara_mat("M_VfxAirDroplet")
    uv = EDITOR.create_material_expression(m_drop, unreal.MaterialExpressionTextureCoordinate)
    pc = EDITOR.create_material_expression(m_drop, unreal.MaterialExpressionParticleColor)
    pr = EDITOR.create_material_expression(m_drop, unreal.MaterialExpressionParticleRandom)
    cr = view_axis_ws(m_drop, (1.0, 0.0, 0.0))
    cu = view_axis_ws(m_drop, (0.0, 1.0, 0.0))
    sc = mpc_scalar(m_drop, env_mpc, "PlayerScaleFactor")
    nf = mpc_scalar(m_drop, env_mpc, "NightFactor")
    df = mpc_scalar(m_drop, env_mpc, "DuskFactor")
    d_wpo = make_custom(
        m_drop,
        """
            float lifeT = saturate(1.0 - AlphaIn);
            float scaleF = clamp(ScaleF, 0.75, 4.5);
            float sz = lerp(4.0, 9.5, Rnd) * scaleF * lerp(1.0, 0.55, lifeT);
            float3 bill = normalize(CamRight) * ((UV.x - 0.5) * sz)
                        + normalize(CamUp)    * ((0.5 - UV.y) * sz * 1.45);
            float ang = Rnd * 6.28318;
            float spread = (16.0 + 46.0 * lifeT) * scaleF;
            float3 shed = float3(cos(ang) * spread, sin(ang) * spread, -lifeT * 260.0 - lifeT * lifeT * 220.0);
            return bill + shed;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("Rnd", pr, ""), ("ScaleF", sc, ""), ("CamRight", cr, ""), ("CamUp", cu, "")],
    )
    d_col = make_custom(
        m_drop,
        """
            float2 p = (UV - 0.5) * float2(1.5, 1.0);
            float spec = smoothstep(0.42, 0.06, length(p - float2(-0.14, -0.18)));
            float3 dayDrop = lerp(float3(0.76, 0.96, 1.02), float3(1.35, 1.40, 1.45), spec);
            float3 duskDrop = lerp(float3(0.95, 0.84, 0.72), float3(1.40, 1.16, 0.86), spec);
            float3 nightDrop = lerp(float3(0.24, 0.82, 1.02), float3(0.78, 1.18, 1.32), spec);
            return lerp(lerp(dayDrop, duskDrop, saturate(DuskF)), nightDrop, saturate(NightF));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("NightF", nf, ""), ("DuskF", df, "")],
    )
    d_op = make_custom(
        m_drop,
        """
            float2 p = (UV - 0.5) * float2(1.65, 1.0);
            float r = length(p) * 2.0;
            float bead = smoothstep(1.0, 0.25, r);
            float lifeFade = smoothstep(0.0, 0.22, AlphaIn) * saturate(AlphaIn * 1.25);
            return saturate(bead * lifeFade * 0.92);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("UV", uv, ""), ("AlphaIn", pc, "A")],
    )
    EDITOR.connect_material_property(d_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    EDITOR.connect_material_property(d_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDITOR.connect_material_property(d_op, "", unreal.MaterialProperty.MP_OPACITY)
    finish(m_drop)

    # 3. M_VfxSplashCrown — Surface Impact Splash Crown Ring + Swirling Underwater Bubble Vortex!
    m_crown = make_niagara_mat("M_VfxSplashCrown")
    uv = EDITOR.create_material_expression(m_crown, unreal.MaterialExpressionTextureCoordinate)
    pc = EDITOR.create_material_expression(m_crown, unreal.MaterialExpressionParticleColor)
    pr = EDITOR.create_material_expression(m_crown, unreal.MaterialExpressionParticleRandom)
    wp = EDITOR.create_material_expression(m_crown, unreal.MaterialExpressionWorldPosition)
    tm = EDITOR.create_material_expression(m_crown, unreal.MaterialExpressionTime)
    cr = view_axis_ws(m_crown, (1.0, 0.0, 0.0))
    cu = view_axis_ws(m_crown, (0.0, 1.0, 0.0))
    sc = mpc_scalar(m_crown, env_mpc, "PlayerScaleFactor")
    nf = mpc_scalar(m_crown, env_mpc, "NightFactor")
    df = mpc_scalar(m_crown, env_mpc, "DuskFactor")
    c_wpo = make_custom(
        m_crown,
        """
            float lifeT = saturate(1.0 - AlphaIn);
            float scaleF = clamp(ScaleF, 0.75, 4.5);
            float isCrown = step(92.0, WorldPos.z);
            float ang = Rnd * 6.28318 + lifeT * (1.0 - isCrown) * 5.2;
            float ringRad = lerp(26.0, isCrown > 0.5 ? 128.0 : 58.0, sqrt(lifeT)) * scaleF;
            // Hold sunlit foaming splash crown visibly near Z=100..220 while underwater vortex bubbles spiral upward!
            float crownZ = sin(lifeT * 3.14159) * 58.0 * scaleF - lifeT * 195.0;
            float3 radial = float3(cos(ang) * ringRad, sin(ang) * ringRad,
                                   isCrown > 0.5 ? crownZ : (lifeT * 125.0));
            float sz = isCrown > 0.5 ? lerp(32.0, 74.0, lifeT) * scaleF : lerp(7.0, 14.5, Rnd) * scaleF;
            // Match UE sprite top-down UV (0.5 - UV.y along +CamUp) so bubbles stay 100% round spheres!
            float3 bill = normalize(CamRight) * ((UV.x - 0.5) * sz)
                        + normalize(CamUp)    * ((0.5 - UV.y) * sz * (isCrown > 0.5 ? 1.25 : 1.0));
            return radial + bill;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("Rnd", pr, ""), ("WorldPos", wp, ""), ("ScaleF", sc, ""), ("CamRight", cr, ""), ("CamUp", cu, "")],
    )
    c_col = make_custom(
        m_crown,
        """
            float r = length(UV - 0.5) * 2.0;
            float isCrown = smoothstep(84.0, 106.0, WorldPos.z);
            float bubbleRim = pow(saturate(r), 1.8) * smoothstep(1.0, 0.78, r);
            float bubbleSpec = smoothstep(0.32, 0.06, length((UV - 0.5) - float2(-0.18, -0.18)));
            float3 foamCol = lerp(float3(0.62, 0.94, 0.98), float3(1.08, 1.10, 1.14), smoothstep(0.9, 0.15, r));
            float3 vortexCol = float3(0.55, 0.95, 1.02) * (0.45 + 0.95 * bubbleRim) + float3(1.15, 1.25, 1.30) * bubbleSpec;
            float3 dayCol = lerp(vortexCol, foamCol, isCrown);
            float3 duskTint = lerp(dayCol, dayCol * float3(1.14, 0.92, 0.74), saturate(DuskF) * 0.75);
            return lerp(duskTint, dayCol * float3(0.38, 0.88, 1.12), saturate(NightF));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("WorldPos", wp, ""), ("NightF", nf, ""), ("DuskF", df, "")],
    )
    c_op = make_custom(
        m_crown,
        """
            float r = length(UV - 0.5) * 2.0;
            float isCrown = smoothstep(84.0, 106.0, WorldPos.z);
            float wisp = 0.72 + 0.28 * sin(UV.x * 14.0 + Rnd * 19.0 + PhaseTime * 3.0) * cos(UV.y * 12.0 - Rnd * 11.0);
            float crownMask = pow(saturate(1.0 - r), 1.6) * wisp * 0.84;
            float bubbleMask = (0.18 + 0.78 * pow(saturate(r), 2.0)) * smoothstep(1.0, 0.80, r);
            float lifeFade = smoothstep(0.0, 0.16, AlphaIn) * saturate(AlphaIn * 1.15);
            return saturate(lerp(bubbleMask, crownMask, isCrown) * lifeFade);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("Rnd", pr, ""), ("WorldPos", wp, ""), ("PhaseTime", tm, "")],
    )
    EDITOR.connect_material_property(c_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    EDITOR.connect_material_property(c_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDITOR.connect_material_property(c_op, "", unreal.MaterialProperty.MP_OPACITY)
    finish(m_crown)

    # 4. M_VfxTailBubble — Delicate Glassy Fresnel Underwater Tail Bubbles (replaces static Sphere bubbles!)
    m_bub = make_niagara_mat("M_VfxTailBubble")
    uv = EDITOR.create_material_expression(m_bub, unreal.MaterialExpressionTextureCoordinate)
    pc = EDITOR.create_material_expression(m_bub, unreal.MaterialExpressionParticleColor)
    pr = EDITOR.create_material_expression(m_bub, unreal.MaterialExpressionParticleRandom)
    wp = EDITOR.create_material_expression(m_bub, unreal.MaterialExpressionWorldPosition)
    tm = EDITOR.create_material_expression(m_bub, unreal.MaterialExpressionTime)
    cr = view_axis_ws(m_bub, (1.0, 0.0, 0.0))
    cu = view_axis_ws(m_bub, (0.0, 1.0, 0.0))
    sc = mpc_scalar(m_bub, env_mpc, "PlayerScaleFactor")
    nf = mpc_scalar(m_bub, env_mpc, "NightFactor")
    tb_wpo = make_custom(
        m_bub,
        """
            float lifeT = saturate(1.0 - AlphaIn);
            float scaleF = clamp(ScaleF, 0.75, 3.5);
            float sz = lerp(3.6, 9.6, Rnd) * scaleF * lerp(0.85, 1.20, lifeT);
            float wobX = sin(PhaseTime * 6.5 + Rnd * 31.0) * 14.0 * lifeT;
            float wobY = cos(PhaseTime * 5.8 + Rnd * 23.0) * 14.0 * lifeT;
            // Cancel fountain air gravity so underwater tail bubbles buoyantly rise toward Snell's Window!
            float riseZ = lifeT * lifeT * 520.0 + lifeT * 110.0;
            float3 bill = normalize(CamRight) * ((UV.x - 0.5) * sz)
                        + normalize(CamUp)    * ((0.5 - UV.y) * sz);
            return float3(wobX, wobY, riseZ) + bill;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("Rnd", pr, ""), ("PhaseTime", tm, ""), ("ScaleF", sc, ""), ("CamRight", cr, ""), ("CamUp", cu, "")],
    )
    tb_col = make_custom(
        m_bub,
        """
            float2 p = UV - 0.5;
            float r = length(p) * 2.0;
            float rim = pow(saturate(r), 2.1);
            float spec = smoothstep(0.28, 0.04, length(p - float2(-0.18, -0.18)));
            float3 dayB = float3(0.66, 0.95, 1.00) * (0.32 + 0.92 * rim) + float3(1.25, 1.32, 1.36) * spec;
            float3 nightB = float3(0.24, 0.88, 1.05) * (0.35 + 0.90 * rim) + float3(0.85, 1.15, 1.28) * spec;
            return lerp(dayB, nightB, saturate(NightF));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("NightF", nf, "")],
    )
    tb_op = make_custom(
        m_bub,
        """
            float r = length(UV - 0.5) * 2.0;
            float circle = smoothstep(1.0, 0.82, r);
            float glass = 0.14 + 0.78 * pow(saturate(r), 2.0);
            float underWater = smoothstep(102.0, 86.0, WorldPos.z);
            float lifeFade = smoothstep(0.0, 0.20, AlphaIn) * saturate(AlphaIn * 1.2);
            return saturate(circle * glass * underWater * lifeFade * 0.88);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("WorldPos", wp, "")],
    )
    EDITOR.connect_material_property(tb_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    EDITOR.connect_material_property(tb_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDITOR.connect_material_property(tb_op, "", unreal.MaterialProperty.MP_OPACITY)
    finish(m_bub)

    # 5. M_VfxPlankton — Near-Camera Niagara Bioluminescent Plankton & Micro-Current Spores
    m_plk = make_niagara_mat("M_VfxPlankton")
    uv = EDITOR.create_material_expression(m_plk, unreal.MaterialExpressionTextureCoordinate)
    pc = EDITOR.create_material_expression(m_plk, unreal.MaterialExpressionParticleColor)
    pr = EDITOR.create_material_expression(m_plk, unreal.MaterialExpressionParticleRandom)
    wp = EDITOR.create_material_expression(m_plk, unreal.MaterialExpressionWorldPosition)
    tm = EDITOR.create_material_expression(m_plk, unreal.MaterialExpressionTime)
    cr = view_axis_ws(m_plk, (1.0, 0.0, 0.0))
    cu = view_axis_ws(m_plk, (0.0, 1.0, 0.0))
    nf = mpc_scalar(m_plk, env_mpc, "NightFactor")
    bb = mpc_scalar(m_plk, env_mpc, "BiolumBoost")
    pk_wpo = make_custom(
        m_plk,
        """
            float lifeT = saturate(1.0 - AlphaIn);
            float ang = Rnd * 6.28318;
            float rad = 110.0 + frac(Rnd * 7.13) * 340.0;
            // Cancel FountainLightweight upward ballistic launch so bioluminescent plankton hover weightlessly underwater!
            float zCancel = -lifeT * 380.0;
            float3 drift = float3(
                cos(ang) * rad + sin(PhaseTime * 0.9 + Rnd * 29.0) * 28.0,
                sin(ang) * rad + cos(PhaseTime * 0.8 + Rnd * 19.0) * 28.0,
                (frac(Rnd * 13.7) - 0.5) * 220.0 + zCancel
            );
            float sz = lerp(3.4, 7.6, Rnd);
            float3 bill = normalize(CamRight) * ((UV.x - 0.5) * sz)
                        + normalize(CamUp)    * ((0.5 - UV.y) * sz);
            return drift + bill;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("Rnd", pr, ""), ("PhaseTime", tm, ""), ("CamRight", cr, ""), ("CamUp", cu, "")],
    )
    pk_col = make_custom(
        m_plk,
        """
            float tw = 0.68 + 0.32 * sin(PhaseTime * 3.4 + Rnd * 45.0);
            float3 dayP = lerp(float3(0.72, 0.98, 1.02), float3(1.10, 1.00, 0.76), smoothstep(0.62, 0.98, Rnd));
            float3 nightP = lerp(float3(0.18, 1.15, 1.25), float3(0.55, 0.88, 1.35), frac(Rnd * 4.3)) * (2.10 + BioB * 0.65);
            return lerp(dayP, nightP, saturate(NightF)) * tw;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("PhaseTime", tm, ""), ("Rnd", pr, ""), ("NightF", nf, ""), ("BioB", bb, "")],
    )
    pk_op = make_custom(
        m_plk,
        """
            float r = length(UV - 0.5) * 2.0;
            float bokeh = pow(saturate(1.0 - r), 1.6);
            float underWater = smoothstep(96.0, 68.0, WorldPos.z);
            float lifeFade = sin(saturate(AlphaIn) * 3.14159);
            return saturate(bokeh * underWater * lifeFade * 0.85);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("WorldPos", wp, "")],
    )
    EDITOR.connect_material_property(pk_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    EDITOR.connect_material_property(pk_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDITOR.connect_material_property(pk_op, "", unreal.MaterialProperty.MP_OPACITY)
    finish(m_plk)

    # 6. M_VfxBloodScale — Volumetric Soft Crimson Blood Mist (58%) + Spinning Iridescent Fish Scales (42%)!
    m_bld = make_niagara_mat("M_VfxBloodScale")
    uv = EDITOR.create_material_expression(m_bld, unreal.MaterialExpressionTextureCoordinate)
    pc = EDITOR.create_material_expression(m_bld, unreal.MaterialExpressionParticleColor)
    pr = EDITOR.create_material_expression(m_bld, unreal.MaterialExpressionParticleRandom)
    tm = EDITOR.create_material_expression(m_bld, unreal.MaterialExpressionTime)
    cr = view_axis_ws(m_bld, (1.0, 0.0, 0.0))
    cu = view_axis_ws(m_bld, (0.0, 1.0, 0.0))
    sc = mpc_scalar(m_bld, env_mpc, "PlayerScaleFactor")
    nf = mpc_scalar(m_bld, env_mpc, "NightFactor")
    bs_wpo = make_custom(
        m_bld,
        """
            float lifeT = saturate(1.0 - AlphaIn);
            float scaleF = clamp(ScaleF, 0.75, 4.0);
            float isScale = step(0.58, Rnd);
            float angA = Rnd * 6.28318;
            float angB = frac(Rnd * 11.37) * 6.28318;
            // Damped 3D underwater bloom: blood clouds expand smoothly in water, scales flutter & drift outward!
            float spread = (isScale > 0.5 ? lerp(12.0, 68.0, sqrt(lifeT)) : lerp(8.0, 42.0, sqrt(lifeT))) * scaleF;
            float3 bloom = float3(
                cos(angA) * sin(angB) * spread,
                sin(angA) * sin(angB) * spread,
                cos(angB) * spread * 0.65 + lifeT * lifeT * (isScale > 0.5 ? 210.0 : 340.0)
            );
            float sz = isScale > 0.5
                ? (lerp(5.5, 10.5, frac(Rnd * 5.7)) * scaleF)
                : (lerp(20.0, 50.0, lifeT) * scaleF * lerp(0.8, 1.3, Rnd));
            float3 bill = normalize(CamRight) * ((UV.x - 0.5) * sz)
                        + normalize(CamUp)    * ((0.5 - UV.y) * sz);
            return bloom + bill;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("Rnd", pr, ""), ("ScaleF", sc, ""), ("CamRight", cr, ""), ("CamUp", cu, "")],
    )
    bs_col = make_custom(
        m_bld,
        """
            float isScale = step(0.58, Rnd);
            float r = length(UV - 0.5) * 2.0;
            // Volumetric soft crimson underwater blood cloud (deep oceanic ruby fading into dark wine)
            float3 bloodCol = lerp(float3(0.58, 0.045, 0.058), float3(0.24, 0.015, 0.028), saturate(r * 0.85));
            // Sparkling spinning iridescent reef fish scales (flashing pearl silver + turquoise + warm coral gold)
            float flash = pow(0.5 + 0.5 * sin(PhaseTime * 11.5 + Rnd * 53.0), 3.0);
            float3 scaleTint = lerp(float3(0.72, 0.92, 0.98), float3(1.00, 0.82, 0.54), frac(Rnd * 7.3));
            float3 scaleCol = scaleTint * (0.65 + 1.45 * flash);
            float3 finalCol = lerp(bloodCol, scaleCol, isScale);
            return lerp(finalCol, finalCol * float3(0.55, 0.72, 0.90), saturate(NightF) * 0.65);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("Rnd", pr, ""), ("PhaseTime", tm, ""), ("NightF", nf, "")],
    )
    bs_op = make_custom(
        m_bld,
        """
            float isScale = step(0.58, Rnd);
            float2 p = UV - 0.5;
            // Organic billowing blood cloud alpha (multi-lobe soft puff — zero hard sphere edges!)
            float r = length(p) * 2.0;
            float puff = 0.74 + 0.26 * sin(p.x * 16.0 + Rnd * 27.0) * cos(p.y * 16.0 - Rnd * 19.0);
            float bloodMask = pow(saturate(1.0 - r), 2.15) * puff * 0.56;
            // Crisp tumbling diamond-oval fish scale silhouette
            float spin = PhaseTime * 7.5 + Rnd * 33.0;
            float cs = cos(spin), sn = sin(spin);
            float2 rp = float2(p.x * cs - p.y * sn, p.x * sn + p.y * cs);
            float flipW = max(0.24, abs(cos(spin * 1.4)));
            float scaleDist = (abs(rp.x) / flipW + abs(rp.y) * 1.35) * 2.4;
            float scaleMask = smoothstep(1.0, 0.58, scaleDist) * 0.92;
            float lifeFade = smoothstep(0.0, 0.20, AlphaIn) * saturate(AlphaIn * 1.15);
            return saturate(lerp(bloodMask, scaleMask, isScale) * lifeFade);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("UV", uv, ""), ("AlphaIn", pc, "A"), ("Rnd", pr, ""), ("PhaseTime", tm, "")],
    )
    EDITOR.connect_material_property(bs_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    EDITOR.connect_material_property(bs_col, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    EDITOR.connect_material_property(bs_op, "", unreal.MaterialProperty.MP_OPACITY)
    finish(m_bld)

    # 7. Duplicate & Configure all 6 Real UE 5.8 GPU Stateless Lightweight Niagara Systems in /Game/Imported/VFX/!
    niagara_specs = [
        ("NS_SurfaceBreachBurst",   "/Niagara/DefaultAssets/Templates/Systems/DirectionalBurstLightweight", "DirectionalBurst_1", m_breach, unreal.NiagaraSpriteAlignment.VELOCITY_ALIGNED, 650.0),
        ("NS_AirborneDropletTrail", "/Niagara/DefaultAssets/Templates/Systems/FountainLightweight",         "Fountain_1",         m_drop,   unreal.NiagaraSpriteAlignment.VELOCITY_ALIGNED, 550.0),
        ("NS_SplashReentryCrown",   "/Niagara/DefaultAssets/Templates/Systems/DirectionalBurstLightweight", "DirectionalBurst_1", m_crown,  unreal.NiagaraSpriteAlignment.UNALIGNED,        800.0),
        ("NS_TailBubbleRibbon",     "/Niagara/DefaultAssets/Templates/Systems/FountainLightweight",         "Fountain_1",         m_bub,    unreal.NiagaraSpriteAlignment.UNALIGNED,        500.0),
        ("NS_MarineSnowPlankton",   "/Niagara/DefaultAssets/Templates/Systems/FountainLightweight",         "Fountain_1",         m_plk,    unreal.NiagaraSpriteAlignment.UNALIGNED,       1200.0),
        ("NS_CombatBloodScaleBurst","/Niagara/DefaultAssets/Templates/Systems/DirectionalBurstLightweight", "DirectionalBurst_1", m_bld,    unreal.NiagaraSpriteAlignment.UNALIGNED,        550.0),
    ]
    for ns_name, tpl_path, em_subname, mat_asset, align_mode, bound_ext in niagara_specs:
        dst_pkg = f"{vfx_dir}/{ns_name}"
        if ASSETS.does_asset_exist(dst_pkg):
            ASSETS.delete_asset(dst_pkg)
        ns_sys = ASSETS.duplicate_asset(tpl_path, dst_pkg)
        if ns_sys is None:
            raise RuntimeError(f"Failed to duplicate Niagara template {tpl_path} -> {dst_pkg}")
        em = unreal.find_object(ns_sys, em_subname)
        rend = unreal.find_object(em, "Renderer") if em else None
        if rend is None:
            raise RuntimeError(f"Missing Stateless Renderer subobject on {dst_pkg}")
        rend.set_editor_property("material", mat_asset)
        rend.set_editor_property("alignment", align_mode)
        ns_sys.set_editor_property(
            "fixed_bounds",
            unreal.Box(unreal.Vector(-bound_ext, -bound_ext, -bound_ext), unreal.Vector(bound_ext, bound_ext, bound_ext)),
        )
        ASSETS.save_loaded_asset(ns_sys)
    unreal.log("PHASE5_NIAGARA_VFX_READY (6 GPU Stateless Systems + 6 Custom Shaders)")


# ============================================================================
# Subnautica-2 Photoreal Seabed Sand, Triplanar Karst Rock, Subsurface Coral & Kelp
# ============================================================================

def build_seabed_sand_material(sand_albedo, sand_normal, sand_orm, rock_albedo, rock_normal, coral_albedo, caustics_tex, env_mpc=None):
    """3-Layer RVT-style Photoreal Seabed (#140): dual-scale rippled sand + crushed coral rubble (VCol.r) + exposed karst slope bedrock + optical caustics & night phytoplankton glow!"""
    material = new_material("M_NurseryReefSand")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("used_with_nanite", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS)
    vc = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexColor)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    uv_detail = make_custom(
        material, "return WorldPos.xy * 0.0024;",
        unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")],
    )
    uv_macro = make_custom(
        material,
        "return float2(WorldPos.x * 0.79 - WorldPos.y * 0.61, WorldPos.x * 0.61 + WorldPos.y * 0.79) * 0.00064;",
        unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")],
    )
    uv_rubble = make_custom(
        material, "return WorldPos.xy * 0.0046;",
        unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")],
    )

    alb_d = sample_tex(material, sand_albedo, uv_detail, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    alb_m = sample_tex(material, sand_albedo, uv_macro, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    nrm_d = sample_tex(material, sand_normal, uv_detail, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    nrm_m = sample_tex(material, sand_normal, uv_macro, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    orm_d = sample_tex(material, sand_orm, uv_detail, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    r_alb = sample_tex(material, rock_albedo, uv_rubble, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    r_nrm = sample_tex(material, rock_normal, uv_rubble, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    c_alb = sample_tex(material, coral_albedo, uv_rubble, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

    base_col = make_custom(
        material,
        """
            float blend = 0.5 + 0.35 * sin(WorldPos.x * 0.0014 + cos(WorldPos.y * 0.0012) * 1.8);
            float3 sand = lerp(DetailAlb, MacroAlb, blend * 0.55);

            // Layer 2: Crushed coral rubble, shell hash & scour gravel around reef outcrops (VertexColor.r)
            float rubbleMask = saturate(VCol.r * 1.15 + smoothstep(0.68, 0.92, sin(WorldPos.x * 0.0035) * cos(WorldPos.y * 0.0031)) * 0.22);
            float3 rubbleCol = lerp(RockAlb * float3(1.18, 1.12, 0.96), CoralAlb * float3(0.95, 0.86, 0.74), 0.38);
            sand = lerp(sand, rubbleCol, rubbleMask * 0.62);

            // Layer 3: Exposed weathered limestone strata on steeper ridge & trench slopes!
            float slopeMask = saturate((1.0 - smoothstep(0.76, 0.94, WorldNormal.z)) * 1.45 + VCol.g * 0.65);
            sand = lerp(sand, RockAlb * float3(0.92, 0.96, 0.90), slopeMask * 0.72);

            // Natural depth absorption: sunlit warm coral sand -> turquoise mid-lagoon -> sapphire abyss
            float shallow = smoothstep(-820.0, -340.0, WorldPos.z);
            float abyss = smoothstep(-820.0, -1240.0, WorldPos.z);
            float3 shallowTint = float3(1.06, 0.98, 0.86);
            float3 midTint     = float3(0.46, 0.78, 0.82);
            float3 abyssTint   = float3(0.16, 0.34, 0.58);
            float3 depthTint = lerp(midTint, shallowTint, shallow);
            depthTint = lerp(depthTint, abyssTint, abyss);
            return sand * depthTint;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("DetailAlb", alb_d, ""), ("MacroAlb", alb_m, ""), ("RockAlb", r_alb, ""),
         ("CoralAlb", c_alb, ""), ("VCol", vc, ""), ("WorldPos", wp, ""), ("WorldNormal", wn, "")],
    )
    normal_blend = make_custom(
        material,
        """
            float3 sandN = normalize(float3(DetailN.xy * 0.85 + MacroN.xy * 0.44, DetailN.z * MacroN.z));
            float rocky = saturate(VCol.r * 0.65 + (1.0 - smoothstep(0.76, 0.94, WorldNormal.z)));
            return normalize(lerp(sandN, RockN, rocky * 0.65));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("DetailN", nrm_d, ""), ("MacroN", nrm_m, ""), ("RockN", r_nrm, ""), ("VCol", vc, ""), ("WorldNormal", wn, "")],
    )
    rough_expr = make_custom(
        material, "return lerp(0.54, 0.86, ORM.g);",
        unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("ORM", orm_d, "")],
    )
    ao_expr = make_custom(
        material, "return lerp(0.70, 1.0, ORM.r);",
        unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("ORM", orm_d, "")],
    )

    sand_bio = None
    if env_mpc is not None:
        sand_bio = make_custom(
            material,
            """
                float nf = saturate(NightF);
                float wave = pow(saturate(0.5 + 0.5 * sin(WorldPos.x * 0.011 + PhaseTime * 0.7) * cos(WorldPos.y * 0.011 - PhaseTime * 0.55)), 4.0);
                float mask = saturate(VCol.r * 0.8 + 0.25) * wave * nf * BioB;
                return float3(0.06, 0.58, 0.72) * (mask * 0.18);
            """,
            unreal.CustomMaterialOutputType.CMOT_FLOAT3,
            [("WorldPos", wp, ""), ("PhaseTime", tm, ""), ("VCol", vc, ""),
             ("NightF", mpc_scalar(material, env_mpc, "NightFactor"), ""),
             ("BioB", mpc_scalar(material, env_mpc, "BiolumBoost"), "")],
        )
    caustics = build_voronoi_caustics_expr(material, caustics_tex, strength=1.22, scale=0.00145,
                                           extra_emissive_expr=sand_bio, env_mpc=env_mpc)

    EDITOR.connect_material_property(base_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(normal_blend, "", unreal.MaterialProperty.MP_NORMAL)
    EDITOR.connect_material_property(rough_expr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    ao_prop = find_material_property("MP_AMBIENT_OCCLUSION")
    if ao_prop is not None:
        EDITOR.connect_material_property(ao_expr, "", ao_prop)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=0.58)
    EDITOR.connect_material_property(caustics, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return finish(material)


def build_triplanar_limestone_material(rock_albedo, rock_normal, rock_orm, sand_albedo, caustics_tex, env_mpc=None):
    """World-space Triplanar Megascans-grade karst reef rock + warm coral-sand top dusting (grounds boulders & pebbles naturally!) + caustics."""
    material = new_material("M_NurseryLimestone")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("used_with_nanite", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS)

    uv_xy = make_custom(material, "return WorldPos.xy * 0.0036;",
                        unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")])
    uv_xz = make_custom(material, "return WorldPos.xz * 0.0036;",
                        unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")])
    uv_yz = make_custom(material, "return WorldPos.yz * 0.0036;",
                        unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")])

    alb_xy = sample_tex(material, rock_albedo, uv_xy, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    alb_xz = sample_tex(material, rock_albedo, uv_xz, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    alb_yz = sample_tex(material, rock_albedo, uv_yz, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    sand_xy = sample_tex(material, sand_albedo, uv_xy, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

    nrm_xy = sample_tex(material, rock_normal, uv_xy, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    nrm_xz = sample_tex(material, rock_normal, uv_xz, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    nrm_yz = sample_tex(material, rock_normal, uv_yz, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)

    orm_xy = sample_tex(material, rock_orm, uv_xy, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    orm_xz = sample_tex(material, rock_orm, uv_xz, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)

    base_col = make_custom(
        material,
        """
            float3 w = pow(abs(normalize(WorldNormal)), 4.0);
            w /= max(w.x + w.y + w.z, 0.0001);
            float3 rock = (AlbYZ * w.x + AlbXZ * w.y + AlbXY * w.z) * 1.32 + float3(0.05, 0.06, 0.055);
            // Warm coral-sand settlement & sunlit reef algae dusting on upper ledges (eliminates dark black pebbles!)
            float topMask = smoothstep(0.32, 0.85, WorldNormal.z);
            float shallow = smoothstep(-1150.0, -320.0, WorldPos.z);
            float3 warmDust = lerp(SandXY * float3(0.95, 0.90, 0.78), float3(0.24, 0.42, 0.30), 0.28);
            rock = lerp(rock, warmDust, topMask * 0.48);
            return lerp(rock * float3(0.55, 0.80, 1.10), rock * 1.08, shallow);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("AlbXY", alb_xy, ""), ("AlbXZ", alb_xz, ""), ("AlbYZ", alb_yz, ""),
         ("SandXY", sand_xy, ""), ("WorldNormal", wn, ""), ("WorldPos", wp, "")],
    )
    tri_norm = make_custom(
        material,
        """
            float3 w = pow(abs(normalize(WorldNormal)), 4.0);
            w /= max(w.x + w.y + w.z, 0.0001);
            float3 n = NrmYZ * w.x + NrmXZ * w.y + NrmXY * w.z;
            return normalize(float3(n.xy * 1.32, max(0.25, n.z)));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("NrmXY", nrm_xy, ""), ("NrmXZ", nrm_xz, ""), ("NrmYZ", nrm_yz, ""), ("WorldNormal", wn, "")],
    )
    rough_expr = make_custom(
        material,
        "float m = lerp(OrmXZ.g, OrmXY.g, abs(WorldNormal.z)); return lerp(0.42, 0.84, m);",
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("OrmXY", orm_xy, ""), ("OrmXZ", orm_xz, ""), ("WorldNormal", wn, "")],
    )
    ao_expr = make_custom(
        material,
        "return lerp(0.68, 1.0, lerp(OrmXZ.r, OrmXY.r, abs(WorldNormal.z)));",
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("OrmXY", orm_xy, ""), ("OrmXZ", orm_xz, ""), ("WorldNormal", wn, "")],
    )
    caustics = build_voronoi_caustics_expr(material, caustics_tex, strength=0.92, scale=0.00165, env_mpc=env_mpc)

    EDITOR.connect_material_property(base_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(tri_norm, "", unreal.MaterialProperty.MP_NORMAL)
    EDITOR.connect_material_property(rough_expr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    ao_prop = find_material_property("MP_AMBIENT_OCCLUSION")
    if ao_prop is not None:
        EDITOR.connect_material_property(ao_expr, "", ao_prop)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=0.66)
    EDITOR.connect_material_property(caustics, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return finish(material)


def build_pbr_coral_material(name, base_rgb, tip_rgb, glow_strength, coral_albedo, coral_normal, coral_orm, caustics_tex, env_mpc=None):
    """Living Subsurface reef coral with photoreal coralite polyp normal relief + dramatic Night Bioluminescence (#141, #145) + caustics."""
    material = new_material(name)
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    material.set_editor_property("two_sided", False)
    material.set_editor_property("used_with_nanite", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)
    uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
    uv.set_editor_property("u_tiling", 2.4)
    uv.set_editor_property("v_tiling", 2.4)

    alb = sample_tex(material, coral_albedo, uv, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    nrm = sample_tex(material, coral_normal, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    orm = sample_tex(material, coral_orm, uv, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)

    br, bg, bb = base_rgb
    tr, tg, tb = tip_rgb
    base_col = make_custom(
        material,
        f"""
            float up = smoothstep(-0.15, 0.85, WorldNormal.z);
            float lum = dot(TexAlb, float3(0.3, 0.59, 0.11));
            float3 baseTint = float3({br:.4f}, {bg:.4f}, {bb:.4f});
            float3 tipTint  = float3({tr:.4f}, {tg:.4f}, {tb:.4f});
            float3 tint = lerp(baseTint, tipTint, saturate(up * 0.65 + (lum - 0.45) * 0.75));
            return TexAlb * tint * 1.52;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("TexAlb", alb, ""), ("WorldNormal", wn, "")],
    )
    bio_conns = [("WorldPos", wp, ""), ("WorldNormal", wn, ""), ("PhaseTime", tm, ""), ("ORM", orm, "")]
    if env_mpc is not None:
        bio_conns.append(("BioB", mpc_scalar(material, env_mpc, "BiolumBoost"), ""))
        # Phase 3 (#168): Strong HDR polyp emissive in Night/Abyss/Shipwreck drives real Lumen GI bounce onto sand & fish!
        bio_scale = "(0.14 + 0.85 * deepBio + BioB * 2.45)"
    else:
        bio_scale = "(0.14 + 0.85 * deepBio)"

    bio_glow = make_custom(
        material,
        f"""
            float deepBio = smoothstep(-520.0, -1080.0, WorldPos.z);
            float topMask = smoothstep(-0.05, 0.80, WorldNormal.z);
            float pulse = 0.76 + 0.24 * sin(PhaseTime * 1.65 + WorldPos.x * 0.012 + WorldPos.y * 0.012);
            float rimPolyp = smoothstep(0.42, 0.90, ORM.b);
            return float3({tr:.4f}, {tg:.4f}, {tb:.4f}) * ({glow_strength:.4f} * {bio_scale} * pulse * (0.38 + 0.62 * rimPolyp) * (0.35 + 0.65 * topMask));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        bio_conns,
    )
    caustics_plus_bio = build_voronoi_caustics_expr(
        material, caustics_tex, strength=0.62, scale=0.0018, extra_emissive_expr=bio_glow, env_mpc=env_mpc
    )
    rough_expr = make_custom(
        material, "return lerp(0.28, 0.64, ORM.g);",
        unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("ORM", orm, "")],
    )

    EDITOR.connect_material_property(base_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(nrm, "", unreal.MaterialProperty.MP_NORMAL)
    EDITOR.connect_material_property(rough_expr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=0.68)
    sss_prop = find_material_property("MP_SUBSURFACE_COLOR")
    if sss_prop is not None:
        wire(material, unreal.MaterialExpressionConstant3Vector, sss_prop,
             constant=unreal.LinearColor(tr * 0.80, tg * 0.80, tb * 0.80, 1))
    EDITOR.connect_material_property(caustics_plus_bio, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    return finish(material)


def build_pbr_anemone_material(coral_normal, caustics_tex, env_mpc=None):
    """Living Magnificent Sea Anemone (#141): velvety rose-magenta tentacles, glowing aqua-pink bubble tips & rhythmic current sway!"""
    material = new_material("M_NurseryAnemone")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    material.set_editor_property("two_sided", False)
    material.set_editor_property("used_with_nanite", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    col = make_custom(
        material,
        """
            float t = saturate(UV.y);
            float3 baseCol = float3(0.48, 0.08, 0.24);
            float3 midCol  = float3(0.95, 0.34, 0.56);
            float3 tipCol  = float3(1.00, 0.72, 0.92);
            float3 c = lerp(baseCol, midCol, smoothstep(0.12, 0.65, t));
            return lerp(c, tipCol, smoothstep(0.70, 0.98, t));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, "")],
    )
    bio_conns = [("UV", uv, ""), ("WorldPos", wp, ""), ("PhaseTime", tm, "")]
    if env_mpc is not None:
        bio_conns.append(("BioB", mpc_scalar(material, env_mpc, "BiolumBoost"), ""))
        # Phase 3 (#168): Vivid Lumen-feeding bioluminescent tentacle tips at Night / Abyss / Shipwreck!
        bio_mult = "(0.34 + BioB * 2.65)"
    else:
        bio_mult = "0.45"

    bio = make_custom(
        material,
        f"""
            float tip = pow(saturate(UV.y), 2.5);
            float pulse = 0.76 + 0.24 * sin(PhaseTime * 2.1 + WorldPos.x * 0.02 + WorldPos.y * 0.02);
            float3 neonTip = lerp(float3(1.00, 0.28, 0.78), float3(0.24, 0.96, 1.00), 0.5 + 0.5 * sin(WorldPos.x * 0.015));
            return neonTip * (tip * pulse * {bio_mult});
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        bio_conns,
    )
    emissive = build_voronoi_caustics_expr(material, caustics_tex, strength=0.32, scale=0.0020,
                                           extra_emissive_expr=bio, env_mpc=env_mpc)
    nrm_tex = sample_tex(material, coral_normal, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    # Phase 3 (#168): Organic soft-tissue micro-papilla normal perturbation (replaces glossy plastic sheen!)
    nrm = make_custom(
        material,
        """
            float m1 = sin(UV.x * 95.0 + UV.y * 42.0) * 0.14;
            float m2 = cos(UV.x * 64.0 - UV.y * 110.0) * 0.14;
            return normalize(float3(BaseN.xy * 0.75 + float2(m1, m2), max(0.35, BaseN.z)));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BaseN", nrm_tex, ""), ("UV", uv, "")],
    )

    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(nrm, "", unreal.MaterialProperty.MP_NORMAL)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=0.52)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=0.42)
    sss_prop = find_material_property("MP_SUBSURFACE_COLOR")
    if sss_prop is not None:
        wire(material, unreal.MaterialExpressionConstant3Vector, sss_prop,
             constant=unreal.LinearColor(1.0, 0.42, 0.68, 1))
    EDITOR.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    # Flowing independent tentacle undulation using UV.y^2 (anchored solidly on oral base, works on ISM!)
    sway = make_custom(
        material,
        """
            float bend = saturate(UV.y);
            float b2 = bend * bend;
            float p1 = PhaseTime * 2.1 + WorldPos.x * 0.045 + WorldPos.y * 0.038;
            float p2 = PhaseTime * 1.45 - WorldPos.y * 0.042 + WorldPos.x * 0.031;
            return float3(sin(p1) * 11.5 * b2, cos(p2) * 11.5 * b2, sin(p1 * 0.8 + p2 * 0.6) * 4.0 * b2);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", uv, ""), ("WorldPos", wp, ""), ("PhaseTime", tm, "")],
    )
    EDITOR.connect_material_property(sway, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    return finish(material)


def build_pbr_kelp_material(kelp_albedo, kelp_normal, kelp_orm, caustics_tex, env_mpc=None):
    """Luminous Two-Sided Foliage backlit tropical seagrass & giant kelp (#142) — fixes ISM black grass via UV.y root-to-tip lighting & ocean-swell sway!"""
    material = new_material("M_NurseryKelp")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    foliage_model = getattr(unreal.MaterialShadingModel, "MSM_TWO_SIDED_FOLIAGE", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    material.set_editor_property("shading_model", foliage_model)
    material.set_editor_property("two_sided", True)
    material.set_editor_property("used_with_nanite", True)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)
    uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)

    alb = sample_tex(material, kelp_albedo, uv, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    nrm = sample_tex(material, kelp_normal, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    orm = sample_tex(material, kelp_orm, uv, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)

    # UV.y = 0 at seabed root -> 1 at sunlit frond tip (works identically on EVERY MeadowISM instance & static kelp!)
    col = make_custom(
        material,
        """
            float h = saturate(UV.y);
            float deep = smoothstep(-580.0, -1080.0, WorldPos.z);
            float patchVar = 0.88 + 0.24 * sin(WorldPos.x * 0.004 + WorldPos.y * 0.003);
            float3 rootGreen = float3(0.11, 0.36, 0.16);
            float3 sunlitTip = float3(0.36, 0.88, 0.34);
            float3 deepTip   = float3(0.16, 0.68, 0.64);
            float3 lushGrad  = lerp(rootGreen, lerp(sunlitTip, deepTip, deep), smoothstep(0.05, 0.92, h));
            float3 texBoost  = saturate(TexAlb * 1.45 + float3(0.06, 0.14, 0.05));
            return lerp(lushGrad, texBoost * lushGrad * 1.65, 0.55) * patchVar;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("TexAlb", alb, ""), ("UV", uv, ""), ("WorldPos", wp, "")],
    )
    bio_conns = [("UV", uv, ""), ("WorldPos", wp, ""), ("PhaseTime", tm, "")]
    if env_mpc is not None:
        bio_conns.append(("BioB", mpc_scalar(material, env_mpc, "BiolumBoost"), ""))
        bio_gain = "(0.12 + 0.55 * deepBio + BioB * 1.85)"
    else:
        bio_gain = "(0.12 + 0.55 * deepBio)"

    bio = make_custom(
        material,
        f"""
            float h = saturate(UV.y);
            float deepBio = smoothstep(-560.0, -1060.0, WorldPos.z);
            float pulse = 0.78 + 0.22 * sin(PhaseTime * 1.4 + WorldPos.x * 0.008 + WorldPos.y * 0.008);
            // Sunlit green backlit scatter by day -> vibrant Lumen-bouncing bioluminescent emerald-aqua tips at night!
            float3 tipGlow = float3(0.10, 0.86, 0.66) * pow(h, 1.65) * {bio_gain} * pulse;
            float3 dayBacklit = float3(0.06, 0.20, 0.07) * h;
            return tipGlow + dayBacklit;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        bio_conns,
    )
    # Phase 3 (#168): Natural waxy-matte seagrass/kelp micro-vein normals (eliminates glossy plastic blades!)
    nrm_vein = make_custom(
        material,
        """
            float vein = sin(UV.x * 84.0) * 0.16;
            float rib  = cos(UV.y * 38.0 + UV.x * 12.0) * 0.08;
            return normalize(float3(BaseN.xy * 0.85 + float2(vein, rib), max(0.35, BaseN.z)));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BaseN", nrm, ""), ("UV", uv, "")],
    )
    rough_expr = make_custom(
        material, "return lerp(0.38, 0.66, ORM.g);",
        unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("ORM", orm, "")],
    )
    emissive = build_voronoi_caustics_expr(material, caustics_tex, strength=0.28, scale=0.0019,
                                           extra_emissive_expr=bio, env_mpc=env_mpc)

    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(nrm_vein, "", unreal.MaterialProperty.MP_NORMAL)
    EDITOR.connect_material_property(rough_expr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=0.46)
    sss_prop = find_material_property("MP_SUBSURFACE_COLOR")
    if sss_prop is not None:
        wire(material, unreal.MaterialExpressionConstant3Vector, sss_prop,
             constant=unreal.LinearColor(0.28, 0.92, 0.36, 1))
    EDITOR.connect_material_property(emissive, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    add_foliage_sway(material)
    return finish(material)


def build_mass_boids_material(scale_normal_tex, caustics_tex, env_mpc=None):
    """ABZU-style GPU-Instanced Mass Boids Schooling Material (#144) — 800 shimmering reef fish in 1 draw call with out-of-phase tail wave & night bioluminescence!"""
    material = new_material("M_NurseryBoidsSchool")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("used_with_nanite", False)
    material.set_editor_property("used_with_instanced_static_meshes", True)

    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS)
    cam = EDITOR.create_material_expression(material, unreal.MaterialExpressionCameraVectorWS)
    tm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)
    body_coord = local_body_coords(material)

    col = make_custom(
        material,
        """
            float along = BodyCoord.x;
            float h = BodyCoord.y;
            float schoolVar = 0.5 + 0.5 * sin(WorldPos.x * 0.0028 + WorldPos.y * 0.0022);
            // Shimmering turquoise-sapphire chromis & sunny golden fusilier color variation across schools!
            float3 dorsalA = float3(0.04, 0.42, 0.78);
            float3 dorsalB = float3(0.08, 0.56, 0.72);
            float3 flank   = lerp(float3(0.18, 0.90, 0.96), float3(0.95, 0.84, 0.28), smoothstep(0.65, 0.95, schoolVar) * smoothstep(0.0, 0.45, 1.0 - along));
            float3 belly   = float3(0.84, 0.96, 1.00);
            float3 c = lerp(belly, flank, smoothstep(0.20, 0.58, h));
            return lerp(c, lerp(dorsalA, dorsalB, schoolVar), smoothstep(0.60, 0.92, h));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BodyCoord", body_coord, ""), ("WorldPos", wp, "")],
    )
    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=0.16)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=0.92)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=0.36)

    if scale_normal_tex:
        uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
        uv.set_editor_property("u_tiling", 4.5)
        uv.set_editor_property("v_tiling", 4.5)
        ns = sample_tex(material, scale_normal_tex, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDITOR.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)

    em_conns = [("WorldPos", wp, ""), ("WorldNormal", wn, ""), ("CameraVec", cam, ""), ("PhaseTime", tm, "")]
    if env_mpc is not None:
        em_conns.append(("BioB", mpc_scalar(material, env_mpc, "BiolumBoost"), ""))
        em_boost = "(0.22 + BioB * 0.75)"
    else:
        em_boost = "0.25"
    shimmer = make_custom(
        material,
        f"""
            float ndotv = saturate(dot(normalize(WorldNormal), normalize(CameraVec)));
            float fres = pow(1.0 - ndotv, 2.2);
            float glint = 0.72 + 0.28 * sin(PhaseTime * 5.0 + WorldPos.x * 0.04 + WorldPos.y * 0.04);
            return float3(0.24, 0.94, 1.00) * (fres * glint * {em_boost});
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        em_conns,
    )
    EDITOR.connect_material_property(shimmer, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)

    # Biological asynchronous GPU tail-beat WPO with per-instance phase & subtle Burst-and-Coast modulation!
    pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedPosition)
    bounds = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedLocalBounds)
    inst_rand = EDITOR.create_material_expression(material, unreal.MaterialExpressionPerInstanceRandom)
    wpo_local = make_custom(
        material,
        """
            float bodyLength = max(BoundsMax.y - BoundsMin.y, 0.001);
            float along = saturate((LocalPos.y - BoundsMin.y) / bodyLength);
            float rear = saturate((0.62 - along) / 0.62);
            float randSeed = InstRand * 6.28318;
            float burst = 0.58 + 0.42 * pow(0.5 + 0.5 * sin(PhaseTime * 1.45 + randSeed), 1.6);
            float phase = PhaseTime * (5.8 + 1.8 * InstRand) + randSeed;
            float wave = sin(phase + along * 5.2);
            return float3(bodyLength * 0.082 * burst * (0.14 * rear + 0.86 * rear * rear) * wave, 0.0, 0.0);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("LocalPos", pos, ""), ("BoundsMin", bounds, "Min"), ("BoundsMax", bounds, "Max"),
         ("InstRand", inst_rand, ""), ("PhaseTime", tm, "")],
    )
    to_world = EDITOR.create_material_expression(material, unreal.MaterialExpressionTransform)
    to_world.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    to_world.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    EDITOR.connect_material_expressions(wpo_local, "", to_world, "")
    EDITOR.connect_material_property(to_world, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    return finish(material)


# ============================================================================
# True Biological Fish Kinematics WPO Shader (Lighthill S-Wave + Pectoral Rowing + Turn C-Curve)
# ============================================================================

def add_fish_animation(material, serpentine=False, slow_giant=False):
    """Lighthill's Elongated-Body Fish Kinematics: pivot recoil, flexible S-wave, caudal feather lag, pectoral rowing, C-turn."""
    position = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedPosition)
    bounds = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedLocalBounds)
    time_node = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    if serpentine:
        # Anguilliform Giant Moray: deep continuous traveling ribbon S-wave across full body + wide hinged jaw.
        wpo_code = """
            float bodyLength = max(BoundsMax.y - BoundsMin.y, 0.001);
            float bodyHeight = max(BoundsMax.z - BoundsMin.z, 0.001);
            float along = saturate((LocalPos.y - BoundsMin.y) / bodyLength);
            float height = saturate((LocalPos.z - BoundsMin.z) / bodyHeight);
            float waveMask = 1.0 - smoothstep(0.0, 0.90, along);
            float headSteady = 1.0 - smoothstep(0.84, 0.98, along);
            float phase = SwimPhase >= 0.0 ? SwimPhase : PhaseTime * SwimRate + SwimPhaseOffset;
            float wave = sin(phase + along * 10.6);
            float headYaw = sin(phase + 2.8) * smoothstep(0.75, 1.0, along) * 0.016;
            float turnArc = bodyLength * 0.24 * pow(1.0 - along, 1.45) * TurnBend;
            float3 offset = float3(
                bodyLength * (0.095 * SwimAmp * (0.18 + 0.82 * waveMask) * headSteady * wave + headYaw * SwimAmp) + turnArc,
                0.0,
                bodyLength * 0.014 * SwimAmp * waveMask * cos(phase * 0.5 + along * 5.4)
            );
            float jawMask = smoothstep(0.84, 0.99, along) * (1.0 - smoothstep(0.22, 0.50, height));
            float angle = JawOpen * jawMask * 0.68;
            float2 hinge = lerp(BoundsMin.yz, BoundsMax.yz, float2(0.84, 0.44));
            float2 mouth = LocalPos.yz - hinge;
            float s = sin(angle), c = cos(angle);
            offset.yz += float2(c * mouth.x + s * mouth.y, -s * mouth.x + c * mouth.y) - mouth;
            return offset;
        """
    elif slow_giant:
        # Majestic Whale Shark: clearly visible, graceful slow-power caudal pendulum S-sweep!
        wpo_code = """
            float bodyLength = max(BoundsMax.y - BoundsMin.y, 0.001);
            float along = saturate((LocalPos.y - BoundsMin.y) / bodyLength);
            float rear = saturate((0.72 - along) / 0.72);
            float tailWeight = 0.12 * rear + 0.88 * pow(rear, 1.55);
            float finLag = pow(saturate((0.30 - along) / 0.30), 1.4);
            float phase = PhaseTime * 2.15;
            float wave = sin(phase + along * 4.8);
            float feather = sin(phase + along * 6.4 - 0.78) * 0.40 * finLag;
            float headRecoil = sin(phase + 2.85) * smoothstep(0.74, 1.0, along) * 0.016;
            return float3(bodyLength * (0.132 * (tailWeight * wave + feather) + headRecoil), 0.0, 0.0);
        """
    else:
        # True Carangiform / Subcarangiform / Labriform Biomechanics:
        # - Center of mass pivot near along = 0.72 -> realistic head yaw recoil + full progressive rear S-wave!
        # - Flexible caudal fin feathering lag (slices water like a hydrofoil instead of stiff plank!)
        # - Labriform pectoral fin rowing/sculling when hovering/cruising (PecRow > 0)!
        # - Expressive full-spine C-curve turn bend (TurnBend) so turning looks genuinely fluid!
        wpo_code = """
            float bodyLength = max(BoundsMax.y - BoundsMin.y, 0.001);
            float bodyHeight = max(BoundsMax.z - BoundsMin.z, 0.001);
            float bodyWidth  = max(BoundsMax.x - BoundsMin.x, 0.001);
            float along   = saturate((LocalPos.y - BoundsMin.y) / bodyLength);
            float height  = saturate((LocalPos.z - BoundsMin.z) / bodyHeight);
            float lateral = ((LocalPos.x - BoundsMin.x) / bodyWidth) * 2.0 - 1.0;

            float phase = SwimPhase >= 0.0 ? SwimPhase : PhaseTime * SwimRate + SwimPhaseOffset;

            // Lighthill progressive traveling wave matched to motion_spec.json:
            // Steady hydrofoil front 42% (along > 0.58) -> supple rear S-wave & caudal fin feather lag!
            float rear = saturate((0.60 - along) / 0.60);
            float spineEnv = 0.12 * rear + 0.88 * pow(rear, 1.72);
            float finLagEnv = pow(saturate((0.25 - along) / 0.25), 1.45);
            float headEnv = smoothstep(0.76, 1.0, along);

            float wave = sin(phase + along * 5.4);
            float caudalFeather = sin(phase + along * 7.2 - 0.86) * 0.34 * finLagEnv;
            float headRecoil = sin(phase + 2.75) * 0.011 * headEnv;

            // Expressive spine C-arc when turning (tail sweeps outward, nose leads inward!)
            float turnArc = bodyLength * (0.21 * pow(1.0 - along, 1.55) - 0.036 * headEnv) * TurnBend;

            float3 offset = float3(
                bodyLength * (0.078 * SwimAmp * (spineEnv * wave + caudalFeather) + headRecoil * SwimAmp) + turnArc,
                0.0,
                bodyLength * 0.007 * SwimAmp * finLagEnv * cos(phase * 0.5 + along * 2.0)
            );

            // Labriform pectoral fin sculling (side fins near shoulder row in graceful figure-8!)
            float pecMask = smoothstep(0.42, 0.72, abs(lateral))
                * smoothstep(0.42, 0.55, along) * (1.0 - smoothstep(0.72, 0.85, along))
                * (1.0 - smoothstep(0.50, 0.72, height));
            float pecSign = lateral >= 0.0 ? 1.0 : -1.0;
            float pecPhase = phase * 1.15 + pecSign * 0.45;
            offset.y += bodyLength * 0.045 * PecRow * pecMask * sin(pecPhase);
            offset.z += bodyLength * 0.022 * PecRow * pecMask * cos(pecPhase);

            // Hinged lower jaw bite opening
            float jawMask = smoothstep(0.76, 0.98, along) * (1.0 - smoothstep(0.25, 0.50, height));
            float angle = JawOpen * jawMask * 0.58;
            float2 hinge = lerp(BoundsMin.yz, BoundsMax.yz, float2(0.82, 0.43));
            float2 mouth = LocalPos.yz - hinge;
            float s = sin(angle), c = cos(angle);
            offset.yz += float2(c * mouth.x + s * mouth.y, -s * mouth.x + c * mouth.y) - mouth;
            return offset;
        """

    conns = [
        ("LocalPos", position, ""),
        ("BoundsMin", bounds, "Min"),
        ("BoundsMax", bounds, "Max"),
        ("PhaseTime", time_node, ""),
    ]
    for name, default in (("SwimRate", 6.5), ("SwimPhase", -1.0),
                          ("SwimPhaseOffset", 0.0), ("SwimAmp", 1.0),
                          ("JawOpen", 0.0), ("TurnBend", 0.0), ("PecRow", 0.55)):
        parameter = EDITOR.create_material_expression(material, unreal.MaterialExpressionScalarParameter)
        parameter.set_editor_property("parameter_name", name)
        parameter.set_editor_property("default_value", default)
        conns.append((name, parameter, ""))

    custom = make_custom(material, wpo_code, unreal.CustomMaterialOutputType.CMOT_FLOAT3, conns)
    to_world = EDITOR.create_material_expression(material, unreal.MaterialExpressionTransform)
    to_world.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    to_world.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    if not EDITOR.connect_material_expressions(custom, "", to_world, "") or not EDITOR.connect_material_property(
        to_world, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET
    ):
        raise RuntimeError(f"Could not connect fish animation on {material.get_name()}")


def add_foliage_sway(material):
    world_pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
    time_node = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)
    custom = make_custom(
        material,
        """
            // Organic traveling ocean-current sway anchored solidly at seabed root (UV.y = 0 -> tip = 1, works on EVERY ISM instance!).
            float bend = saturate(UV.y);
            float b2 = bend * bend;
            float phase = PhaseTime * 1.45 + WorldPos.x * 0.0045 + WorldPos.y * 0.0038 + bend * 1.8;
            float swell = sin(phase) + 0.35 * sin(phase * 2.15 + 1.3);
            return float3(swell * 15.0 * b2, cos(phase * 0.82) * 10.5 * b2, 0.0);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("WorldPos", world_pos, ""), ("UV", uv, ""), ("PhaseTime", time_node, "")],
    )
    EDITOR.connect_material_property(custom, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)


# ============================================================================
# Creature Shaders & Importers
# ============================================================================

def wire_dynamic_wet_clear_coat(material, wet_param, base_rough=0.18):
    """Phase 3 (#168): Dynamic WetSheen ClearCoat + low-roughness sun glint for wet glistening fish scales when breaching!"""
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    rough_expr = make_custom(
        material,
        f"return lerp({base_rough:.4f}, 0.038, saturate(Wet));",
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("Wet", wet_param, "")],
    )
    EDITOR.connect_material_property(rough_expr, "", unreal.MaterialProperty.MP_ROUGHNESS)
    prop0 = find_material_property("MP_CUSTOM_DATA_0", "MP_CUSTOM_DATA0", "MP_CLEAR_COAT")
    prop1 = find_material_property("MP_CUSTOM_DATA_1", "MP_CUSTOM_DATA1", "MP_CLEAR_COAT_ROUGHNESS")
    if prop0 is not None:
        coat_expr = make_custom(
            material, "return lerp(0.62, 1.0, saturate(Wet));",
            unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("Wet", wet_param, "")],
        )
        EDITOR.connect_material_property(coat_expr, "", prop0)
    if prop1 is not None:
        coat_r = make_custom(
            material, "return lerp(0.11, 0.016, saturate(Wet));",
            unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("Wet", wet_param, "")],
        )
        EDITOR.connect_material_property(coat_r, "", prop1)


def build_wet_and_backlit_sheen(material, base_em_expr, albedo_expr, wet_param, is_fin=False):
    """Phase 3 (#168): Sunlit Wet Glistening Specular Rim + View-Dependent Backlit Fin Subsurface Translucency!"""
    wn = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexNormalWS)
    cam = EDITOR.create_material_expression(material, unreal.MaterialExpressionCameraVectorWS)
    wp = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    if is_fin:
        code = """
            float3 N = normalize(WorldNormal);
            float3 V = normalize(CameraVec);
            float3 sunDir = normalize(float3(0.56, -0.34, 0.75));
            float ndotv = saturate(abs(dot(N, V)));
            float fres = pow(1.0 - ndotv, 1.85);
            // View-dependent sunlit translucent membrane scatter when backlit by tropical sun!
            float backlit = pow(saturate(dot(-V, sunDir)), 2.6) * 0.85 + pow(saturate(dot(N, sunDir)), 1.6) * 0.25;
            float shallow = smoothstep(-1050.0, 120.0, WorldPos.z);
            float3 sssGlow = Alb * float3(1.42, 1.18, 0.86) * (backlit * (0.28 + 0.72 * fres) * (0.35 + 0.65 * shallow));
            // Wet sunlit edge glint when breaching
            float wetSpec = pow(saturate(dot(N, normalize(sunDir + V))), 32.0) * saturate(Wet) * 0.85;
            return BaseEm + sssGlow + float3(1.0, 0.96, 0.88) * wetSpec;
        """
    else:
        code = """
            float3 N = normalize(WorldNormal);
            float3 V = normalize(CameraVec);
            float3 sunDir = normalize(float3(0.56, -0.34, 0.75));
            float ndotv = saturate(dot(N, V));
            float fres = pow(1.0 - ndotv, 2.8);
            float wet = saturate(Wet);
            // Crisp mirror-wet sunlit specular sheen across wet scales when surfacing/breaching!
            float wetGlint = pow(saturate(dot(N, normalize(sunDir + V))), 64.0) * wet * 1.45;
            float wetRim = fres * wet * 0.48;
            return BaseEm + float3(0.95, 0.98, 1.00) * (wetGlint + wetRim);
        """
    return make_custom(
        material,
        code,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BaseEm", base_em_expr, ""), ("Alb", albedo_expr, ""), ("WorldNormal", wn, ""),
         ("CameraVec", cam, ""), ("WorldPos", wp, ""), ("Wet", wet_param, "")],
    )


def fish_surface(folder, prefix, label, normal, roughness, scale_normal_tex, caustics_tex,
                 tex_dir="/Game/Imported/Fish/Textures", slot_kind="skin", skeletal=False):
    albedo = import_asset(folder / f"{prefix}_{label}_Albedo.png", tex_dir)
    mat_name = f"M_{prefix}Skel{label}" if skeletal else f"M_{prefix}{label}"
    material = new_material(mat_name)
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    if skeletal:
        material.set_editor_property("used_with_skeletal_mesh", True)

    albedo_node = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureSample)
    albedo_node.set_editor_property("texture", albedo)
    albedo_node.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

    p_wet = EDITOR.create_material_expression(material, unreal.MaterialExpressionScalarParameter)
    p_wet.set_editor_property("parameter_name", "WetSheen")
    p_wet.set_editor_property("default_value", 0.15)

    if slot_kind == "eye":
        EDITOR.connect_material_property(albedo_node, "", unreal.MaterialProperty.MP_BASE_COLOR)
        wire_clear_coat(material, 1.0, 0.02)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.04)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=1.0)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.10)
    elif slot_kind in ("fins", "pectoral"):
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
        material.set_editor_property("two_sided", True)
        fin_rough = make_custom(
            material, "return lerp(0.24, 0.07, saturate(Wet));",
            unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("Wet", p_wet, "")],
        )
        EDITOR.connect_material_property(fin_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.86)
        sss_prop = find_material_property("MP_SUBSURFACE_COLOR")
        if sss_prop is not None:
            sss_mul = EDITOR.create_material_expression(material, unreal.MaterialExpressionMultiply)
            sss_gain = EDITOR.create_material_expression(material, unreal.MaterialExpressionConstant)
            sss_gain.set_editor_property("r", 0.72)
            EDITOR.connect_material_expressions(albedo_node, "", sss_mul, "A")
            EDITOR.connect_material_expressions(sss_gain, "", sss_mul, "B")
            EDITOR.connect_material_property(sss_mul, "", sss_prop)
        em_base = add_underwater_fish_sheen(material, (0.35, 0.85, 0.96), caustics_tex, caustic_strength=0.14, connect_emissive=False)
        em = build_wet_and_backlit_sheen(material, em_base, albedo_node, p_wet, is_fin=True)
        wire_evolution_mutation_overlay(material, albedo_node, em)
    else:
        wire_dynamic_wet_clear_coat(material, p_wet, base_rough=min(roughness, .17))
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.92)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.18)
        em_base = add_underwater_fish_sheen(material, (0.28, 0.86, 0.96), caustics_tex, caustic_strength=0.26, connect_emissive=False)
        em = build_wet_and_backlit_sheen(material, em_base, albedo_node, p_wet, is_fin=False)
        wire_evolution_mutation_overlay(material, albedo_node, em)

    if normal:
        base_norm_tex = import_normal_texture(folder / f"{prefix}_{label}_Normal.png", tex_dir, flip_green=True)
        base_norm = sample_tex(material, base_norm_tex, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        if slot_kind == "skin" and scale_normal_tex:
            uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
            uv.set_editor_property("u_tiling", 6.5)
            uv.set_editor_property("v_tiling", 6.5)
            detail_norm = sample_tex(material, scale_normal_tex, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            blend = make_custom(
                material, "return normalize(float3(A.xy + B.xy * 0.52, A.z * B.z));",
                unreal.CustomMaterialOutputType.CMOT_FLOAT3, [("A", base_norm, ""), ("B", detail_norm, "")],
            )
            EDITOR.connect_material_property(blend, "", unreal.MaterialProperty.MP_NORMAL)
        else:
            EDITOR.connect_material_property(base_norm, "", unreal.MaterialProperty.MP_NORMAL)

    if not skeletal:
        add_fish_animation(material)
    return finish(material)


def build_wet_reef_fish_material(name, dorsal_rgb, flank_rgb, belly_rgb, rim_rgb, scale_normal_tex, caustics_tex):
    """Iridescent wet-scaled reef fish shader with VertexInterpolator countershading + Voronoi caustics."""
    material = new_material(name)
    EDITOR.delete_all_material_expressions(material)
    wire_clear_coat(material, 0.94, 0.05)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.14)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.92)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.28)

    dr, dg, db = dorsal_rgb
    fr, fg, fb = flank_rgb
    br, bg, bb = belly_rgb
    body_coord = local_body_coords(material)
    col = make_custom(
        material,
        f"""
            float along = BodyCoord.x;
            float h = BodyCoord.y;
            float bars = 0.5 + 0.5 * sin(along * 34.0 + sin(h * 9.0) * 1.2);
            float spots = 0.5 + 0.5 * sin(along * 52.0) * cos(h * 28.0);
            float3 dorsal = float3({dr:.4f}, {dg:.4f}, {db:.4f});
            float3 flank  = float3({fr:.4f}, {fg:.4f}, {fb:.4f});
            float3 belly  = float3({br:.4f}, {bg:.4f}, {bb:.4f});
            float3 c = lerp(belly, flank, smoothstep(0.18, 0.56, h));
            c = lerp(c, dorsal, smoothstep(0.58, 0.90, h));
            c *= (0.86 + 0.18 * bars + 0.10 * spots);
            float gillMask = smoothstep(0.68, 0.76, along) * (1.0 - smoothstep(0.76, 0.84, along));
            c *= (1.0 - 0.25 * gillMask);
            return c;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BodyCoord", body_coord, "")],
    )
    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if scale_normal_tex:
        uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
        uv.set_editor_property("u_tiling", 5.5)
        uv.set_editor_property("v_tiling", 5.5)
        ns = sample_tex(material, scale_normal_tex, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDITOR.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)
    add_underwater_fish_sheen(material, rim_rgb, caustics_tex, caustic_strength=0.25)
    add_fish_animation(material)
    return finish(material)


def import_creature_mesh(folder, stem, prefix, slot_specs, tex_dir, scale_normal_tex, caustics_tex, lod_paths=()):
    mesh = import_static(folder / f"{stem}.fbx", "/Game/Imported/Fish", nanite=False)
    materials = {
        key: fish_surface(folder, prefix, label, has_normal, rough, scale_normal_tex, caustics_tex, tex_dir, slot_kind=key)
        for key, (label, has_normal, rough) in slot_specs.items()
    }
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        label = str(slot.get_editor_property("material_slot_name")).lower()
        matches = [name for name in materials if name in label]
        if len(matches) != 1:
            raise RuntimeError(f"Unrecognized {stem} material slot: {label}")
        mesh.set_material(index, materials[matches[0]])
    if lod_paths:
        sm_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        for lod_idx, lod_path in enumerate(lod_paths, start=1):
            if not lod_path.is_file():
                continue
            lod_mesh = import_static(lod_path, "/Game/Imported/Fish/LODs", nanite=False)
            for index, slot in enumerate(lod_mesh.get_editor_property("static_materials")):
                label = str(slot.get_editor_property("material_slot_name")).lower()
                matches = [name for name in materials if name in label]
                if len(matches) == 1:
                    lod_mesh.set_material(index, materials[matches[0]])
            ASSETS.save_loaded_asset(lod_mesh)
            if sm_sub is not None:
                sm_sub.set_lod_from_static_mesh(mesh, lod_idx, lod_mesh, 0, True)
    ASSETS.save_loaded_asset(mesh)
    return mesh


def import_skeletal_creature(fbx_path, destination, folder, prefix, slot_specs, tex_dir, scale_normal_tex, caustics_tex):
    package = f"{destination}/{fbx_path.stem}"
    swim_clip = f"{destination}/{fbx_path.stem}_Anim_Armature_Swim_Slow"
    if not ASSETS.does_asset_exist(package) or not ASSETS.does_asset_exist(swim_clip):
        options = unreal.FbxImportUI()
        options.set_editor_property("automated_import_should_detect_type", False)
        options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_SKELETAL_MESH)
        options.set_editor_property("import_as_skeletal", True)
        options.set_editor_property("import_mesh", True)
        options.set_editor_property("import_animations", True)
        options.set_editor_property("import_materials", False)
        options.set_editor_property("import_textures", False)
        options.set_editor_property("create_physics_asset", False)
        import_asset(fbx_path, destination, options, replace=True)

    skel_mesh = ASSETS.load_asset(package)
    if not isinstance(skel_mesh, unreal.SkeletalMesh):
        raise RuntimeError(f"Expected SkeletalMesh at {package}, got {type(skel_mesh)}")

    materials = {
        key: fish_surface(folder, prefix, label, has_normal, rough, scale_normal_tex, caustics_tex, tex_dir,
                          slot_kind=key, skeletal=True)
        for key, (label, has_normal, rough) in slot_specs.items()
    }
    skel_mats = list(skel_mesh.get_editor_property("materials"))
    for slot in skel_mats:
        label = str(slot.get_editor_property("material_slot_name")).lower()
        matches = [name for name in materials if name in label]
        if len(matches) == 1:
            slot.set_editor_property("material_interface", materials[matches[0]])
    skel_mesh.set_editor_property("materials", skel_mats)

    listed = ASSETS.list_assets(destination, recursive=False)
    for asset_path in listed:
        ASSETS.save_asset(asset_path, only_if_is_dirty=False)
    unreal.log(f"NURSERY_SKELETAL_IMPORTED ({package}, assets={listed})")
    return skel_mesh


def build_moray_materials(scale_normal_tex, caustics_tex):
    # Authentic dark olive-umber Giant Moray (Gymnothorax javanicus) with dynamic WetSheen & organic leopard rosettes!
    skin = new_material("M_MoraySkin")
    EDITOR.delete_all_material_expressions(skin)
    skin.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    p_wet_skin = EDITOR.create_material_expression(skin, unreal.MaterialExpressionScalarParameter)
    p_wet_skin.set_editor_property("parameter_name", "WetSheen")
    p_wet_skin.set_editor_property("default_value", 0.15)
    wire_dynamic_wet_clear_coat(skin, p_wet_skin, base_rough=0.30)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.68)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.06)
    body_coord = local_body_coords(skin)
    skin_col = make_custom(
        skin,
        """
            float along = BodyCoord.x;
            float h = BodyCoord.y;
            float2 p = float2(along * 30.0, h * 11.0 + BodyCoord.z * 3.4);
            float w = sin(p.x * 1.4 + cos(p.y * 1.8)) * 0.9;
            float spot = sin(p.x * 2.3 + w) * cos(p.y * 2.5 - w);
            float blotch = smoothstep(0.14, 0.58, spot);
            float fine = sin(p.x * 6.2) * cos(p.y * 6.8);
            float3 umberBase  = float3(0.16, 0.17, 0.09);
            float3 darkSpot   = float3(0.025, 0.032, 0.022);
            float3 sandyBelly = float3(0.32, 0.31, 0.22);
            float3 backCol = lerp(umberBase, darkSpot, blotch * 0.88) * (0.86 + 0.18 * fine);
            // Signature Giant Moray dark gill-opening patch + greenish-bronze head wash
            float gillSpot = smoothstep(0.76, 0.82, along) * (1.0 - smoothstep(0.84, 0.89, along)) * smoothstep(0.35, 0.65, h);
            backCol = lerp(backCol, float3(0.015, 0.018, 0.014), gillSpot * 0.85);
            return lerp(sandyBelly, backCol, smoothstep(0.16, 0.54, h));
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BodyCoord", body_coord, "")],
    )
    if scale_normal_tex:
        uv = EDITOR.create_material_expression(skin, unreal.MaterialExpressionTextureCoordinate)
        uv.set_editor_property("u_tiling", 9.0)
        uv.set_editor_property("v_tiling", 4.5)
        ns = sample_tex(skin, scale_normal_tex, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDITOR.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)
    skin_em_base = add_underwater_fish_sheen(skin, (0.28, 0.56, 0.42), caustics_tex, caustic_strength=0.22, connect_emissive=False)
    skin_em = build_wet_and_backlit_sheen(skin, skin_em_base, skin_col, p_wet_skin, is_fin=False)
    wire_evolution_mutation_overlay(skin, skin_col, skin_em)
    add_fish_animation(skin, serpentine=True)
    finish(skin)

    fins = new_material("M_MorayFins")
    EDITOR.delete_all_material_expressions(fins)
    fins.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    fins.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    fins.set_editor_property("two_sided", True)
    p_wet_fin = EDITOR.create_material_expression(fins, unreal.MaterialExpressionScalarParameter)
    p_wet_fin.set_editor_property("parameter_name", "WetSheen")
    p_wet_fin.set_editor_property("default_value", 0.15)
    fin_base = EDITOR.create_material_expression(fins, unreal.MaterialExpressionConstant3Vector)
    fin_base.set_editor_property("constant", unreal.LinearColor(0.12, 0.14, 0.07, 1))
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.32)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.62)
    sss_prop = find_material_property("MP_SUBSURFACE_COLOR")
    if sss_prop is not None:
        wire(fins, unreal.MaterialExpressionConstant3Vector, sss_prop,
             constant=unreal.LinearColor(0.24, 0.30, 0.12, 1))
    fin_em_base = add_underwater_fish_sheen(fins, (0.26, 0.48, 0.34), caustics_tex, caustic_strength=0.14, connect_emissive=False)
    fin_em = build_wet_and_backlit_sheen(fins, fin_em_base, fin_base, p_wet_fin, is_fin=True)
    wire_evolution_mutation_overlay(fins, fin_base, fin_em)
    add_fish_animation(fins, serpentine=True)
    finish(fins)

    # Realistic dark-pupiled amber reptilian predator eye (NO cartoon solid neon yellow!)
    eye = new_material("M_MorayEye")
    EDITOR.delete_all_material_expressions(eye)
    wire_clear_coat(eye, 1.0, 0.02)
    uv_pattern(eye, unreal.MaterialProperty.MP_BASE_COLOR, """
        float d = abs(UV.y - 0.5) * 2.0;
        float pupil = 1.0 - smoothstep(0.18, 0.36, d);
        float3 iris = float3(0.62, 0.44, 0.06);
        return lerp(iris, float3(0.01, 0.01, 0.01), pupil);
    """)
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.05)
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.95)
    add_fish_animation(eye, serpentine=True)
    finish(eye)

    teeth = new_material("M_MorayTeeth")
    EDITOR.delete_all_material_expressions(teeth)
    wire(teeth, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.92, 0.90, 0.82, 1))
    wire(teeth, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.18)
    wire(teeth, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.85)
    add_fish_animation(teeth, serpentine=True)
    finish(teeth)
    return {"skin": skin, "fins": fins, "eye": eye, "teeth": teeth}


def build_whale_shark_materials(denticle_normal_tex, caustics_tex):
    # Velvety matte dermal-denticle Whale Shark skin (NO glossy pool-toy balloon ClearCoat!)
    skin = new_material("M_WhaleSharkSkin")
    EDITOR.delete_all_material_expressions(skin)
    skin.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    skin.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.48)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.42)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.02)
    body_coord = local_body_coords(skin)
    col = make_custom(
        skin,
        """
            float along = BodyCoord.x;
            float h = BodyCoord.y;
            // Authentic Rhincodon typus checkerboard pale cream bars + constellation spots across matte slate-indigo back!
            float2 grid = float2(along * 38.0, BodyCoord.z * 14.0);
            float2 cell = frac(grid) - 0.5;
            float2 cellId = floor(grid);
            float jitter = frac(sin(dot(cellId, float2(127.1, 311.7))) * 43758.5453);
            float dist = length(cell + (jitter - 0.5) * 0.30);
            float spot = 1.0 - smoothstep(0.15, 0.27, dist);
            float bar = pow(saturate(0.5 + 0.5 * sin(along * 54.0)), 8.0) * 0.32;
            float hStripe = pow(saturate(0.5 + 0.5 * cos(BodyCoord.z * 26.0)), 10.0) * 0.24;
            float3 deepBack = float3(0.055, 0.115, 0.175);
            float3 starCream = float3(0.78, 0.84, 0.86);
            float3 bellyWhite = float3(0.68, 0.74, 0.78);
            float3 dorsalCol = lerp(deepBack, starCream, saturate(spot * 0.86 + bar + hStripe));
            // Dark recessed mouth cavity at very tip of broad snout (along > 0.94)
            float mouthDark = smoothstep(0.94, 0.99, along) * (1.0 - smoothstep(0.25, 0.52, h));
            float3 c = lerp(bellyWhite, dorsalCol, smoothstep(0.30, 0.50, h));
            return lerp(c, float3(0.015, 0.025, 0.040), mouthDark * 0.85);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BodyCoord", body_coord, "")],
    )
    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if denticle_normal_tex:
        uv = EDITOR.create_material_expression(skin, unreal.MaterialExpressionTextureCoordinate)
        uv.set_editor_property("u_tiling", 14.0)
        uv.set_editor_property("v_tiling", 10.0)
        ns = sample_tex(skin, denticle_normal_tex, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDITOR.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)
    add_underwater_fish_sheen(skin, (0.24, 0.62, 0.78), caustics_tex, caustic_strength=0.45)
    add_fish_animation(skin, slow_giant=True)
    finish(skin)

    fins = new_material("M_WhaleSharkFins")
    EDITOR.delete_all_material_expressions(fins)
    fins.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    fins.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    uv_pattern(fins, unreal.MaterialProperty.MP_BASE_COLOR, """
        float2 g = UV * float2(14.0, 10.0);
        float d = length(frac(g) - 0.5);
        float sp = (1.0 - smoothstep(0.14, 0.24, d)) * smoothstep(0.15, 0.75, UV.y);
        return lerp(float3(0.06, 0.125, 0.19), float3(0.72, 0.80, 0.84), sp * 0.55);
    """)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.50)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.38)
    add_underwater_fish_sheen(fins, (0.22, 0.58, 0.76), caustics_tex, caustic_strength=0.32)
    add_fish_animation(fins, slow_giant=True)
    finish(fins)

    eye = new_material("M_WhaleSharkEye")
    EDITOR.delete_all_material_expressions(eye)
    wire_clear_coat(eye, 0.95, 0.04)
    wire(eye, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.015, 0.02, 0.03, 1))
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.08)
    add_fish_animation(eye, slow_giant=True)
    finish(eye)
    return {"skin": skin, "fins": fins, "eye": eye}


def build_barracuda_materials(scale_normal_tex, caustics_tex):
    skin = new_material("M_BarracudaSkin")
    EDITOR.delete_all_material_expressions(skin)
    wire_clear_coat(skin, 0.85, 0.08)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.18)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.88)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.42)
    body_coord = local_body_coords(skin)
    col = make_custom(
        skin,
        """
            float along = BodyCoord.x;
            float h = BodyCoord.y;
            float chevron = smoothstep(0.35, 0.72, sin(along * 46.0 - h * 4.5));
            float3 steelBack = float3(0.08, 0.16, 0.22);
            float3 chromeFlank = float3(0.64, 0.72, 0.78);
            float3 silverBelly = float3(0.84, 0.90, 0.94);
            float3 body = lerp(silverBelly, chromeFlank, smoothstep(0.24, 0.56, h));
            body = lerp(body, steelBack, smoothstep(0.62, 0.90, h));
            float barMask = smoothstep(0.45, 0.75, h) * smoothstep(0.15, 0.78, along);
            return lerp(body, steelBack * 0.45, chevron * barMask * 0.65);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BodyCoord", body_coord, "")],
    )
    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if scale_normal_tex:
        uv = EDITOR.create_material_expression(skin, unreal.MaterialExpressionTextureCoordinate)
        uv.set_editor_property("u_tiling", 7.0)
        uv.set_editor_property("v_tiling", 5.0)
        ns = sample_tex(skin, scale_normal_tex, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDITOR.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)
    add_underwater_fish_sheen(skin, (0.48, 0.84, 0.94), caustics_tex, caustic_strength=0.28)
    add_fish_animation(skin)
    finish(skin)

    fins = new_material("M_BarracudaFins")
    EDITOR.delete_all_material_expressions(fins)
    fins.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    wire(fins, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.20, 0.28, 0.34, 1))
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.28)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.22)
    add_underwater_fish_sheen(fins, (0.45, 0.80, 0.92), caustics_tex, caustic_strength=0.16)
    add_fish_animation(fins)
    finish(fins)

    eye = new_material("M_BarracudaEye")
    EDITOR.delete_all_material_expressions(eye)
    wire_clear_coat(eye, 1.0, 0.02)
    wire(eye, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.84, 0.80, 0.48, 1))
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.04)
    add_fish_animation(eye)
    finish(eye)

    teeth = new_material("M_BarracudaTeeth")
    EDITOR.delete_all_material_expressions(teeth)
    wire(teeth, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.95, 0.94, 0.89, 1))
    wire(teeth, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.12)
    add_fish_animation(teeth)
    finish(teeth)
    return {"skin": skin, "fins": fins, "eye": eye, "teeth": teeth}


def build_reef_shark_materials(denticle_normal_tex, caustics_tex):
    # Velvety matte dermal-denticle Blacktip Reef Shark skin (NO shiny plastic chrome look!)
    skin = new_material("M_SharkSkin")
    EDITOR.delete_all_material_expressions(skin)
    skin.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    skin.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.45)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.44)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.02)
    body_coord = local_body_coords(skin)
    col = make_custom(
        skin,
        """
            float along = BodyCoord.x;
            float h = BodyCoord.y;
            // Natural warm bronze-grey dorsal countershading -> crisp white lateral stripe -> pale belly!
            float3 dorsal = float3(0.18, 0.20, 0.21);
            float3 flank  = float3(0.32, 0.34, 0.33);
            float3 belly  = float3(0.76, 0.80, 0.82);
            float gills = smoothstep(0.65, 0.67, along) * (1.0 - smoothstep(0.74, 0.76, along))
                * smoothstep(0.30, 0.56, h) * (1.0 - smoothstep(0.56, 0.72, h))
                * smoothstep(0.35, 0.78, sin(along * 220.0));
            float3 c = lerp(belly, flank, smoothstep(0.28, 0.46, h));
            c = lerp(c, dorsal, smoothstep(0.54, 0.82, h));
            return lerp(c, float3(0.02, 0.03, 0.035), gills * 0.82);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("BodyCoord", body_coord, "")],
    )
    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if denticle_normal_tex:
        uv = EDITOR.create_material_expression(skin, unreal.MaterialExpressionTextureCoordinate)
        uv.set_editor_property("u_tiling", 10.0)
        uv.set_editor_property("v_tiling", 7.0)
        ns = sample_tex(skin, denticle_normal_tex, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDITOR.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)
    add_underwater_fish_sheen(skin, (0.28, 0.62, 0.76), caustics_tex, caustic_strength=0.38)
    add_fish_animation(skin)
    finish(skin)

    fins = new_material("M_SharkFins")
    EDITOR.delete_all_material_expressions(fins)
    fins.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    fins.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.46)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.40)
    uv_pattern(fins, unreal.MaterialProperty.MP_BASE_COLOR, """
        float tip = smoothstep(0.66, 0.82, UV.y);
        float whiteBand = smoothstep(0.50, 0.66, UV.y) * (1.0 - tip);
        float3 baseCol = float3(0.20, 0.22, 0.23);
        float3 c = lerp(baseCol, float3(0.84, 0.88, 0.90), whiteBand * 0.82);
        return lerp(c, float3(0.012, 0.014, 0.018), tip);
    """)
    add_underwater_fish_sheen(fins, (0.24, 0.58, 0.74), caustics_tex, caustic_strength=0.22)
    add_fish_animation(fins)
    finish(fins)

    eye = new_material("M_SharkEye")
    EDITOR.delete_all_material_expressions(eye)
    wire_clear_coat(eye, 1.0, 0.03)
    wire(eye, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.015, 0.018, 0.025, 1))
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.04)
    add_fish_animation(eye)
    finish(eye)

    teeth = new_material("M_SharkTeeth")
    EDITOR.delete_all_material_expressions(teeth)
    wire(teeth, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.95, 0.95, 0.92, 1))
    wire(teeth, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.14)
    add_fish_animation(teeth)
    finish(teeth)
    return {"skin": skin, "fins": fins, "eye": eye, "teeth": teeth}


def build_chromis_materials(scale_normal_tex, caustics_tex):
    """Shimmering iridescent Blue-Green Chromis (Chromis viridis) for brand-new sleek fork-tailed schooling mesh!"""
    skin = build_wet_reef_fish_material(
        "M_NurseryChromis",
        dorsal_rgb=(.04, .34, .62), flank_rgb=(.12, .84, .88), belly_rgb=(.74, .96, .98),
        rim_rgb=(.38, .98, 1.0), scale_normal_tex=scale_normal_tex, caustics_tex=caustics_tex,
    )
    fins = new_material("M_ChromisFins")
    EDITOR.delete_all_material_expressions(fins)
    fins.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    fins.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    fins.set_editor_property("two_sided", True)
    wire(fins, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.18, 0.72, 0.84, 1))
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.22)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.78)
    sss_prop = find_material_property("MP_SUBSURFACE_COLOR")
    if sss_prop is not None:
        wire(fins, unreal.MaterialExpressionConstant3Vector, sss_prop,
             constant=unreal.LinearColor(0.28, 0.88, 0.96, 1))
    add_underwater_fish_sheen(fins, (0.42, 0.96, 1.0), caustics_tex, caustic_strength=0.18)
    add_fish_animation(fins)
    finish(fins)

    eye = new_material("M_ChromisEye")
    EDITOR.delete_all_material_expressions(eye)
    wire_clear_coat(eye, 1.0, 0.02)
    wire(eye, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.03, 0.05, 0.08, 1))
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.04)
    add_fish_animation(eye)
    finish(eye)
    return {"skin": skin, "fins": fins, "eye": eye}


def import_procedural_creature(obj_path, materials_by_key):
    mesh = import_static(obj_path, "/Game/Imported/Fish", nanite=False, replace=False)
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        label = str(slot.get_editor_property("material_slot_name")).lower()
        for key, mat in materials_by_key.items():
            if key in label:
                mesh.set_material(index, mat)
                break
    ASSETS.save_loaded_asset(mesh)
    unreal.log(f"NURSERY_PROC_CREATURE ({obj_path.stem}, slots={[str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]})")
    return mesh


def build_shipwreck_materials(rock_albedo, rock_normal, rock_orm, caustics_tex, env_mpc=None):
    """Weathered sunken ship timber, rusted iron hull plating & glowing underwater wreck lanterns (#147)."""
    hull = new_material("M_NurseryShipwreckHull")
    EDITOR.delete_all_material_expressions(hull)
    hull.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    hull.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    hull.set_editor_property("used_with_nanite", False)
    hull.set_editor_property("two_sided", True)

    wp = EDITOR.create_material_expression(hull, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(hull, unreal.MaterialExpressionVertexNormalWS)
    uv_w = make_custom(hull, "return WorldPos.xy * 0.0042 + WorldPos.z * 0.0028;",
                       unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")])
    alb = sample_tex(hull, rock_albedo, uv_w, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    nrm = sample_tex(hull, rock_normal, uv_w, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    orm = sample_tex(hull, rock_orm, uv_w, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)

    base_col = make_custom(
        hull,
        """
            float grain = 0.5 + 0.5 * sin(WorldPos.x * 0.12 + sin(WorldPos.z * 0.04) * 3.0);
            float rustMask = smoothstep(0.35, 0.85, 0.5 + 0.5 * sin(WorldPos.x * 0.009 - WorldPos.y * 0.011 + WorldPos.z * 0.014));
            float mossMask = smoothstep(0.28, 0.82, WorldNormal.z);
            float3 timber = float3(0.16, 0.11, 0.075) * (0.78 + 0.44 * grain);
            float3 rust   = float3(0.28, 0.10, 0.045);
            float3 algae  = float3(0.08, 0.24, 0.16);
            float3 c = lerp(timber, rust, rustMask * 0.62);
            c = lerp(c, algae, mossMask * 0.45);
            return c * (0.72 + 0.55 * TexAlb);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("TexAlb", alb, ""), ("WorldPos", wp, ""), ("WorldNormal", wn, "")],
    )
    rough = make_custom(hull, "return lerp(0.52, 0.88, ORM.g);",
                        unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("ORM", orm, "")])
    caust = build_voronoi_caustics_expr(hull, caustics_tex, strength=0.58, scale=0.0018, env_mpc=env_mpc)
    EDITOR.connect_material_property(base_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(nrm, "", unreal.MaterialProperty.MP_NORMAL)
    EDITOR.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    wire(hull, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=0.28)
    EDITOR.connect_material_property(caust, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(hull)

    lantern = new_material("M_NurseryShipwreckLantern")
    EDITOR.delete_all_material_expressions(lantern)
    lantern.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    lantern.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_UNLIT)
    lwp = EDITOR.create_material_expression(lantern, unreal.MaterialExpressionWorldPosition)
    ltm = EDITOR.create_material_expression(lantern, unreal.MaterialExpressionTime)
    glow = make_custom(
        lantern,
        """
            float flicker = 0.82 + 0.18 * sin(PhaseTime * 4.5 + WorldPos.x * 0.02) * cos(PhaseTime * 2.1);
            float warmMix = 0.5 + 0.5 * sin(WorldPos.x * 0.006 + WorldPos.y * 0.006);
            float3 amber = float3(1.00, 0.72, 0.24) * 4.2;
            float3 aqua  = float3(0.18, 0.96, 0.92) * 3.8;
            return lerp(amber, aqua, warmMix * 0.45) * flicker;
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("WorldPos", lwp, ""), ("PhaseTime", ltm, "")],
    )
    EDITOR.connect_material_property(glow, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(lantern)


def build_mangrove_bark_material(rock_albedo, rock_normal, rock_orm, kelp_albedo, caustics_tex, env_mpc=None):
    """Submerged tropical Rhizophora mangrove root bark with emerald moss waterline & sunlit golden caustics (#147)."""
    bark = new_material("M_NurseryMangroveBark")
    EDITOR.delete_all_material_expressions(bark)
    bark.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    bark.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    bark.set_editor_property("used_with_nanite", False)

    wp = EDITOR.create_material_expression(bark, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(bark, unreal.MaterialExpressionVertexNormalWS)
    uv_b = make_custom(bark, "return float2(WorldPos.x + WorldPos.y, WorldPos.z) * 0.0045;",
                       unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")])
    r_alb = sample_tex(bark, rock_albedo, uv_b, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    r_nrm = sample_tex(bark, rock_normal, uv_b, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    r_orm = sample_tex(bark, rock_orm, uv_b, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    k_alb = sample_tex(bark, kelp_albedo, uv_b, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)

    base_col = make_custom(
        bark,
        """
            float striations = 0.5 + 0.5 * sin((WorldPos.x + WorldPos.y) * 0.16 + sin(WorldPos.z * 0.05) * 2.0);
            float3 warmBark = float3(0.28, 0.17, 0.095) * (0.76 + 0.42 * striations);
            float3 deepBark = float3(0.14, 0.12, 0.08);
            float mossBand = smoothstep(-580.0, -240.0, WorldPos.z) * smoothstep(-0.1, 0.65, WorldNormal.z);
            float3 c = lerp(deepBark, warmBark, smoothstep(-720.0, -180.0, WorldPos.z));
            c = lerp(c, lerp(float3(0.12, 0.38, 0.16), KelpAlb * float3(0.45, 0.85, 0.35), 0.5), mossBand * 0.55);
            return c * (0.78 + 0.48 * RockAlb);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("RockAlb", r_alb, ""), ("KelpAlb", k_alb, ""), ("WorldPos", wp, ""), ("WorldNormal", wn, "")],
    )
    rough = make_custom(bark, "return lerp(0.58, 0.90, ORM.g);",
                        unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("ORM", r_orm, "")])
    caust = build_voronoi_caustics_expr(bark, caustics_tex, strength=0.88, scale=0.0017, env_mpc=env_mpc)
    EDITOR.connect_material_property(base_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(r_nrm, "", unreal.MaterialProperty.MP_NORMAL)
    EDITOR.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    EDITOR.connect_material_property(caust, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(bark)


def build_apex_boss_materials(scale_normal_tex, denticle_normal_tex, caustics_tex):
    """4 bespoke Apex Bounty Boss materials (#146) with live BossEnraged crimson/cyan/gold flare & Lighthill kinematics!"""
    def make_boss(name, base_code, glow_rgb, rage_rgb, normal_tex, serpentine=False, rough=0.34, metal=0.12):
        mat = new_material(name)
        EDITOR.delete_all_material_expressions(mat)
        mat.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
        mat.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
        wire(mat, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=rough)
        wire(mat, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=0.72)
        wire(mat, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=metal)

        bc = local_body_coords(mat)
        col = make_custom(mat, base_code, unreal.CustomMaterialOutputType.CMOT_FLOAT3, [("BodyCoord", bc, "")])
        EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)

        if normal_tex:
            uv = EDITOR.create_material_expression(mat, unreal.MaterialExpressionTextureCoordinate)
            uv.set_editor_property("u_tiling", 9.0)
            uv.set_editor_property("v_tiling", 6.0)
            ns = sample_tex(mat, normal_tex, uv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            EDITOR.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)

        wn = EDITOR.create_material_expression(mat, unreal.MaterialExpressionVertexNormalWS)
        cam = EDITOR.create_material_expression(mat, unreal.MaterialExpressionCameraVectorWS)
        tm = EDITOR.create_material_expression(mat, unreal.MaterialExpressionTime)
        p_rage = EDITOR.create_material_expression(mat, unreal.MaterialExpressionScalarParameter)
        p_rage.set_editor_property("parameter_name", "BossEnraged")
        p_rage.set_editor_property("default_value", 0.0)

        gr, gg, gb = glow_rgb
        rr, rg, rb = rage_rgb
        boss_em = make_custom(
            mat,
            f"""
                float ndotv = saturate(dot(normalize(WorldNormal), normalize(CameraVec)));
                float fres = pow(1.0 - ndotv, 2.1);
                float pulse = 0.70 + 0.30 * sin(PhaseTime * lerp(2.8, 7.2, saturate(Enraged)));
                float scar = pow(saturate(0.5 + 0.5 * sin(BodyCoord.x * 26.0 + BodyCoord.y * 14.0)), 8.0);
                float3 baseG = float3({gr:.4f}, {gg:.4f}, {gb:.4f}) * (fres * 0.72 + scar * 0.58);
                float3 rageG = float3({rr:.4f}, {rg:.4f}, {rb:.4f}) * (fres * 1.95 + scar * 1.45) * saturate(Enraged);
                return (baseG + rageG) * pulse;
            """,
            unreal.CustomMaterialOutputType.CMOT_FLOAT3,
            [("BodyCoord", bc, ""), ("WorldNormal", wn, ""), ("CameraVec", cam, ""),
             ("PhaseTime", tm, ""), ("Enraged", p_rage, "")],
        )
        em = build_voronoi_caustics_expr(mat, caustics_tex, strength=0.30, scale=0.0020, extra_emissive_expr=boss_em)
        EDITOR.connect_material_property(em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
        add_fish_animation(mat, serpentine=serpentine)
        return finish(mat)

    # 1. OLD SCAR (Andaman Lagoon Elder Battle-Scarred Reef Shark)
    make_boss(
        "M_BossOldScar",
        """
            float along = BodyCoord.x; float h = BodyCoord.y;
            float3 dorsal = float3(0.08, 0.09, 0.11);
            float3 flank  = float3(0.18, 0.19, 0.21);
            float3 belly  = float3(0.68, 0.70, 0.72);
            float3 c = lerp(lerp(belly, flank, smoothstep(0.24, 0.48, h)), dorsal, smoothstep(0.54, 0.84, h));
            float slash = smoothstep(0.92, 0.99, sin(along * 32.0 + h * 11.0)) * smoothstep(0.25, 0.85, along);
            return lerp(c, float3(0.74, 0.14, 0.12), slash * 0.88);
        """,
        glow_rgb=(0.92, 0.20, 0.14), rage_rgb=(1.00, 0.12, 0.08),
        normal_tex=denticle_normal_tex, serpentine=False, rough=0.42, metal=0.06,
    )

    # 2. PHANTOM (Abyssal Drop-Off Spectral Bioluminescent Giant Moray)
    make_boss(
        "M_BossPhantom",
        """
            float along = BodyCoord.x; float h = BodyCoord.y;
            float veins = smoothstep(0.75, 0.96, sin(along * 42.0 + cos(h * 16.0) * 2.5));
            float3 paleBody = lerp(float3(0.56, 0.52, 0.72), float3(0.16, 0.10, 0.30), smoothstep(0.30, 0.85, h));
            return lerp(paleBody, float3(0.14, 0.92, 1.00), veins * 0.72);
        """,
        glow_rgb=(0.18, 0.88, 1.00), rage_rgb=(0.95, 0.16, 0.92),
        normal_tex=scale_normal_tex, serpentine=True, rough=0.28, metal=0.14,
    )

    # 3. IRONJAW (Sunken Shipwreck Armored Dreadnought Barracuda)
    make_boss(
        "M_BossIronjaw",
        """
            float along = BodyCoord.x; float h = BodyCoord.y;
            float plate = smoothstep(0.25, 0.75, sin(along * 52.0 - h * 5.0));
            float3 ironBack = float3(0.14, 0.12, 0.11);
            float3 bronzeFlank = float3(0.54, 0.38, 0.22);
            float3 steelBelly = float3(0.72, 0.74, 0.78);
            float3 c = lerp(lerp(steelBelly, bronzeFlank, smoothstep(0.22, 0.56, h)), ironBack, smoothstep(0.62, 0.90, h));
            return lerp(c, float3(0.95, 0.52, 0.14), plate * smoothstep(0.55, 0.88, h) * 0.55);
        """,
        glow_rgb=(1.00, 0.62, 0.18), rage_rgb=(1.00, 0.28, 0.06),
        normal_tex=scale_normal_tex, serpentine=False, rough=0.22, metal=0.62,
    )

    # 4. MANGROVE KING (Mangrove Nursery Ancient Sovereign Goliath Grouper)
    make_boss(
        "M_BossMangroveKing",
        """
            float along = BodyCoord.x; float h = BodyCoord.y;
            float spots = smoothstep(0.35, 0.82, sin(along * 40.0) * cos(h * 22.0));
            float3 emeraldBack = float3(0.06, 0.28, 0.16);
            float3 goldFlank   = float3(0.76, 0.56, 0.14);
            float3 creamBelly  = float3(0.84, 0.80, 0.58);
            float3 c = lerp(lerp(creamBelly, goldFlank, smoothstep(0.20, 0.55, h)), emeraldBack, smoothstep(0.60, 0.90, h));
            return lerp(c, float3(1.00, 0.82, 0.24), spots * 0.65);
        """,
        glow_rgb=(0.98, 0.80, 0.22), rage_rgb=(1.00, 0.36, 0.10),
        normal_tex=scale_normal_tex, serpentine=False, rough=0.26, metal=0.28,
    )


# ============================================================================
# Phase 4 (#170): Above-Water Andaman Archipelago & 4-Biome Skyline Shaders
# ============================================================================

def build_surface_archipelago_materials(rock_alb, rock_nrm, rock_orm, sand_alb, sand_nrm, sand_orm, kelp_alb, kelp_nrm, env_mpc):
    """Creates 8 dedicated above-water PBR + Wind/Wing WPO shaders for the 360-degree Andaman Archipelago."""
    wave_t_fn = lambda mat: mpc_scalar(mat, env_mpc, "WaveTime")

    # 1. M_SurfaceKarstCliff: Iconic Koh Phi Phi undercut limestone cliff + dark wet tidal zone + emerald jungle ledges!
    karst = new_material("M_SurfaceKarstCliff")
    EDITOR.delete_all_material_expressions(karst)
    karst.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    karst.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    karst.set_editor_property("used_with_nanite", True)
    karst.set_editor_property("used_with_instanced_static_meshes", True)
    wp = EDITOR.create_material_expression(karst, unreal.MaterialExpressionWorldPosition)
    wn = EDITOR.create_material_expression(karst, unreal.MaterialExpressionVertexNormalWS)
    uv_xy = make_custom(karst, "return WorldPos.xy * 0.0014;", unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")])
    uv_xz = make_custom(karst, "return WorldPos.xz * 0.0014;", unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")])
    uv_yz = make_custom(karst, "return WorldPos.yz * 0.0014;", unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", wp, "")])
    ra_xy = sample_tex(karst, rock_alb, uv_xy, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    ra_xz = sample_tex(karst, rock_alb, uv_xz, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    ra_yz = sample_tex(karst, rock_alb, uv_yz, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    rn_xz = sample_tex(karst, rock_nrm, uv_xz, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    rn_yz = sample_tex(karst, rock_nrm, uv_yz, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    ro_xz = sample_tex(karst, rock_orm, uv_xz, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    ka_xy = sample_tex(karst, kelp_alb, uv_xy, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    k_col = make_custom(
        karst,
        """
            float3 w = pow(abs(normalize(WorldNormal)), 4.0);
            w /= max(w.x + w.y + w.z, 0.0001);
            float3 texRock = (AYZ * w.x + AXZ * w.y + AXY * w.z);
            // Bright sunlit Koh Phi Phi creamy-silver Andaman limestone + subtle vertical mineral weather streaks!
            float strata = 0.5 + 0.5 * sin(WorldPos.z * 0.012 + sin(WorldPos.x * 0.0025) * 1.4);
            float streak = 0.84 + 0.16 * sin(WorldPos.x * 0.007 + WorldPos.y * 0.006);
            float3 limestone = lerp(float3(0.56, 0.53, 0.47), float3(0.76, 0.71, 0.61), strata) * streak * (0.72 + 0.48 * texRock);
            // Natural dark-olive wet tidal algae band right at waterline (Z = 60..210cm)
            float tidal = smoothstep(225.0, 125.0, WorldPos.z) * smoothstep(-40.0, 80.0, WorldPos.z);
            limestone = lerp(limestone, float3(0.20, 0.24, 0.20) * (0.75 + 0.4 * texRock), tidal * 0.62);
            // Organic tropical jungle moss & fern vegetation draping over upper 40% of cliff ledges & summits!
            float mossSlope = smoothstep(0.26, 0.72, WorldNormal.z);
            float heightPatch = smoothstep(950.0, 2150.0, WorldPos.z) * (0.5 + 0.5 * sin(WorldPos.x * 0.0045 - WorldPos.y * 0.004));
            float mossCap = saturate(mossSlope * smoothstep(260.0, 750.0, WorldPos.z) * 0.92 + heightPatch * 0.58);
            float3 jungleCol = lerp(float3(0.09, 0.28, 0.10), float3(0.24, 0.48, 0.16), saturate(KelpAlb.g * 1.3 + WorldNormal.z * 0.35));
            return lerp(limestone, jungleCol, mossCap);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("AXY", ra_xy, ""), ("AXZ", ra_xz, ""), ("AYZ", ra_yz, ""), ("KelpAlb", ka_xy, ""), ("WorldPos", wp, ""), ("WorldNormal", wn, "")],
    )
    k_nrm = make_custom(karst, "return normalize(lerp(NXZ, NYZ, abs(WorldNormal.x)));",
                        unreal.CustomMaterialOutputType.CMOT_FLOAT3, [("NXZ", rn_xz, ""), ("NYZ", rn_yz, ""), ("WorldNormal", wn, "")])
    k_rough = make_custom(
        karst,
        """
            float tidal = smoothstep(250.0, 125.0, WorldPos.z) * smoothstep(-60.0, 80.0, WorldPos.z);
            float baseR = lerp(0.62, 0.90, ORM.g);
            return lerp(baseR, 0.20, tidal * 0.85);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("ORM", ro_xz, ""), ("WorldPos", wp, "")],
    )
    EDITOR.connect_material_property(k_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(k_nrm, "", unreal.MaterialProperty.MP_NORMAL)
    EDITOR.connect_material_property(k_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(karst)

    # 2. M_SurfaceTidalSand: Sunlit Andaman golden-white beach sand + wet wave-washed shoreline sheen!
    sand = new_material("M_SurfaceTidalSand")
    EDITOR.delete_all_material_expressions(sand)
    sand.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    sand.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    sand.set_editor_property("used_with_nanite", True)
    sand.set_editor_property("used_with_instanced_static_meshes", True)
    swp = EDITOR.create_material_expression(sand, unreal.MaterialExpressionWorldPosition)
    suv = make_custom(sand, "return WorldPos.xy * 0.0022;", unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", swp, "")])
    sa = sample_tex(sand, sand_alb, suv, unreal.MaterialSamplerType.SAMPLERTYPE_COLOR)
    sn = sample_tex(sand, sand_nrm, suv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    so = sample_tex(sand, sand_orm, suv, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    s_col = make_custom(
        sand,
        """
            float dryMask = smoothstep(118.0, 152.0, WorldPos.z);
            float wetBand = smoothstep(82.0, 112.0, WorldPos.z) * (1.0 - dryMask);
            float3 drySand = SandAlb * float3(1.18, 1.10, 0.92) + float3(0.08, 0.06, 0.03);
            float3 wetSand = SandAlb * float3(0.58, 0.52, 0.42);
            float3 subSand = SandAlb * float3(0.45, 0.82, 0.80);
            float3 c = lerp(subSand, wetSand, smoothstep(75.0, 108.0, WorldPos.z));
            return lerp(c, drySand, dryMask);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("SandAlb", sa, ""), ("WorldPos", swp, "")],
    )
    s_rough = make_custom(
        sand,
        """
            float dryMask = smoothstep(118.0, 152.0, WorldPos.z);
            float wetBand = smoothstep(82.0, 112.0, WorldPos.z) * (1.0 - dryMask);
            return lerp(lerp(0.68, 0.88, ORM.g), 0.16, wetBand);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT1,
        [("ORM", so, ""), ("WorldPos", swp, "")],
    )
    EDITOR.connect_material_property(s_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(sn, "", unreal.MaterialProperty.MP_NORMAL)
    EDITOR.connect_material_property(s_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    finish(sand)

    foliage_model = getattr(unreal.MaterialShadingModel, "MSM_TWO_SIDED_FOLIAGE", unreal.MaterialShadingModel.MSM_SUBSURFACE)

    # 3. M_SurfaceTropicalPalm: Ringed bark trunk (UV.x < 0.45) + backlit sunlit emerald palm fronds (UV.x >= 0.45) + Breeze WPO!
    palm = new_material("M_SurfaceTropicalPalm")
    EDITOR.delete_all_material_expressions(palm)
    palm.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    palm.set_editor_property("shading_model", foliage_model)
    palm.set_editor_property("two_sided", True)
    palm.set_editor_property("used_with_nanite", False)
    palm.set_editor_property("used_with_instanced_static_meshes", True)
    pwp = EDITOR.create_material_expression(palm, unreal.MaterialExpressionWorldPosition)
    puv = EDITOR.create_material_expression(palm, unreal.MaterialExpressionTextureCoordinate)
    pwt = wave_t_fn(palm)
    p_col = make_custom(
        palm,
        """
            float isFrond = smoothstep(0.42, 0.52, UV.x);
            float rings = 0.72 + 0.28 * sin(UV.y * 85.0);
            float3 bark = float3(0.32, 0.23, 0.15) * rings;
            float veins = 0.86 + 0.14 * sin((UV.x - 0.55) * 90.0 + UV.y * 28.0);
            float3 frondBase = float3(0.08, 0.34, 0.08);
            float3 frondTip  = float3(0.28, 0.68, 0.16);
            float3 frond = lerp(frondBase, frondTip, smoothstep(0.10, 0.92, UV.y)) * veins;
            return lerp(bark, frond, isFrond);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", puv, "")],
    )
    p_sss = make_custom(palm, "return lerp(float3(0.0,0.0,0.0), float3(0.34, 0.78, 0.16), smoothstep(0.42, 0.52, UV.x));",
                        unreal.CustomMaterialOutputType.CMOT_FLOAT3, [("UV", puv, "")])
    p_wpo = make_custom(
        palm,
        """
            float isFrond = smoothstep(0.42, 0.52, UV.x);
            float bend = UV.y * UV.y;
            float phase = WaveT * 1.9 + WorldPos.x * 0.002 + WorldPos.y * 0.0018;
            float gust = sin(phase) + 0.38 * sin(phase * 2.3 + 1.4);
            float swayTrunk = (1.0 - isFrond) * smoothstep(220.0, 1200.0, WorldPos.z) * 14.0;
            float swayFrond = isFrond * bend * 34.0;
            return float3(gust * (swayTrunk + swayFrond), cos(phase * 0.85) * swayFrond * 0.55, sin(phase * 1.6) * swayFrond * 0.25);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", puv, ""), ("WorldPos", pwp, ""), ("WaveT", pwt, "")],
    )
    EDITOR.connect_material_property(p_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    wire(palm, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=0.52)
    sss_prop = find_material_property("MP_SUBSURFACE_COLOR")
    if sss_prop is not None:
        EDITOR.connect_material_property(p_sss, "", sss_prop)
    EDITOR.connect_material_property(p_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    finish(palm)

    # 4. M_SurfaceCliffFoliage: Lush tropical cliff-cap ferns, pandanus & rainforest foliage!
    cfol = new_material("M_SurfaceCliffFoliage")
    EDITOR.delete_all_material_expressions(cfol)
    cfol.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    cfol.set_editor_property("shading_model", foliage_model)
    cfol.set_editor_property("two_sided", True)
    cfol.set_editor_property("used_with_nanite", False)
    cfol.set_editor_property("used_with_instanced_static_meshes", True)
    fwp = EDITOR.create_material_expression(cfol, unreal.MaterialExpressionWorldPosition)
    fwn = EDITOR.create_material_expression(cfol, unreal.MaterialExpressionVertexNormalWS)
    fuv = EDITOR.create_material_expression(cfol, unreal.MaterialExpressionTextureCoordinate)
    fwt = wave_t_fn(cfol)
    fn_tex = sample_tex(cfol, kelp_nrm, fuv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    f_col = make_custom(
        cfol,
        """
            float var = 0.5 + 0.5 * sin(WorldPos.x * 0.004 + WorldPos.y * 0.003);
            float topSun = smoothstep(-0.1, 0.85, WorldNormal.z);
            float3 deepJade = float3(0.04, 0.20, 0.07);
            float3 emerald  = float3(0.14, 0.44, 0.13);
            float3 sunLime  = float3(0.32, 0.62, 0.18);
            float3 c = lerp(deepJade, emerald, saturate(UV.y * 0.7 + topSun * 0.45));
            return lerp(c, sunLime, topSun * var * 0.55);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("WorldPos", fwp, ""), ("WorldNormal", fwn, ""), ("UV", fuv, "")],
    )
    f_wpo = make_custom(
        cfol,
        """
            float b = UV.y * UV.y;
            float ph = WaveT * 1.7 + WorldPos.x * 0.003 + WorldPos.y * 0.003;
            return float3(sin(ph) * 14.0 * b, cos(ph * 0.9) * 10.0 * b, 0.0);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", fuv, ""), ("WorldPos", fwp, ""), ("WaveT", fwt, "")],
    )
    EDITOR.connect_material_property(f_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(fn_tex, "", unreal.MaterialProperty.MP_NORMAL)
    wire(cfol, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=0.56)
    if sss_prop is not None:
        wire(cfol, unreal.MaterialExpressionConstant3Vector, sss_prop, constant=unreal.LinearColor(0.24, 0.64, 0.16, 1))
    EDITOR.connect_material_property(f_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    finish(cfol)

    # 5. M_SurfaceShipwreckMast: Salt-bleached timber mast (UV.x < 0.48) + tattered wind-billowing canvas sail (UV.x >= 0.48)!
    mast = new_material("M_SurfaceShipwreckMast")
    EDITOR.delete_all_material_expressions(mast)
    mast.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    mast.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    mast.set_editor_property("two_sided", True)
    mast.set_editor_property("used_with_nanite", False)
    mast.set_editor_property("used_with_instanced_static_meshes", True)
    mwp = EDITOR.create_material_expression(mast, unreal.MaterialExpressionWorldPosition)
    muv = EDITOR.create_material_expression(mast, unreal.MaterialExpressionTextureCoordinate)
    mwt = wave_t_fn(mast)
    m_col = make_custom(
        mast,
        """
            float isSail = smoothstep(0.46, 0.54, UV.x);
            float grain = 0.74 + 0.26 * sin(WorldPos.z * 0.18 + WorldPos.x * 0.07);
            float3 timber = float3(0.14, 0.095, 0.062) * grain;
            float wetBase = smoothstep(220.0, 95.0, WorldPos.z);
            timber = lerp(timber, float3(0.055, 0.085, 0.065), wetBase * 0.72);
            float weave = 0.88 + 0.12 * sin(UV.x * 160.0) * cos(UV.y * 160.0);
            float grime = smoothstep(0.42, 0.98, UV.y);
            float3 sail = lerp(float3(0.68, 0.62, 0.50), float3(0.32, 0.29, 0.22), grime * 0.68) * weave;
            return lerp(timber, sail, isSail);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", muv, ""), ("WorldPos", mwp, "")],
    )
    m_wpo = make_custom(
        mast,
        """
            float isSail = smoothstep(0.46, 0.54, UV.x);
            float hang = saturate(UV.y);
            float ph = WaveT * 3.4 + UV.x * 11.0 + WorldPos.z * 0.008;
            float billow = (sin(ph) * 28.0 + sin(ph * 1.9 + 1.1) * 14.0) * hang * isSail;
            return float3(billow, billow * 0.38, sin(ph * 0.7) * 9.0 * hang * isSail);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", muv, ""), ("WorldPos", mwp, ""), ("WaveT", mwt, "")],
    )
    EDITOR.connect_material_property(m_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    wire(mast, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=0.84)
    wire(mast, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=0.28)
    if sss_prop is not None:
        wire(mast, unreal.MaterialExpressionConstant3Vector, sss_prop, constant=unreal.LinearColor(0.55, 0.48, 0.34, 1))
    EDITOR.connect_material_property(m_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    finish(mast)

    # 6. M_SurfaceMangroveCanopy: Overarching tropical Rhizophora mangrove crown (bark UV.x < 0.46 + sunlit leaves UV.x >= 0.46)!
    mcan = new_material("M_SurfaceMangroveCanopy")
    EDITOR.delete_all_material_expressions(mcan)
    mcan.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    mcan.set_editor_property("shading_model", foliage_model)
    mcan.set_editor_property("two_sided", True)
    mcan.set_editor_property("used_with_nanite", False)
    mcan.set_editor_property("used_with_instanced_static_meshes", True)
    cwp = EDITOR.create_material_expression(mcan, unreal.MaterialExpressionWorldPosition)
    cwn = EDITOR.create_material_expression(mcan, unreal.MaterialExpressionVertexNormalWS)
    cuv = EDITOR.create_material_expression(mcan, unreal.MaterialExpressionTextureCoordinate)
    cwt = wave_t_fn(mcan)
    c_col = make_custom(
        mcan,
        """
            float isLeaf = smoothstep(0.42, 0.52, UV.x);
            float3 bark = float3(0.32, 0.22, 0.14) * (0.82 + 0.18 * sin(WorldPos.z * 0.12));
            float topSun = smoothstep(-0.35, 0.75, WorldNormal.z);
            float3 shadeGreen = float3(0.11, 0.34, 0.13);
            float3 sunGreen   = float3(0.30, 0.64, 0.18);
            float3 leaf = lerp(shadeGreen, sunGreen, topSun * 0.72 + 0.18 * sin(WorldPos.x * 0.01));
            return lerp(bark, leaf, isLeaf);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", cuv, ""), ("WorldPos", cwp, ""), ("WorldNormal", cwn, "")],
    )
    c_em = make_custom(
        mcan,
        "float isLeaf = smoothstep(0.42, 0.52, UV.x); return float3(0.05, 0.16, 0.04) * isLeaf;",
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", cuv, "")],
    )
    c_wpo = make_custom(
        mcan,
        """
            float isLeaf = smoothstep(0.42, 0.52, UV.x);
            float ph = WaveT * 1.55 + WorldPos.x * 0.0025 + WorldPos.y * 0.0022;
            return float3(sin(ph) * 12.0 * isLeaf, cos(ph * 0.85) * 9.0 * isLeaf, 0.0);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", cuv, ""), ("WorldPos", cwp, ""), ("WaveT", cwt, "")],
    )
    EDITOR.connect_material_property(c_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(c_em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    wire(mcan, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=0.52)
    if sss_prop is not None:
        wire(mcan, unreal.MaterialExpressionConstant3Vector, sss_prop, constant=unreal.LinearColor(0.38, 0.82, 0.22, 1))
    EDITOR.connect_material_property(c_wpo, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    finish(mcan)

    # 7. M_SurfaceBasaltPillar: Volcanic dark obsidian-slate hexagonal columns + wet splash band + Abyss night biolum veins!
    basalt = new_material("M_SurfaceBasaltPillar")
    EDITOR.delete_all_material_expressions(basalt)
    basalt.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    basalt.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    basalt.set_editor_property("used_with_nanite", True)
    basalt.set_editor_property("used_with_instanced_static_meshes", True)
    bwp = EDITOR.create_material_expression(basalt, unreal.MaterialExpressionWorldPosition)
    buv = make_custom(basalt, "return float2(WorldPos.x + WorldPos.y, WorldPos.z) * 0.0018;",
                      unreal.CustomMaterialOutputType.CMOT_FLOAT2, [("WorldPos", bwp, "")])
    bn = sample_tex(basalt, rock_nrm, buv, unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    bo = sample_tex(basalt, rock_orm, buv, unreal.MaterialSamplerType.SAMPLERTYPE_MASKS)
    b_col = make_custom(
        basalt,
        """
            float joint = smoothstep(0.86, 0.98, abs(sin(WorldPos.z * 0.035)));
            float wet = smoothstep(260.0, 115.0, WorldPos.z);
            float3 darkBasalt = lerp(float3(0.06, 0.075, 0.10), float3(0.13, 0.15, 0.19), ORM.r);
            darkBasalt *= (1.0 - 0.35 * joint);
            return lerp(darkBasalt, darkBasalt * 0.55, wet * 0.65);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("ORM", bo, ""), ("WorldPos", bwp, "")],
    )
    b_rough = make_custom(
        basalt, "float wet = smoothstep(260.0, 115.0, WorldPos.z); return lerp(lerp(0.46, 0.78, ORM.g), 0.14, wet);",
        unreal.CustomMaterialOutputType.CMOT_FLOAT1, [("ORM", bo, ""), ("WorldPos", bwp, "")],
    )
    b_em = make_custom(
        basalt,
        """
            float crack = pow(saturate(sin(WorldPos.z * 0.025 + WorldPos.x * 0.008)), 10.0);
            float lowMask = smoothstep(650.0, 140.0, WorldPos.z) * smoothstep(-400.0, 90.0, WorldPos.z);
            return float3(0.08, 0.56, 0.92) * (crack * lowMask * saturate(BioB) * 0.45);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("WorldPos", bwp, ""), ("BioB", mpc_scalar(basalt, env_mpc, "BiolumBoost"), "")],
    )
    EDITOR.connect_material_property(b_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    EDITOR.connect_material_property(bn, "", unreal.MaterialProperty.MP_NORMAL)
    EDITOR.connect_material_property(b_rough, "", unreal.MaterialProperty.MP_ROUGHNESS)
    wire(basalt, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=0.68)
    EDITOR.connect_material_property(b_em, "", unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    finish(basalt)

    # 8. M_SurfaceSeabird: Graceful Andaman Sea Eagle / Tern with out-of-phase GPU ISM flap-and-glide WPO!
    bird = new_material("M_SurfaceSeabird")
    EDITOR.delete_all_material_expressions(bird)
    bird.set_editor_property("blend_mode", unreal.BlendMode.BLEND_OPAQUE)
    bird.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    bird.set_editor_property("two_sided", True)
    bird.set_editor_property("used_with_nanite", False)
    bird.set_editor_property("used_with_instanced_static_meshes", True)
    buv_b = EDITOR.create_material_expression(bird, unreal.MaterialExpressionTextureCoordinate)
    b_plumage = make_custom(
        bird,
        """
            float tipMask = smoothstep(0.76, 0.94, UV.x);
            float3 whitePlume = float3(0.95, 0.96, 0.98);
            float3 slateTip   = float3(0.14, 0.17, 0.22);
            return lerp(whitePlume, slateTip, tipMask);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("UV", buv_b, "")],
    )
    EDITOR.connect_material_property(b_plumage, "", unreal.MaterialProperty.MP_BASE_COLOR)
    wire(bird, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=0.58)
    bpos = EDITOR.create_material_expression(bird, unreal.MaterialExpressionPreSkinnedPosition)
    brand = EDITOR.create_material_expression(bird, unreal.MaterialExpressionPerInstanceRandom)
    bwt = wave_t_fn(bird)
    wing_local = make_custom(
        bird,
        """
            float spanFrac = saturate((abs(LocalPos.y) - 8.0) / 98.0);
            float seed = InstRand * 6.28318;
            // Natural tropical seabird cycle: rhythmic wingbeats alternating with graceful thermal glides!
            float glideGate = smoothstep(-0.15, 0.55, sin(WaveT * 0.72 + seed * 1.7));
            float flap = sin(WaveT * (6.2 + InstRand * 2.0) + seed - spanFrac * 0.85);
            float zWing = (spanFrac * spanFrac) * 44.0 * flap * lerp(0.15, 1.0, glideGate);
            return float3(0.0, 0.0, zWing);
        """,
        unreal.CustomMaterialOutputType.CMOT_FLOAT3,
        [("LocalPos", bpos, ""), ("InstRand", brand, ""), ("WaveT", bwt, "")],
    )
    b_to_world = EDITOR.create_material_expression(bird, unreal.MaterialExpressionTransform)
    b_to_world.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    b_to_world.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    EDITOR.connect_material_expressions(wing_local, "", b_to_world, "")
    EDITOR.connect_material_property(b_to_world, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)
    finish(bird)


def main():
    # 1. Import UI Logo + Ability Icons + Upgraded 512px Fish Scales Normal Map.
    for ui_file in ("T_UI_Logo.png", "T_UI_Icon_Lunge.png", "T_UI_Icon_Dart.png", "T_UI_Icon_CoilStrike.png"):
        if (UI_DIR / ui_file).is_file():
            import_ui_texture(ui_file)

    scale_normal = None
    if (UI_DIR / "T_FishScales_Normal.png").is_file():
        scale_normal = import_normal_texture(
            UI_DIR / "T_FishScales_Normal.png",
            "/Game/Imported/Fish/Textures",
            flip_green=False,
            replace=True,
        )

    # 2. Import Photoreal Subnautica-2 PBR Environment Texture Sets, Spectral Water Waves & Shark Denticles!
    caustics_tex = import_albedo_texture(TEX_DIR / "T_WaterCaustics.png", REEF_TEX, replace=True)
    water_wave_nrm = import_normal_texture(TEX_DIR / "T_WaterWave_Normal.png", REEF_TEX, flip_green=False, replace=True)
    denticle_nrm = import_normal_texture(TEX_DIR / "T_SharkDenticles_Normal.png", "/Game/Imported/Fish/Textures", flip_green=False, replace=True)

    sand_alb = import_albedo_texture(TEX_DIR / "T_Sand_Albedo.png", REEF_TEX, replace=True)
    sand_nrm = import_normal_texture(TEX_DIR / "T_Sand_Normal.png", REEF_TEX, flip_green=False, replace=True)
    sand_orm = import_linear_texture(TEX_DIR / "T_Sand_ORM.png", REEF_TEX, replace=True)

    rock_alb = import_albedo_texture(TEX_DIR / "T_Rock_Albedo.png", REEF_TEX, replace=True)
    rock_nrm = import_normal_texture(TEX_DIR / "T_Rock_Normal.png", REEF_TEX, flip_green=False, replace=True)
    rock_orm = import_linear_texture(TEX_DIR / "T_Rock_ORM.png", REEF_TEX, replace=True)

    coral_alb = import_albedo_texture(TEX_DIR / "T_Coral_Albedo.png", REEF_TEX, replace=True)
    coral_nrm = import_normal_texture(TEX_DIR / "T_Coral_Normal.png", REEF_TEX, flip_green=False, replace=True)
    coral_orm = import_linear_texture(TEX_DIR / "T_Coral_ORM.png", REEF_TEX, replace=True)

    kelp_alb = import_albedo_texture(TEX_DIR / "T_Kelp_Albedo.png", REEF_TEX, replace=True)
    kelp_nrm = import_normal_texture(TEX_DIR / "T_Kelp_Normal.png", REEF_TEX, flip_green=False, replace=True)
    kelp_orm = import_linear_texture(TEX_DIR / "T_Kelp_ORM.png", REEF_TEX, replace=True)

    # 3. Import Hero Creature Meshes with Lighthill Fish Biomechanics + Voronoi Caustics.
    import_creature_mesh(
        FISH, "amphiprion_ocellaris", "Ocellaris",
        {
            "skin": ("Skin", True, .18),
            "fins": ("Fins", True, .24),
            "pectoral": ("Pectoral", True, .24),
            "eye": ("Eye", False, .04),
        },
        "/Game/Imported/Fish/Textures",
        scale_normal, caustics_tex,
    )
    if (CORAL_HIND / "cephalopholis_miniata.fbx").is_file():
        grouper_slots = {
            "skin": ("Skin", True, .16),
            "fins": ("Fins", True, .22),
            "pectoral": ("Pectoral", True, .22),
            "eye": ("Eye", True, .04),
        }
        import_creature_mesh(
            CORAL_HIND, "cephalopholis_miniata", "Grouper",
            grouper_slots,
            "/Game/Imported/Fish/GrouperTextures",
            scale_normal, caustics_tex,
            lod_paths=(
                CORAL_HIND / "cephalopholis_miniata_LOD1.fbx",
                CORAL_HIND / "cephalopholis_miniata_LOD2.fbx",
            ),
        )
        if CORAL_HIND_SKEL.is_file():
            import_skeletal_creature(
                CORAL_HIND_SKEL,
                "/Game/Imported/Fish/Skeletal",
                CORAL_HIND, "Grouper",
                grouper_slots,
                "/Game/Imported/Fish/GrouperTextures",
                scale_normal, caustics_tex,
            )

    if (MESH_DIR / "moray_eel.obj").is_file():
        import_procedural_creature(MESH_DIR / "moray_eel.obj", build_moray_materials(scale_normal, caustics_tex))
    if (MESH_DIR / "whale_shark.obj").is_file():
        import_procedural_creature(MESH_DIR / "whale_shark.obj", build_whale_shark_materials(denticle_nrm, caustics_tex))
    if (MESH_DIR / "barracuda.obj").is_file():
        import_procedural_creature(MESH_DIR / "barracuda.obj", build_barracuda_materials(scale_normal, caustics_tex))
    if (MESH_DIR / "reef_shark.obj").is_file():
        import_procedural_creature(MESH_DIR / "reef_shark.obj", build_reef_shark_materials(denticle_nrm, caustics_tex))
    if (MESH_DIR / "chromis_reef.obj").is_file():
        import_procedural_creature(MESH_DIR / "chromis_reef.obj", build_chromis_materials(scale_normal, caustics_tex))

    # 4. Keep legacy ReefKit imports + Import 12 High-Detail Subnautica-2 Nanite Reef Meshes!
    for name in ("LimestoneBoulder", "LimestoneShelf", "Staghorn", "PlateCoral", "TubeSponges", "Seagrass", "Kelp"):
        import_static(REEF / f"{name}.fbx", "/Game/Imported/Reef", nanite=True)

    # Concave hollow swim-through karst arch, sunken shipwreck & mangrove root cathedrals: exact per-poly collision!
    for concave_fname in ("reef_arch_karst.obj", "shipwreck_hull.obj", "shipwreck_ribs.obj", "mangrove_root_cluster.obj"):
        if (MESH_DIR / concave_fname).is_file():
            import_static(MESH_DIR / concave_fname, "/Game/Imported/Reef", nanite=False, replace=False, complex_concave=True)

    nanite_reef_objs = (
        "reef_boulder_craggy.obj",
        "reef_shelf_overhang.obj",
        "coral_table_tiered.obj",
        "coral_staghorn_lush.obj",
        "coral_brain_ribbed.obj",
        "coral_tube_cluster.obj",
        "kelp_frond_stalk.obj",
        "seagrass_tuft.obj",
        "pebble_cluster.obj",
        "anemone_cluster.obj",
    )
    for fname in nanite_reef_objs:
        if (MESH_DIR / fname).is_file():
            import_static(MESH_DIR / fname, "/Game/Imported/Reef", nanite=True, replace=False)

    for fname in ("plankton_cluster.obj", "sunbeam_shaft.obj"):
        if (MESH_DIR / fname).is_file():
            import_static(MESH_DIR / fname, "/Game/Imported/Reef", nanite=False, replace=False)

    # Phase 3 (#165): 550m Concentric Radial Ocean Surface Grid (Translucent -> non-Nanite, no collision)
    if (MESH_DIR / "SM_OceanSurfaceGrid.obj").is_file():
        ocean_mesh = import_static(MESH_DIR / "SM_OceanSurfaceGrid.obj", "/Game/Imported/Reef", nanite=False, replace=False)
        sm_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        if sm_sub is not None:
            sm_sub.remove_collisions(ocean_mesh)
        ASSETS.save_loaded_asset(ocean_mesh)

    # Phase 4 (#170): Import 11 Above-Water Andaman Archipelago & 4-Biome Skyline Meshes into /Game/Imported/Surface/!
    reimport_surface_stems = set()
    surface_nanite_objs = (
        "SM_KarstIslandStack_A.obj",
        "SM_KarstIslandStack_B.obj",
        "SM_KarstIslandStack_C.obj",
        "SM_TidalSandbar.obj",
        "SM_BasaltSeaPillar.obj",
    )
    for fname in surface_nanite_objs:
        if (MESH_DIR / fname).is_file():
            stem = Path(fname).stem
            pkg = f"/Game/Imported/Surface/{stem}"
            if stem in reimport_surface_stems and ASSETS.does_asset_exist(pkg):
                ASSETS.delete_asset(pkg)
            import_static(MESH_DIR / fname, "/Game/Imported/Surface", nanite=True, replace=False)

    surface_wpo_objs = (
        "SM_TropicalPalm_A.obj",
        "SM_TropicalPalm_B.obj",
        "SM_CliffFoliage.obj",
        "SM_ShipwreckBrokenMast.obj",
        "SM_MangroveCanopy.obj",
        "SM_Seabird.obj",
    )
    for fname in surface_wpo_objs:
        if (MESH_DIR / fname).is_file():
            stem = Path(fname).stem
            pkg = f"/Game/Imported/Surface/{stem}"
            if stem in reimport_surface_stems and ASSETS.does_asset_exist(pkg):
                ASSETS.delete_asset(pkg)
            wpo_mesh = import_static(MESH_DIR / fname, "/Game/Imported/Surface", nanite=False, replace=False)
            sm_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
            if sm_sub is not None:
                sm_sub.remove_collisions(wpo_mesh)
            ASSETS.save_loaded_asset(wpo_mesh)

    # Phase 5 (#174-#175): Import 2-tri SM_PlanktonCard.obj into /Game/Imported/VFX/ (no collision, non-Nanite)
    if (MESH_DIR / "SM_PlanktonCard.obj").is_file():
        pcard_pkg = "/Game/Imported/VFX/SM_PlanktonCard"
        if ASSETS.does_asset_exist(pcard_pkg):
            ASSETS.delete_asset(pcard_pkg)
        pcard_mesh = import_static(MESH_DIR / "SM_PlanktonCard.obj", "/Game/Imported/VFX", nanite=False, replace=False)
        sm_sub = unreal.get_editor_subsystem(unreal.StaticMeshEditorSubsystem)
        if sm_sub is not None:
            sm_sub.remove_collisions(pcard_mesh)
        ASSETS.save_loaded_asset(pcard_mesh)

    # 5. Build Global Day/Night/Dual-Domain MPC + Subnautica-2 Phase 3, 4 & 5 Photoreal Environment Shaders, Niagara VFX, Bosses & Mass Boids!
    env_mpc = create_environment_mpc()
    build_surface_archipelago_materials(rock_alb, rock_nrm, rock_orm, sand_alb, sand_nrm, sand_orm, kelp_alb, kelp_nrm, env_mpc=env_mpc)
    build_seabed_sand_material(sand_alb, sand_nrm, sand_orm, rock_alb, rock_nrm, coral_alb, caustics_tex, env_mpc=env_mpc)
    build_triplanar_limestone_material(rock_alb, rock_nrm, rock_orm, sand_alb, caustics_tex, env_mpc=env_mpc)
    build_pbr_coral_material("M_NurseryCoralWarm",   (.88, .22, .12), (1.00, .58, .32), .48, coral_alb, coral_nrm, coral_orm, caustics_tex, env_mpc=env_mpc)
    build_pbr_coral_material("M_NurseryCoralViolet", (.34, .12, .68), (.82, .52, 1.00), .68, coral_alb, coral_nrm, coral_orm, caustics_tex, env_mpc=env_mpc)
    build_pbr_coral_material("M_NurseryCoralAqua",   (.06, .54, .68), (.36, 1.00, 1.00), .64, coral_alb, coral_nrm, coral_orm, caustics_tex, env_mpc=env_mpc)
    build_pbr_coral_material("M_NurseryCoralGold",   (.78, .48, .12), (1.00, .82, .36), .46, coral_alb, coral_nrm, coral_orm, caustics_tex, env_mpc=env_mpc)
    build_pbr_anemone_material(coral_nrm, caustics_tex, env_mpc=env_mpc)
    build_pbr_kelp_material(kelp_alb, kelp_nrm, kelp_orm, caustics_tex, env_mpc=env_mpc)
    build_mass_boids_material(scale_normal, caustics_tex, env_mpc=env_mpc)
    build_shipwreck_materials(rock_alb, rock_nrm, rock_orm, caustics_tex, env_mpc=env_mpc)
    build_mangrove_bark_material(rock_alb, rock_nrm, rock_orm, kelp_alb, caustics_tex, env_mpc=env_mpc)
    build_apex_boss_materials(scale_normal, denticle_nrm, caustics_tex)

    build_snells_window_water(water_wave_nrm, caustics_tex, env_mpc=env_mpc)
    build_caustics_light_function(caustics_tex, env_mpc=env_mpc)
    build_underwater_post_process(env_mpc=env_mpc)
    build_volumetric_cloud_material(env_mpc=env_mpc)
    build_god_ray_material(env_mpc=env_mpc)
    build_translucent_vfx_materials(env_mpc=env_mpc)
    build_phase5_niagara_vfx_suite(env_mpc=env_mpc)

    # 6. Iridescent Wet-Scaled Reef AI Fish (Coral Hind fallback, Rival).
    build_wet_reef_fish_material(
        "M_NurseryCoralHind",
        dorsal_rgb=(.52, .08, .05), flank_rgb=(.82, .22, .10), belly_rgb=(.92, .54, .34),
        rim_rgb=(1.0, .62, .32), scale_normal_tex=scale_normal, caustics_tex=caustics_tex,
    )
    build_wet_reef_fish_material(
        "M_NurseryRival",
        dorsal_rgb=(.24, .04, .08), flank_rgb=(.56, .11, .16), belly_rgb=(.74, .42, .40),
        rim_rgb=(.96, .35, .38), scale_normal_tex=scale_normal, caustics_tex=caustics_tex,
    )

    # 7. Gameplay Props (Flesh chunk, Beacons, Eggs).
    surface("M_NurseryFlesh", (.72, .14, .18), .28)
    beacon = surface("M_NurseryBeacon", (.12, .78, .48), .22)
    wire(beacon, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.12, .78, .48, 1))
    finish(beacon)
    den_beacon = surface("M_NurseryDenBeacon", (.92, .68, .16), .22)
    wire(den_beacon, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.92, .68, .16, 1))
    finish(den_beacon)
    egg = surface("M_NurseryEgg", (.96, .74, .34), .24)
    wire(egg, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.42, .26, .08, 1))
    finish(egg)

    unreal.log("NURSERY_ASSETS_READY")


if __name__ == "__main__":
    main()
