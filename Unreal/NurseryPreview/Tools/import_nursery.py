"""Run inside Unreal Editor Python. Imports only this project's own existing FBX and PNG files."""

from pathlib import Path

import unreal


ROOT = Path(__file__).resolve().parents[3]
FISH = ROOT / "Assets/Resources/Creatures/amphiprion_ocellaris"
CORAL_HIND = ROOT / "Assets/Resources/Creatures/cephalopholis_miniata"
REEF = ROOT / "Assets/Resources/ReefKit"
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


def import_asset(path, destination, options=None):
    package = f"{destination}/{path.stem}"
    if ASSETS.does_asset_exist(package):
        return ASSETS.load_asset(package)
    task = unreal.AssetImportTask()
    task.set_editor_property("filename", source_file(path))
    task.set_editor_property("destination_path", destination)
    task.set_editor_property("automated", True)
    task.set_editor_property("save", True)
    if options:
        task.set_editor_property("options", options)
        task.set_editor_property("factory", unreal.FbxFactory())
    TOOLS.import_asset_tasks([task])
    asset = ASSETS.load_asset(package)
    if not asset:
        raise RuntimeError(f"Import did not create {package}")
    return asset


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
    wire(material, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_BASE_COLOR,
         constant=unreal.LinearColor(*color, 1))
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=roughness)
    return finish(material)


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


def world_pattern(material, property_name, code, animated=False, need_normal=False, need_actor=False):
    output = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    output.set_editor_property("code", code)
    output.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    sources = {"WorldPos": unreal.MaterialExpressionWorldPosition}
    if animated:
        sources["PhaseTime"] = unreal.MaterialExpressionTime
    if need_normal:
        sources["WorldNormal"] = unreal.MaterialExpressionVertexNormalWS
    if need_actor:
        sources["ActorPos"] = unreal.MaterialExpressionActorPositionWS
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


def water_surface():
    material = new_material("M_NurseryWaterReef")
    EDITOR.delete_all_material_expressions(material)
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    material.set_editor_property("two_sided", True)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.028)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.85)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_OPACITY, r=.09)
    wave_normal(material, """
        // 5-octave Subnautica-style photoreal ocean swell + fine wind-driven capillary ripples.
        float p1 = dot(UV, float2(185, 112)) - PhaseTime * 1.35;
        float p2 = dot(UV, float2(-132, 248)) + PhaseTime * 1.05;
        float p3 = dot(UV, float2(340, -165)) - PhaseTime * 1.95;
        float p4 = dot(UV, float2(-490, -370)) + PhaseTime * 2.60;
        float p5 = dot(UV, float2(780, 620)) - PhaseTime * 3.40;
        float nx = .135*cos(p1) - .095*cos(p2) + .048*cos(p3) - .025*cos(p4) + .014*cos(p5);
        float ny = .072*cos(p1) + .125*cos(p2) - .040*cos(p3) + .026*cos(p4) - .013*cos(p5);
        return normalize(float3(nx, ny, 1.0));
    """, animated=True)
    output = EDITOR.create_material_expression(material, unreal.MaterialExpressionSingleLayerWaterMaterialOutput)
    inputs = {
        "Scattering Coefficients": (.00016, .00148, .00275),
        "Absorption Coefficients": (.0052, .00175, .00085),
        "Color Scale Behind Water": (.66, .91, .98),
    }
    for input_name, rgb in inputs.items():
        expression = EDITOR.create_material_expression(material, unreal.MaterialExpressionConstant3Vector)
        expression.set_editor_property("constant", unreal.LinearColor(*rgb, 1))
        connected = EDITOR.connect_material_expressions(expression, "", output, input_name)
        if not connected and not EDITOR.connect_material_expressions(expression, "", output, input_name.replace(" ", "")):
            raise RuntimeError(f"Unable to connect Single Layer Water input {input_name}")
    return finish(material)


def coral_surface(name, base_rgb, tip_rgb, glow_strength):
    material = surface(name, base_rgb, .38)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.62)
    br, bg, bb = base_rgb
    tr, tg, tb = tip_rgb
    world_pattern(material, unreal.MaterialProperty.MP_BASE_COLOR, f"""
        // Subnautica 2 biome-shifted coral: warm sunlit shallows -> twilight sapphire -> deep bioluminescent drop-off.
        float3 p = WorldPos * 0.048;
        float mottle = 0.5 + 0.5 * sin(p.x * 2.8 + sin(p.y * 3.2 + p.z * 2.4)) * cos(p.z * 3.0 - p.y * 1.8);
        float pores = 0.5 + 0.5 * sin(WorldPos.x * 0.42) * cos(WorldPos.y * 0.42) * sin(WorldPos.z * 0.42);
        float up = saturate(WorldNormal.z * 0.58 + 0.42);
        float deepZone = smoothstep(-520.0, -1080.0, WorldPos.z);
        float3 baseCol = float3({br:.4f}, {bg:.4f}, {bb:.4f});
        float3 tipCol = float3({tr:.4f}, {tg:.4f}, {tb:.4f});
        float3 col = lerp(baseCol * 0.65, tipCol, saturate(mottle * 0.55 + up * 0.45));
        col *= (0.88 + 0.16 * pores);
        return lerp(col, col * float3(0.55, 0.82, 1.12), deepZone * 0.55);
    """, need_normal=True)
    world_pattern(material, unreal.MaterialProperty.MP_NORMAL, """
        float3 p = WorldPos * 0.30;
        float a = sin(p.x * 3.4 + cos(p.y * 3.0)) + cos(p.z * 3.6);
        float b = cos(p.y * 3.5 - sin(p.x * 2.8)) + sin(p.z * 3.2);
        float micro = sin(WorldPos.x * 1.15) * cos(WorldPos.y * 1.15);
        return normalize(float3(a * 0.16 + micro * 0.05, b * 0.16 - micro * 0.05, 1.0));
    """)
    world_pattern(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR, f"""
        // Shallow chromatic caustics + Subnautica-style deep-biome bioluminescent coral tips!
        float2 c = WorldPos.xy * 0.0155;
        float2 wR = sin(float2(dot(c + 0.018, float2(2.1, 0.65)), dot(c + 0.018, float2(-0.62, 2.25))) + sin(c.yx * 1.35 + PhaseTime * 0.52) * 1.45);
        float2 wG = sin(float2(dot(c,         float2(2.1, 0.65)), dot(c,         float2(-0.62, 2.25))) + sin(c.yx * 1.35 + PhaseTime * 0.52) * 1.45);
        float2 wB = sin(float2(dot(c - 0.018, float2(2.1, 0.65)), dot(c - 0.018, float2(-0.62, 2.25))) + sin(c.yx * 1.35 + PhaseTime * 0.52) * 1.45);
        float3 caustic = float3(
            pow(saturate(1.0 - abs(wR.x + wR.y) * 1.82), 3.6),
            pow(saturate(1.0 - abs(wG.x + wG.y) * 1.82), 3.6),
            pow(saturate(1.0 - abs(wB.x + wB.y) * 1.82), 3.6));
        float shallow = smoothstep(-900.0, -240.0, WorldPos.z);
        float deepBio = smoothstep(-620.0, -1080.0, WorldPos.z);
        float topMask = saturate(WorldNormal.z * 0.85 + 0.15);
        float pulse = 0.78 + 0.22 * sin(PhaseTime * 1.4 + WorldPos.x * 0.01 + WorldPos.y * 0.01);
        float3 tipCol = float3({tr:.4f}, {tg:.4f}, {tb:.4f});
        float3 bioGlow = tipCol * ({glow_strength:.4f} * (0.08 + 0.42 * deepBio) * pulse * topMask);
        return caustic * float3(0.042, 0.105, 0.135) * shallow * topMask + bioGlow;
    """, animated=True, need_normal=True)
    return finish(material)


def add_fish_animation(material):
    # Fish meshes are scaled to gameplay size after import. Shape the motion in
    # normalized local coordinates so it follows the mesh instead of its units.
    position = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedPosition)
    bounds = EDITOR.create_material_expression(material, unreal.MaterialExpressionPreSkinnedLocalBounds)
    time_node = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)

    custom = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("code", """
        // The Ocellaris mesh faces +Y, with X lateral and Z vertical.
        float bodyLength = max(BoundsMax.y - BoundsMin.y, 0.001);
        float bodyHeight = max(BoundsMax.z - BoundsMin.z, 0.001);
        float along = saturate((LocalPos.y - BoundsMin.y) / bodyLength);
        float height = saturate((LocalPos.z - BoundsMin.z) / bodyHeight);
        float tailWeight = 1.0 - smoothstep(0.08, 0.70, along);
        float phase = SwimPhase >= 0.0 ? SwimPhase : PhaseTime * SwimRate + SwimPhaseOffset;
        float wave = sin(phase + along * 4.2);
        float turnArc = bodyLength * 0.11 * tailWeight * TurnBend;
        float3 offset = float3(bodyLength * 0.058 * SwimAmp * tailWeight * tailWeight * wave + turnArc, 0.0, 0.0);

        float jawMask = smoothstep(0.76, 0.98, along) * (1.0 - smoothstep(0.25, 0.50, height));
        float angle = JawOpen * jawMask * 0.55;
        float2 hinge = lerp(BoundsMin.yz, BoundsMax.yz, float2(0.82, 0.43));
        float2 mouth = LocalPos.yz - hinge;
        float s = sin(angle), c = cos(angle);
        offset.yz += float2(c * mouth.x + s * mouth.y, -s * mouth.x + c * mouth.y) - mouth;
        return offset;
    """)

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
        // Gentle underwater current sway anchored at the seabed root (matching Unity _Current).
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


def fish_surface(folder, prefix, label, normal, roughness, tex_dir="/Game/Imported/Fish/Textures"):
    albedo = import_asset(folder / f"{prefix}_{label}_Albedo.png", tex_dir)
    material = new_material(f"M_{prefix}{label}")
    EDITOR.delete_all_material_expressions(material)
    wire(material, unreal.MaterialExpressionTextureSample, unreal.MaterialProperty.MP_BASE_COLOR, texture=albedo)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=roughness)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.72)
    if normal:
        texture = import_asset(folder / f"{prefix}_{label}_Normal.png", tex_dir)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        texture.set_editor_property("srgb", False)
        texture.set_editor_property("flip_green_channel", True)
        ASSETS.save_loaded_asset(texture)
        wire(material, unreal.MaterialExpressionTextureSample, unreal.MaterialProperty.MP_NORMAL,
             texture=texture, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    add_fish_animation(material)
    return finish(material)


def import_creature_mesh(folder, stem, prefix, slot_specs, tex_dir):
    mesh = import_static(folder / f"{stem}.fbx", "/Game/Imported/Fish", nanite=False)
    materials = {
        key: fish_surface(folder, prefix, label, has_normal, rough, tex_dir)
        for key, (label, has_normal, rough) in slot_specs.items()
    }
    for index, slot in enumerate(mesh.get_editor_property("static_materials")):
        label = str(slot.get_editor_property("material_slot_name")).lower()
        matches = [name for name in materials if name in label]
        if len(matches) != 1:
            raise RuntimeError(f"Unrecognized {stem} material slot: {label}")
        mesh.set_material(index, materials[matches[0]])
    ASSETS.save_loaded_asset(mesh)
    return mesh


def main():
    import_creature_mesh(
        FISH, "amphiprion_ocellaris", "Ocellaris",
        {
            "skin": ("Skin", True, .28),
            "fins": ("Fins", True, .42),
            "pectoral": ("Pectoral", True, .42),
            "eye": ("Eye", False, .15),
        },
        "/Game/Imported/Fish/Textures",
    )
    if (CORAL_HIND / "cephalopholis_miniata.fbx").is_file():
        import_creature_mesh(
            CORAL_HIND, "cephalopholis_miniata", "Grouper",
            {
                "skin": ("Skin", True, .26),
                "fins": ("Fins", True, .40),
                "pectoral": ("Pectoral", True, .40),
                "eye": ("Eye", True, .14),
            },
            "/Game/Imported/Fish/GrouperTextures",
        )
    for name in ("LimestoneBoulder", "LimestoneShelf", "Staghorn", "PlateCoral", "TubeSponges", "Seagrass", "Kelp"):
        import_static(REEF / f"{name}.fbx", "/Game/Imported/Reef", nanite=True)

    sand = surface("M_NurseryReefSand", (.38, .31, .21), .78)
    wire(sand, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.58)
    wave_normal(sand, """
        float phase = dot(UV, float2(1039, 1330)) + sin(UV.x * 115) * 3.4;
        float crossRipple = dot(UV, float2(-460, 790)) + cos(UV.y * 88) * 2.1;
        float micro = dot(UV, float2(4896, -4192)) + cos(UV.y * 971);
        return normalize(float3(
            .095*cos(phase) + .034*cos(crossRipple) + .028*cos(micro),
            .170*cos(phase) - .036*cos(crossRipple) - .020*cos(micro),
            1.0));
    """)
    world_pattern(sand, unreal.MaterialProperty.MP_BASE_COLOR, """
        // 3-biome depth transition: warm coral shallows -> turquoise reef corridor -> deep abyssal trench.
        float2 p = WorldPos.xy * 0.0085;
        float dune = sin(p.x * 1.4 + sin(p.y * 2.1)) * cos(p.y * 1.6);
        float ripple = sin(dot(WorldPos.xy, float2(0.125, 0.160)) + sin(WorldPos.x * 0.014) * 3.2);
        float2 cell = floor(WorldPos.xy * 0.36);
        float speck = frac(sin(dot(cell, float2(81.34, 29.17))) * 18939.4);
        float shallow = smoothstep(-820.0, -480.0, WorldPos.z);
        float abyss = smoothstep(-840.0, -1220.0, WorldPos.z);
        float3 warmSand = lerp(float3(0.32, 0.27, 0.18), float3(0.56, 0.48, 0.34), 0.5 + 0.34 * dune);
        float3 midSand  = lerp(float3(0.16, 0.24, 0.24), float3(0.28, 0.35, 0.33), 0.5 + 0.32 * dune);
        float3 deepSand = lerp(float3(0.05, 0.09, 0.14), float3(0.10, 0.15, 0.22), 0.5 + 0.30 * dune);
        float3 sandTint = lerp(midSand, warmSand, shallow);
        sandTint = lerp(sandTint, deepSand, abyss);
        return sandTint * (0.86 + 0.11 * ripple + 0.13 * speck);
    """)
    world_pattern(sand, unreal.MaterialProperty.MP_EMISSIVE_COLOR, """
        // Chromatic RGB-dispersed ocean caustics (Subnautica-style sunlit seabed shimmer fading into the abyss).
        float2 P1 = WorldPos.xy * 0.0145;
        float2 P2 = WorldPos.xy * 0.0225 + float2(7.3, -4.1);
        float2 Rr = sin(float2(dot(P1 + 0.022, float2(2.1, 0.6)), dot(P1 + 0.022, float2(-0.65, 2.2))) + sin(P1.yx * 1.4 + PhaseTime * 0.52) * 1.48);
        float2 Rg = sin(float2(dot(P1,         float2(2.1, 0.6)), dot(P1,         float2(-0.65, 2.2))) + sin(P1.yx * 1.4 + PhaseTime * 0.52) * 1.48);
        float2 Rb = sin(float2(dot(P1 - 0.022, float2(2.1, 0.6)), dot(P1 - 0.022, float2(-0.65, 2.2))) + sin(P1.yx * 1.4 + PhaseTime * 0.52) * 1.48);
        float2 R2 = sin(float2(dot(P2, float2(-1.8, 1.1)), dot(P2, float2(1.2, 1.9))) + sin(P2.yx * 1.25 - PhaseTime * 0.66) * 1.35);
        float3 web1 = float3(
            pow(saturate(1.0 - abs(Rr.x + Rr.y) * 1.80), 3.4),
            pow(saturate(1.0 - abs(Rg.x + Rg.y) * 1.80), 3.4),
            pow(saturate(1.0 - abs(Rb.x + Rb.y) * 1.80), 3.4));
        float web2 = pow(saturate(1.0 - abs(R2.x + R2.y) * 1.88), 3.8);
        float shallow = smoothstep(-1050.0, -380.0, WorldPos.z);
        return (web1 * float3(0.068, 0.155, 0.185) + float3(0.032, 0.082, 0.110) * web2) * shallow;
    """, animated=True)
    finish(sand)

    coral_surface("M_NurseryCoralWarm", (.68, .15, .085), (.98, .44, .26), .38)
    coral_surface("M_NurseryCoralViolet", (.26, .09, .48), (.68, .46, .96), .52)
    coral_surface("M_NurseryCoralAqua", (.06, .42, .52), (.34, .92, .96), .48)

    kelp_mat = surface("M_NurseryKelp", (.095, .31, .090), .42)
    wire(kelp_mat, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.60)
    world_pattern(kelp_mat, unreal.MaterialProperty.MP_BASE_COLOR, """
        float height = saturate((WorldPos.z - ActorPos.z) / 145.0);
        float vein = 0.5 + 0.5 * sin(WorldPos.z * 0.18 + WorldPos.x * 0.08);
        float deepZone = smoothstep(-600.0, -1100.0, WorldPos.z);
        float3 rootCol = float3(0.042, 0.145, 0.065);
        float3 tipCol = lerp(float3(0.19, 0.56, 0.24), float3(0.10, 0.46, 0.52), deepZone);
        return lerp(rootCol, tipCol, height) * (0.88 + 0.16 * vein);
    """, need_actor=True)
    world_pattern(kelp_mat, unreal.MaterialProperty.MP_EMISSIVE_COLOR, """
        // Subtle bioluminescent kelp tips in deeper zones (Subnautica kelp-forest mood).
        float height = saturate((WorldPos.z - ActorPos.z) / 145.0);
        float deepBio = smoothstep(-580.0, -1050.0, WorldPos.z);
        float pulse = 0.8 + 0.2 * sin(PhaseTime * 1.2 + ActorPos.x * 0.01);
        return float3(0.04, 0.24, 0.22) * pow(height, 2.2) * (0.12 + 0.75 * deepBio) * pulse;
    """, animated=True, need_actor=True)
    add_foliage_sway(kelp_mat)
    finish(kelp_mat)

    for mat_name, tint, rough in (
        ("M_NurseryCoralHind", (.76, .19, .09), .26),
        ("M_NurseryChromis", (.12, .68, .66), .24),
        ("M_NurseryRival", (.50, .09, .14), .26),
    ):
        fish_mat = surface(mat_name, tint, rough)
        wire(fish_mat, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.78)
        wire(fish_mat, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_METALLIC, r=.12)
        add_fish_animation(fish_mat)
        finish(fish_mat)
    surface("M_NurseryFlesh", (.72, .16, .20), .44)
    beacon = surface("M_NurseryBeacon", (.12, .78, .48), .25)
    wire(beacon, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.12, .78, .48, 1))
    finish(beacon)
    den_beacon = surface("M_NurseryDenBeacon", (.92, .68, .16), .25)
    wire(den_beacon, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.92, .68, .16, 1))
    finish(den_beacon)
    plankton = surface("M_NurseryPlankton", (.32, .88, .44), .35)
    wire(plankton, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.18, .55, .24, 1))
    finish(plankton)
    egg = surface("M_NurseryEgg", (.96, .74, .34), .28)
    wire(egg, unreal.MaterialExpressionConstant3Vector, unreal.MaterialProperty.MP_EMISSIVE_COLOR,
         constant=unreal.LinearColor(.35, .22, .06, 1))
    finish(egg)
    limestone = surface("M_NurseryLimestone", (.27, .30, .27), .70)
    wire(limestone, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_SPECULAR, r=.62)
    world_pattern(limestone, unreal.MaterialProperty.MP_BASE_COLOR, """
        // World-space Andaman karst limestone: sedimentary strata + algae top patina + depth cooling.
        float strata = sin(WorldPos.z * 0.068 + sin(WorldPos.x * 0.015 + WorldPos.y * 0.012) * 2.2);
        float grain = sin(WorldPos.x * 0.14) * cos(WorldPos.y * 0.13) * sin(WorldPos.z * 0.19);
        float topAlgae = smoothstep(0.45, 0.88, WorldNormal.z);
        float shallow = smoothstep(-1150.0, -350.0, WorldPos.z);
        float3 darkRock = float3(0.14, 0.18, 0.19);
        float3 paleRock = float3(0.36, 0.37, 0.32);
        float3 rock = lerp(darkRock, paleRock, 0.48 + 0.32 * strata + 0.10 * grain);
        float3 algae = float3(0.16, 0.27, 0.19);
        rock = lerp(rock, algae, topAlgae * 0.36);
        return lerp(rock * float3(0.68, 0.86, 1.02), rock, shallow);
    """, need_normal=True)
    world_pattern(limestone, unreal.MaterialProperty.MP_NORMAL, """
        float strata = WorldPos.z * 0.12 + sin(WorldPos.x * 0.025 + WorldPos.y * 0.020) * 2.4;
        float fracture = WorldPos.x * 0.085 + cos(WorldPos.y * 0.075 - WorldPos.z * 0.045);
        return normalize(float3(0.18 * cos(fracture), 0.22 * cos(strata) + 0.08 * cos(fracture), 1.0));
    """)
    world_pattern(limestone, unreal.MaterialProperty.MP_EMISSIVE_COLOR, """
        // Sunlit caustics dancing on upward-facing shallow limestone ledges for readability in shadow.
        float2 P = WorldPos.xy * 0.015;
        float2 R = sin(float2(dot(P, float2(2.1, 0.6)), dot(P, float2(-0.65, 2.2)))
                       + sin(P.yx * 1.4 + PhaseTime * 0.50) * 1.45);
        float web = pow(saturate(1.0 - abs(R.x + R.y) * 1.85), 3.8);
        float shallow = smoothstep(-980.0, -280.0, WorldPos.z);
        float topMask = smoothstep(0.15, 0.85, WorldNormal.z);
        return float3(0.036, 0.088, 0.110) * web * shallow * topMask;
    """, animated=True, need_normal=True)
    finish(limestone)
    water_surface()
    unreal.log("NURSERY_ASSETS_READY")


if __name__ == "__main__":
    main()
