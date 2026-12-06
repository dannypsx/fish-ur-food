# ข้อตกลงการทำงาน FISH UR FOOD (Unreal Engine 5.8)

ใช้ GitHub เป็นแหล่งหลักสำหรับงาน (`Issues`), ลำดับเวอร์ชัน (`Milestones v0.1 → v1.0`) และประวัติโค้ด

## กติกา Phase & Branch
- ทำงานตามลำดับ [แผนพัฒนาเวอร์ชัน (`v0.1 → v1.0`)](docs/DEVELOPMENT_ROADMAP_TH.md) — **ต้องปิดทุก Issue และผ่าน QA Gate ของ Phase ปัจจุบันให้ครบ 100% ก่อนเริ่ม Phase ถัดไป**

| Branch | ใช้เมื่อ |
|---|---|
| `main` | โค้ดและแอสเซ็ตที่ผ่าน Build + Smoke + ตรวจภาพ GPU แล้ว ใช้เป็นฐานสร้างบิลด์ทดสอบ |
| `feature/<issue>-<slug>` | เพิ่มระบบหรือฟีเจอร์ใหม่ เช่น `feature/155-biteable-massboids` |
| `fix/<issue>-<slug>` | แก้บั๊ก เช่น `fix/156-fish-swim-blend` |
| `art/<issue>-<slug>` | สร้างโมเดล 3D, Texture, Shader หรือ UI |
| `docs/<slug>` | อัปเดตเอกสาร คู่มือ หรือสเปก |

1. **อ้างอิง Issue เสมอ:** ทุก Commit / PR ระบุเลข Issue (`Closes #...` หรือ `Refs #...`)
2. **ลบ Branch ที่รวมแล้วทันที:** หลังรวมเข้า `main` ให้ลบ Branch เก่าเพื่อไม่ให้ค้างในรีโป
3. **Strict Git Hygiene (ห้าม Commit ของชั่วคราว):**
   - **ห้าม** stage หรือ commit `Build/`, `Saved/`, `Intermediate/`, `Unreal/NurseryPreview 5.8/` (โฟลเดอร์สำรองเก่า) หรือภาพ PNG/Log ชั่วคราว
   - Commit เฉพาะซอร์สโค้ด (`Unreal/NurseryPreview/Source/`, `Tools/`, `Config/`), แอสเซ็ตที่ตั้งใจเก็บ (`Content/`, `ArtSource/`), เอกสาร และ `.agents/`

---

## กฎวิศวกรรม Unreal Engine 5.8 C++ & UI
1. **UE 5.8 Clean Compile:** ห้ามตั้งชื่อตัวแปรท้องถิ่นซ้อนทับสมาชิกของ `AActor` / `AHUD` (เช่น `Layers`, `Canvas`, `PlayerOwner`) เพราะ MSVC ถือว่า `C4458` เป็น Error และให้วาง `#include "*.generated.h"` ไว้บรรทัดสุดท้ายของทุก UObject Header เสมอ
2. **HarfBuzz ภาษาไทย (ห้ามทำพังเด็ดขาด):** การวาดข้อความบน Canvas ต้องผ่านตัวช่วยของ `ANurseryHUD` (`DrawAiryText`, `DrawSoftVecText`, `DrawFlatVecText`, `DrawVecText`) ที่ใช้ `FSlateFontCache::ShapeUnidirectionalText(..., FullShaping)` + `FCanvasShapedTextItem` เท่านั้น และห้ามใส่ `LetterSpacing != 0` กับตัวอักษรไทย (`0x0E00–0x0E7F`)
3. **Art Direction Lock ([DESIGN.md](DESIGN.md)):** ยึดภาษาศิลป์ **Fantasy Soft Ocean Sanctuary (*ABZÛ × Ori × Endless Ocean*)** — ห้ามนำกรอบเหลี่ยมตัดมุม Sci-Fi (`DrawChamferPanel`), เส้นกริดนีออน หรือกรอบรก 4 มุมกลับมาใช้
4. **Asset Pipeline (Python + Blender):**
   - เก็บไฟล์ต้นฉบับ `.blend` และไฟล์ FBX/PNG ต้นทางใน `ArtSource/` (`ArtSource/Creatures/`, `ArtSource/ImportedSources/`)
   - โมเดล Procedural Nanite และ Material ในเกมสร้าง/นำเข้าผ่าน `Unreal/NurseryPreview/Tools/generate_reef_kit.py`, `generate_pbr_textures.py` และ `import_nursery.py`
   - ใช้เฉพาะแอสเซ็ตที่ทำเองหรือมีสิทธิ์ถูกต้อง พร้อมบันทึกแหล่งที่มาสำหรับทะเบียนสิทธิ (`#19`, `#21`)

---

## เกณฑ์พร้อมรวม (Mandatory Verification Gate)

ทุกงานที่แก้โค้ด C++, Shader, UI หรือแอสเซ็ต ต้องผ่านคำสั่งตรวจอัตโนมัติก่อน Commit:

```powershell
# คอมไพล์เร็ว (-skipcook) + รัน Smoke Test + จับภาพจริงบน GPU ทั้ง EN/TH
powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" -Captures Hub -Languages English,Thai
```

*(ใส่ `-FullCook` เพิ่มเมื่อมีการแก้ไข Material, Texture, Map หรือ `.uasset`)*

| ประเภทงาน | หลักฐานขั้นต่ำที่ต้องมี |
|---|---|
| **C++ / ระบบเกม / AI** | `BUILD_EXIT=0` + `-NurserySmoke` ผ่านครบทุก Suite (`SMOKE_EXIT=0`) |
| **UI / HUD / แสง / Shader** | ผ่าน Build + Smoke + จับภาพจริงบน GPU (`1280×720`) ทั้ง **EN และ ไทย** และตรวจด้วยตาเปล่าแล้วว่าไม่มีบั๊กภาพหรือสระไทยซ้อน |
| **โมเดล 3D / แมพ** | รัน `import_nursery.py` ได้ `NURSERY_ASSETS_READY` + `-FullCook` ผ่าน + ตรวจภาพจริงในเกม |
| **เอกสาร** | ลิงก์และชื่อไฟล์ตรงกับโครงสร้าง UE 5.8 ปัจจุบันทั้งหมด |
