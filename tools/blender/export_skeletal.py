"""Export a rigged creature with its clips, for engines that play skeletal animation.

  blender -b <creature.blend> --python tools/blender/export_skeletal.py -- <out.fbx | out.glb>

FBX: armature + skinned meshes + every action as its own take (Unreal: import as Skeletal
Mesh with "Import Animations"). glTF (.glb): the same, with textures embedded, for any engine.
The rest pose is exported with the mouth closed; markers (Mouth, Jaw_Hinge) go along as empties.
The Unity game does not use this file: it loads the static FBX through CreatureArt.
"""
import sys
from pathlib import Path

import bpy

OUT = Path(sys.argv[sys.argv.index("--") + 1])
OUT.parent.mkdir(parents=True, exist_ok=True)
for arm in bpy.data.armatures:
    arm.pose_position = "POSE"
for obj in bpy.context.scene.objects:
    if obj.type == "ARMATURE" and obj.animation_data:
        obj.animation_data.action = None          # bind pose = rest pose
bpy.context.scene.frame_set(1)

keep = [o for o in bpy.context.scene.objects
        if o.type in ("ARMATURE", "MESH") or (o.type == "EMPTY" and o.name in ("Mouth", "Jaw_Hinge"))]
bpy.ops.object.select_all(action="DESELECT")
for o in keep:
    o.select_set(True)
bpy.context.view_layer.objects.active = next(o for o in keep if o.type == "ARMATURE")

if OUT.suffix.lower() == ".fbx":
    bpy.ops.export_scene.fbx(filepath=str(OUT), use_selection=True,
                             object_types={"ARMATURE", "MESH", "EMPTY"}, use_mesh_modifiers=False,
                             add_leaf_bones=False, use_armature_deform_only=True,
                             bake_anim=True, bake_anim_use_all_actions=True, bake_anim_use_nla_strips=False,
                             bake_anim_force_startend_keying=True, bake_anim_simplify_factor=0.0,
                             path_mode="STRIP", embed_textures=False, use_tspace=True,
                             mesh_smooth_type="FACE")
else:
    bpy.ops.export_scene.gltf(filepath=str(OUT), export_format="GLB", use_selection=True,
                              export_skins=True, export_animations=True, export_animation_mode="ACTIONS",
                              export_force_sampling=True, export_yup=True, export_apply=False,
                              export_image_format="AUTO")
print("EXPORTED", OUT, f"{OUT.stat().st_size / 1e6:.1f} MB", "clips", [a.name for a in bpy.data.actions])
