"""Make one static LOD of a hand-made creature, for distant AI fish.

  blender -b <creature.blend> --python tools/blender/make_creature_lod.py -- <level 1|2> <out.blend>
  then: blender -b <out.blend> --python tools/blender/export_creature.py -- <id> LOD<level>

LOD1 is about 50% of the source triangles, LOD2 about 25%. Loose parts smaller than 60 faces
(LOD1) or 120 faces (LOD2), such as teeth, gill rakers and gill arches, are removed from Body
and Jaw; the largest part of each always stays. Jaw stays a separate object so the mouth
still opens. Decimation is symmetric across X and keeps
UV seams. The eyes are not decimated (collapsing them folds their UVs). Armature, actions and modifiers are dropped: LODs are static, like the game's LOD0.
"""
import sys
import bpy, bmesh

level, OUT = sys.argv[sys.argv.index("--") + 1:][:2]
level = int(level)
SHARE = {1: 0.5, 2: 0.25}[level]
MIN_PART = {1: 60, 2: 120}[level]      # faces: smaller loose parts are removed

def tris(o):
    return sum(len(p.vertices) - 2 for p in o.data.polygons)

for a in bpy.data.armatures: a.pose_position = "REST"
meshes = [o for o in bpy.context.scene.objects if o.type == "MESH"]
TARGET = int(SHARE * sum(tris(o) for o in meshes))
for o in meshes:
    o.modifiers.clear()
    o.vertex_groups.clear()
    o.data.shape_keys and o.shape_key_clear()
for o in [o for o in bpy.context.scene.objects if o.type == "ARMATURE"]:
    bpy.data.objects.remove(o)
for a in list(bpy.data.actions):
    bpy.data.actions.remove(a)

# drop small loose parts (teeth, rakers; at LOD2 also gill arches) from Body and Jaw
for name in ("Body", "Jaw"):
    o = bpy.data.objects[name]
    bm = bmesh.new(); bm.from_mesh(o.data); bm.faces.ensure_lookup_table()
    seen, kill = set(), []
    comps = []
    for f in bm.faces:
        if f.index in seen: continue
        st, mem = [f], []; seen.add(f.index)
        while st:
            g = st.pop(); mem.append(g)
            for e in g.edges:
                for h in e.link_faces:
                    if h.index not in seen: seen.add(h.index); st.append(h)
        comps.append(mem)
    biggest = max(len(c) for c in comps)
    for c in comps:
        if len(c) < MIN_PART and len(c) != biggest:
            kill.extend(c)
    verts = {v for f in kill for v in f.verts}
    bmesh.ops.delete(bm, geom=list(verts), context="VERTS")
    bm.to_mesh(o.data); bm.free()
    print("LOD%d %s removed %d small-part faces" % (level, name, len(kill)))

EYES = {"Eye_L", "Eye_R"}
total = sum(tris(o) for o in meshes)
eyes = sum(tris(o) for o in meshes if o.name in EYES)
ratio = min(1.0, (TARGET - eyes) / (total - eyes))
for o in meshes:
    if o.name in EYES: continue
    m = o.modifiers.new("lod", "DECIMATE")
    m.decimate_type = "COLLAPSE"; m.ratio = ratio
    m.use_collapse_triangulate = True
    m.use_symmetry = True; m.symmetry_axis = "X"
    with bpy.context.temp_override(object=o, active_object=o):
        bpy.ops.object.modifier_apply(modifier="lod")
after = {o.name: tris(o) for o in meshes}
print("LOD%d ratio %.3f triangles %d -> %d" % (level, ratio, total, sum(after.values())), after)
bpy.ops.wm.save_as_mainfile(filepath=OUT)
