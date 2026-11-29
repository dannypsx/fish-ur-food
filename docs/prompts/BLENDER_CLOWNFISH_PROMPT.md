# Prompt: Ocellaris clownfish model for FISH UR FOOD (Blender)

ใช้สำหรับส่งให้ AI หรือคนทำโมเดลใน Blender คัดลอกตั้งแต่หัวข้อ **PROMPT** ลงไปทั้งหมด
ถ้ามีไฟล์ตั้งต้น ให้แนบ `Ocellaris_Clownfish.blend` ไปด้วย โมเดลที่ส่งกลับมาต้องผ่านรายการตรวจท้ายเอกสาร
จึงจะนำเข้าเกมด้วย `tools/blender/export_creature.py` ได้โดยไม่ต้องแก้โค้ด

---

## PROMPT

You are a senior 3D creature artist working in Blender 4.2+ (tested on 5.3). Build a
**game-ready, photoreal-leaning adult Ocellaris clownfish (*Amphiprion ocellaris*)** for a
Unity underwater survival game. The player sees it all the time from a third-person camera
behind and slightly above, and up close on a species-select screen. If a starting file
`Ocellaris_Clownfish.blend` is attached, improve it instead of starting over and keep its
object names, UVs and rig wherever they already meet the rules below.

### 1. Anatomy and look (match real adult A. ocellaris)
- **Body:** laterally compressed oval; body depth about 45–50% of standard length. Short blunt
  rounded snout, small terminal mouth with slightly fleshy lips, gentle forehead slope.
  Deepest point at the dorsal-fin origin, then a smooth convex taper to a fairly deep, short
  caudal peduncle. No cone or egg shapes.
- **Colour:** warm tangerine orange (roughly #E8701A), slightly darker on the back and
  lighter, yellower toward the belly; subtle mottling. No purple, red or neon.
- **Three opaque ivory-white bands (#F4F1E8)**, each outlined by a **thin crisp black border**
  (about 1/4 the band width, never torn or jagged):
  1. Head bar directly behind the eye over the gill cover, from nape to throat, slightly
     curved.
  2. Mid-body bar under the dorsal-fin notch with a distinct **forward-pointing bulge**
     (wedge toward the head) at mid-flank.
  3. Narrow bar on the caudal peduncle just before the tail fin, with a little orange
     behind it.
- **Fins** (thin membranes with visible rays; rays slightly darker, membrane lighter and
  thinner toward the edge):
  - Dorsal: 10–11 spines with incised membrane and a low notch, then a taller rounded soft
    dorsal (14–17 rays). **Black margin.**
  - Anal: 2 spines + 11–13 soft rays, rounded. **Black margin.**
  - Caudal: rounded fan. **Black margin.**
  - Pelvic: pair, pointed, **black margin.**
  - Pectoral: pair, rounded paddles, **plain orange with no black margin.**
- **Eyes:** relatively large (about a quarter of head length), black round pupil, orange-gold
  iris with a dark outer ring, glossy cornea; sit flush in a slightly raised orange socket.
- **Skin detail:** small overlapping cycloid scales on the body (in the normal map and very
  subtly in colour), scaleless smooth head and snout.
- Avoid: cartoon "Nemo" proportions, oversized eyes, a smile, eyelids, teeth showing,
  baked lighting or shadows in the textures, underwater colour cast, glow.

### 2. Scene structure and naming (the game code depends on these)
| Item | Requirement |
|---|---|
| Orientation | Head points to Blender **−Y**, top is **+Z**, symmetric across X = 0 |
| Origin | All mesh objects at the world origin with **applied** rotation and scale (1,1,1) |
| Scale | 1 Blender unit = 1 m. Model length (snout to tail tip) about **2.0 units**. The game rescales it, but keep proportions exact |
| Meshes | `Body`, `Dorsal_Fin`, `Anal_Fin`, `Tail_Fin`, `Pectoral_L`, `Pectoral_R`, `Pelvic_L`, `Pelvic_R`, `Eye_L`, `Eye_R` (eye sockets/rims optional) |
| Mouth | Lower jaw/lip as its own object named **`Lower_Lip`** (or `Jaw`). The game opens the mouth by rotating every object whose name contains `Lower_Lip` or `Jaw` downward around its back edge, so it must be a separate piece that hides a dark mouth interior when opened |
| Marker | Empty named **`Mouth`** at the centre of the mouth opening |
| Rig (optional) | Armature with bones `Root`, `Head`, `Jaw`, `Spine_01`, `Spine_02`, `Tail_01`, `Tail_02`, `Pectoral_L`, `Pectoral_R`, and a looping action `Swim_Loop`. The current game swims with a shader and ignores the rig, so the mesh in rest pose must look correct on its own |
| Budget | **10,000–18,000 triangles in total** (body ≈ 7–9k, all fins ≈ 4–6k, eyes ≈ 1k) |
| Modifiers | Apply everything except `Armature`. No shape keys, no particles/hair |

### 3. Materials and textures
- One **Principled BSDF** per material, using only: an **Image Texture → Base Color**
  (sRGB) and, optionally, an **Image Texture (Non-Color) → Normal Map → Normal**
  (OpenGL, +Y up). Roughness and Metallic as plain values. No procedural nodes, no
  transparency, no emission, no SSS (the game ignores them).
- Materials: `Ocellaris_Skin` (body, lips), `Ocellaris_Fins` (dorsal, anal, caudal,
  pelvic), `Ocellaris_Pectoral` (pectorals, no black margin), `Ocellaris_Eye`.
- Texture names `<Material>_Albedo.png` and `<Material>_Normal.png`, e.g.
  `Ocellaris_Skin_Albedo.png`. Sizes: body 4096×2048 (or 2048×2048), fins 2048×1024,
  eye 512–1024. PNG, 8-bit, sRGB for albedo.
- UVs: one non-overlapping 0–1 layout per material, seams on the belly or hidden edges,
  even texel density, at least 8 px padding. Band edges must stay crisp at 1080p from
  2–4 m away.

### 4. Delivery
1. `amphiprion_ocellaris.blend` with all images **packed**.
2. The PNG textures as separate files.
3. Preview renders (neutral grey background, white light, Standard view transform):
   left side, right side, top, front, rear three-quarter, head close-up.
4. A short note: triangle count per object, texture list, anything that breaks the rules
   above and why.

### 5. Self-check before delivering
- [ ] Head toward −Y, up +Z, transforms applied, origin at world origin
- [ ] Object names exactly as listed; `Lower_Lip` (or `Jaw`) is separate; `Mouth` empty exists
- [ ] 10k–18k triangles total
- [ ] Exactly three white bands with thin black borders; mid band bulges forward
- [ ] Black margins on dorsal, anal, caudal and pelvic fins; pectorals plain orange
- [ ] Each material uses only Base Color texture (+ optional Normal Map); images packed
- [ ] No baked lighting, no transparency, no flipped normals (check Face Orientation)
- [ ] Renders attached

---

## หมายเหตุสำหรับทีม (ไม่ต้องส่งให้ AI)

- ชื่อวัตถุ `Lower_Lip` / `Jaw` และวัสดุแบบ Base Color + Normal Map เป็นสิ่งที่ `CreatureArt.cs` ใช้ ถ้าเปลี่ยนต้องแก้โค้ดด้วย
- ทิศ −Y ใน Blender จะกลายเป็น +Z ใน Unity เมื่อส่งออกด้วย `tools/blender/export_creature.py` สคริปต์นี้ตรวจตำแหน่ง empty `Mouth` และหมุนให้เองถ้าหัวกลับด้าน
- เกมปรับขนาดโมเดลให้ยาว 2.43 หน่วยและจมูกอยู่ที่ z = +1 เสมอ สเกลใน Blender จึงไม่กระทบระยะกัดหรือการชน
