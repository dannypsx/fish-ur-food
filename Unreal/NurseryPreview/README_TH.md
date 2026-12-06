# FISH UR FOOD · NurseryPreview (Unreal Engine 5.8)

โปรเจกต์หลักของเกม **FISH UR FOOD** บน **Unreal Engine 5.8** เขียนด้วย **Pure C++ Runtime (`NurseryPreview` module)** ร่วมกับ Python Asset & Shader Pipeline (`Tools/`)

## โครงสร้างซอร์สโค้ดหลัก (`Source/NurseryPreview/`)
- `NurseryTypes.h` — โครงสร้างข้อมูลสายพันธุ์, 4 แผนที่, Mutations, Achievements, Contracts และตารางกติกา (`NurseryRules`)
- `NurserySave.h` — ระบบบันทึกข้อมูลถาวร `UNurserySaveGame` (`NurseryProfile.sav` + Backup)
- `NurseryPreviewMode.h/.cpp` — GameMode, การสร้างแนวปะการังทั้ง 4 ไบโอม, Mass Boids, บอสประจำโซน, ระบบความก้าวหน้า, ชุดตรวจ `-NurserySmoke` (17+ Suites) และ Flag จับภาพอัตโนมัติบน GPU
- `NurserySwimmer.h/.cpp` — ตัวละครปลาผู้เล่น 3 สายพันธุ์, สกิล, กล้อง Showcase 360° + Bokeh DOF และ Post-Process Grading
- `NurseryPredatorAI.cpp` — ระบบ AI นักล่าและบอส (Telegraph Windup, Ambush, Retreat, Scent)
- `NurseryHUD.h/.cpp` — ระบบ UI เต็มรูปแบบบน Canvas + Slate HarfBuzz (Frameless Title Sanctuary, Organic Contextual Gameplay HUD, Death Modal, Loadout, Evolution, Codex, Trophies, Settings, Photo Mode, Dive Report)
- `NurseryAudio.h/.cpp` — ระบบสังเคราะห์เสียง Procedural SFX, ดนตรี Adaptive 4 เลเยอร์ และ 3D Spatial Audio + Biome Reverb

## การบิลด์ นำเข้าแอสเซ็ต และรันทดสอบ

1. **ติดตั้งข้อกำหนด:** Unreal Engine 5.8 + MSVC x64 + Windows SDK และรัน `git lfs pull` ที่รากรีโป
2. **นำเข้าแอสเซ็ต/สร้าง Material ใหม่ทั้งหมด (ดึงซอร์สจาก `ArtSource/` และ `Tools/`):**
   ```powershell
   powershell -NoProfile -File Unreal/NurseryPreview/Tools/Build-Preview.ps1 -Play
   ```
   *(ใส่ `-OpenEditor` เพื่อเปิด Unreal Editor หรือ `-Package` เพื่อแพ็กเกจเต็ม)*
3. **คอมไพล์เร็ว + รัน `-NurserySmoke` + จับภาพ GPU ตรวจ EN/TH:**
   ```powershell
   powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" -Captures Hub,HudCalm,HudCombat -Languages English,Thai
   ```
   *(เพิ่ม `-FullCook` ทุกครั้งที่แก้ Material, Texture หรือ `.uasset`)*

## ข้อมูลเทคนิคเรนเดอร์ (UE 5.8)
- **RHI & Features (`Config/DefaultEngine.ini`):** DirectX 12 SM6, **Lumen GI**, **Lumen Reflections**, **Virtual Shadow Maps**, **TSR**, **Mesh Distance Fields**, **Nanite**
- **แหล่งโมเดลต้นทาง:**
  - ต้นฉบับ Blender & Skeletal Export: `ArtSource/Creatures/`
  - ต้นฉบับ FBX/PNG (Clownfish, Coral Hind, ReefKit): `ArtSource/ImportedSources/`
  - สคริปต์สร้างโมเดล Nanite & PBR อัตโนมัติ: `Tools/generate_reef_kit.py`, `Tools/generate_creatures.py`, `Tools/generate_pbr_textures.py` → นำเข้าผ่าน `Tools/import_nursery.py`
- **ผลบิลด์แพ็กเกจ (ไม่อยู่ใน Git):** `Build/UnrealNursery/Windows/NurseryPreview/Binaries/Win64/NurseryPreview.exe`
