# Prompt: Blue-spotted grouper model for FISH UR FOOD (Blender)

ใช้สำหรับส่งให้ AI หรือคนทำโมเดลใน Blender ให้คัดลอกตั้งแต่หัวข้อ **PROMPT** ลงไปทั้งหมด แล้วแนบภาพอ้างอิงปลาที่ทีมเลือกไปด้วย (ภาพเต็มตัวด้านข้าง ภาพหัวระยะใกล้ ภาพมุมเฉียง และภาพตอนอ้าปาก)
งานนี้ให้สร้างโมเดลใหม่จากภาพอ้างอิง ไม่ต้องอิงโมเดลปลาการ์ตูนหรือไฟล์ที่ AI ตัวอื่นเคยทำ
โมเดลที่ส่งกลับมาต้องผ่านรายการตรวจท้ายเอกสารก่อน จึงจะนำเข้าเกมด้วย `tools/blender/export_creature.py` ได้โดยไม่ต้องแก้โค้ด

---

## PROMPT

You are a senior 3D creature artist working in Blender 4.2+ (tested on 5.3). Build a
**game-ready, realistic adult blue-spotted grouper / coral hind (*Cephalopholis miniata*)**
for a Unity underwater survival game. It is a playable ambush predator: the player sees it
from a third-person camera behind and slightly above, up close on a species-select screen,
and with its mouth opening wide on every bite. Model it **from scratch** from the attached
reference photos. Match the real animal, not a stylised or cartoon fish.

### 1. Anatomy and look (match the reference photos and real adult *C. miniata*)
- **Body:** robust, oblong and moderately compressed. Body depth about **36–38% of standard
  length**, deepest just behind the head at the dorsal-fin origin. The back is gently arched,
  the belly is fuller and fairly straight, and the body tapers smoothly to a deep, short
  caudal peduncle. No torpedo, cone or egg shapes.
- **Head:** large, about a third of standard length. Profile slopes straight from nape to
  snout with a slight dip over the eyes. Snout moderately pointed.
- **Mouth (gameplay-critical):** large, terminal and slightly oblique. The **lower jaw juts
  a little beyond the upper jaw**. Thick, fleshy lips. The upper-jaw bone (maxilla) is a
  broad plate that reaches back to below the rear edge of the eye. Show the gill cover:
  - a rounded preopercle with a finely serrated rear edge
  - an opercle with three flat spines, subtle in the mesh or normal map
- **Eyes:** fairly large, set high and forward. Black round pupil, red-orange iris with a
  darker rim, glossy cornea, flush in a slightly raised socket. Small paired nostrils in front
  of the eye.
- **Base colour:** saturated **orange-red to scarlet** (around #D9442A; a little deeper red
  #B8321F on the back; a warmer orange #E8662E on the lower head and belly). Add faint,
  irregular paler blotches and 4–5 diffuse darker vertical bars on the flank, as in the
  side-on reference. They must stay subtle. No brown, purple or neon.
- **Blue spots (the defining feature):**
  - Colour: many small, round to slightly oval, bright **cyan-blue (#4FBFE8)** ocelli, each
    with a **thin dark-blue ring (#1C3F8C)**.
  - Size: about 1.2–1.8% of total length on the body, smaller and denser on the head, cheek
    and gill cover. Gaps of roughly 1–1.5 spot diameters.
  - Placement: natural and irregular (Poisson-disk-like), never a grid or rows. Spots follow
    the body curvature and stretch slightly where the surface does.
  - Fin coverage: spots continue onto the dorsal, anal and caudal fins, onto the lips and
    around the eye.
  - Edges: crisp, not blurred. They must still read clearly at 1080p from 2–4 m away.
- **Fins** (thin membranes with visible rays; rays slightly darker, membranes a little paler
  and thinner toward the edge):
  - **Dorsal:** one continuous fin with **9 spines and 14–16 soft rays**.
    - Spiny part: lower, the membrane notched behind each spine tip with small orange tips.
    - Soft part: taller and rounded.
    - Markings: blue spots throughout and a **thin blue to dark-blue margin** on the soft part.
  - **Anal:** 3 spines + 8–9 soft rays, rounded, spotted, with a thin blue margin.
  - **Caudal:** **rounded (convex)**, with spots and a thin blue margin. Not forked, not
    truncated.
  - **Pectoral:** pair, large and rounded, plain orange-red and slightly translucent-looking
    in the colour (keep it opaque), with fine darker rays and **no blue spots**.
  - **Pelvic:** pair, below or just behind the pectoral base, orange-red with a faint blue
    leading edge and no spots.
- **Skin detail:** small ctenoid scales over body and head, mostly in the normal map with only
  a faint hint in colour. A soft, slightly velvety sheen. Faint lateral line following the
  back's curve.
- **Mouth interior (match the open-mouth reference photo; seen on every bite):**
  - **Lips:** thick and rounded like a soft rim. The outer lips and chin carry the same blue
    ocelli, slightly larger and more oval there.
  - **Colour:** the inside is warm **salmon to orange-pink (#E8906E)**, a bit paler on the
    palate and the floor of the mouth. Not grey.
  - **Teeth:** many slender, needle-like, **inward-curving white teeth** in a dense band along
    the upper and lower jaw edges, a few slightly longer at the front. Make them geometry,
    small and thin: they must read as a fine comb, not big fangs.
  - **Palate:** shallow lengthwise ridges.
  - **Throat:** at the back of the mouth, **3–4 curved gill arches** show as darker red bars
    with pale, comb-like gill rakers, then a dark throat behind them.
- **Avoid:**
  - Look-alike species: coral trout (*Plectropomus*) with its slender body and squared-off
    tail, and the dark peacock grouper (*C. argus*)
  - Stylisation: cartoon proportions, oversized eyes, a smile, visible eyelids, big fangs
  - Texture problems: lighting, shadows or an underwater colour cast baked into the
    textures, and any glow

### 2. Scene structure and naming (the game code depends on these)
| Item | Requirement |
|---|---|
| Orientation | Head points to Blender **−Y**, top is **+Z**, symmetric across X = 0 |
| Origin | All mesh objects at the world origin with **applied** rotation and scale (1,1,1) |
| Scale | 1 Blender unit = 1 m. Model length (snout tip to tail tip) about **2.0 units**. The game rescales it, but keep proportions exact |
| Meshes | `Body`, `Dorsal_Fin`, `Anal_Fin`, `Tail_Fin`, `Pectoral_L`, `Pectoral_R`, `Pelvic_L`, `Pelvic_R`, `Eye_L`, `Eye_R` |
| Lower jaw | Its own object named **`Jaw`** containing the whole lower jaw: lower lip, outer skin, lower teeth and the mouth floor. The game opens the mouth by rotating every object whose name contains `Jaw` (or `Lower_Lip`) about **0.6 rad (34°) downward around the jaw's back-top edge**. Put that back-top edge exactly on the real jaw joint, below the rear of the eye |
| Mouth interior | Palate, upper teeth, cheek walls, gill arches and a back wall (throat) as part of `Body`. Lower teeth belong to `Jaw`. The interior must be closed, so no holes, back faces or empty space show at any opening up to 0.6 rad. The closed mouth must look natural with no gaps, and no teeth may poke through the closed lips |
| Marker | Empty named **`Mouth`** at the centre of the mouth opening |
| Rig (optional) | Armature with bones `Root`, `Head`, `Jaw`, `Spine_01`, `Spine_02`, `Tail_01`, `Tail_02`, `Pectoral_L`, `Pectoral_R`, and a looping action `Swim_Loop` with slow, heavy strokes. The current game swims with a shader and ignores the rig, so the mesh in rest pose must look correct on its own |
| Budget | **12,000–20,000 triangles in total** (body and head ≈ 8–10k, jaw, teeth, gill arches and mouth interior ≈ 2–3.5k, all fins ≈ 3–6k, eyes ≈ 1k) |
| Modifiers | Apply everything except `Armature`. No shape keys, no particles or hair |

### 3. Materials and textures
- One **Principled BSDF** per material, using only:
  - an **Image Texture → Base Color** (sRGB)
  - optionally, an **Image Texture (Non-Color) → Normal Map → Normal** (OpenGL, +Y up)

  Roughness and Metallic are plain values. No procedural nodes, transparency, emission or
  SSS (the game ignores them).
- **Materials:**
  - `Grouper_Skin`: body, head, jaw and mouth interior
  - `Grouper_Fins`: dorsal, anal and caudal, with spots and blue margins
  - `Grouper_Pectoral`: pectorals and pelvics, no spots
  - `Grouper_Eye`
- **Texture files:** name them `<Material>_Albedo.png` and `<Material>_Normal.png`, e.g.
  `Grouper_Skin_Albedo.png`. PNG, 8-bit, sRGB for albedo.
  - Body: **4096×2048**, because the dense spots need it
  - Fins: 2048×1024
  - Eye: 512–1024
- **UVs:** one non-overlapping 0–1 layout per material, with these rules:
  - seams along the belly or other hidden edges
  - even texel density, so spots keep the same size across UV islands
  - at least 8 px padding
  - no spot cut in half at a visible seam

### 4. Delivery
1. `cephalopholis_miniata.blend` with all images **packed**.
2. The PNG textures as separate files.
3. Preview renders (neutral grey background, white light, Standard view transform):
   left side, right side, top, front, rear three-quarter, head close-up, and **head
   close-up with `Jaw` rotated 0.6 rad open**.
4. A short note covering:
   - triangle count per object
   - texture list with sizes
   - where the jaw joint is
   - anything that breaks the rules above, and why

### 5. Self-check before delivering
- [ ] Head toward −Y, up +Z, transforms applied, origin at world origin
- [ ] Object names exactly as listed; `Jaw` is a separate object; `Mouth` empty exists
- [ ] Opening `Jaw` 0.6 rad around its back-top edge shows a closed mouth interior with no holes
- [ ] Open mouth: salmon-pink interior, fine white needle teeth on both jaws, gill arches at the back; spotted lips
- [ ] 12k–20k triangles total
- [ ] Orange-red body covered with small, dark-ringed cyan-blue spots, placed irregularly
- [ ] Spots and thin blue margins on dorsal, anal and caudal fins; pectorals and pelvics plain
- [ ] Rounded caudal fin; lower jaw slightly longer than the upper
- [ ] Each material uses only a Base Color texture (+ optional Normal Map); images packed
- [ ] No baked lighting, no transparency, no flipped normals (check Face Orientation)
- [ ] Renders attached, including the open-mouth close-up

---

## หมายเหตุสำหรับทีม (ไม่ต้องส่งให้ AI)

- **ชนิดปลา:** ปลากะรังในเกมใช้ *Cephalopholis miniata* (Coral hind) ตามภาพอ้างอิงที่ทีมกราฟิกเลือก แทน *C. argus* เดิม ชื่อใน `ANDAMAN_GAME_DESIGN_TH.md` และ `Assets/Resources/NurseryRules/Grouper.asset` เปลี่ยนตามแล้ว
- **การนำเข้าเกม:** ต้องใช้ `CreatureArt.cs` และ `tools/blender/export_creature.py` จาก PR ปลาการ์ตูน (dannypsx/fish-ur-food#115) ส่งออกด้วยคำสั่งด้านล่าง แล้วใส่ `"cephalopholis_miniata"` ในช่องที่ 3 ของ `creatureArt[]` ใน `Dive.cs` (ช่องเดียวกับ `prototypeMesh: 3`)

  ```
  blender -b cephalopholis_miniata.blend --python tools/blender/export_creature.py -- cephalopholis_miniata
  ```
- **ชื่อที่โค้ดใช้:** `CreatureArt.cs` อ้างชื่อวัตถุ `Jaw` / `Lower_Lip` และใช้วัสดุแบบ Base Color + Normal Map ถ้าเปลี่ยนชื่อหรือวิธีทำวัสดุ ต้องแก้โค้ดด้วย
- **บานพับกราม:** `CreatureArt.cs` คำนวณจากขอบหลังบนของชิ้น `Jaw` จึงต้องวางขอบนั้นตรงข้อต่อจริง ปลากะรังใช้การงับเป็นท่าหลัก ถ้าบานพับผิดที่ ปากจะอ้าแปลกทันที
- **ขนาด:** เกมปรับให้ทุกโมเดลยาว 2.43 หน่วยและจมูกอยู่ที่ z = +1 ขนาดตัวในฉากมาจาก `spawnScale` (1.65) ใน `Grouper.asset` สเกลใน Blender จึงไม่กระทบระยะกัดหรือการชน
- **ภาพอ้างอิง:** แนบภาพไปกับ prompt ทุกครั้ง แต่ไม่ต้องเก็บใน repo ถ้าไม่มีสิทธิ์ใช้ภาพนั้น ภาพอ้าปากเป็นภาพสต็อกที่มีลายน้ำ ใช้ได้แค่เป็นแนวทางให้คนปั้น ห้ามนำไปใช้เป็น texture หรือใส่ในเกม
- **ไฟล์ตั้งต้น:** ใน `E:\model_blender\Blue_Spotted_Grouper.blend` มีไฟล์อยู่แล้ว แต่ prompt นี้ให้สร้างใหม่จากภาพตามที่ทีมกราฟิกต้องการ
