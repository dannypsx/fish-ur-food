# FISH UR FOOD

เกมแอ็กชันเอาตัวรอดและระบบนิเวศใต้น้ำ 3 มิติแบบผู้เล่นคนเดียวบน Windows PC สร้างด้วย **Unreal Engine 5.8 (Pure C++ Runtime module `NurseryPreview` · DX12 SM6 · Lumen · Virtual Shadow Maps · Nanite · HarfBuzz EN/TH)**

> **สถานะปัจจุบัน:** จบ **`v0.1 · Phase 0`** (Organic Contextual HUD + Frameless *Subnautica 2 × ABZÛ* Title Sanctuary + ล้างโค้ด Unity เดิมครบ 100%) — กำลังเดินหน้าตาม [แผนพัฒนาเวอร์ชัน `v0.1 → v1.0`](docs/DEVELOPMENT_ROADMAP_TH.md) และ [GitHub Milestones](https://github.com/dannypsx/fish-ur-food/milestones)

## เอกสารหลักของโปรเจกต์
- [แผนพัฒนาเวอร์ชันและ Milestones (`v0.1 → v1.0`)](docs/DEVELOPMENT_ROADMAP_TH.md) — ลำดับ Phase, เลข Issue และ QA Gate ของทุกเวอร์ชัน
- [คู่มือการเล่นและฟีเจอร์ UE 5.8](docs/UE5_PLAYTEST_GUIDE_TH.md) — ระบบทั้งหมด โหมด แมพ บอส และปุ่มควบคุม
- [Design System (`DESIGN.md`)](DESIGN.md) — มาตรฐานศิลป์ *Fantasy Soft Ocean Sanctuary (ABZÛ × Ori × Endless Ocean)* และ Typography ไทย/อังกฤษ
- [ข้อตกลงการทำงานของทีม (`CONTRIBUTING.md`)](CONTRIBUTING.md) — กติกา Branch, PR, UE 5.8 Build & Real-GPU QA
- [คู่มือโปรเจกต์ Unreal (`Unreal/NurseryPreview/README_TH.md`)](Unreal/NurseryPreview/README_TH.md) — โครงสร้าง C++, Python Import Pipeline และ Smoke Tests
- [สเปกโลกอันดามัน (`ANDAMAN_GAME_DESIGN_TH.md`)](ANDAMAN_GAME_DESIGN_TH.md) — ข้อมูลอ้างอิงภูมิประเทศและชีววิทยาสายพันธุ์ทะเลอันดามัน

---

## ฟีเจอร์ปัจจุบันในบิลด์ (`v0.1`)
- **3 สายพันธุ์ที่เล่นได้พร้อมท่าเฉพาะตัว:**
  - **Coral Hind Grouper (ปลากะรังจุดฟ้า)** — *Ambush Lunge* (Skeletal Rig + 6 Clips)
  - **Ocellaris Clownfish (ปลาการ์ตูนส้มขาว)** — *Reef Dart* + มุดช่องแคบดอกไม้ทะเล
  - **Giant Moray Eel (ปลาไหลมอเรย์ยักษ์)** — *Coil Strike* + โบนัสซุ่มซอกหิน
- **4 แผนที่ทะเลอันดามัน + บอสค่าหัวประจำโซน (Named Apex Bounties):**
  - **Andaman Lagoon** (*Old Scar*), **Abyssal Drop-Off** (*Phantom*), **Sunken Shipwreck** (*Ironjaw*), **Mangrove Nursery** (*Mangrove King*)
- **4 โหมดการเล่น & 3 ระดับความยาก:** `Free Swim`, `Nursery Campaign`, `Timed 10:00`, `Survival` · ความยาก `Chill / Normal / Apex` · ช่วงเวลา `Dynamic Cycle / Sunlit Day / Golden Dusk / Biolum Night`
- **UI & Typography ระดับ AAA (EN / ไทย 100%):**
  - **Frameless *Subnautica 2 × ABZÛ* Title Sanctuary** พร้อมหมุนชมปลา 360° และ Bokeh DOF
  - **Bioluminescent Organic Contextual Gameplay HUD** (เปิดพื้นที่มหาสมุทร 80%+, จางอัตโนมัติตอนว่ายสงบ, แสดงคมชัดทันทีเมื่อต่อสู้/อันตราย, Zero-Crosshair + Diegetic Bite Teeth)
  - **Fantasy Ocean Death Screen**, **Evolution Lab & 3 Mutation Sets**, **Reef Codex**, **30 Achievements + Trophy Room**, **Photo Mode (`P`)**, **Accessibility** (Colorblind 3 โหมด, UI Text Scale, Reduced Motion, Audio Subtitles, Gamepad Haptics)
  - แสดงผลภาษาไทยผ่าน **Slate HarfBuzz `FullShaping`** ไม่มีสระหรือวรรณยุกต์ซ้อน
- **ระบบเสียง Procedural Spatial Audio:** ดนตรี Adaptive 4 เลเยอร์, เสียงนักล่าแยกทิศซ้าย-ขวา และ Reverb เฉพาะ 4 ไบโอม

---

## เริ่มต้นบิลด์และเล่น (Unreal Engine 5.8 · Windows)

### สิ่งที่ต้องติดตั้ง
1. **Unreal Engine 5.8** (Epic Games Launcher · ตำแหน่งเริ่มต้น `C:\Program Files\Epic Games\UE_5.8`)
2. **Visual Studio / MSVC x64 + Windows SDK** ที่รองรับ UE 5.8
3. **Git LFS** (`git lfs install` แล้วรัน `git lfs pull` เพื่อให้ไฟล์โมเดล/เท็กซ์เจอร์โหลดครบ)

### คำสั่งบิลด์ ทดสอบ และเปิดเล่น
- **เปิดเล่นเร็ว (Compile + Import Assets + Launch):**
  ```powershell
  powershell -NoProfile -File Unreal/NurseryPreview/Tools/Build-Preview.ps1 -Play
  ```
- **คอมไพล์ C++ + แพ็กเกจ + รัน 17-Suite GPU Smoke Test + จับภาพตรวจ EN/TH (แนะนำสำหรับงาน Dev/QA):**
  ```powershell
  powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" -Captures Hub -Languages English,Thai
  ```
- **แพ็กเกจเต็มรูปแบบรวม Cook (ใช้เมื่อแก้ Material / Texture / `.uasset`):**
  ```powershell
  powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" -FullCook
  ```
- **ไฟล์เกมที่แพ็กเกจแล้ว:** `Build/UnrealNursery/Windows/NurseryPreview/Binaries/Win64/NurseryPreview.exe` *(ไม่ commit ลง Git)*

---

## ปุ่มควบคุมเริ่มต้น (ปรับแต่งได้ทั้ง 15 ปุ่มใน Settings · รองรับจอยเกมเต็มรูปแบบ)

| ปุ่ม | คำสั่ง |
|---|---|
| `W` / `S` | ว่ายไปข้างหน้า / ถอยหลัง |
| `A` / `D` + เมาส์ | เลี้ยวซ้าย-ขวา และหันทิศทางว่าย 3 มิติ |
| `Space` / `C` | ว่ายขึ้น / ดำลง |
| `Left Shift` | พุ่งเร่งความเร็ว (Sprint) |
| `คลิกซ้าย` | กัด / ฉีกซาก (กดค้างเพื่อคาบเหยื่อ) |
| `คลิกขวา` | กลืนอาหาร / กินแพลงก์ตอน |
| `E` | ใช้สกิลประจำสายพันธุ์ |
| `F` | โต้ตอบรัง / โพรง |
| `P` | โหมดถ่ายภาพ (Photo Mode) |
| `H` / `F3` / `Esc` | คู่มือปุ่ม / แสดง FPS / เมนูพักเกม |

---

## โครงสร้างโฟลเดอร์หลัก

```text
Abyssborne/
├─ Unreal/NurseryPreview/           # โปรเจกต์หลัก Unreal Engine 5.8 (.uproject)
│  ├─ Source/NurseryPreview/        # ซอร์สโค้ด C++ ทั้งหมด (GameMode, Swimmer, AI, HUD, Audio, Save)
│  ├─ Tools/                        # สคริปต์ Python สร้างโมเดล Nanite, PBR Textures และนำเข้า UE 5.8
│  └─ Content/                      # แอสเซ็ตที่นำเข้าแล้วใน Unreal
├─ ArtSource/                       # ต้นฉบับ Blender (.blend), Skeletal Export และไฟล์ FBX/PNG ต้นทาง (ImportedSources/)
├─ docs/                            # แผนพัฒนา คู่มือเล่น สเปกสายพันธุ์ และพรอมป์ปั้นโมเดล
├─ tools/blender/                   # สคริปต์ช่วย Export โมเดลจาก Blender
├─ .agents/                         # สกิลและสคริปต์อัตโนมัติสำหรับ Build / Smoke / GPU QA
├─ DESIGN.md                        # มาตรฐาน UI/UX และ Art Direction
└─ AGENTS.md                        # กฎวิศวกรรมและคุณภาพสำหรับผู้พัฒนาและ AI Agent
```
