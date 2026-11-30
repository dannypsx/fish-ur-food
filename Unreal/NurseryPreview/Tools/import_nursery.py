"""Run inside Unreal Editor Python. Imports only this project's own existing FBX and PNG files."""

from pathlib import Path

import unreal


ROOT = Path(__file__).resolve().parents[3]
FISH = ROOT / "Assets/Resources/Creatures/amphiprion_ocellaris"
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
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.048)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_OPACITY, r=.11)
    wave_normal(material, """
        // 4-octave tropical Andaman swell + crisp capillary shimmer (clear Snell's window from below).
        float phaseA = dot(UV, float2(215, 128)) - PhaseTime * 1.45;
        float phaseB = dot(UV, float2(-148, 286)) + PhaseTime * 1.15;
        float phaseC = dot(UV, float2(382, -174)) - PhaseTime * 2.10;
        float phaseD = dot(UV, float2(-520, -410)) + PhaseTime * 2.85;
        float nx = .12*cos(phaseA) - .085*cos(phaseB) + .042*cos(phaseC) - .022*cos(phaseD);
        float ny = .065*cos(phaseA) + .115*cos(phaseB) - .035*cos(phaseC) + .024*cos(phaseD);
        return normalize(float3(nx, ny, 1.0));
    """, animated=True)
    output = EDITOR.create_material_expression(material, unreal.MaterialExpressionSingleLayerWaterMaterialOutput)
    inputs = {
        "Scattering Coefficients": (.00018, .00135, .00245),
        "Absorption Coefficients": (.0058, .0019, .00095),
        "Color Scale Behind Water": (.62, .88, .96),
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
    br, bg, bb = base_rgb
    tr, tg, tb = tip_rgb
    world_pattern(material, unreal.MaterialProperty.MP_BASE_COLOR, f"""
        float3 p = WorldPos * 0.045;
        float mottle = 0.5 + 0.5 * sin(p.x * 2.7 + sin(p.y * 3.1 + p.z * 2.3)) * cos(p.z * 2.9 - p.y * 1.7);
        float up = saturate(WorldNormal.z * 0.55 + 0.45);
        float depthFade = 1.0 - smoothstep(-1050.0, -320.0, WorldPos.z);
        float3 baseCol = float3({br:.4f}, {bg:.4f}, {bb:.4f});
        float3 tipCol = float3({tr:.4f}, {tg:.4f}, {tb:.4f});
        float3 col = lerp(baseCol * 0.72, tipCol, saturate(mottle * 0.58 + up * 0.42));
        return lerp(col, col * float3(0.70, 0.88, 1.05), depthFade * 0.42);
    """, need_normal=True)
    world_pattern(material, unreal.MaterialProperty.MP_NORMAL, """
        float3 p = WorldPos * 0.28;
        float a = sin(p.x * 3.2 + cos(p.y * 2.9)) + cos(p.z * 3.5);
        float b = cos(p.y * 3.4 - sin(p.x * 2.7)) + sin(p.z * 3.1);
        return normalize(float3(a * 0.14, b * 0.14, 1.0));
    """)
    world_pattern(material, unreal.MaterialProperty.MP_EMISSIVE_COLOR, f"""
        float2 c = WorldPos.xy * 0.0155;
        float2 w = sin(float2(dot(c, float2(2.1, 0.65)), dot(c, float2(-0.62, 2.25)))
                       + sin(c.yx * 1.35 + PhaseTime * 0.52) * 1.45);
        float caustic = pow(saturate(1.0 - abs(w.x + w.y) * 1.8), 3.6);
        float shallow = smoothstep(-980.0, -260.0, WorldPos.z);
        float topMask = saturate(WorldNormal.z * 0.85 + 0.15);
        float3 tipCol = float3({tr:.4f}, {tg:.4f}, {tb:.4f});
        return float3(0.036, 0.088, 0.112) * caustic * shallow * topMask + tipCol * ({glow_strength:.4f} * 0.06);
    """, animated=True, need_normal=True)
    return finish(material)


def add_fish_animation(material):
    world_pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionWorldPosition)
    actor_pos = EDITOR.create_material_expression(material, unreal.MaterialExpressionActorPositionWS)
    rel_world = EDITOR.create_material_expression(material, unreal.MaterialExpressionSubtract)
    EDITOR.connect_material_expressions(world_pos, "", rel_world, "A")
    EDITOR.connect_material_expressions(actor_pos, "", rel_world, "B")

    to_local = EDITOR.create_material_expression(material, unreal.MaterialExpressionTransform)
    to_local.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_WORLD)
    to_local.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_LOCAL)
    EDITOR.connect_material_expressions(rel_world, "", to_local, "")

    time_node = EDITOR.create_material_expression(material, unreal.MaterialExpressionTime)
    swim_rate = EDITOR.create_material_expression(material, unreal.MaterialExpressionScalarParameter)
    swim_rate.set_editor_property("parameter_name", "SwimRate")
    swim_rate.set_editor_property("default_value", 6.5)

    jaw_open = EDITOR.create_material_expression(material, unreal.MaterialExpressionScalarParameter)
    jaw_open.set_editor_property("parameter_name", "JawOpen")
    jaw_open.set_editor_property("default_value", 0.0)

    custom = EDITOR.create_material_expression(material, unreal.MaterialExpressionCustom)
    custom.set_editor_property("output_type", unreal.CustomMaterialOutputType.CMOT_FLOAT3)
    custom.set_editor_property("code", """
        // Travelling body-tail swim wave + lower-jaw bite opening (matching Unity LagoonTextured.shader).
        // amphiprion_ocellaris local bounds are roughly Y along body length, X lateral, Z vertical.
        float phase = ActorPos.x * 0.016 + ActorPos.y * 0.010;
        float along = clamp(LocalPos.y / 48.0, -1.2, 1.2);
        float tailWeight = saturate(0.15 + 0.85 * saturate((0.45 - along) * 0.9));
        float wave = sin(PhaseTime * SwimRate + phase + along * 3.4);
        float3 offset = float3(tailWeight * tailWeight * 5.8 * wave, 0.0, 0.0);

        // Jaw opening: rotate front-lower mouth vertices downward around jaw hinge.
        float jawMask = saturate((along - 0.25) * 2.2) * saturate((-LocalPos.z + 4.0) / 14.0);
        float rot = JawOpen * jawMask * 0.65;
        if (rot > 0.001)
        {
            float2 hinge = float2(18.0, -2.0);
            float2 rel = float2(LocalPos.y, LocalPos.z) - hinge;
            float s = sin(rot), c = cos(rot);
            float2 rotated = float2(c * rel.x + s * rel.y, -s * rel.x + c * rel.y) + hinge;
            offset.y += rotated.x - LocalPos.y;
            offset.z += rotated.y - LocalPos.z;
        }
        return offset;
    """)
    inputs = []
    for name in ("LocalPos", "ActorPos", "PhaseTime", "SwimRate", "JawOpen"):
        entry = unreal.CustomInput()
        entry.set_editor_property("input_name", name)
        inputs.append(entry)
    custom.set_editor_property("inputs", inputs)

    EDITOR.connect_material_expressions(to_local, "", custom, "LocalPos")
    EDITOR.connect_material_expressions(actor_pos, "", custom, "ActorPos")
    EDITOR.connect_material_expressions(time_node, "", custom, "PhaseTime")
    EDITOR.connect_material_expressions(swim_rate, "", custom, "SwimRate")
    EDITOR.connect_material_expressions(jaw_open, "", custom, "JawOpen")

    to_world = EDITOR.create_material_expression(material, unreal.MaterialExpressionTransform)
    to_world.set_editor_property("transform_source_type", unreal.MaterialVectorCoordTransformSource.TRANSFORMSOURCE_LOCAL)
    to_world.set_editor_property("transform_type", unreal.MaterialVectorCoordTransform.TRANSFORM_WORLD)
    EDITOR.connect_material_expressions(custom, "", to_world, "")
    EDITOR.connect_material_property(to_world, "", unreal.MaterialProperty.MP_WORLD_POSITION_OFFSET)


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


def fish_surface(label, normal, roughness):
    directory = "/Game/Imported/Fish/Textures"
    albedo = import_asset(FISH / f"Ocellaris_{label}_Albedo.png", directory)
    material = new_material(f"M_Ocellaris{label}")
    EDITOR.delete_all_material_expressions(material)
    wire(material, unreal.MaterialExpressionTextureSample, unreal.MaterialProperty.MP_BASE_COLOR, texture=albedo)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=roughness)
    if normal:
        texture = import_asset(FISH / f"Ocellaris_{label}_Normal.png", directory)
        texture.set_editor_property("compression_settings", unreal.TextureCompressionSettings.TC_NORMALMAP)
        texture.set_editor_property("srgb", False)
        texture.set_editor_property("flip_green_channel", True)
        ASSETS.save_loaded_asset(texture)
        wire(material, unreal.MaterialExpressionTextureSample, unreal.MaterialProperty.MP_NORMAL,
             texture=texture, sampler_type=unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)
    add_fish_animation(material)
    return finish(material)


def main():
    fish = import_static(FISH / "amphiprion_ocellaris.fbx", "/Game/Imported/Fish", nanite=False)
    for name in ("LimestoneBoulder", "LimestoneShelf", "Staghorn", "PlateCoral", "TubeSponges", "Seagrass", "Kelp"):
        import_static(REEF / f"{name}.fbx", "/Game/Imported/Reef", nanite=True)

    materials = {
        "skin": fish_surface("Skin", True, .31),
        "fins": fish_surface("Fins", True, .46),
        "pectoral": fish_surface("Pectoral", True, .45),
        "eye": fish_surface("Eye", False, .18),
    }
    for index, slot in enumerate(fish.get_editor_property("static_materials")):
        label = str(slot.get_editor_property("material_slot_name")).lower()
        matches = [name for name in materials if name in label]
        if len(matches) != 1:
            raise RuntimeError(f"Unrecognized clownfish material slot: {label}")
        fish.set_material(index, materials[matches[0]])
    ASSETS.save_loaded_asset(fish)

    sand = surface("M_NurseryReefSand", (.38, .31, .21), .82)
    wave_normal(sand, """
        float phase = dot(UV, float2(1039, 1330)) + sin(UV.x * 115) * 3.4;
        float crossRipple = dot(UV, float2(-460, 790)) + cos(UV.y * 88) * 2.1;
        float micro = dot(UV, float2(4896, -4192)) + cos(UV.y * 971);
        return normalize(float3(
            .082*cos(phase) + .028*cos(crossRipple) + .024*cos(micro),
            .155*cos(phase) - .032*cos(crossRipple) - .018*cos(micro),
            1.0));
    """)
    world_pattern(sand, unreal.MaterialProperty.MP_BASE_COLOR, """
        float2 p = WorldPos.xy * 0.0085;
        float dune = sin(p.x * 1.4 + sin(p.y * 2.1)) * cos(p.y * 1.6);
        float ripple = sin(dot(WorldPos.xy, float2(0.125, 0.160)) + sin(WorldPos.x * 0.014) * 3.2);
        float2 cell = floor(WorldPos.xy * 0.36);
        float speck = frac(sin(dot(cell, float2(81.34, 29.17))) * 18939.4);
        float shallow = smoothstep(-1180.0, -520.0, WorldPos.z);
        float3 warmSand = lerp(float3(0.28, 0.23, 0.15), float3(0.50, 0.42, 0.29), 0.5 + 0.34 * dune);
        float3 deepSand = lerp(float3(0.11, 0.16, 0.17), float3(0.20, 0.26, 0.25), 0.5 + 0.30 * dune);
        float3 sandTint = lerp(deepSand, warmSand, shallow);
        return sandTint * (0.86 + 0.11 * ripple + 0.12 * speck);
    """)
    world_pattern(sand, unreal.MaterialProperty.MP_EMISSIVE_COLOR, """
        // Dual-layer chromatic Andaman caustics that brighten shallow flats and fade smoothly into the deep trench.
        float2 P1 = WorldPos.xy * 0.0145;
        float2 P2 = WorldPos.xy * 0.0220 + float2(7.3, -4.1);
        float2 R1 = sin(float2(dot(P1, float2(2.1, 0.6)), dot(P1, float2(-0.65, 2.2)))
                        + sin(P1.yx * 1.4 + PhaseTime * 0.50) * 1.48);
        float2 R2 = sin(float2(dot(P2, float2(-1.8, 1.1)), dot(P2, float2(1.2, 1.9)))
                        + sin(P2.yx * 1.25 - PhaseTime * 0.64) * 1.35);
        float web1 = pow(saturate(1.0 - abs(R1.x + R1.y) * 1.82), 3.6);
        float web2 = pow(saturate(1.0 - abs(R2.x + R2.y) * 1.90), 4.0);
        float shallow = smoothstep(-1120.0, -420.0, WorldPos.z);
        float3 primary = float3(0.052, 0.125, 0.148) * web1;
        float3 secondary = float3(0.028, 0.072, 0.095) * web2;
        return (primary + secondary) * shallow;
    """, animated=True)
    finish(sand)

    coral_surface("M_NurseryCoralWarm", (.68, .15, .085), (.96, .42, .26), .28)
    coral_surface("M_NurseryCoralViolet", (.26, .09, .48), (.66, .44, .92), .36)
    coral_surface("M_NurseryCoralAqua", (.06, .42, .52), (.36, .84, .90), .34)

    kelp_mat = surface("M_NurseryKelp", (.095, .31, .090), .52)
    world_pattern(kelp_mat, unreal.MaterialProperty.MP_BASE_COLOR, """
        float height = saturate((WorldPos.z - ActorPos.z) / 145.0);
        float vein = 0.5 + 0.5 * sin(WorldPos.z * 0.18 + WorldPos.x * 0.08);
        float3 rootCol = float3(0.045, 0.155, 0.068);
        float3 tipCol = float3(0.18, 0.52, 0.22);
        return lerp(rootCol, tipCol, height) * (0.88 + 0.16 * vein);
    """, need_actor=True)
    add_foliage_sway(kelp_mat)
    finish(kelp_mat)
    for mat_name, tint, rough in (
        ("M_NurseryCoralHind", (.76, .19, .09), .34),
        ("M_NurseryChromis", (.12, .68, .66), .30),
        ("M_NurseryRival", (.50, .09, .14), .34),
    ):
        fish_mat = surface(mat_name, tint, rough)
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
    limestone = surface("M_NurseryLimestone", (.27, .30, .27), .78)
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
