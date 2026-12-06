"""Export a hand-made creature .blend for Unity.

  blender -b <creature.blend> --python tools/blender/export_creature.py -- <id> [LOD1|LOD2|...]

Writes Assets/Resources/Creatures/<id>/<id>.fbx plus every texture as <image name>.png in
the same folder (CreatureArt.cs loads it from there). The fish is exported in rest pose,
meshes and the Mouth empty only. If the Mouth empty is on the +Y side (head toward +Y) the
model is turned 180 degrees so the head ends up at Unity +Z.
With a level name (for example LOD1) it writes <id>_LOD1.fbx into the same folder and no
textures: LOD files reuse the textures of the main model. CreatureArt loads them if present.
"""
import math
import sys
from pathlib import Path

import bpy
from mathutils import Matrix

ARGS = sys.argv[sys.argv.index("--") + 1:]
ID = ARGS[0]
LEVEL = ARGS[1] if len(ARGS) > 1 else ""
STEM = f"{ID}_{LEVEL}" if LEVEL else ID
ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "ArtSource" / "ImportedSources" / "Creatures" / ID
OUT.mkdir(parents=True, exist_ok=True)

for arm in bpy.data.armatures:
    arm.pose_position = "REST"
bpy.context.view_layer.update()

meshes = [o for o in bpy.context.scene.objects if o.type == "MESH" and not o.hide_render]
mouth = bpy.context.scene.objects.get("Mouth")
centre_y = sum((o.matrix_world.translation.y for o in meshes), 0) / max(len(meshes), 1)
if mouth is not None:
    ys = [(o.matrix_world @ v.co).y for o in meshes for v in o.data.vertices]
    centre_y = (min(ys) + max(ys)) / 2
    if mouth.matrix_world.translation.y > centre_y:
        turn = Matrix.Rotation(math.pi, 4, "Z")
        for obj in bpy.context.scene.objects:
            if obj.parent is None:
                obj.matrix_world = turn @ obj.matrix_world
        bpy.context.view_layer.update()
        print("EXPORT turned 180 degrees so the head faces -Y (Unity +Z)")

# Write every texture next to the FBX and point the images there, so Unity finds them.
for image in bpy.data.images:
    if LEVEL or image.users == 0 or image.type != "IMAGE":
        continue
    target = OUT / f"{image.name}.png"
    image.filepath_raw = str(target)
    image.file_format = "PNG"
    image.save()
    print("TEXTURE", target.name, tuple(image.size))

bpy.ops.object.select_all(action="DESELECT")
for obj in meshes + ([mouth] if mouth else []):
    obj.select_set(True)
bpy.context.view_layer.objects.active = meshes[0]
bpy.ops.export_scene.fbx(filepath=str(OUT / f"{STEM}.fbx"), use_selection=True,
                         object_types={"MESH", "EMPTY"}, use_mesh_modifiers=False,
                         axis_forward="-Z", axis_up="Y", apply_unit_scale=True,
                         apply_scale_options="FBX_SCALE_UNITS", bake_space_transform=True,
                         add_leaf_bones=False, path_mode="STRIP", embed_textures=False,
                         use_tspace=True)
print("EXPORTED", OUT / f"{STEM}.fbx", "triangles",
      sum(len(p.vertices) - 2 for o in meshes for p in o.data.polygons))
