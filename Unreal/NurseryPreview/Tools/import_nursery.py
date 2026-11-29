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


def wave_normal(material, code, animated=False):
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
    if not EDITOR.connect_material_property(output, "", unreal.MaterialProperty.MP_NORMAL):
        raise RuntimeError(f"Could not connect normal on {material.get_name()}")


def water_surface():
    package = f"{MATERIALS}/M_NurseryWater"
    if ASSETS.does_asset_exist(package):
        return ASSETS.load_asset(package)
    material = new_material("M_NurseryWater")
    material.set_editor_property("shading_model", unreal.MaterialShadingModel.MSM_SINGLE_LAYER_WATER)
    material.set_editor_property("two_sided", True)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_ROUGHNESS, r=.065)
    wire(material, unreal.MaterialExpressionConstant, unreal.MaterialProperty.MP_OPACITY, r=.18)
    wave_normal(material, """
        float phaseA = dot(UV, float2(154, 79)) - PhaseTime * 1.6;
        float phaseB = dot(UV, float2(-103, 184)) + PhaseTime * 1.2;
        float phaseC = dot(UV, float2(241, -101)) - PhaseTime * 2.2;
        return normalize(float3(.14*cos(phaseA) - .09*cos(phaseB) + .04*cos(phaseC),
                                .07*cos(phaseA) + .13*cos(phaseB) - .03*cos(phaseC), 1));
    """, animated=True)
    output = EDITOR.create_material_expression(material, unreal.MaterialExpressionSingleLayerWaterMaterialOutput)
    inputs = {
        "Scattering Coefficients": (.00025, .0012, .0024),
        "Absorption Coefficients": (.0062, .0023, .0013),
        "Color Scale Behind Water": (.62, .92, 1.0),
    }
    for input_name, rgb in inputs.items():
        expression = EDITOR.create_material_expression(material, unreal.MaterialExpressionConstant3Vector)
        expression.set_editor_property("constant", unreal.LinearColor(*rgb, 1))
        connected = EDITOR.connect_material_expressions(expression, "", output, input_name)
        if not connected and not EDITOR.connect_material_expressions(expression, "", output, input_name.replace(" ", "")):
            raise RuntimeError(f"Unable to connect Single Layer Water input {input_name}")
    return finish(material)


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
    return finish(material)


def main():
    fish = import_static(FISH / "amphiprion_ocellaris.fbx", "/Game/Imported/Fish", nanite=False)
    import_static(REEF / "LimestoneBoulder.fbx", "/Game/Imported/Reef", nanite=True)
    import_static(REEF / "Staghorn.fbx", "/Game/Imported/Reef", nanite=True)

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

    sand = surface("M_NurserySand", (.38, .32, .21), .81)
    wave_normal(sand, """
        float phase = dot(UV, float2(206, 351)) + sin(UV.x * 33) * 2.2;
        return normalize(float3(.05*cos(phase), .13*cos(phase), 1));
    """)
    finish(sand)
    surface("M_NurseryCoralWarm", (.59, .095, .055), .52)
    surface("M_NurseryCoralViolet", (.30, .08, .48), .52)
    water_surface()
    unreal.log("NURSERY_ASSETS_READY")


if __name__ == "__main__":
    main()
