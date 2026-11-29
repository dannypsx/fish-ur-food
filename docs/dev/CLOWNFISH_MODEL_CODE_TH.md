# รายงานโค้ด: นำโมเดลปลาการ์ตูนที่ทำมือเข้าเกม

**Branch:** `feature/clownfish-model` · **Unity:** 6000.3.29f1 · **สถานะ:** คอมไพล์และเรนเดอร์ผ่านในสำเนาโปรเจกต์ ยังไม่ได้กด Play เล่นจริง

## สรุปสั้น

ปลาการ์ตูน (`kind 1`) เปลี่ยนจากปลาที่ `ReefMesh.Fish()` สร้างด้วยโค้ด มาใช้โมเดล FBX ที่ทำใน Blender ตาม `docs/prompts/BLENDER_CLOWNFISH_PROMPT.md` พร้อม texture สีและผิวนูน ทั้งตัวผู้เล่น ปลาการ์ตูน AI และลูกปลา ปลาชนิดอื่นยังเป็นแบบเดิม ถ้าหาไฟล์โมเดลไม่เจอหรือโหลดไม่ได้ เกมจะกลับไปใช้ปลาแบบเดิมเอง ระบบเกมไม่ต้องเปลี่ยน

## ไฟล์ที่เปลี่ยน

| ไฟล์ | สถานะ | หน้าที่ |
|---|---|---|
| `Assets/Scripts/Dive.cs` | แก้ | เพิ่ม `modelMaterials`, ตาราง `creatureArt`, `DressHero()` และส่งวัสดุให้ `ModelPool.Rent()` ตอนสร้างปลาและลูกปลา |
| `Assets/Scripts/ModelPool.cs` | แก้ | `Rent()` รับ `materials` เพิ่ม (ไม่ใส่ก็ได้) ถ้าไม่ส่งจะใช้วัสดุเดิมของ pool เพื่อให้ของที่นำกลับมาใช้ซ้ำได้วัสดุถูกชุด |
| `Assets/Scripts/CreatureArt.cs` | ใหม่ | โหลด FBX จาก Resources แล้วรวมเป็น Mesh เดียวตามสัญญาปลาเดิม |
| `Assets/Resources/LagoonTextured.shader` | ใหม่ | `Lagoon.shader` ที่รองรับ texture + normal map ใช้ท่าว่าย แสง และหมอกน้ำชุดเดิม |
| `Assets/Editor/CreatureImport.cs` | ใหม่ | ตั้งค่า import ให้โฟลเดอร์ `Resources/Creatures` อัตโนมัติ |
| `Assets/Resources/Creatures/amphiprion_ocellaris/` | ใหม่ | FBX 1 ไฟล์ + PNG 7 ไฟล์ (รวมประมาณ 12 MB) |
| `tools/blender/export_creature.py` | ใหม่ | ส่งออก `.blend` เป็น FBX + PNG ไปที่โฟลเดอร์ด้านบน |
| `ArtSource/Creatures/amphiprion_ocellaris/` | ใหม่ | `.blend` ต้นฉบับ (ฝังภาพทั้ง 7 ไฟล์ไว้แล้ว ไม่เก็บ PNG แยก), `Asset_Notes.md` และภาพรวม `Ocellaris_Views.jpg` |
| `docs/prompts/BLENDER_CLOWNFISH_PROMPT.md` | ใหม่ | prompt ให้ AI ทำโมเดลใน Blender ตามสัญญานี้ |

## การทำงาน

1. `Dive.Start()` เรียก `CreatureArt.Load("amphiprion_ocellaris", LagoonTextured)` สำหรับชนิดที่มีชื่ออยู่ใน `creatureArt[]`
2. `CreatureArt` อ่านทุก Renderer ใน FBX แล้วรวมเป็น **Mesh เดียวหลาย submesh** ตามสัญญาปลาเดิม
   - หัวชี้ +Z จมูกอยู่ที่ z = +1 และยาวรวม 2.43 หน่วยที่ scale 1 สเกลจาก Blender จึงไม่กระทบ `Mouth()`, ระยะกัด หรือ capsule ชน
   - UV0 = พิกัด texture
   - UV1.x = แรงโยกตัว ใช้สูตรเดียวกับ `ReefMesh`
   - UV1.y = น้ำหนักกราม เป็น 1 สำหรับวัตถุที่ชื่อมี `Lower_Lip` หรือ `Jaw`
   - วัสดุแต่ละชิ้นกลายเป็น `LagoonTextured` โดยคัดลอก `_MainTex`, `_BumpMap`, `_Color` จากวัสดุที่ Unity สร้างตอน import FBX
   - บานพับกราม (`_JawHinge`) คำนวณจากขอบหลังบนของชิ้นปาก ซึ่งตรงกับจุดหมุนที่ตั้งไว้ใน Blender (origin ของทุกเมช) และมุมอ้าสุดคือ 0.6 rad
3. วัสดุถูกใส่ตาม `prototypeMesh` ของชนิดปลา
   - ปลา AI และลูกปลา: ส่ง `modelMaterials[prototypeMesh]` ให้ `ModelPool.Rent()`
   - ตัวผู้เล่น: `PlayerController.Reset()` และ `Preview()` เป็นตัวเปลี่ยน mesh แล้ว `DressHero()` ตั้งวัสดุให้ตรงกันหลังเรียกสองฟังก์ชันนี้
4. `SetJaw()` ไม่ต้องแก้ เพราะ `SetPropertyBlock` ใส่ `_JawOpen` ให้ทุก submesh

**ถ้าจะเพิ่มชนิดใหม่:** วางโมเดลที่ `Resources/Creatures/<id>/<id>.fbx` แล้วใส่ `<id>` ในช่องของชนิดนั้นใน `creatureArt[]`

## ผลทดสอบ

ทดสอบในสำเนาโปรเจกต์ที่ `E:\Games\Fish-ur-food\unity_check` ด้วย Unity batch mode เพราะ Editor เปิดโปรเจกต์จริงค้างไว้

| รายการ | ผล |
|---|---|
| คอมไพล์ C# ทั้งโปรเจกต์ | ผ่าน ไม่มี error |
| คอมไพล์เชดเดอร์ (d3d11) | ผ่าน หลังแก้ `UnpackScaleNormal` เป็น `UnpackNormal` |
| `CreatureArt.Load` | 8,239 vertices, 14,588 triangles, 4 submesh (`Skin`, `Fins`, `Pectoral`, `Eye`), bounds z = −1.43…1.00 ตามสัญญา |
| Texture และ normal map ทุกวัสดุ | โหลดได้ครบ (ตาไม่มี normal map ซึ่งตั้งใจไว้) |
| เรนเดอร์ใต้น้ำ | หัวชี้ +Z ถูกต้อง แถบ ขอบดำ และครีบขึ้นครบ ภาพอยู่ที่ `E:\Games\Fish-ur-food\clownfish_preview\codex_unity_check\` |
| อ้าปาก (`_JawOpen` = 1) | ขากรรไกรล่างหมุนลงรอบบานพับ (y −0.07, z 0.81) เห็นโพรงปากชัด |
| **ยังไม่ได้ทดสอบ** | กด Play ใน `Nursery`, การชนกับหิน, การกัดและการอ้าปากระหว่างเล่น, ลูกปลา, บิลด์ Windows และ FPS |

## สิ่งที่คนเขียนโค้ดต้องทำต่อ

1. **ตรวจ `.meta` หลังเปิด Unity:** `.meta` ทุกไฟล์มาจากการ import ของ Unity 6000.3.29f1 ในสำเนาทดสอบ และมีค่าจาก `CreatureImport` แล้ว (FBX เป็น Read/Write, normal map ปิด sRGB) หลังเปิดโปรเจกต์ ถ้า `git status` แสดงว่า `.meta` เปลี่ยน ให้คอมมิตตามไป
2. **ถ้าค่า import ไม่ตรง:** คลิกขวา `Assets/Resources/Creatures` แล้วเลือก Reimport ให้ `CreatureImport` ตั้งค่า Read/Write และ Normal map ใหม่
3. **ทดสอบใน `Nursery`:** เล่นเป็นปลาการ์ตูนจนถึงตอนให้อาหารลูกปลา แล้วเล่นเป็นปลากะรังเพื่อดูปลาการ์ตูน AI ตรวจการกัด การชน และ Console
4. **ไฟล์ไบนารีอยู่ใน Git LFS:** FBX, PNG และ `.blend` รวมประมาณ 21 MB เก็บผ่าน LFS ตาม `.gitattributes` ของ `main` ต้องติดตั้ง Git LFS ก่อน pull ถ้าต้องการ PNG แยกเพื่อแก้ภาพ ให้เปิด `.blend` แล้วใช้ File › External Data › Unpack Resources หรือใช้ PNG ใน `Assets/Resources/Creatures/amphiprion_ocellaris/`

## ข้อจำกัดและงานถัดไป

- **ยังไม่ใช้โครงกระดูกและท่า `Swim_Loop`:** ใน `.blend` มี rig 9 กระดูกและท่าว่าย 32 เฟรมแล้ว แต่ `export_creature.py` ส่งออกเฉพาะท่าพัก การว่ายในเกมยังใช้คลื่นในเชดเดอร์ ครีบจึงไม่ขยับเอง ถ้าจะใช้ rig ต้องเพิ่ม `com.unity.modules.animation` ใน `Packages/manifest.json`, ใช้ `SkinnedMeshRenderer` และเปลี่ยน `ModelPool` กับ `PlayerController` (เป็นไฟล์ร่วม ต้องคุยกับทีมก่อน)
- **ตัวลึกกว่าปลาเดิม:** เมื่อปรับความยาวเป็น 2.43 แล้ว ความสูงรวมครีบประมาณ 1.24 หน่วย (y −0.62…0.62) ปลาจาก `ReefMesh` เตี้ยกว่า ตอนเล่นจริงครีบอาจทะลุหินเล็กน้อย เพราะ capsule ชนยังเป็นขนาดเดิม ให้ดูตอนทดสอบใน `Nursery`
- **ตำแหน่งไฟล์ต่างจากแผนกราฟิก:** แผนเสนอ `Assets/Art` และ `ArtCatalog` แต่รอบนี้ใช้ `Resources/Creatures` แบบเดียวกับ `ReefKit` เพื่อให้ใช้กลไกโหลดเดิม ถ้าจะย้าย ให้ทำเป็น PR แยก
- **ไฟล์ `ProjectSettings` ที่ไม่เกี่ยวกับงานนี้:** `ProjectVersion.txt` (6000.3.0f1 → 6000.3.29f1) และไฟล์ `PackageManager*.asset` สองไฟล์ ไม่ควรรวมเข้า PR นี้
