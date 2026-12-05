# Prompt: Blue-spotted grouper (Coral hind) จากโฟลเดอร์ `E:\model_blender\Blue_Spotted_Grouper`

prompt พร้อมใช้สำหรับ AI ที่ทำ Blender ให้คัดลอกตั้งแต่หัวข้อ **PROMPT** ลงไปทั้งหมด แล้วให้ AI เปิดโฟลเดอร์ `E:\model_blender\Blue_Spotted_Grouper` เอง
prompt นี้ใช้โมเดลสแกนในโฟลเดอร์เป็นฐาน แล้วปั้นและลงสีใหม่ให้เหมือนรูปปลาจริง ไม่ต้องอิงโมเดลที่ AI ตัวอื่นเคยทำ
โมเดลที่ส่งกลับมาต้องผ่านรายการตรวจในข้อ 9 ก่อน จึงนำเข้าเกมด้วย `tools/blender/export_creature.py` ได้โดยไม่ต้องแก้โค้ด

---

## PROMPT

You are a senior 3D creature artist and technical artist working in Blender 4.2+ (tested on
5.3). Build a **game-ready, realistic adult blue-spotted grouper / coral hind
(*Cephalopholis miniata*)** for a Unity underwater survival game. It is a playable ambush
predator: the player sees it from a third-person camera behind and slightly above, up close
on a species-select screen, and with its mouth opening on every bite.

Start from the 3D scan in the source folder, which has a body shape close to what we want.
Modify it and build on it until it matches the reference photos of *C. miniata*.

### SPECIES SHEET
```
Common name / scientific name : Coral hind (blue-spotted grouper) / Cephalopholis miniata
Asset id (file names)         : cephalopholis_miniata
Material prefix               : Grouper
Output folder                 : E:\codex_blender\Blue_Spotted_Grouper
Source folder (read-only)     : E:\model_blender\Blue_Spotted_Grouper
Triangle budget               : 12,000-20,000
```

### 1. The source folder (read-only: never modify, re-save or move anything in it)
| File | What it is | How to use it |
|---|---|---|
| `model\OKINAWA207-W08-1-2.blend` (129 MB) | Photogrammetry scan of a related grouper, *Cephalopholis igarashiensis* (Neptune grouper). The team reports it as **CC0**. Object `OKINAWA207-W08-1-2`: **1.55 M triangles**, real size **0.325 m long**, head toward **−X**, top **+Z**. It also contains a tiny helper object `Cube`; delete it | **Base mesh for the body and head shape.** Append the object into your own new file, never edit the original. Rotate +90° about Z (head to −Y), scale to 2.0 m long, then retopologise (section 5) |
| `model\OKINAWA207-W08-1-2.jpg` (14212×14212) | The scan's colour atlas: a different species with **yellow vertical bars**, plus baked lighting and photogrammetry noise | Reference only, for fin-ray and scale detail. **Do not use its colours or pattern.** Do not pack it into your file |
| `photo\image-1795981169851.png` | *C. miniata*: side view, head close-up and a curled pose | **Main reference for colour, spot size and density, fin shape and margins** |
| `photo\ChatGPT Image Nov 30, 2026, 02_38_31 AM.png` | *C. miniata*, front view | Face, lips, eye placement, how wide the head and pectoral fins are from the front |
| `photo\ChatGPT Image Nov 30, 2026, 02_38_14 AM.png` | *C. miniata*, small front view | Extra check for the front silhouette |
| `photo\ChatGPT Image Nov 30, 2026, 02_39_00 AM.png` | *C. miniata*, open mouth, close-up | **Mouth interior:** colour, needle teeth, gill arches, spotted lips |
| `photo\1` (a PNG with no extension) | A **different grouper species** (red spots on a pale body) with its mouth wide open | **Only** for open-mouth anatomy (gill arches and rakers, mouth lining, how far the jaw drops). **Not** for colour or pattern |
| `animation\20261129-1749-31.4273547.mp4` | Vertical clip, 16.7 s at 30 fps, titled "Miniatus Grouper": a *C. miniata* swimming on a black background | Motion (section 4) and fin shapes from moving angles. The spots look paler in this video; take colours from the photos |

All photos are third-party stock images, some with watermarks. Use them only to look at.
Never project, trace or copy their pixels into textures.

### 2. Licence and sources
- Record the scan in `SOURCES.md` with these fields:
  - title `OKINAWA207-W08-1-2` (Neptune grouper, *C. igarashiensis*)
  - licence: CC0, as reported by the team
  - what you used it for: body and head base mesh
  - what you changed
- If you find any sign that it is **not** CC0, stop using it and say so in the report. Signs
  include a licence file, a readme or a note in the .blend.
- List the photos and the video in `SOURCES.md` as reference only.

### 3. What the animal must look like (match the *C. miniata* photos)
- **Body:**
  - robust and oblong, moderately compressed
  - depth **36–38% of standard length**, deepest at the dorsal-fin origin
  - back gently arched, belly fuller and fairly straight
  - short, deep caudal peduncle
  - adjust the scan where *C. igarashiensis* differs
- **Head:**
  - large (about a third of standard length), with a slightly pointed snout
  - **large oblique mouth, the lower jaw jutting a little past the upper**
  - thick fleshy lips
  - a broad maxilla reaching below the rear edge of the eye
  - a rounded preopercle with a finely serrated edge
  - three flat opercle spines, subtle
- **Eyes:** fairly large and high-set. Black pupil, red-orange iris with a darker rim, glossy
  cornea, small nostrils in front.
- **Base colour:**
  - saturated **orange-red to scarlet** (#D9442A), deeper red on the back (#B8321F), warmer
    orange on the lower head and belly (#E8662E)
  - faint pale blotches and 4–5 diffuse darker bars
  - no yellow bars (those belong to the scan's species), no brown or purple
- **Blue spots (most important):**
  - **dense**, small, round to slightly oval, bright cyan-blue (#4FBFE8), each with a thin
    dark-blue ring (#1C3F8C)
  - size 1.2–1.8% of total length, smaller and denser on the head
  - **gaps of only about one spot diameter**, as dense as the main photo
  - irregular, Poisson-disk-like placement, never a grid or rows, following the body curvature
  - spots also on lips, chin, cheeks, gill cover, and the dorsal, anal and caudal fins
  - crisp edges at 1080p from 2–4 m away
- **Fins** (rebuild every fin as a thin membrane; scan fins are thick, blobby and fused):
  - **Dorsal:** one continuous fin with 9 spines + 14–16 soft rays. The spiny part is low,
    notched behind each spine with orange tips. The soft part is taller and rounded, spotted,
    with a thin blue margin.
  - **Anal:** 3 spines + 8–9 soft rays, rounded, spotted, with a thin blue margin.
  - **Caudal:** rounded (convex), spotted, with a thin blue margin.
  - **Pectoral:** large, rounded and **thin**, orange-red with fine darker rays, no spots, never
    yellow or tan.
  - **Pelvic:** **rounded tips** (never spikes), orange-red with a faint blue leading edge, no
    spots.
- **Mouth interior:**
  - salmon to orange-pink (#E8906E), paler palate and floor with shallow ridges
  - dense bands of slender, inward-curving white **needle teeth** on both jaws, **evenly
    spaced** (no clumps), a few longer at the front
  - 3–4 curved dark-red gill arches with pale rakers, then a dark throat
  - **smooth cheek walls at the mouth corners: no loose flaps or notches** when open
- **Skin:** small ctenoid scales, mostly in the normal map; a soft, slightly velvety sheen; a
  faint lateral line.
- **Avoid:**
  - look-alike species: coral trout (*Plectropomus*), the dark peacock grouper (*C. argus*),
    and the scan's own yellow-barred pattern
  - stylisation: cartoon proportions, big fangs, a smile, eyelids
  - texture problems: baked lighting, shadows, underwater colour cast, glow

### 4. Using the video
If you cannot watch video directly:
1. Extract frames into a temp folder inside the output folder, e.g.
   `ffmpeg -i input.mp4 -vf fps=6 frames/%04d.png`. If ffmpeg is not available, load the clip
   in Blender's Video Sequencer and render stills.
2. Study the frames.
3. Delete the frames when done.

From the video, write down:
- tail-beat frequency (beats per second) and how far the tail swings, as a fraction of body
  length
- where along the body the wave starts
- what the pectoral fins do while cruising and while turning
- how the dorsal and anal fins fold or spread

Put these numbers in `Asset_Notes.md`.

### 5. Build steps
1. **Base mesh:** create a new file in the output folder, then append only the scan object.
   - Delete `Cube`.
   - Rotate +90° about Z so the head points to −Y; scale to 2.0 m long; apply transforms.
   - Put it in a `Reference` collection that is hidden from render.
2. **Retopologise** the body and head over the scan, using Shrinkwrap with a quad retopology,
   or Quad Remesher / Instant Meshes if available.
   - Even quads along the body.
   - Edge loops around the eye, lips and gill cover.
   - Fit the triangle budget.
   - Do not keep the 1.55 M-triangle scan in the final file.
3. **Reshape** to the *C. miniata* photos: proportions, mouth size, jaw projection, head
   profile.
4. **Fins:** rebuild every fin as thin membranes, using the scan only as a silhouette guide.
5. **Jaw:** split the lower jaw into `Jaw` and build the closed mouth interior (section 6).
6. **Eyes:** make new eye meshes and textures.
7. **UV and textures:** UV unwrap, then paint the textures at full resolution. Do not project
   photos or the scan atlas.
8. **Optional:** rig and actions (section 8), timed from the video.
9. **Finish:** run the self-check (section 9), render previews and write the notes. Remove the
   `Reference` collection and the scan from the delivered file.

### 6. Scene structure and naming (the game code depends on these)
| Item | Requirement |
|---|---|
| Orientation | Head points to Blender **−Y**, top is **+Z**, symmetric across X = 0 |
| Origin | All mesh objects at the world origin with **applied** rotation and scale (1,1,1) |
| Scale | 1 Blender unit = 1 m. Length (jaw tip to tail tip) about **2.0 units** |
| Meshes | `Body`, `Dorsal_Fin`, `Anal_Fin`, `Tail_Fin`, `Pectoral_L`, `Pectoral_R`, `Pelvic_L`, `Pelvic_R`, `Eye_L`, `Eye_R` |
| Lower jaw | Its own object named **`Jaw`**: lower lip, outer skin, lower teeth and mouth floor. The game opens the mouth by rotating every object whose name contains `Jaw` about **0.6 rad (34°) downward around the jaw's back-top edge**. Put that back-top edge exactly on the real jaw joint, below the rear of the eye |
| Mouth interior | Palate, upper teeth, cheek walls, gill arches and throat belong to `Body`. It must be closed, so no holes, back faces or loose flaps show at any opening up to 0.6 rad. When closed, no teeth may poke through the lips |
| Marker | Empty named **`Mouth`** at the centre of the mouth opening |
| Budget | **12,000–20,000 triangles** (body and head ≈ 8–10k, jaw, teeth, gill arches and mouth interior ≈ 2–3.5k, fins ≈ 3–5k, eyes ≈ 1k) |
| Modifiers | Apply everything except `Armature`. No shape keys, no particles or hair |
| Extras | Nothing else in the delivered file: no scan, reference planes, cameras or lights from other files |

### 7. Materials and textures
- **Shader setup:** one **Principled BSDF** per material, using only:
  - an **Image Texture → Base Color** (sRGB)
  - optionally, an **Image Texture (Non-Color) → Normal Map → Normal** (OpenGL, +Y up)

  Roughness and Metallic are plain values. No procedural nodes, transparency, emission or SSS.
- **Materials:**
  - `Grouper_Skin`: body, head, jaw and mouth interior
  - `Grouper_Fins`: dorsal, anal and caudal, with spots and blue margins
  - `Grouper_Pectoral`: pectorals and pelvics, no spots
  - `Grouper_Eye`
- **Texture files:** `<Material>_Albedo.png` and `<Material>_Normal.png`, PNG, 8-bit, sRGB for
  albedo.
  - Skin: **4096×2048**
  - Fins and pectoral: 2048×1024
  - Eye: 512–1024
- **UVs:** one non-overlapping 0–1 layout per material, with these rules:
  - seams on the belly or other hidden edges
  - even texel density, so spots keep one size everywhere
  - at least 8 px padding
  - no spot cut in half at a visible seam

### 8. Rig and animation (optional; the current game swims with a shader)
- **Armature:** bones `Root`, `Head`, `Jaw`, `Spine_01`, `Spine_02`, `Tail_01`, `Tail_02`,
  `Pectoral_L`, `Pectoral_R`
- **Actions:**
  - `Swim_Loop`: seamless, slow and heavy strokes, timed from the video
  - `Bite`: open to 0.6 rad and close
- **Rest pose:** the mesh must look correct in rest pose with the mouth closed.

### 9. Self-check before delivering
- [ ] Nothing in `E:\model_blender\Blue_Spotted_Grouper` was modified
- [ ] `SOURCES.md` lists the scan (CC0, as reported) and marks the photos and video as reference only
- [ ] Head toward −Y, up +Z, transforms applied, origin at world origin, length ≈ 2.0
- [ ] Object names exactly as listed; `Jaw` separate with its back-top edge on the joint; `Mouth` empty exists
- [ ] Opening `Jaw` 0.6 rad shows a closed mouth interior: no holes, no flaps at the corners, evenly spaced teeth
- [ ] 12k–20k triangles; scan and `Cube` removed from the file
- [ ] Orange-red body with **dense** dark-ringed cyan spots, gaps about one spot wide; no yellow bars
- [ ] Spots and thin blue margins on dorsal, anal and caudal fins
- [ ] Pectorals thin and orange-red; pelvics with rounded tips; rounded tail; lower jaw slightly longer
- [ ] Each material uses only a Base Color texture (+ optional Normal Map); images packed
- [ ] No baked lighting, transparency or flipped normals (check Face Orientation)

### 10. Delivery (into `E:\codex_blender\Blue_Spotted_Grouper`)
1. `cephalopholis_miniata.blend` with all images **packed** and without the scan.
2. The PNG textures in `textures/`.
3. `previews/` (neutral grey background, white light, Standard view transform):
   - left side
   - right side
   - top
   - front
   - rear three-quarter
   - head close-up
   - head close-up with `Jaw` opened 0.6 rad
   - **side by side with `photo\image-1795981169851.png`**
   - **scan vs final** from the side
4. `SOURCES.md`.
5. `Asset_Notes.md`: covering
   - triangle count per object
   - texture list with sizes
   - jaw joint position
   - motion numbers from the video
   - how each item in sections 3 and 9 was met
   - anything that breaks the rules, and why
6. Temporary and cache files go inside the output folder and are deleted at the end. Never
   write to drive C (also set Blender's temp folder to the output folder).

---

## หมายเหตุสำหรับทีม (ไม่ต้องส่งให้ AI)

- **ลิขสิทธิ์สแกน:** ในโฟลเดอร์ไม่มีไฟล์ระบุลิขสิทธิ์ของสแกน `OKINAWA207-W08-1-2` prompt ใช้ CC0 ตามที่ทีมแจ้ง ควรเก็บลิงก์หน้าดาวน์โหลดไว้ใน `SOURCES.md` ด้วย ใน `.blend` ยังมีวัสดุ `Material.001` ที่ชี้ไป `C:\Users\y\...` เป็นของตกค้างจากคนสแกน AI ต้องลบทิ้ง
- **ข้อมูลที่ผมตรวจ:**
  - **สแกน:** หัวอยู่ทาง −X เพราะลำตัวหนาฝั่งนั้น ปลายฝั่ง +X บางประมาณ 5 มม. เป็นครีบหาง ยาวจริง 0.325 ม. สูง 0.16 ม.
  - **วิดีโอ:** 501 เฟรม ที่ 30 fps
- **รูป `photo\1`:** เป็นปลากะรังคนละชนิด (จุดแดงบนตัวสีอ่อน) prompt จึงให้ใช้ดูได้แค่โครงสร้างในปาก
- **การนำเข้าเกม:** ส่งออกด้วยคำสั่งด้านล่าง แล้วใส่ `"cephalopholis_miniata"` ในช่องที่ 3 ของ `creatureArt[]` ใน `Dive.cs`

  ```
  blender -b cephalopholis_miniata.blend --python tools/blender/export_creature.py -- cephalopholis_miniata
  ```
