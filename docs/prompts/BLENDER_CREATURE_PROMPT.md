# Prompt: สร้างหรือปรับโมเดลสัตว์สำหรับ FISH UR FOOD จากรูป วิดีโอ และโมเดลภายนอก (Blender)

prompt กลางสำหรับทุกชนิดสัตว์ ใช้คู่กับวัตถุดิบเหล่านี้ ส่งเท่าที่มี:

1. **รูปอ้างอิง** ของสัตว์จริง เช่น ด้านข้าง หัว และตอนอ้าปาก
2. **วิดีโอ** สัตว์ว่ายหรืองับ หรือวิดีโอแอนิเมชันที่อยากได้
3. **โมเดลจากภายนอก** เช่น `.glb`, `.gltf`, `.blend`, `.fbx` หรือ `.obj` จะแนบไฟล์มา หรือให้ไปเปิดดูในโฟลเดอร์เอง (ตอนนี้คือ `E:\model_blender`) ก็ได้

**วิธีใช้:**
- เติมช่อง **SPECIES SHEET** ใน prompt หรือคัดลอกชุดที่เติมไว้แล้วท้ายไฟล์นี้ไปวางแทน
- คัดลอกตั้งแต่หัวข้อ **PROMPT** ลงไปทั้งหมด แล้วแนบวัตถุดิบ
- โมเดลที่ส่งกลับมาต้องผ่านรายการตรวจในข้อ 9 ก่อน จึงนำเข้าเกมด้วย `tools/blender/export_creature.py` ได้โดยไม่ต้องแก้โค้ด

---

## PROMPT

You are a senior 3D creature artist and technical artist working in Blender 4.2+ (tested on
5.3). Build a **game-ready, realistic** model of the animal in the species sheet below for a
Unity underwater survival game. The player sees it from a third-person camera behind and
slightly above, up close on a species-select screen, and with its mouth opening on every
bite.

### SPECIES SHEET (filled in by the team)
```
Common name / scientific name : <e.g. Coral hind / Cephalopholis miniata>
Asset id (file names)         : <lowercase_with_underscores, e.g. cephalopholis_miniata>
Material prefix               : <e.g. Grouper>
Output folder                 : <e.g. E:\codex_blender\Coral_Hind_v2>
Source folder to inspect      : <e.g. E:\model_blender, or "none">
Previous version to improve   : <path to an earlier .blend, or "none">
Anatomy and proportions       : <body depth, head, mouth, eyes>
Colour and pattern            : <base colours with hex, spots/bands, what must stay crisp>
Fins                          : <each fin: shape, rays, colour, margins>
Mouth interior                : <colour, teeth, gill arches>
Must avoid                    : <look-alike species, stylisation>
Known issues to fix           : <feedback on the previous version, or "none">
Triangle budget               : <e.g. 12,000-20,000>
```

### 1. What the inputs are for
Use each input only for its own job. When inputs disagree, follow this order:
**reference photos > species sheet > video > external model**.

| Input | Use it for | Do not |
|---|---|---|
| Reference photos | Shape, proportions, colour, pattern, fins, mouth and teeth. This is the truth for the look | Copy photo pixels into textures, or trace watermarks |
| Video | How the animal moves: tail-beat rhythm, body wave, fin motion, how wide and how fast it bites. Also checks fin shapes from angles the photos miss | Treat it as the target look if it shows a different species or a stylised animation |
| External model | A starting base mesh, proportions, or a rig and motion reference, **after the licence check in section 2** | Ship its look unchanged when it differs from the photos, or keep anything that breaks section 6 |
| Previous version | The starting point when one is given. Keep what already passes and fix the known issues | Start over unless the sheet says so |

### 2. Licence gate for external models (do this first)
For every external model you consider:
1. Find its licence: the file, a readme, the download page text or a note from the team.
2. Allowed:
   - **CC0 / public domain**
   - **CC BY**: commercial use is allowed, but the author must be credited
   - the team's own work
3. **Not allowed:**
   - **NC** (non-commercial), **ND** (no derivatives) or "editorial only" licences
   - unknown licences
   - ripped game assets

   Do not open these beyond reading their licence. List them in your report as rejected.
4. Write every model you use into `SOURCES.md`: title, author, URL, licence, what you used it
   for (base mesh, proportions, motion reference) and what you changed.

### 3. Working with the source folder and external files
- **Read-only:** never modify, re-save or move anything in the source folder or any attached
  file. Work in a new file in the output folder.
- **Inventory:** if a source folder is given, list its files (name, type, size, date). For each
  candidate, note the species, triangle count, whether it has UVs, textures, rig and
  animations, and its licence. Pick only what helps this species, and say why.
- **Importing:**

  | Format | How |
  |---|---|
  | `.glb` / `.gltf` | File › Import › glTF 2.0. Animations arrive as actions on an armature. Textures arrive packed. Metallic-roughness and occlusion maps are not used by the game |
  | `.blend` | Use File › Append (Object or Collection) into your own file, not Open-and-edit |
  | `.fbx` / `.obj` | Import, then check the scale (cm vs m) and the axes |
- **Cleanup after import:**
  - apply transforms
  - delete cameras, lights and helper objects
  - merge split vertices only where it does not break UV seams
  - fix flipped normals
  - remove hidden or duplicate meshes
- **Base mesh from another species or a low-quality model:** treat it as clay. Reshape it to
  the photos, retopologise if the edge flow or density is poor, and make new UVs and
  textures if the old ones do not fit section 7.

### 4. Using the video
You may not be able to watch video directly. If not:
1. Extract frames with ffmpeg, e.g. `ffmpeg -i input.mp4 -vf fps=8 frames/%04d.png`, into a
   temp folder inside the output folder.
2. Study them.
3. Delete the frames when done.

From the video, write down:
- tail-beat frequency (beats per second) and how far the tail swings, as a fraction of body
  length
- where along the body the wave starts
- what the pectoral fins do while cruising and while braking
- how wide the mouth opens on a bite, and how long the open–close takes

Put these numbers in the delivery note. The game's coders use them to tune the shader swim.

### 5. Build steps
1. Block out proportions over side and top photo planes (scaled so length = 2.0 units).
2. Sculpt or shape the body, head, mouth and fins to match the photos.
3. Retopologise or clean up to the triangle budget, with even quads along the body.
4. Split the **lower jaw** and build a closed mouth interior (section 6).
5. UV unwrap, then paint or bake textures (section 7). Paint the pattern procedurally or by
   hand at full resolution. Do not project photos.
6. Optional: make the rig and actions (section 8) using the video.
7. Run the self-check (section 9), render the previews and write the notes.

### 6. Scene structure and naming (the game code depends on these)
| Item | Requirement |
|---|---|
| Orientation | Head points to Blender **−Y**, top is **+Z**, symmetric across X = 0 |
| Origin | All mesh objects at the world origin with **applied** rotation and scale (1,1,1) |
| Scale | 1 Blender unit = 1 m. Model length (snout or jaw tip to tail tip) about **2.0 units**. The game rescales it, but keep proportions exact |
| Meshes | `Body`, `Dorsal_Fin`, `Anal_Fin`, `Tail_Fin`, `Pectoral_L`, `Pectoral_R`, `Pelvic_L`, `Pelvic_R`, `Eye_L`, `Eye_R`. Skip a fin the species does not have and say so |
| Lower jaw | Its own object named **`Jaw`**: lower lip, outer skin, lower teeth and mouth floor. The game opens the mouth by rotating every object whose name contains `Jaw` (or `Lower_Lip`) about **0.6 rad (34°) downward around the jaw's back-top edge**. Put that back-top edge exactly on the real jaw joint |
| Mouth interior | Palate, upper teeth, cheek walls, gill arches and throat belong to `Body`. It must be closed, so no holes, back faces or loose flaps show at any opening up to 0.6 rad. When closed, no teeth may poke through the lips |
| Marker | Empty named **`Mouth`** at the centre of the mouth opening |
| Budget | Triangle total from the species sheet. Body ≈ half, jaw and mouth interior ≈ 15%, fins ≈ 25%, eyes ≈ 5% |
| Modifiers | Apply everything except `Armature`. No shape keys, no particles or hair |
| Extras | Delete every imported object that is not part of the final animal |

### 7. Materials and textures
- **Shader setup:** one **Principled BSDF** per material, using only:
  - an **Image Texture → Base Color** (sRGB)
  - optionally, an **Image Texture (Non-Color) → Normal Map → Normal** (OpenGL, +Y up)

  Roughness and Metallic are plain values. No procedural nodes, transparency, emission or
  SSS (the game ignores them). Convert imported glTF materials to this setup.
- **Materials:**
  - `<Prefix>_Skin`: body, head, jaw and mouth interior
  - `<Prefix>_Fins`: median fins
  - `<Prefix>_Pectoral`: paired fins, if they look different
  - `<Prefix>_Eye`
- **Texture files:** name them `<Material>_Albedo.png` and `<Material>_Normal.png`. PNG,
  8-bit, sRGB for albedo.
  - Body: 4096×2048 when the pattern is fine, otherwise 2048×2048
  - Fins: 2048×1024
  - Eye: 512–1024
- **UVs:** one non-overlapping 0–1 layout per material, with these rules:
  - seams in hidden places
  - even texel density
  - at least 8 px padding
  - no pattern element cut in half at a visible seam
- **No lighting in textures:** no baked lighting, shadows, underwater colour cast or glow.

### 8. Rig and animation (optional; the current game swims with a shader)
If a usable rig comes with an external model, or the video gives clear motion:
- **Armature:** bones `Root`, `Head`, `Jaw`, `Spine_01`, `Spine_02`, `Tail_01`, `Tail_02`,
  `Pectoral_L`, `Pectoral_R`
- **Actions:**
  - `Swim_Loop`: seamless, timed from the video
  - `Bite`: open to 0.6 rad and close, timed from the video
- **Retargeting:** retarget or re-key motion from other models onto this rig. Do not keep the
  foreign armature.
- **Rest pose:** the mesh must look correct in rest pose with the mouth closed, because the
  game reads the rest pose.

### 9. Self-check before delivering
- [ ] Licence of every external model checked; `SOURCES.md` written; nothing NC, ND or unknown used
- [ ] Source folder and attached files untouched
- [ ] Head toward −Y, up +Z, transforms applied, origin at world origin
- [ ] Object names exactly as listed; `Jaw` is separate with its back-top edge on the joint; `Mouth` empty exists
- [ ] Opening `Jaw` 0.6 rad shows a closed mouth interior with no holes or flaps
- [ ] Triangle total within the budget
- [ ] Look matches the reference photos: shape, colour, pattern density, fins, mouth
- [ ] Every item under "Known issues to fix" is fixed, or explained
- [ ] Each material uses only a Base Color texture (+ optional Normal Map); images packed
- [ ] No baked lighting, transparency or flipped normals (check Face Orientation)
- [ ] No leftover imported objects, cameras or lights from external files

### 10. Delivery (into the output folder)
1. `<asset id>.blend` with all images **packed**.
2. The PNG textures as separate files in `textures/`.
3. `previews/` (neutral grey background, white light, Standard view transform):
   - left side
   - right side
   - top
   - front
   - rear three-quarter
   - head close-up
   - head close-up with `Jaw` opened 0.6 rad
   - **side-by-side comparison with the main reference photo**
4. `SOURCES.md`: external models used and rejected, with licences.
5. `Asset_Notes.md`: covering
   - triangle count per object
   - texture list with sizes
   - jaw joint position
   - motion numbers from the video
   - what each known issue became
   - anything that breaks the rules, and why
6. Put temporary and cache files inside the output folder and delete them at the end. Do not
   write to drive C.

---

## ตัวอย่างที่ใช้จริง

- **ปลากะรังจุดฟ้า:** [BLENDER_BLUE_SPOTTED_GROUPER_PROMPT.md](BLENDER_BLUE_SPOTTED_GROUPER_PROMPT.md) เป็น prompt ฉบับเต็มที่เติมข้อมูลจากโฟลเดอร์ `E:\model_blender\Blue_Spotted_Grouper` แล้ว ใช้ไฟล์นั้นแทนบล็อกด้านล่าง
- **บล็อกด้านล่าง:** เป็น SPECIES SHEET รุ่นแรกของ Coral hind ที่ปรับต่อจากโมเดล Codex รอบแรก เก็บไว้ดูเป็นตัวอย่างวิธีเติมช่อง

```
Common name / scientific name : Coral hind / Cephalopholis miniata
Asset id (file names)         : cephalopholis_miniata
Material prefix               : Grouper
Output folder                 : E:\codex_blender\Coral_Hind_v2
Source folder to inspect      : E:\model_blender
Previous version to improve   : E:\codex_blender\Coral_Hind\cephalopholis_miniata.blend
Anatomy and proportions       : Robust oblong body, depth 36-38% of standard length, deepest at
                                the dorsal-fin origin. Large head (~1/3 SL), slightly pointed
                                snout, large oblique mouth, lower jaw juts a little past the
                                upper, thick fleshy lips, broad maxilla reaching below the rear
                                of the eye. Fairly large high-set eyes with red-orange iris.
Colour and pattern            : Saturated orange-red to scarlet (#D9442A; back #B8321F; lower
                                head and belly #E8662E), faint pale blotches and 4-5 diffuse
                                darker bars. DENSE small cyan-blue spots (#4FBFE8), each with a
                                thin dark-blue ring (#1C3F8C), 1.2-1.8% of total length,
                                smaller and denser on the head, irregular (Poisson-disk), gaps
                                of only about 1 spot diameter. Spots also on lips, chin, dorsal,
                                anal and caudal fins. Edges crisp at 1080p from 2-4 m.
Fins                          : Dorsal: IX spines + 14-16 soft rays, notched low spiny part,
                                taller rounded soft part, thin blue margin. Anal: III + 8-9,
                                rounded, spotted, blue margin. Caudal: rounded, spotted, blue
                                margin. Pectoral: large, rounded, THIN, orange-red with darker
                                rays, no spots. Pelvic: rounded tips, orange-red, faint blue
                                leading edge, no spots.
Mouth interior                : Salmon to orange-pink (#E8906E), paler palate and floor with
                                shallow ridges; dense bands of slender inward-curving white
                                needle teeth on both jaws, a few longer at the front, evenly
                                spaced; 3-4 curved dark-red gill arches with pale rakers; dark
                                throat.
Must avoid                    : Coral trout (Plectropomus) and the dark peacock grouper
                                (C. argus); cartoon proportions, big fangs, a smile, eyelids.
Known issues to fix           : 1. Spots too sparse (gaps 2-3 diameters); make them as dense
                                   as the photos.
                                2. Pectoral fins too thick and too yellow/tan; make them thin,
                                   orange-red, with fine darker rays.
                                3. Pelvic fins read as sharp spikes; give them rounded tips and
                                   a faint blue leading edge.
                                4. Open mouth shows a pink flap with a V notch at the mouth
                                   corners; replace it with a smooth closed cheek wall.
                                5. Upper front teeth clump together on one side; space them
                                   evenly.
Triangle budget               : 12,000-20,000
```

ไฟล์ที่แนบไปกับรอบนี้:
- **รูปปลาจริง:** ด้านข้าง หัว และตอนอ้าปาก
- **วิดีโอ:** `20261129-1749-31.4273547.mp4`
- **โมเดล CC0:** `cc0___neptune_grouper_c_igarashiensis` เป็นปลากะรังคนละชนิด ใช้เป็นโครงหรือเทียบสัดส่วนได้ แต่สีและลายต้องทำตามรูป *C. miniata*

---

## หมายเหตุสำหรับทีม (ไม่ต้องส่งให้ AI)

- **ลิขสิทธิ์:**
  - **CC0:** ใช้ได้เลยและไม่ต้องให้เครดิต แต่ควรจดที่มาไว้
  - **CC BY:** เช่นโมเดลฝูงปลาบน Sketchfab ในภาพที่ส่งมา ใช้เชิงพาณิชย์ได้ แต่ต้องใส่เครดิตผู้สร้างในเกม ให้คัดลอกข้อความจากปุ่ม "Copy credits" มาเก็บไว้
  - เวลานำงานเข้า repo ให้คัดลอก `SOURCES.md` จาก AI ไปไว้ใน `ArtSource/Creatures/<id>/` และรวมไว้ใน `docs/ASSET_CREDITS.md` ตามแผนกราฟิก
- **โมเดลฝูงปลาจาก Sketchfab:** เป็นปลาเขตร้อนทั่วไป ไม่ใช่ปลากะรัง เหมาะใช้เป็นแนวทางจังหวะว่ายเท่านั้น ใช้แทนตัวปลาไม่ได้ ไฟล์ `.glb` 52 MB ไม่ต้องเข้า repo
- **วิดีโอ:** ตอนนี้เกมว่ายด้วยคลื่นในเชดเดอร์ ความเร็วคงที่ประมาณ 1 รอบต่อวินาที (6 rad/s) และแกว่งปลายหางประมาณ 0.4 หน่วยจากความยาวตัว 2.43 หน่วย ตัวเลขจังหวะว่ายใน `Asset_Notes.md` ใช้ปรับค่านี้แยกตามชนิดได้ในอนาคต งานนี้ต้องแก้โค้ด
- **Rig และท่า `Swim_Loop` / `Bite`:** เกมยังไม่ได้ใช้ และ `export_creature.py` ส่งออกเฉพาะท่าพัก ถ้าจะใช้ rig ต้องตกลงกับทีมเรื่องเพิ่มโมดูล Animation ก่อน
- **การนำเข้าเกม:** ส่งออกด้วยคำสั่งด้านล่าง แล้วใส่ `<id>` ในช่องของชนิดนั้นใน `creatureArt[]` ใน `Dive.cs`

  ```
  blender -b <id>.blend --python tools/blender/export_creature.py -- <id>
  ```
