# Coral hind · Cephalopholis miniata

ไฟล์หลักคือ `cephalopholis_miniata.blend` บันทึกด้วย Blender 5.3.0 และฝังภาพไว้ครบ 8 ไฟล์ ใน repo จึงไม่เก็บ PNG แยกที่นี่ ส่วน PNG ที่เกมใช้อยู่ใน `Assets/Resources/Creatures/cephalopholis_miniata/` ภาพรวมด้านข้าง บน หน้า และตอนอ้าปากอยู่ใน `Coral_Hind_Views.jpg`

## ที่มา

| ขั้น | ผู้ทำ | งาน |
|---|---|---|
| โมเดลหลัก | Antigravity | ปั้นใหม่จากสแกน 3D `OKINAWA207-W08-1-2` (Neptune grouper, CC0 ตามที่ทีมแจ้ง) ให้เป็นทรง *C. miniata* ตามรูปอ้างอิงใน brief #116 ไม่ได้คัดลอกพิกเซลจากสแกนหรือรูปถ่าย |
| แก้มุมปาก | Antigravity | ปิดช่องที่มองทะลุด้านข้างตอนอ้าปาก ต่อท้ายกรามกับคอให้เรียบ ลบจุดสีเลอะ แก้ชื่อภาพ ฝังฟันบน และแก้ UV ครีบ (ชนะงานที่ Claude แก้แข่ง) |
| ปรับให้ตรงสเปกเกม | Claude | เพิ่ม empty `Jaw_Hinge` และลดเส้นในครีบหลัง ครีบก้น และหาง ด้วย planar dissolve 1–2° เพื่อให้อยู่ในงบปลาที่ผู้เล่นคุม (≤ 18k, GRAPHICS_PLAN ข้อ 2.2) แล้วคัดลอก normal เดิมกลับมา รูปทรงและ UV จึงไม่เปลี่ยน |

## ขนาดและการขยับ

- **ขนาดและทิศ:** ยาวจากปลายปากถึงปลายหาง 2.000 ม. หัวไปทาง −Y สันหลังชี้ +Z ทุกเมชมี origin ที่ (0, 0, 0)
- **กราม:** `Jaw` เป็นขากรรไกรล่างชิ้นเดียว หมุนรอบแกน X ด้วยมุมบวกเพื่ออ้าปาก บานพับอยู่ที่ (y −0.708, z −0.092) ตรงกับกฎของ `CreatureArt.cs` (ใช้ Y สูงสุดและ Z สูงสุดของ `Jaw`) และ empty `Jaw_Hinge` วางไว้ที่จุดเดียวกัน
- **ปาก:** empty `Mouth` อยู่ที่ (0, −0.94, −0.098) กลางช่องปาก
- **rig (รอบสอง):** `Armature` 17 กระดูก (`Root`, `Spine_01–03`, `Tail_01–03`, `Head`, `Jaw`, `Gill_L/R`, `Pectoral_L/R`, `Pelvic_L/R`, `Dorsal`, `Anal`)
  - น้ำหนักไม่เกิน 4 กระดูกต่อจุด และ `Jaw` ผูกกับกระดูก `Jaw` 100%
  - ท่า 6 ท่าที่ 30 fps: `Swim_Slow` (loop 0.75 Hz, หาง 0.18 BL), `Swim_Fast` (loop 1.5 Hz, ค่าตั้งเอง ยังไม่ได้วัด), `Turn_L`, `Turn_R`, `Bite` (อ้า 0.6 rad), `Idle_Hover` (loop)
  - ทำโดย Antigravity และผ่านการตรวจของ Claude
- **เกม Unity ไม่ใช้ rig:** `export_creature.py` ส่งออกเฉพาะเมชในท่าพักกับ `Mouth` ส่วนการว่ายมาจาก `LagoonTextured.shader` ซึ่งอ่านจังหวะจาก `motion_spec.json` (ดูข้อ "รอบสอง")
- **Unreal และ engine อื่น:** ใช้ `export/cephalopholis_miniata_skeletal.fbx` (กระดูก + ท่าทั้ง 6) สร้างด้วย `tools/blender/export_skeletal.py`

## จำนวนสามเหลี่ยม

| เมช | สามเหลี่ยม |
|---|---:|
| `Body` (หัว ลำตัว ช่องปาก ซี่เหงือก ฟันบน เนื้อแก้มที่มุมปาก) | 10,540 |
| `Jaw` (ขากรรไกรล่าง พื้นปาก ฟันล่าง) | 1,944 |
| `Dorsal_Fin` | 1,246 |
| `Anal_Fin` | 560 |
| `Tail_Fin` | 924 |
| `Pectoral_L` / `Pectoral_R` | 542 / 542 |
| `Pelvic_L` / `Pelvic_R` | 334 / 334 |
| `Eye_L` / `Eye_R` | 480 / 480 |
| **รวม** | **17,926** |

## เท็กซ์เจอร์

| PNG | พิกเซล | Color space |
|---|---:|---|
| `Grouper_Skin_Albedo.png` | 4096 × 2048 | sRGB |
| `Grouper_Skin_Normal.png` | 4096 × 2048 | Non-Color · tangent-space +Y |
| `Grouper_Fins_Albedo.png` / `_Normal.png` | 2048 × 1024 | sRGB / Non-Color |
| `Grouper_Pectoral_Albedo.png` / `_Normal.png` | 2048 × 1024 | sRGB / Non-Color |
| `Grouper_Eye_Albedo.png` / `_Normal.png` | 1024 × 1024 | sRGB / Non-Color |

- **วัสดุ:** 4 ชิ้น (`Grouper_Skin`, `Grouper_Fins`, `Grouper_Pectoral`, `Grouper_Eye`) เป็น Principled BSDF ที่มีแค่ Base Color กับ Normal Map
- **ชื่อไฟล์:** ตั้งตามแบบปลาการ์ตูน (`Ocellaris_*`) ไม่ใช่ `<ชื่อ>_BaseColor` ตามคู่มือ ทีมยังต้องตัดสินว่าจะใช้แบบไหน

## ผลตรวจ

**ตรวจด้วยเครื่องมือตามข้อกำหนดแอสเซทของทีมกราฟิก:**
- **เมช:** `Body` และ `Jaw` ไม่มีขอบเปิด หน้ากลับด้าน หรือชิ้นกลับในออกนอก ทั้งสองชิ้นสมมาตร
- **ตอนอ้าปาก:** มองด้านข้างที่ 0.15, 0.30, 0.45 และ 0.60 rad ไม่ทะลุเลย
- **ตอนหุบปาก:** ท้ายกรามกับคอต่างกันสูงสุด 1.2 มม.
- **UV:** ไม่หลุดกรอบ 0–1 ไม่มีสามเหลี่ยมพื้นที่เป็นศูนย์ และ UV ของ `Grouper_Skin` ไม่ซ้อนกัน
- **ข้อเล็กที่ยังเหลือ:**
  - ฟันล่าง 13 จาก 58 ซี่ลอยจากเหงือกไม่เกิน 1.6 มม.
  - UV ของ `Grouper_Fins` ซ้อนกัน 0.05%
  - `Dorsal_Fin` มีหน้าแทบไม่มีพื้นที่ 2 หน้า

**Unity 6000.3.29f1:**
- **โหลดผ่าน `CreatureArt.Load`:** 12,978 vertices, 17,926 สามเหลี่ยม, 4 submesh และ bounds z −1.43…1.00 ตามสัญญาเดิม
- **นำเข้า:** FBX ตั้ง Read/Write และ normal map ปิด sRGB โดย `CreatureImport.cs`
- **เทสต์ EditMode:** ผ่าน 24/24
- **ภาพในฉาก Nursery:** สร้างฉากด้วย `LagoonWorld.Create()` แล้วเรนเดอร์จากกล้องตามหลังสองระยะ ตอนอ้าปาก และคู่กับปลาการ์ตูน ภาพแนบไว้ใน PR

## รอบสอง (#29)

| ไฟล์ | สามเหลี่ยม | ใช้ทำอะไร |
|---|---:|---|
| `cephalopholis_miniata.fbx` | 17,926 | LOD0: ตัวผู้เล่นและปลา AI ระยะใกล้ |
| `cephalopholis_miniata_LOD1.fbx` | 8,948 | LOD1: ไม่มีฟันกับซี่กรองเหงือก |
| `cephalopholis_miniata_LOD2.fbx` | 4,472 | LOD2: ไม่มีซี่เหงือกด้วย |
| `motion_spec.json` | – | จังหวะว่ายของชนิดนี้ |

**วิธีสร้าง LOD:**
1. รัน `tools/blender/make_creature_lod.py` กับไฟล์ `.blend` หลัก
2. ส่งออกด้วย `export_creature.py -- cephalopholis_miniata LOD1` (หรือ `LOD2`)

**ผลตรวจของ LOD:** ตาไม่ลดสามเหลี่ยมเพื่อไม่ให้ UV พับ และปากยังอ้าได้โดยไม่มีช่องมองทะลุ

**ในเกม:**
- `CreatureArt` โหลด LOD ด้วยสเกลและวัสดุชุดเดียวกับ LOD0
- `CreatureLod` สลับเมชของปลา AI ตามขนาดบนจอ: ช่วง 1 (สเกล 1.02) เป็น LOD1 ที่ 6.3 ม. และ LOD2 ที่ 15.3 ม.
- ตัวผู้เล่นใช้ LOD0 เสมอ

**จังหวะว่ายจาก `motion_spec.json`:**
- ใช้ cruise 0.75 Hz และหาง 0.18 BL peak-to-peak
- ได้ `_SwimRate` 4.71 rad/s (ปลาการ์ตูนยังเป็นค่าเดิม 6) และ `_SwimScale` 0.55 ของคลื่นเดิม

**ยังไม่ได้ทดสอบ:**
- กด Play จริงใน Nursery
- นำ `export/cephalopholis_miniata_skeletal.fbx` เข้า Unreal เพราะเครื่องนี้ไม่มี Unreal Engine
