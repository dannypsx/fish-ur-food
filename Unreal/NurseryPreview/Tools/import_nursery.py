"""Run inside Unreal Editor Python. Imports project FBX/PNG files and builds wet PBR underwater shaders."""

from pathlib import Path

import unreal


ROOT = Path(__file__).resolve().parents[3]
FISH = ROOT / "Assets/Resources/Creatures/amphiprion_ocellaris"
CORAL_HIND = ROOT / "Assets/Resources/Creatures/cephalopholis_miniata"
CORAL_HIND_SKEL = ROOT / "ArtSource/Creatures/cephalopholis_miniata/export/cephalopholis_miniata_skeletal.fbx"
REEF = ROOT / "Assets/Resources/ReefKit"
UI_DIR = Path(__file__).resolve().parent / "UI"
MESH_DIR = Path(__file__).resolve().parent / "Meshes"
MATERIALS = "/Game/Imported/Materials"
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


def import_normal_texture(path, destination, flip_green=False, replace=False):
    tex = import_asset(path, destination, replace=replace)
    tex.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
    tex.set_editor_property("srgb", False)
    tex.set_editor_property("flip_green_channel", flip_green)
    ASSETS.save_loaded_asset(tex)
    return tex


def import_static(path, destination, nanite):
    options = unreal.FbxImportUI()
    options.set_editor_property("automated_import_should_detect_type", False)
    options.set_editor_property("mesh_type_to_import", unreal.FBXImportType.FBXIT_STATIC_MESH)
    options.set_editor_property("import_as_skeletal", False)
    options.set_editor_property("import_materials", False)
    options.set_editor_property("import_textures", False)
    settings = options.get_editor_property("static_mesh_import_data")
    settings.set_editor_property("combine_meshes", True)
    settings.set_editor_property("auto_generate_collision", True)
    settings.set_editor_property("build_nanite", nanite)
    mesh = import_asset(path, destination, options)
    if not isinstance(mesh, unreal.StaticMesh):
        raise RuntimeError(f"Expected a static mesh for {path.name}")
    if nanite:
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


def surface(name, color, roughness):
    material = new_material(name)
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_DEFAULT_LIT)
    material.set_editor_property("two_sided", False)
    material.set_editor_property("used_with_nanite", True)
    wire(material, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(*color, 1))
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=roughness)
    return finish(material)


def local_body_coords(material):
    """Computes normalized (along 0..1, height 0..1, lateral -1..1) in the Vertex Shader and interpolates to Pixel Shader."""
    pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedPosition)
    bounds = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedLocalBounds)
    vs_custom = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    vs_custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    vs_custom.set_editor_property("code", """
        float len = max(BoundsMax.y - BoundsMin.y, 0.001);
        float hgt = max(BoundsMax.z - BoundsMin.z, 0.001);
        float wid = max(BoundsMax.x - BoundsMin.x, 0.001);
        float along = saturate((LocalPos.y - BoundsMin.y) / len);
        float height = saturate((LocalPos.z - BoundsMin.z) / hgt);
        float lateral = ((LocalPos.x - BoundsMin.x) / wid) * 2.0 - 1.0;
        return float3(along, height, lateral);
    """)
    inputs = []
    for name in ("LocalPos", "BoundsMin", "BoundsMax"):
        inp = unreal.CustomInput()
        inp.set_editor_property("input_name", name)
        inputs.append(inp)
    vs_custom.set_editor_property("inputs", inputs)
    EDITOR.connect_material_expressions(pos, "", vs_custom, "LocalPos")
    EDITOR.connect_material_expressions(bounds, "Min", vs_custom, "BoundsMin")
    EDITOR.connect_material_expressions(bounds, "Max", vs_custom, "BoundsMax")

    interp = EDITOR.create_material_expression(material, unreal.MaterialExpressionVertexInterpolator)
    if not EDITOR.connect_material_expressions(vs_custom, "", interp, ""):
        raise RuntimeError(f"Could not connect VertexInterpolator on {material.get_name()}")
    return interp


def uv_pattern(material, property_name, code, animated=False):
    output = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    output.set_editor_property("code", code)
    output.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    sources = {"UV": unreal.MaterialExpressionTextureCoordinate}
    if animated:
        sources["PhaseTime"] = unreal.MaterialExpressionTime
    inputs = []
    for name in sources:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        inputs.append(entry)
    output.set_editor_property("inputs", inputs)
    for name, kind in sources.items():
        node = EDITOR.create_material_expression(material, kind)
        if not EDITOR.connect_material_expressions(node, "", output, name):
            raise RuntimeError(f"Could not connect wave input {name}")
    if not EDITOR.connect_material_property(output, "", property_name):
        raise RuntimeError(f"Could not connect {property_name} on {material.get_name()}")


def world_pattern(material, property_name, code, animated=False, need_normal=False,
                  need_actor=False, need_camera=False, output_float=False):
    output = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    output.set_editor_property("code", code)
    output.set_editor_property(
        "output_type",
        unreal.CustomMaterialOutputType.CMOT_FLOAT1 if output_float else unreal.CustomMaterialOutputType.CMOT_FLOAT3,
    )
    sources = {"WorldPos": unreal.MaterialExpressionWorldPosition}
    if animated:
        sources["PhaseTime"] = unreal.MaterialExpressionTime
    if need_normal:
        sources["WorldNormal"] = unreal.MaterialExpressionVertexNormalWS
    if need_actor:
        sources["ActorPos"] = unreal.MaterialExpressionActorPositionWS
    if need_camera:
        sources["CameraVec"] = unreal.MaterialExpressionCameraVectorWS
    inputs = []
    for name in sources:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        inputs.append(entry)
    output.set_editor_property("inputs", inputs)
    for name, kind in sources.items():
        node = EDITOR.create_material_expression(material, kind)
        if not EDITOR.connect_material_expressions(node, "", output, name):
            raise RuntimeError(f"Could not connect world input {name}")
    if not EDITOR.connect_material_property(output, "", property_name):
        raise RuntimeError(f"Could not connect {property_name} on {material.get_name()}")


def wave_normal(material, code, animated=False):
    uv_pattern(material, unreal.MaterialProperty.MP_NORMAL, code, animated)


def find_material_property(*names):
    for name in names:
        prop = getattr(unreal.MaterialProperty, name, None)
        if prop is not None:
            return prop
    return None


def wire_clear_coat(material, coat_strength=0.90, coat_roughness=0.07):
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_CLEAR_COAT)
    prop0 = find_material_property("MP_CUSTOM_DATA_0", "MP_CUSTOM_DATA0", "MP_CLEAR_COAT")
    prop1 = find_material_property("MP_CUSTOM_DATA_1", "MP_CUSTOM_DATA1", "MP_CLEAR_COAT_ROUGHNESS")
    if prop0 is not None:
        wire(material, unreal.MaterialExpressionConstant, prop0, r=coat_strength)
    if prop1 is not None:
        wire(material, unreal.MaterialExpressionConstant, prop1, r=coat_roughness)


def add_underwater_fish_sheen(material, rim_rgb, caustic_strength=0.11):
    rr, rg, rb = rim_rgb
    world_pattern(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR, f"""
        // Underwater sunlit caustic dance across dorsal scales + iridescent wet rim Fresnel.
        float2 P = WorldPos.xy * 0.017;
        float2 W = sin(float2(dot(P, float2(2.15, 0.68)), dot(P, float2(-0.62, 2.28)))
                       + sin(P.yx * 1.42 + PhaseTime * 0.65) * 1.45);
        float caustic = pow(saturate(1.0 - abs(W.x + W.y) * 1.82), 3.4);
        float topMask = smoothstep(-0.05, 0.88, WorldNormal.z);
        float shallow = smoothstep(-1050.0, -220.0, WorldPos.z);
        float ndotv = saturate(dot(normalize(WorldNormal), normalize(CameraVec)));
        float fresnel = pow(1.0 - ndotv, 3.2);
        float3 causticCol = float3(0.24, 0.72, 0.92) * caustic * topMask * shallow * {caustic_strength:.4f};
        float3 rimCol = float3({rr:.4f}, {rg:.4f}, {rb:.4f}) * fresnel * (0.14 + 0.14 * shallow);
        return causticCol + rimCol;
    """, animated=True, need_normal=True, need_camera=True)


def water_surface():
    material = new_material("M_NurseryWaterReef")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    material.set_editor_property("two_sided", True)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.022)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.95)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_OPACITY, r=.08)
    wave_normal(material, """
        // 5-octave photoreal ocean swell + sharp wind-driven capillary sparkle ripples.
        float p1 = dot(UV, float2(185, 112)) - PhaseTime * 1.35;
        float p2 = dot(UV, float2(-132, 248)) + PhaseTime * 1.05;
        float p3 = dot(UV, float2(340, -165)) - PhaseTime * 1.95;
        float p4 = dot(UV, float2(-490, -370)) + PhaseTime * 2.60;
        float p5 = dot(UV, float2(780, 620)) - PhaseTime * 3.40;
        float nx = .155*cos(p1) - .110*cos(p2) + .055*cos(p3) - .028*cos(p4) + .016*cos(p5);
        float ny = .085*cos(p1) + .142*cos(p2) - .046*cos(p3) + .030*cos(p4) - .015*cos(p5);
        return normalize(float3(nx, ny, 1.0));
    """, animated=True)
    output = EDITOR.create_material_expression(material, unreal.MaterialExpressionSingleLayerWaterMaterialOutput)
    inputs = {
        "Scattering Coefficients": (.00012, .00135, .00310),
        "Absorption Coefficients": (.0062, .00195, .00072),
        "Color Scale Behind Water": (.60, .88, 1.00),
    }
    for input_name, rgb in inputs.items():
        expression = EDITOR.create_material_expression(material, unreal.MaterialExpressionConstant3Vector)
        expression.set_editor_property("constant", unreal.LinearColor(*rgb, 1))
        connected = EDITOR.connect_material_expressions(expression, "", output, input_name)
        if not connected and not EDITOR.connect_material_expressions(expression, "", output, input_name.replace(" ", "")):
            raise RuntimeError(f"Unable to connect Single Layer Water input {input_name}")
    return finish(material)


def coral_surface(name, base_rgb, tip_rgb, glow_strength):
    material = surface(name, base_rgb, .44)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.68)
    br, bg, bb = base_rgb
    tr, tg, tb = tip_rgb
    world_pattern(material, unreal.MaterialProperty.MP_BASE_COLOR, f"""
        // High-contrast calcareous reef coral with polyp micro-pitting, crevice AO, and deep bioluminescence.
        float3 p = WorldPos * 0.055;
        float warp = sin(p.x * 2.3 + cos(p.y * 2.7)) * cos(p.z * 2.5 - p.x * 1.4);
        float polyp = sin(WorldPos.x * 0.62 + warp * 2.1) * cos(WorldPos.y * 0.62 - warp * 1.9) * sin(WorldPos.z * 0.62);
        float crevice = smoothstep(-0.65, 0.35, polyp);
        float up = saturate(WorldNormal.z * 0.62 + 0.38);
        float deepZone = smoothstep(-520.0, -1080.0, WorldPos.z);
        float3 baseCol = float3({br:.4f}, {bg:.4f}, {bb:.4f});
        float3 tipCol = float3({tr:.4f}, {tg:.4f}, {tb:.4f});
        float3 col = lerp(baseCol * 0.42, tipCol, saturate(warp * 0.35 + up * 0.65));
        col *= (0.68 + 0.42 * crevice);
        return lerp(col, col * float3(0.45, 0.78, 1.18), deepZone * 0.58);
    """, need_normal=True)
    world_pattern(material, unreal.MaterialProperty.MP_NORMAL, """
        // Craggy multi-octave coral skeleton + sharp micro-polyp bumps (never smooth plastic).
        float3 p = WorldPos * 0.24;
        float w = sin(p.x * 2.1 + cos(p.z * 1.9));
        float gx = cos(p.x * 3.8 + w * 2.4) + 0.55 * sin(WorldPos.x * 1.35 + WorldPos.y * 0.95);
        float gy = sin(p.y * 3.6 - w * 2.2) + 0.55 * cos(WorldPos.y * 1.40 - WorldPos.z * 1.05);
        return normalize(float3(gx * 0.32, gy * 0.32, 1.0));
    """)
    world_pattern(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR, f"""
        // Sharp chromatic sun caustics + Subnautica-style bioluminescent tips in deeper zones.
        float2 c = WorldPos.xy * 0.0155;
        float2 wR = sin(float2(dot(c + 0.018, float2(2.1, 0.65)), dot(c + 0.018, float2(-0.62, 2.25))) + sin(c.yx * 1.35 + PhaseTime * 0.52) * 1.45);
        float2 wG = sin(float2(dot(c,         float2(2.1, 0.65)), dot(c,         float2(-0.62, 2.25))) + sin(c.yx * 1.35 + PhaseTime * 0.52) * 1.45);
        float2 wB = sin(float2(dot(c - 0.018, float2(2.1, 0.65)), dot(c - 0.018, float2(-0.62, 2.25))) + sin(c.yx * 1.35 + PhaseTime * 0.52) * 1.45);
        float3 caustic = float3(
            pow(saturate(1.0 - abs(wR.x + wR.y) * 1.82), 3.4),
            pow(saturate(1.0 - abs(wG.x + wG.y) * 1.82), 3.4),
            pow(saturate(1.0 - abs(wB.x + wB.y) * 1.82), 3.4));
        float shallow = smoothstep(-950.0, -220.0, WorldPos.z);
        float deepBio = smoothstep(-600.0, -1080.0, WorldPos.z);
        float topMask = saturate(WorldNormal.z * 0.85 + 0.15);
        float pulse = 0.78 + 0.22 * sin(PhaseTime * 1.4 + WorldPos.x * 0.01 + WorldPos.y * 0.01);
        float3 tipCol = float3({tr:.4f}, {tg:.4f}, {tb:.4f});
        float3 bioGlow = tipCol * ({glow_strength:.4f} * (0.08 + 0.48 * deepBio) * pulse * topMask);
        return caustic * float3(0.055, 0.145, 0.185) * shallow * topMask + bioGlow;
    """, animated=True, need_normal=True)
    return finish(material)


def add_fish_animation(material, serpentine=False, slow_giant=False):
    # Fish meshes are scaled to gameplay size after import. Shape the motion in
    # normalized local coordinates so it follows the mesh instead of its units.
    position = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedPosition)
    bounds = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedLocalBounds)
    time_node = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    custom = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    if serpentine:
        # Anguilliform Giant Moray swimming: continuous traveling S-wave across the full ribbon body + wide jaw hinge.
        wpo_code = """
            float bodyLength = max(BoundsMax.y - BoundsMin.y, 0.001);
            float bodyHeight = max(BoundsMax.z - BoundsMin.z, 0.001);
            float along = saturate((LocalPos.y - BoundsMin.y) / bodyLength);
            float height = saturate((LocalPos.z - BoundsMin.z) / bodyHeight);
            float waveMask = 1.0 - smoothstep(0.0, 0.88, along);
            float headSteady = 1.0 - smoothstep(0.82, 0.96, along);
            float phase = SwimPhase >= 0.0 ? SwimPhase : PhaseTime * SwimRate + SwimPhaseOffset;
            float wave = sin(phase + along * 9.8);
            float turnArc = bodyLength * 0.14 * waveMask * TurnBend;
            float3 offset = float3(
                bodyLength * 0.068 * SwimAmp * (0.20 + 0.80 * waveMask) * headSteady * wave + turnArc,
                0.0,
                bodyLength * 0.010 * SwimAmp * waveMask * cos(phase * 0.5 + along * 5.0)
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
        # Majestic slow Whale Shark broad tail sweep (head rock-steady, slow grand caudal pendulum).
        wpo_code = """
            float bodyLength = max(BoundsMax.y - BoundsMin.y, 0.001);
            float along = saturate((LocalPos.y - BoundsMin.y) / bodyLength);
            float tailWeight = pow(1.0 - smoothstep(0.0, 0.65, along), 1.7);
            float phase = PhaseTime * 1.45;
            float wave = sin(phase + along * 3.8);
            return float3(bodyLength * 0.055 * tailWeight * wave, 0.0, 0.0);
        """
    else:
        wpo_code = """
            // The fish meshes face +Y, with X lateral and Z vertical.
            float bodyLength = max(BoundsMax.y - BoundsMin.y, 0.001);
            float bodyHeight = max(BoundsMax.z - BoundsMin.z, 0.001);
            float along = saturate((LocalPos.y - BoundsMin.y) / bodyLength);
            float height = saturate((LocalPos.z - BoundsMin.z) / bodyHeight);
            // Natural S-curve spine undulation: head stays steady while caudal fin whips fluidly.
            float tailWeight = 1.0 - smoothstep(0.04, 0.74, along);
            float finFlutter = pow(1.0 - smoothstep(0.0, 0.35, along), 1.6);
            float phase = SwimPhase >= 0.0 ? SwimPhase : PhaseTime * SwimRate + SwimPhaseOffset;
            float wave = sin(phase + along * 4.8);
            float tipLag = sin(phase + along * 6.4 - 0.85) * 0.32 * finFlutter;
            float turnArc = bodyLength * 0.125 * tailWeight * TurnBend;
            float3 offset = float3(
                bodyLength * 0.062 * SwimAmp * (tailWeight * tailWeight * wave + tipLag) + turnArc,
                0.0,
                bodyLength * 0.006 * SwimAmp * finFlutter * cos(phase * 0.5)
            );

            float jawMask = smoothstep(0.76, 0.98, along) * (1.0 - smoothstep(0.25, 0.50, height));
            float angle = JawOpen * jawMask * 0.58;
            float2 hinge = lerp(BoundsMin.yz, BoundsMax.yz, float2(0.82, 0.43));
            float2 mouth = LocalPos.yz - hinge;
            float s = sin(angle), c = cos(angle);
            offset.yz += float2(c * mouth.x + s * mouth.y, -s * mouth.x + c * mouth.y) - mouth;
            return offset;
        """
    custom.set_editor_property("code", wpo_code)

    sources = {
        "LocalPos": (position, ""),
        "BoundsMin": (bounds, "Min"),
        "BoundsMax": (bounds, "Max"),
        "PhaseTime": (time_node, ""),
    }
    for name, default in (("SwimRate", 6.5), ("SwimPhase", -1.0),
                          ("SwimPhaseOffset", 0.0), ("SwimAmp", 1.0),
                          ("JawOpen", 0.0), ("TurnBend", 0.0)):
        parameter = EDITOR.create_material_expression(material, unreal.MaterialExpressionScalarParameter)
        parameter.set_editor_property("parameter_name", name)
        parameter.set_editor_property("default_value", default)
        sources[name] = (parameter, "")

    inputs = []
    for name in sources:
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        inputs.append(entry)
    custom.set_editor_property("inputs", inputs)
    for name, (expression, output) in sources.items():
        if not EDITOR.connect_material_expressions(expression, output, custom, name):
            raise RuntimeError(f"Could not connect fish animation input {name} on {material.get_name()}")

    to_world = EDITOR.create_material_expression(material, unreal.MaterialExpressionTransform)
    to_world.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    to_world.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    if not EDITOR.connect_material_expressions(custom, "", to_world, "") or not EDITOR.connect_material_property(
        to_world, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET
    ):
        raise RuntimeError(f"Could not connect fish animation on {material.get_name()}")


def add_foliage_sway(material):
    world_pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    actor_pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionActorPositionWS)
    time_node = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    custom = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("code", """
        // Gentle underwater current sway anchored at the seabed root.
        float height = max(0.0, WorldPos.z - ActorPos.z);
        float bend = saturate(height / 140.0);
        float phase = PhaseTime * 1.45 + ActorPos.x * 0.008 + ActorPos.y * 0.006 + height * 0.015;
        return float3(sin(phase) * 14.0 * bend * bend, cos(phase * 0.77) * 9.0 * bend * bend, 0.0);
    """)
    inputs = []
    for name in ("WorldPos", "ActorPos", "PhaseTime"):
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        inputs.append(entry)
    custom.set_editor_property("inputs", inputs)
    EDITOR.connect_material_expressions(world_pos, "", custom, "WorldPos")
    EDITOR.connect_material_expressions(actor_pos, "", custom, "ActorPos")
    EDITOR.connect_material_expressions(time_node, "", custom, "PhaseTime")
    EDITOR.connect_material_property(custom, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)


def fish_surface(folder, prefix, label, normal, roughness, scale_normal_tex,
                 tex_dir="/Game/Imported/Fish/Textures", slot_kind="skin", skeletal=False):
    albedo = import_asset(folder / f"{prefix}_{label}_Albedo.png", tex_dir)
    mat_name = f"M_{prefix}Skel{label}" if skeletal else f"M_{prefix}{label}"
    material = new_material(mat_name)
    EDITOR.delete_all_material_expressions(material)
    if skeletal:
        material.set_editor_property("used_with_skeletal_mesh", True)

    albedo_node = wire(material, unreal.MaterialExpressionTextureSample,
                       unreal.MaterialProperty.MP_BASE_COLOR, texture=albedo)

    if slot_kind == "eye":
        wire_clear_coat(material, 1.0, 0.02)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.04)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=1.0)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.10)
    elif slot_kind in ("fins", "pectoral"):
        # Translucent backlit reef fins (Subsurface Scattering + wet specular, two-sided).
        material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
        material.set_editor_property("two_sided", True)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.22)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.82)
        sss_prop = find_material_property("MP_SUBSURFACE_COLOR")
        if sss_prop is not None:
            sss_mul = EDITOR.create_material_expression(material, unreal.MaterialExpressionMultiply)
            sss_gain = EDITOR.create_material_expression(material, unreal.MaterialExpressionConstant)
            sss_gain.set_editor_property("r", 0.55)
            EDITOR.connect_material_expressions(albedo_node, "", sss_mul, "A")
            EDITOR.connect_material_expressions(sss_gain, "", sss_mul, "B")
            EDITOR.connect_material_property(sss_mul, "", sss_prop)
        add_underwater_fish_sheen(material, (0.35, 0.85, 0.96), caustic_strength=0.07)
    else:
        # Wet slimy fish skin: ClearCoat mucus layer + low roughness + metallic scale iridescence + caustics.
        wire_clear_coat(material, 0.92, 0.06)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=min(roughness, .18))
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.88)
        wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.14)
        add_underwater_fish_sheen(material, (0.28, 0.86, 0.96), caustic_strength=0.14)

    if normal:
        base_norm_tex = import_normal_texture(folder / f"{prefix}_{label}_Normal.png", tex_dir, flip_green=True)
        base_norm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureSample)
        base_norm.set_editor_property("texture", base_norm_tex)
        base_norm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)

        if slot_kind == "skin" and scale_normal_tex:
            # Blend artist normal map with tiled diamond micro-scales so skin never looks smooth/clay-like.
            uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
            uv.set_editor_property("u_tiling", 6.5)
            uv.set_editor_property("v_tiling", 6.5)
            detail_norm = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureSample)
            detail_norm.set_editor_property("texture", scale_normal_tex)
            detail_norm.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
            EDITOR.connect_material_expressions(uv, "", detail_norm, "Coordinates")

            blend = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
            blend.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
            blend.set_editor_property("code", "return normalize(float3(A.xy + B.xy * 0.48, A.z * B.z));")
            in_a = unreal.CustomInput(); in_a.set_editor_property("input_name", "A")
            in_b = unreal.CustomInput(); in_b.set_editor_property("input_name", "B")
            blend.set_editor_property("inputs", [in_a, in_b])
            EDITOR.connect_material_expressions(base_norm, "", blend, "A")
            EDITOR.connect_material_expressions(detail_norm, "", blend, "B")
            EDITOR.connect_material_property(blend, "", unreal.MaterialProperty.MP_NORMAL)
        else:
            EDITOR.connect_material_property(base_norm, "", unreal.MaterialProperty.MP_NORMAL)

    if not skeletal:
        add_fish_animation(material)
    return finish(material)


def build_wet_reef_fish_material(name, dorsal_rgb, flank_rgb, belly_rgb, rim_rgb, scale_normal_tex):
    """Iridescent wet-scaled shader for Chromis/fallback reef fish (eliminates clay/flat look)."""
    material = new_material(name)
    EDITOR.delete_all_material_expressions(material)
    wire_clear_coat(material, 0.94, 0.06)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.15)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.92)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.26)

    dr, dg, db = dorsal_rgb
    fr, fg, fb = flank_rgb
    br, bg, bb = belly_rgb

    # Biological countershading: dark dorsal back -> iridescent patterned flanks -> silvery belly.
    body_coord = local_body_coords(material)
    color_custom = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    color_custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    color_custom.set_editor_property("code", f"""
        float along = BodyCoord.x;
        float h = BodyCoord.y;
        float bars = 0.5 + 0.5 * sin(along * 34.0 + sin(h * 9.0) * 1.2);
        float spots = 0.5 + 0.5 * sin(along * 52.0) * cos(h * 28.0);
        float3 dorsal = float3({dr:.4f}, {dg:.4f}, {db:.4f});
        float3 flank  = float3({fr:.4f}, {fg:.4f}, {fb:.4f});
        float3 belly  = float3({br:.4f}, {bg:.4f}, {bb:.4f});
        float3 col = lerp(belly, flank, smoothstep(0.18, 0.56, h));
        col = lerp(col, dorsal, smoothstep(0.58, 0.90, h));
        col *= (0.86 + 0.18 * bars + 0.10 * spots);
        // Subtle dark gill/eye region contrast near head.
        float gillMask = smoothstep(0.68, 0.76, along) * (1.0 - smoothstep(0.76, 0.84, along));
        col *= (1.0 - 0.25 * gillMask);
        return col;
    """)
    in_c = unreal.CustomInput(); in_c.set_editor_property("input_name", "BodyCoord")
    color_custom.set_editor_property("inputs", [in_c])
    EDITOR.connect_material_expressions(body_coord, "", color_custom, "BodyCoord")
    EDITOR.connect_material_property(color_custom, "", unreal.MaterialProperty.MP_BASE_COLOR)

    if scale_normal_tex:
        uv = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureCoordinate)
        uv.set_editor_property("u_tiling", 5.5)
        uv.set_editor_property("v_tiling", 5.5)
        norm_sample = EDITOR.create_material_expression(material, unreal.MaterialExpressionTextureSample)
        norm_sample.set_editor_property("texture", scale_normal_tex)
        norm_sample.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDITOR.connect_material_expressions(uv, "", norm_sample, "Coordinates")
        EDITOR.connect_material_property(norm_sample, "", unreal.MaterialProperty.MP_NORMAL)

    add_underwater_fish_sheen(material, rim_rgb, caustic_strength=0.14)
    add_fish_animation(material)
    return finish(material)


def import_creature_mesh(folder, stem, prefix, slot_specs, tex_dir, scale_normal_tex, lod_paths=()):
    mesh = import_static(folder / f"{stem}.fbx", "/Game/Imported/Fish", nanite=False)
    materials = {
        key: fish_surface(folder, prefix, label, has_normal, rough, scale_normal_tex, tex_dir, slot_kind=key)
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


def import_skeletal_creature(fbx_path, destination, folder, prefix, slot_specs, tex_dir, scale_normal_tex):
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
        key: fish_surface(folder, prefix, label, has_normal, rough, scale_normal_tex, tex_dir,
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


def build_moray_materials(scale_normal_tex):
    """4 bespoke wet PBR materials for Giant Moray Eel (Leopard-Emerald Skin, Ribbon Fins, Golden Eye, Ivory Fangs)."""
    # 1. Moray Skin: wet slimy olive-emerald with dark leopard blotches & pale cream belly.
    skin = new_material("M_MoraySkin")
    EDITOR.delete_all_material_expressions(skin)
    wire_clear_coat(skin, 0.96, 0.05)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.14)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.92)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.12)
    body_coord = local_body_coords(skin)
    skin_col = EDITOR.create_material_expression(skin, unreal.MaterialExpressionCustom)
    skin_col.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    skin_col.set_editor_property("code", """
        float along = BodyCoord.x;
        float h = BodyCoord.y;
        // Giant Moray (Gymnothorax javanicus) organic leopard rosettes + olive-gold nape!
        float2 p = float2(along * 26.0, h * 9.5 + BodyCoord.z * 3.0);
        float w = sin(p.x * 1.3 + cos(p.y * 1.9)) * 0.8;
        float spot = sin(p.x * 2.1 + w) * cos(p.y * 2.4 - w);
        float blotch = smoothstep(0.18, 0.62, spot);
        float fine = sin(p.x * 5.2) * cos(p.y * 5.8);
        float3 oliveGold = float3(0.28, 0.34, 0.14);
        float3 deepSpot  = float3(0.04, 0.07, 0.05);
        float3 creamBelly = float3(0.54, 0.56, 0.38);
        float3 backCol = lerp(oliveGold, deepSpot, blotch * 0.85);
        backCol *= (0.88 + 0.16 * fine);
        // Dark menacing gill-patch & snout contrast.
        float headTint = smoothstep(0.74, 0.95, along);
        backCol = lerp(backCol, float3(0.14, 0.22, 0.12), headTint * 0.45);
        return lerp(creamBelly, backCol, smoothstep(0.12, 0.52, h));
    """)
    in_c = unreal.CustomInput(); in_c.set_editor_property("input_name", "BodyCoord")
    skin_col.set_editor_property("inputs", [in_c])
    EDITOR.connect_material_expressions(body_coord, "", skin_col, "BodyCoord")
    EDITOR.connect_material_property(skin_col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if scale_normal_tex:
        uv = EDITOR.create_material_expression(skin, unreal.MaterialExpressionTextureCoordinate)
        uv.set_editor_property("u_tiling", 8.0); uv.set_editor_property("v_tiling", 4.0)
        ns = EDITOR.create_material_expression(skin, unreal.MaterialExpressionTextureSample)
        ns.set_editor_property("texture", scale_normal_tex)
        ns.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDITOR.connect_material_expressions(uv, "", ns, "Coordinates")
        EDITOR.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)
    add_underwater_fish_sheen(skin, (0.32, 0.92, 0.48), caustic_strength=0.14)
    add_fish_animation(skin, serpentine=True)
    finish(skin)

    # 2. Moray Ribbon Crest Fins: translucent olive-emerald with golden rim.
    fins = new_material("M_MorayFins")
    EDITOR.delete_all_material_expressions(fins)
    fins.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SUBSURFACE)
    fins.set_editor_property("two_sided", True)
    wire(fins, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.22, 0.34, 0.15, 1))
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.20)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.85)
    sss_prop = find_material_property("MP_SUBSURFACE_COLOR")
    if sss_prop is not None:
        wire(fins, unreal.MaterialExpressionConstant3Vector, sss_prop,
             constant=unreal.LinearColor(0.28, 0.48, 0.18, 1))
    add_underwater_fish_sheen(fins, (0.45, 0.95, 0.42), caustic_strength=0.10)
    add_fish_animation(fins, serpentine=True)
    finish(fins)

    # 3. Moray Eye: menacing glowing golden reptilian eye.
    eye = new_material("M_MorayEye")
    EDITOR.delete_all_material_expressions(eye)
    wire_clear_coat(eye, 1.0, 0.02)
    wire(eye, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.95, 0.72, 0.08, 1))
    wire(eye, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(0.65, 0.46, 0.04, 1))
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.04)
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=1.0)
    add_fish_animation(eye, serpentine=True)
    finish(eye)

    # 4. Moray Teeth: razor-sharp glistening ivory fangs.
    teeth = new_material("M_MorayTeeth")
    EDITOR.delete_all_material_expressions(teeth)
    wire(teeth, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.95, 0.93, 0.84, 1))
    wire(teeth, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.12)
    wire(teeth, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.95)
    add_fish_animation(teeth, serpentine=True)
    finish(teeth)
    return {"skin": skin, "fins": fins, "eye": eye, "teeth": teeth}


def build_whale_shark_materials(scale_normal_tex):
    """3 bespoke wet PBR materials for the majestic Andaman Whale Shark (starry spotted sapphire back + snowy belly)."""
    skin = new_material("M_WhaleSharkSkin")
    EDITOR.delete_all_material_expressions(skin)
    wire_clear_coat(skin, 0.88, 0.08)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.18)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.86)
    body_coord = local_body_coords(skin)
    col = EDITOR.create_material_expression(skin, unreal.MaterialExpressionCustom)
    col.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    col.set_editor_property("code", """
        float along = BodyCoord.x;
        float h = BodyCoord.y;
        // Starry constellation white spots + subtle cream vertical bars across deep slate-sapphire back!
        float2 grid = float2(along * 34.0, BodyCoord.z * 11.0);
        float2 cell = frac(grid) - 0.5;
        float2 cellId = floor(grid);
        float jitter = frac(sin(dot(cellId, float2(127.1, 311.7))) * 43758.5453);
        float dist = length(cell + (jitter - 0.5) * 0.34);
        float spot = 1.0 - smoothstep(0.16, 0.28, dist);
        float bar = pow(saturate(0.5 + 0.5 * sin(along * 46.0)), 6.0) * 0.35;
        float3 deepBack = float3(0.05, 0.13, 0.22);
        float3 starWhite = float3(0.86, 0.93, 0.96);
        float3 bellyWhite = float3(0.78, 0.86, 0.90);
        float3 dorsalCol = lerp(deepBack, starWhite, saturate(spot * 0.88 + bar));
        return lerp(bellyWhite, dorsalCol, smoothstep(0.32, 0.52, h));
    """)
    in_c = unreal.CustomInput(); in_c.set_editor_property("input_name", "BodyCoord")
    col.set_editor_property("inputs", [in_c])
    EDITOR.connect_material_expressions(body_coord, "", col, "BodyCoord")
    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    add_underwater_fish_sheen(skin, (0.30, 0.82, 0.98), caustic_strength=0.18)
    add_fish_animation(skin, slow_giant=True)
    finish(skin)

    fins = new_material("M_WhaleSharkFins")
    EDITOR.delete_all_material_expressions(fins)
    wire_clear_coat(fins, 0.86, 0.10)
    wire(fins, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.06, 0.15, 0.24, 1))
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.20)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.84)
    add_underwater_fish_sheen(fins, (0.28, 0.80, 0.98), caustic_strength=0.14)
    add_fish_animation(fins, slow_giant=True)
    finish(fins)

    eye = new_material("M_WhaleSharkEye")
    EDITOR.delete_all_material_expressions(eye)
    wire_clear_coat(eye, 1.0, 0.02)
    wire(eye, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.02, 0.03, 0.05, 1))
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.04)
    add_fish_animation(eye, slow_giant=True)
    finish(eye)
    return {"skin": skin, "fins": fins, "eye": eye}


def import_procedural_creature(obj_path, materials_by_key):
    mesh = import_static(obj_path, "/Game/Imported/Fish", nanite=False)
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        label = str(slot.get_editor_property("material_slot_name")).lower()
        for key, mat in materials_by_key.items():
            if key in label:
                mesh.set_material(index, mat)
                break
    ASSETS.save_loaded_asset(mesh)
    unreal.log(f"NURSERY_PROC_CREATURE ({obj_path.stem}, slots={[str(s.get_editor_property('material_slot_name')) for s in mesh.get_editor_property('static_materials')]})")
    return mesh


def build_barracuda_materials(scale_normal_tex):
    """Chrome-silver pelagic Great Barracuda with dark dorsal chevron tiger bars & dagger fangs."""
    skin = new_material("M_BarracudaSkin")
    EDITOR.delete_all_material_expressions(skin)
    wire_clear_coat(skin, 0.96, 0.04)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.10)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.98)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.58)
    body_coord = local_body_coords(skin)
    col = EDITOR.create_material_expression(skin, unreal.MaterialExpressionCustom)
    col.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    col.set_editor_property("code", """
        float along = BodyCoord.x;
        float h = BodyCoord.y;
        float chevron = smoothstep(0.35, 0.72, sin(along * 46.0 - h * 4.5));
        float3 steelBack = float3(0.08, 0.16, 0.22);
        float3 chromeFlank = float3(0.68, 0.76, 0.82);
        float3 silverBelly = float3(0.88, 0.94, 0.98);
        float3 body = lerp(silverBelly, chromeFlank, smoothstep(0.24, 0.56, h));
        body = lerp(body, steelBack, smoothstep(0.62, 0.90, h));
        float barMask = smoothstep(0.45, 0.75, h) * smoothstep(0.15, 0.78, along);
        return lerp(body, steelBack * 0.45, chevron * barMask * 0.65);
    """)
    in_c = unreal.CustomInput(); in_c.set_editor_property("input_name", "BodyCoord")
    col.set_editor_property("inputs", [in_c])
    EDITOR.connect_material_expressions(body_coord, "", col, "BodyCoord")
    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    if scale_normal_tex:
        uv = EDITOR.create_material_expression(skin, unreal.MaterialExpressionTextureCoordinate)
        uv.set_editor_property("u_tiling", 7.0); uv.set_editor_property("v_tiling", 5.0)
        ns = EDITOR.create_material_expression(skin, unreal.MaterialExpressionTextureSample)
        ns.set_editor_property("texture", scale_normal_tex)
        ns.set_editor_property("sampler_type", unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
        EDITOR.connect_material_expressions(uv, "", ns, "Coordinates")
        EDITOR.connect_material_property(ns, "", unreal.MaterialProperty.MP_NORMAL)
    add_underwater_fish_sheen(skin, (0.58, 0.94, 1.0), caustic_strength=0.18)
    add_fish_animation(skin)
    finish(skin)

    fins = new_material("M_BarracudaFins")
    EDITOR.delete_all_material_expressions(fins)
    wire_clear_coat(fins, 0.88, 0.08)
    wire(fins, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.22, 0.30, 0.36, 1))
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.18)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.30)
    add_underwater_fish_sheen(fins, (0.55, 0.90, 0.98), caustic_strength=0.10)
    add_fish_animation(fins)
    finish(fins)

    eye = new_material("M_BarracudaEye")
    EDITOR.delete_all_material_expressions(eye)
    wire_clear_coat(eye, 1.0, 0.02)
    wire(eye, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.88, 0.84, 0.52, 1))
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.04)
    add_fish_animation(eye)
    finish(eye)

    teeth = new_material("M_BarracudaTeeth")
    EDITOR.delete_all_material_expressions(teeth)
    wire(teeth, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.96, 0.95, 0.90, 1))
    wire(teeth, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.10)
    add_fish_animation(teeth)
    finish(teeth)
    return {"skin": skin, "fins": fins, "eye": eye, "teeth": teeth}


def build_reef_shark_materials(scale_normal_tex):
    """Blacktip Reef Shark (Carcharhinus melanopterus): sleek bronze-slate torpedo + iconic jet-black fin tips!"""
    skin = new_material("M_SharkSkin")
    EDITOR.delete_all_material_expressions(skin)
    wire_clear_coat(skin, 0.86, 0.10)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.20)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.86)
    wire(skin, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.10)
    body_coord = local_body_coords(skin)
    col = EDITOR.create_material_expression(skin, unreal.MaterialExpressionCustom)
    col.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    col.set_editor_property("code", """
        float along = BodyCoord.x;
        float h = BodyCoord.y;
        float3 dorsal = float3(0.22, 0.24, 0.25);
        float3 flank  = float3(0.38, 0.40, 0.39);
        float3 belly  = float3(0.86, 0.90, 0.92);
        // Subtle dark gill slits near t=0.66..0.74
        float gills = smoothstep(0.65, 0.67, along) * (1.0 - smoothstep(0.73, 0.75, along))
            * smoothstep(0.32, 0.56, h) * (1.0 - smoothstep(0.56, 0.70, h))
            * smoothstep(0.35, 0.75, sin(along * 210.0));
        float3 c = lerp(belly, flank, smoothstep(0.28, 0.48, h));
        c = lerp(c, dorsal, smoothstep(0.56, 0.84, h));
        return lerp(c, float3(0.03, 0.04, 0.05), gills * 0.75);
    """)
    in_c = unreal.CustomInput(); in_c.set_editor_property("input_name", "BodyCoord")
    col.set_editor_property("inputs", [in_c])
    EDITOR.connect_material_expressions(body_coord, "", col, "BodyCoord")
    EDITOR.connect_material_property(col, "", unreal.MaterialProperty.MP_BASE_COLOR)
    add_underwater_fish_sheen(skin, (0.38, 0.78, 0.92), caustic_strength=0.16)
    add_fish_animation(skin)
    finish(skin)

    # Iconic Blacktip Reef Shark Fins: slate base -> sharp snowy white band -> JET BLACK TIP (along UV.y)!
    fins = new_material("M_SharkFins")
    EDITOR.delete_all_material_expressions(fins)
    wire_clear_coat(fins, 0.86, 0.10)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.20)
    wire(fins, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.84)
    uv_pattern(fins, unreal.MaterialProperty.MP_BASE_COLOR, """
        float tip = smoothstep(0.64, 0.80, UV.y);
        float whiteBand = smoothstep(0.50, 0.64, UV.y) * (1.0 - tip);
        float3 baseCol = float3(0.24, 0.27, 0.28);
        float3 c = lerp(baseCol, float3(0.86, 0.90, 0.92), whiteBand * 0.75);
        return lerp(c, float3(0.015, 0.018, 0.024), tip);
    """)
    add_underwater_fish_sheen(fins, (0.34, 0.76, 0.92), caustic_strength=0.12)
    add_fish_animation(fins)
    finish(fins)

    eye = new_material("M_SharkEye")
    EDITOR.delete_all_material_expressions(eye)
    wire_clear_coat(eye, 1.0, 0.02)
    wire(eye, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.02, 0.02, 0.03, 1))
    wire(eye, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.03)
    add_fish_animation(eye)
    finish(eye)

    teeth = new_material("M_SharkTeeth")
    EDITOR.delete_all_material_expressions(teeth)
    wire(teeth, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(0.96, 0.96, 0.94, 1))
    wire(teeth, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.10)
    add_fish_animation(teeth)
    finish(teeth)
    return {"skin": skin, "fins": fins, "eye": eye, "teeth": teeth}


def main():
    # 1. Import custom FISH UR FOOD UI Logo + Ability Icons + Fish Micro-Scale Normal Map.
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

    # 2. Import hero creature meshes with wet ClearCoat + Micro-Scales + SSS Fins.
    import_creature_mesh(
        FISH, "amphiprion_ocellaris", "Ocellaris",
        {
            "skin": ("Skin", True, .18),
            "fins": ("Fins", True, .24),
            "pectoral": ("Pectoral", True, .24),
            "eye": ("Eye", False, .04),
        },
        "/Game/Imported/Fish/Textures",
        scale_normal,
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
            scale_normal,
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
                scale_normal,
            )

    if (MESH_DIR / "moray_eel.obj").is_file():
        import_procedural_creature(MESH_DIR / "moray_eel.obj", build_moray_materials(scale_normal))
    if (MESH_DIR / "whale_shark.obj").is_file():
        import_procedural_creature(MESH_DIR / "whale_shark.obj", build_whale_shark_materials(scale_normal))
    if (MESH_DIR / "barracuda.obj").is_file():
        import_procedural_creature(MESH_DIR / "barracuda.obj", build_barracuda_materials(scale_normal))
    if (MESH_DIR / "reef_shark.obj").is_file():
        import_procedural_creature(MESH_DIR / "reef_shark.obj", build_reef_shark_materials(scale_normal))

    for name in ("LimestoneBoulder", "LimestoneShelf", "Staghorn", "PlateCoral", "TubeSponges", "Seagrass", "Kelp"):
        import_static(REEF / f"{name}.fbx", "/Game/Imported/Reef", nanite=True)

    # 3. High-contrast Subnautica-grade Seabed Sand with crisp ocean ripples & chromatic caustics.
    sand = surface("M_NurseryReefSand", (.34, .29, .20), .68)
    wire(sand, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.65)
    wave_normal(sand, """
        // Sharp ocean-current sand ridges + cross ripples + gritty shell/pebble micro-grain.
        float p1 = dot(UV, float2(1040, 1340)) + sin(UV.x * 115) * 3.4;
        float p2 = dot(UV, float2(-480, 820)) + cos(UV.y * 92) * 2.2;
        float grit = dot(UV, float2(5400, -4700)) + sin(UV.x * 1240) * 1.8;
        float fine = dot(UV, float2(-8200, 7600));
        return normalize(float3(
            .165*cos(p1) + .055*cos(p2) + .048*cos(grit) + .026*sin(fine),
            .250*cos(p1) - .058*cos(p2) - .042*cos(grit) + .022*cos(fine),
            1.0));
    """)
    world_pattern(sand, unreal.MaterialProperty.MP_BASE_COLOR, """
        // Rich ocean depth contrast: sunlit golden-coral sand -> cool turquoise reef -> dark midnight abyss.
        float2 p = WorldPos.xy * 0.0085;
        float dune = sin(p.x * 1.4 + sin(p.y * 2.1)) * cos(p.y * 1.6);
        float ripple = sin(dot(WorldPos.xy, float2(0.135, 0.168)) + sin(WorldPos.x * 0.014) * 3.2);
        float2 cell = floor(WorldPos.xy * 0.42);
        float speck = frac(sin(dot(cell, float2(81.34, 29.17))) * 18939.4);
        float shallow = smoothstep(-780.0, -420.0, WorldPos.z);
        float abyss = smoothstep(-780.0, -1180.0, WorldPos.z);
        float3 warmSand = lerp(float3(0.26, 0.23, 0.15), float3(0.58, 0.49, 0.34), 0.5 + 0.38 * dune);
        float3 midSand  = lerp(float3(0.08, 0.18, 0.24), float3(0.18, 0.30, 0.34), 0.5 + 0.34 * dune);
        float3 deepSand = lerp(float3(0.02, 0.05, 0.11), float3(0.05, 0.10, 0.18), 0.5 + 0.30 * dune);
        float3 sandTint = lerp(midSand, warmSand, shallow);
        sandTint = lerp(sandTint, deepSand, abyss);
        return sandTint * (0.80 + 0.16 * ripple + 0.16 * speck);
    """)
    world_pattern(sand, unreal.MaterialProperty.MP_EMISSIVE_COLOR, """
        // Crisp Subnautica-style RGB-dispersed sunlit caustic webs dancing on seabed sand.
        float2 P1 = WorldPos.xy * 0.0145;
        float2 P2 = WorldPos.xy * 0.0225 + float2(7.3, -4.1);
        float2 Rr = sin(float2(dot(P1 + 0.024, float2(2.1, 0.6)), dot(P1 + 0.024, float2(-0.65, 2.2))) + sin(P1.yx * 1.4 + PhaseTime * 0.55) * 1.48);
        float2 Rg = sin(float2(dot(P1,         float2(2.1, 0.6)), dot(P1,         float2(-0.65, 2.2))) + sin(P1.yx * 1.4 + PhaseTime * 0.55) * 1.48);
        float2 Rb = sin(float2(dot(P1 - 0.024, float2(2.1, 0.6)), dot(P1 - 0.024, float2(-0.65, 2.2))) + sin(P1.yx * 1.4 + PhaseTime * 0.55) * 1.48);
        float2 R2 = sin(float2(dot(P2, float2(-1.8, 1.1)), dot(P2, float2(1.2, 1.9))) + sin(P2.yx * 1.25 - PhaseTime * 0.68) * 1.35);
        float3 web1 = float3(
            pow(saturate(1.0 - abs(Rr.x + Rr.y) * 1.80), 3.2),
            pow(saturate(1.0 - abs(Rg.x + Rg.y) * 1.80), 3.2),
            pow(saturate(1.0 - abs(Rb.x + Rb.y) * 1.80), 3.2));
        float web2 = pow(saturate(1.0 - abs(R2.x + R2.y) * 1.86), 3.6);
        float shallow = smoothstep(-1050.0, -320.0, WorldPos.z);
        return (web1 * float3(0.095, 0.220, 0.265) + float3(0.042, 0.115, 0.150) * web2) * shallow;
    """, animated=True)
    finish(sand)

    # 4. Rich Calcareous Corals & Translucent Swaying Kelp.
    coral_surface("M_NurseryCoralWarm", (.68, .14, .075), (1.00, .46, .24), .42)
    coral_surface("M_NurseryCoralViolet", (.24, .08, .50), (.70, .46, .98), .56)
    coral_surface("M_NurseryCoralAqua", (.04, .40, .54), (.32, .94, .98), .52)

    kelp_mat = surface("M_NurseryKelp", (.08, .30, .09), .34)
    kelp_mat.set_editor_property("two_sided", True)
    wire(kelp_mat, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.72)
    world_pattern(kelp_mat, unreal.MaterialProperty.MP_BASE_COLOR, """
        float height = saturate((WorldPos.z - ActorPos.z) / 145.0);
        float vein = 0.5 + 0.5 * sin(WorldPos.z * 0.24 + WorldPos.x * 0.10);
        float deepZone = smoothstep(-580.0, -1080.0, WorldPos.z);
        float3 rootCol = float3(0.025, 0.115, 0.055);
        float3 tipCol = lerp(float3(0.18, 0.58, 0.22), float3(0.08, 0.48, 0.56), deepZone);
        return lerp(rootCol, tipCol, height) * (0.82 + 0.24 * vein);
    """, need_actor=True)
    world_pattern(kelp_mat, unreal.MaterialProperty.MP_EMISSIVE_COLOR, """
        float height = saturate((WorldPos.z - ActorPos.z) / 145.0);
        float deepBio = smoothstep(-560.0, -1040.0, WorldPos.z);
        float pulse = 0.8 + 0.2 * sin(PhaseTime * 1.2 + ActorPos.x * 0.01);
        return float3(0.04, 0.28, 0.25) * pow(height, 2.0) * (0.14 + 0.80 * deepBio) * pulse;
    """, animated=True, need_actor=True)
    add_foliage_sway(kelp_mat)
    finish(kelp_mat)

    # 5. Iridescent Wet-Scaled Reef AI Fish (no more flat clay!).
    build_wet_reef_fish_material(
        "M_NurseryCoralHind",
        dorsal_rgb=(.52, .08, .05), flank_rgb=(.82, .22, .10), belly_rgb=(.92, .54, .34),
        rim_rgb=(1.0, .62, .32), scale_normal_tex=scale_normal,
    )
    build_wet_reef_fish_material(
        "M_NurseryChromis",
        dorsal_rgb=(.04, .26, .48), flank_rgb=(.10, .74, .82), belly_rgb=(.72, .94, .98),
        rim_rgb=(.32, .96, 1.0), scale_normal_tex=scale_normal,
    )
    build_wet_reef_fish_material(
        "M_NurseryRival",
        dorsal_rgb=(.24, .04, .08), flank_rgb=(.56, .11, .16), belly_rgb=(.74, .42, .40),
        rim_rgb=(.96, .35, .38), scale_normal_tex=scale_normal,
    )

    surface("M_NurseryFlesh", (.72, .14, .18), .28)
    beacon = surface("M_NurseryBeacon", (.12, .78, .48), .22)
    wire(beacon, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.12, .78, .48, 1))
    finish(beacon)
    den_beacon = surface("M_NurseryDenBeacon", (.92, .68, .16), .22)
    wire(den_beacon, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.92, .68, .16, 1))
    finish(den_beacon)
    plankton = surface("M_NurseryPlankton", (.32, .88, .44), .30)
    wire(plankton, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.22, .68, .32, 1))
    finish(plankton)
    egg = surface("M_NurseryEgg", (.96, .74, .34), .24)
    wire(egg, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.42, .26, .08, 1))
    finish(egg)

    # 6. Craggy High-Contrast Andaman Karst Limestone (multi-octave strata + dark fissures + wet algae).
    limestone = surface("M_NurseryLimestone", (.22, .25, .24), .62)
    wire(limestone, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.72)
    world_pattern(limestone, unreal.MaterialProperty.MP_BASE_COLOR, """
        // Craggy layered karst reef rock: sharp strata, deep shadowed fissures, moss/algae shelves, deep blue shift.
        float warp = sin(WorldPos.x * 0.018 + WorldPos.y * 0.015) * 2.8 + cos(WorldPos.z * 0.025) * 1.4;
        float strata = sin(WorldPos.z * 0.082 + warp);
        float crack = abs(sin(WorldPos.x * 0.065 + warp * 0.9) * cos(WorldPos.y * 0.072 - WorldPos.z * 0.045));
        float fissureAO = smoothstep(0.04, 0.32, crack);
        float micro = sin(WorldPos.x * 0.42) * cos(WorldPos.y * 0.39) * sin(WorldPos.z * 0.48);
        float topAlgae = smoothstep(0.48, 0.86, WorldNormal.z);
        float shallow = smoothstep(-1150.0, -320.0, WorldPos.z);
        float3 darkRock = float3(0.06, 0.09, 0.12);
        float3 paleRock = float3(0.32, 0.33, 0.28);
        float3 rock = lerp(darkRock, paleRock, saturate(0.44 + 0.36 * strata + 0.14 * micro));
        rock *= (0.45 + 0.55 * fissureAO);
        float3 algae = float3(0.11, 0.24, 0.15);
        rock = lerp(rock, algae, topAlgae * 0.44);
        return lerp(rock * float3(0.52, 0.78, 1.08), rock, shallow);
    """, need_normal=True)
    world_pattern(limestone, unreal.MaterialProperty.MP_NORMAL, """
        // Jagged 3-octave rock fracture normal (eliminates smooth clay boulder look).
        float w = sin(WorldPos.x * 0.024 + WorldPos.y * 0.021) * 2.6;
        float strata = WorldPos.z * 0.15 + w;
        float frac1 = WorldPos.x * 0.11 + cos(WorldPos.y * 0.095 - WorldPos.z * 0.06);
        float grit = WorldPos.x * 0.58 - WorldPos.y * 0.52 + sin(WorldPos.z * 0.64);
        return normalize(float3(
            0.34 * cos(frac1) + 0.14 * sin(grit),
            0.38 * cos(strata) + 0.18 * cos(frac1) - 0.14 * cos(grit),
            1.0));
    """)
    world_pattern(limestone, unreal.MaterialProperty.MP_EMISSIVE_COLOR, """
        // Sunlit caustics dancing on upward-facing shallow limestone ledges.
        float2 P = WorldPos.xy * 0.015;
        float2 R = sin(float2(dot(P, float2(2.1, 0.6)), dot(P, float2(-0.65, 2.2)))
                       + sin(P.yx * 1.4 + PhaseTime * 0.52) * 1.45);
        float web = pow(saturate(1.0 - abs(R.x + R.y) * 1.85), 3.4);
        float shallow = smoothstep(-980.0, -240.0, WorldPos.z);
        float topMask = smoothstep(0.18, 0.85, WorldNormal.z);
        return float3(0.055, 0.135, 0.175) * web * shallow * topMask;
    """, animated=True, need_normal=True)
    finish(limestone)
    water_surface()
    unreal.log("NURSERY_ASSETS_READY")


if __name__ == "__main__":
    main()
