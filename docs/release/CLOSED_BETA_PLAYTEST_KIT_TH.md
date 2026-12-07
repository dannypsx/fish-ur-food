# FISH UR FOOD — ชุดคู่มือทดสอบ Closed Beta, คัดแยกบั๊ก, ปรับบาลานซ์ และส่งมอบทีม (`v1.0`)

> **ครอบคลุม GitHub Issues:** `#95` (Closed Beta 15–20 คน), `#96` (Balance Telemetry & Tuning), `#99` (P0–P3 Bug Triage), `#103` (Team Delivery & Post-Test Patch)
> **บิลด์เป้าหมาย:** `FISH_UR_FOOD_v1.0-rc1_Win64.zip` (Unreal Engine 5.8 · Windows 10/11 64-bit · DirectX 12)

---

## 1. ภาพรวมและโครงสร้างรอบ Closed Beta (`#95`)

- **กลุ่มเป้าหมายผู้ทดสอบ:** **15–20 คน** (แนะนำให้คละโปรไฟล์เพื่อครอบคลุมการเล่นจริงทุกแนว):
  - กลุ่ม A (5–6 คน): ผู้เล่นสายชิล / สำรวจ / ถ่ายภาพ (เน้น Free Swim, 4 แผนที่, Photo Mode, UI/ภาษาไทย)
  - กลุ่ม B (5–6 คน): ผู้เล่นสายแอ็กชัน / ล่าบอส / Speedrun (เน้น Stage 1→4, บอส 4 ตัว, Leviathan Overgrowth, Prestige)
  - กลุ่ม C (3–4 คน): ผู้ใช้จอยเกม (Xbox / XInput Gamepad) และทดสอบ Accessibility (Colorblind / Text Scale / Subtitles)
  - กลุ่ม D (2–4 คน): เครื่องสเปกเริ่มต้น–กลาง (ทดสอบความลื่น 60 FPS ที่ `1280×720` และ `1920×1080`)
- **ระยะเวลาทดสอบ:** 5–7 วัน · ผู้ทดสอบแต่ละคนเล่นอย่างน้อย **45–60 นาที** (อย่างน้อย 3 รอบดำน้ำ)
- **แพ็กไฟล์ที่ส่งให้ผู้ทดสอบ:**
  1. `FISH_UR_FOOD_v1.0-rc1_Win64.zip` และไฟล์ตรวจสอบ `FISH_UR_FOOD_v1.0-rc1_Win64.zip.sha256`
  2. คู่มือผู้เล่น `README_PLAYER_GUIDE.md` (แนบอยู่ภายในไฟล์ ZIP แล้ว)
  3. ลิงก์ GitHub Issue Template (`Bug Report / รายงานบั๊ก`) และแบบฟอร์มบันทึกผลสมดุลเกม (ส่วนที่ 5)

---

## 2. ขั้นตอนต้อนรับและเริ่มทดสอบ (Tester Onboarding — 5 นาที)

ส่งข้อความและขั้นตอนด้านล่างนี้ให้ผู้ทดสอบทั้ง 15–20 คน:

1. **ดาวน์โหลดและแตกไฟล์สะอาด:**
   - แตกไฟล์ `FISH_UR_FOOD_v1.0-rc1_Win64.zip` ทั้งหมดลงโฟลเดอร์ใหม่ เช่น `C:\Games\FISH_UR_FOOD_Beta\`
   - ⚠️ **ห้าม** กดรันเกมจากในหน้าต่างพรีวิวไฟล์ ZIP โดยตรง
   - *(ทางเลือกสำหรับตรวจไฟล์ครบ)* เปิด PowerShell แล้วรัน:
     ```powershell
     Get-FileHash .\FISH_UR_FOOD_v1.0-rc1_Win64.zip -Algorithm SHA256
     ```
     เทียบค่ากับไฟล์ `.sha256` ที่ได้รับ
2. **เปิดเกมและเช็กเวอร์ชัน:**
   - ดับเบิลคลิก **`Launch_FISH_UR_FOOD.bat`**
   - ตรวจสอบไฟล์ `VERSION.txt` ในโฟลเดอร์เกมเพื่อเก็บเลขเวอร์ชันและรหัส Commit ไว้แจ้งตอนส่งบั๊ก
3. **ลองสลับภาษา EN / ไทย:**
   - ทดสอบเปลี่ยนภาษาที่หน้า Title Sanctuary และตรวจสอบว่าตัวอักษรไทยอ่านง่าย ไม่มีสระ/วรรณยุกต์ซ้อน
4. **รู้จักวิธีส่งรายงานบั๊กใน 10 วินาที:**
   - หากพบบั๊กขณะเล่น ให้กด **`Esc` (Pause)** หรือเข้า **Settings → แท็บ 2** → กดปุ่ม **"ส่งออก Log รายงานบั๊ก" (`Export Bug Report & Log`)**
   - จากนั้นดับเบิลคลิก **`Collect_Bug_Report.bat`** ในโฟลเดอร์เกมเพื่อเปิดโฟลเดอร์ `Saved\BugReports\` แล้วแนบไฟล์ `FISHURFOOD_Report_*.txt` คู่กับ `VERSION.txt` ส่งใน GitHub Issues

---

## 3. ภารกิจทดสอบมาตรฐาน 6 สถานการณ์ (Test Scenarios `T1`–`T6`)

| รหัส | สถานการณ์ทดสอบ | สิ่งที่ให้ผู้ทดสอบทำ | สิ่งที่ต้องสังเกต / เกณฑ์ผ่าน |
|---|---|---|---|
| **`T1`** | **Free Swim & Core Combat** *(10–15 นาที)* | ลงโหมด `Free Swim` ด้วยสายพันธุ์แรก, เล่นบทสอน First-Dive (หรือลองกด `Tab` ข้าม), กัดฝูงปลา `MassBoids`, กัด/ฉีก/กลืนเหยื่อ, เก็บคอมโบเข้า **Feeding Frenzy** | ว่ายและหัน 3 มิติลื่นไหล, กัดฝูงปลาติดง่าย, HUD จางหลบสายตาตอนว่ายสงบและสว่างชัดตอนต่อสู้, ไม่เวียนหัว |
| **`T2`** | **Growth Stage 1 → 4 → Leviathan Overgrowth & Prestige** *(15–20 นาที)* | กินอาหารต่อเนื่องจับเวลาโต **Stage 1 → 4**, กินต่อเข้า **Stage 5–8+ Overgrowth** จนถึง **18.0 ม.** → ดูฉากจบ *"ใหญ่คับทะเลอันดามัน!"* → กด **Apex Rebirth Prestige** → ปิดเกมและเปิดใหม่ | จังหวะโตสนุกไม่น่าเบื่อ, นักล่า/บอสหนีตอนตัวใหญ่, กล้องซูมออกไม่ทะลุตัวปลา, ตราดาว `★ Prestige 1` และเซฟคงอยู่หลังเปิดเกมใหม่ |
| **`T3`** | **Surface Breach, Porpoise Chain & Anti-Beaching** *(5–10 นาที)* | ลื่นผิวน้ำ (`SurfaceSkim`), กด `Shift` พุ่งทะลุคลื่นกระโดดสูง `2.5–3.8 ม.`, ลองคาบเหยื่อกระโดด, ทำ **Porpoise Chain `x2/x3`**, ว่ายชิดเกาะ/สันทรายและขอบอ่าว 260 ม. | กระโดดพ้นน้ำได้จริงทั้ง 3 สายพันธุ์, ข้อความ Breach Whisper ชัดเจน, ไม่มีอาการเกยตื้นติดบกหรือชนกำแพงล่องหนแข็งทื่อ |
| **`T4`** | **Studio Photo Mode `[P]`** *(5 นาที)* | กด **`P`** ตอนกำลังกระโดดกลางอากาศและใต้น้ำ, ลากเมาส์หมุน 360°, ซูม, กด `T` สลับแสง Day/Dusk/Night, กด `[` / `]` ปรับ FOV `32°–92°`, กด `D` โบเก้, กด `H` ซ่อน HUD, กด `Space` ถ่ายภาพ | ภาพหยุดนิ่งกลางอากาศคมชัด, แสงเดิมไม่เพี้ยนหลังออกจากโหมดถ่ายภาพ, ได้ไฟล์ PNG 1920×1080 ใน `Saved\Screenshots\Windows\` |
| **`T5`** | **4 Andaman Biomes, 3 Species & Bosses** *(15 นาที)* | ลองให้ครบ 4 แผนที่ (**Lagoon / Old Scar**, **Abyss / Phantom**, **Shipwreck / Ironjaw**, **Mangrove / Mangrove King**) และ 3 สายพันธุ์ (Grouper, Clownfish, Moray) + ทดลอง Death Screen, Evolution Lab, Ocean Codex | แสง/บรรยากาศและหมู่เกาะเหนือน้ำต่างกันชัดเจนทั้ง 4 โซน, บอสมีแถบ HP และโหมดคลั่ง `<50%`, Death Screen แสดงผลถูกต้อง |
| **`T6`** | **EN/TH, Gamepad, Performance & Bug Export** *(5 นาที)* | สลับภาษา EN ↔ TH ทุกหน้าจอ, กด `F3` ดู FPS ที่ 720p/1080p, ทดสอบจอยเกม (ถ้ามี), กด **"ส่งออก Log รายงานบั๊ก"** แล้วรัน `Collect_Bug_Report.bat` | ภาษาไทยไม่ซ้อนทุกหน้า, FPS ลื่น (`>= 60` บนสเปกแนะนำ), โหลดเข้าฉาก `< 10 วิ`, สร้างและเปิดไฟล์ `FISHURFOOD_Report_*.txt` ได้สำเร็จ |

---

## 4. เกณฑ์คัดแยกความรุนแรงบั๊ก P0–P3 (`#99` · Bug Triage Rubric)

ทุกบั๊กที่รายงานจากผู้ทดสอบต้องถูกติดป้ายระดับความรุนแรงภายใน 24 ชม. ตามเกณฑ์นี้:

| ระดับ | คำนิยาม / ตัวอย่างอาการ | เงื่อนไขการปล่อย (`Release Gate`) | เป้าหมายเวลาแก้ (SLA) |
|---|---|---|---|
| **P0 · Blocker** | เกม Crash / ค้าง (Freeze) / เปิดไม่ได้บน Win10-11, เซฟหายหรือเสีย (`NurseryProfile.sav`), หลุดโลก/ติดเกยตื้นเล่นต่อไม่ได้, บั๊กทำลายโปรเกรส Prestige/Achievements | **ห้ามปล่อย (HARD BLOCK)** — ต้องแก้และยืนยันผ่าน Smoke + Clean Extract ใหม่ 100% | ทันที (ภายใน 24 ชม.) |
| **P1 · High** | กลไกหลักพัง (กัด/กลืน/Breach/Photo Mode ใช้ไม่ได้), เฟรมเรตตก `< 60 FPS` ต่อเนื่องที่ 1080p High บนสเปกแนะนำ, สระ/วรรณยุกต์ไทยซ้อนอ่านไม่ออก, ปุ่ม UI ทับกันหรือกดไม่ติด, `Export Bug Report` ไม่สร้างไฟล์ | **ต้องแก้ก่อน `v1.0` Release** | ภายใน 48 ชม. |
| **P2 · Medium** | อาการภาพ/เงา/VFX เพี้ยนเล็กน้อยไม่กระทบการเล่น, บาลานซ์บอส/การโตเร็วหรือช้าเกินไป, เสียงดัง/เบาเกินไปบางจุด, ข้อความยาวชิดขอบเล็กน้อย | แก้ในรอบ Beta Tuning (`#96`) หรือจัดลง Day-1 Patch (`v1.0.1`) | ภายในรอบ Beta |
| **P3 · Low / QoL** | คำแนะนำปรับปรุงความสวยงาม, คำแปลให้สละสลวยขึ้น, ไอเดียฟีเจอร์เสริมหลัง `v1.0` | ไม่บล็อก Release — บันทึกไว้ใน Backlog หลัง `v1.0` | Post-Launch |

### ตารางติดตามการคัดแยกบั๊ก Closed Beta (Triage Log)
| Bug ID | GitHub Issue | ระดับ (P0–P3) | หมวดหมู่ (Gameplay / UI / Perf / Audio / Save) | พบซ้ำ (คน/20) | ผู้รับผิดชอบ | บิลด์ที่แก้ | สถานะยืนยัน |
|---|---|---|---|---|---|---|---|
| `CB-001` | `#___` | `P_` | — | `0/20` | — | — | `OPEN` |
| `CB-002` | `#___` | `P_` | — | `0/20` | — | — | `OPEN` |
| `CB-003` | `#___` | `P_` | — | `0/20` | — | — | `OPEN` |

---

## 5. แบบบันทึกข้อมูลสมดุลเกม & ตาราง Before/After (`#96` · Balance Telemetry)

### 5.1 เป้าหมายตัวชี้วัดสมดุลหลัก (Balance KPIs)
| ตัวชี้วัด (Metric) | เป้าหมายการออกแบบ (`v1.0` Target) | ค่าเฉลี่ยก่อนปรับ (`v1.0-rc1`) | ค่าเฉลี่ยหลังปรับ (`v1.0`) | หมายเหตุ |
|---|---|---|---|---|
| **Win Rate / อัตราจบเป้าหมาย Nursery & Boss Kill** | `55% – 75%` (ระดับ Normal) | `PENDING_BETA` | `PENDING_TUNING` | ไม่ยากจนท้อ และไม่ง่ายเกินไป |
| **Average Dive Duration (ระยะเวลาดำน้ำเฉลี่ย/รอบ)** | `8 – 15 นาที` | `PENDING_BETA` | `PENDING_TUNING` | เหมาะกับจังหวะ "ลงว่ายชิลๆ หรือไล่ล่าเข้มข้น" |
| **Stage 1 → Stage 4 Growth Time** | `4.5 – 7.5 นาที` | `PENDING_BETA` | `PENDING_TUNING` | รู้สึกโตไวกำลังดี มีจังหวะล่าและหลบชัดเจน |
| **Time to Leviathan Overgrowth (18.0 ม.)** | `11 – 16 นาที` (Free Swim) | `PENDING_BETA` | `PENDING_TUNING` | จุดพีคความฮาหลัง Stage 4 |
| **Pearls Earned / Dive (ไข่มุกเฉลี่ยต่อรอบ)** | `80 – 160 Pearls` | `PENDING_BETA` | `PENDING_TUNING` | อัปเกรด Evolution ขั้นแรกได้ใน 1–2 รอบ |
| **1080p High Average FPS (สเปกแนะนำ)** | `>= 60 FPS` (`<= 16.6 ms`) | `PENDING_BETA` | `PENDING_TUNING` | ยืนยันจาก `F3` และ `FISHURFOOD_Report_*.txt` |
| **คะแนนความสนุก / การควบคุม / ภาพและ UI (เต็ม 5)** | `>= 4.2 / 5.0` | `PENDING_BETA` | `PENDING_TUNING` | จากแบบสอบถามหลังเล่น |

### 5.2 ตารางบันทึกค่าปรับสมดุล Before / After (`#96`)
| หัวข้อปรับจูน (Parameter / System) | ค่าเดิม (`Before · v1.0-rc1`) | ข้อมูลที่พบจากผู้ทดสอบ (Beta Finding) | ค่าใหม่ (`After · v1.0`) | ผลทดสอบซ้ำ (Re-Test) |
|---|---|---|---|---|
| อัตราการโต Stage 1→4 (`Nutrition / Digestion`) | Baseline `v1.0-rc1` | `PENDING_BETA` | `TBD` | `PENDING` |
| พลังโจมตี / ความเร็วบอส 4 โซน (`Boss HP / Enrage`) | Baseline `v1.0-rc1` | `PENDING_BETA` | `TBD` | `PENDING` |
| อัตราการใช้/ฟื้น Stamina & Surface Skim | Baseline `v1.0-rc1` | `PENDING_BETA` | `TBD` | `PENDING` |
| อัตราการได้ไข่มุก & ราคา Evolution/Mutations | Baseline `v1.0-rc1` | `PENDING_BETA` | `TBD` | `PENDING` |
| ระยะ/จังหวะ Overgrowth Stage 5→8 (`18.0 ม.`) | Baseline `v1.0-rc1` | `PENDING_BETA` | `TBD` | `PENDING` |

### 5.3 ตารางสรุปผลรายผู้ทดสอบ (15–20 Testers Log)
| # | ชื่อเล่นผู้ทดสอบ | สเปกเครื่อง (GPU / Res) | ภาษา / Input | โหมด & สายพันธุ์ที่เล่น | เวลา Stage 1→4 (นาที) | จบ Overgrowth? | เวลา/รอบ (นาที) | Win / Death | FPS เฉลี่ย | คะแนน (1–5) | ข้อเสนอแนะสั้นๆ |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 01 | `Tester_01` | — | TH / KBM | — | — | Y/N | — | — | — | — | — |
| 02 | `Tester_02` | — | TH / KBM | — | — | Y/N | — | — | — | — | — |
| 03 | `Tester_03` | — | EN / KBM | — | — | Y/N | — | — | — | — | — |
| 04 | `Tester_04` | — | TH / Pad | — | — | Y/N | — | — | — | — | — |
| 05–20 | *(คัดลอกแถวเพิ่มจนครบ 15–20 คน)* | — | — | — | — | — | — | — | — | — | — |

---

## 6. เช็กลิสต์ส่งมอบทีม & แผนปล่อยแพตช์หลังทดสอบ (`#103` · Team Delivery & Post-Test Patch)

### 6.1 เช็กลิสต์ก่อนส่งมอบบิลด์ให้ทีมและผู้ทดสอบ (Pre-Delivery Gate)
- [ ] **Build & Smoke Gate:** `BUILD_EXIT=0`, `SMOKE_EXIT=0` (ครบทุก Suite `>= 20`, รวม `diagReport=1` และ `perfBudget=1`), `ZERO_DRAWCHAMFERPANEL`
- [ ] **Performance Gate (`#93`):** ผ่าน `>= 60 FPS` (`<= 16.6 ms`) ที่ `1280×720` และ `1920×1080` High และโหลดฉาก `< 10 วินาที`
- [ ] **Windows Test Matrix (`#100` / `R32`):** กรอกผลจริงครบทุกหัวข้อใน [WINDOWS_TEST_MATRIX_R32.md](WINDOWS_TEST_MATRIX_R32.md)
- [ ] **Packaging & Clean Extract (`#101` / `R40`):** สร้าง `FISH_UR_FOOD_<Version>_Win64.zip` + `.sha256` ผ่าน `Tools/package_windows_release.ps1` พร้อมผล `CLEAN_EXTRACT_SMOKE_EXIT=0`
- [ ] **Rollback Drill (`#102` / `R41`):** มีไฟล์สำรองใน `Build\Releases\Archive\` และผ่าน `ROLLBACK_DRILL_EXIT=0`
- [ ] **Legal & Provenance (`#18`, `#19`, `#21`):** ตรวจเอกสารใน `docs/legal/` (`TRADEMARK_NAME_CHECK_R01.md`, `AUDIO_REGISTRY_A01.md`, `ASSET_AND_AI_PROVENANCE_R02.md`, `THIRD_PARTY_NOTICES.txt`) และยืนยันไม่มี `Leela*.ttf` (`LeelaUIb.ttf` / `LeelawUI.ttf`) ติดในไฟล์ ZIP
- [ ] **Reference Media (`#97` / `R34`):** ภาพอ้างอิงความละเอียด `1920×1080` จากบิลด์จริงบันทึกครบใน `docs/release/REFERENCE_MEDIA_R34.md`

### 6.2 แพ็กส่งมอบทีม (Team Handoff Bundle)
1. **Release Artifact:** `Build\Releases\FISH_UR_FOOD_<Version>_Win64.zip` + `.sha256` (อัปโหลดขึ้นช่องทางแจกจ่ายภายใน / GitHub Release Draft)
2. **Rollback Archive:** เก็บ `Build\Releases\Archive\FISH_UR_FOOD_<Version>_Win64_*.zip` + `.sha256` ไว้ในที่เก็บปลอดภัยห้ามลบ
3. **Documentation Links:** `README_PLAYER_GUIDE.md`, `WINDOWS_TEST_MATRIX_R32.md`, `CLOSED_BETA_PLAYTEST_KIT_TH.md`, `REFERENCE_MEDIA_R34.md`, และ `docs/legal/*`
4. **Support Routing:** กำหนดผู้เฝ้า GitHub Issues (ใช้แบบฟอร์ม `bug_report.md`) ตอบกลับผู้ทดสอบภายใน 24 ชม.

### 6.3 แผนออก Post-Test Patch & Day-1 Hotfix (`v1.0` → `v1.0.1`)
1. **ปิดรับผล Beta & สรุปข้อมูล (วันที่ 6–7):** รวบรวมรายงานจากผู้ทดสอบ 15–20 คน ลงตาราง Triage (ส่วนที่ 4) และ Telemetry (ส่วนที่ 5)
2. **แก้ P0/P1 และปรับบาลานซ์ (`#96`, `#99`):** ปรับโค้ด C++ / ค่าสมดุลเฉพาะจุดที่พิสูจน์ด้วยข้อมูลจริง (ห้ามปรับแบบเดา) และบันทึกผลลงตาราง Before/After
3. **Re-Verify Real-GPU:** รัน `.agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1` ให้ผ่าน 100% ทั้ง Smoke และภาพ EN/TH 1080p
4. **ออกแพ็กเกจเวอร์ชันใหม่พร้อมเก็บ Rollback อัตโนมัติ:**
   ```powershell
   powershell -ExecutionPolicy Bypass -File Tools/package_windows_release.ps1 -Version "v1.0" -VerifyCleanExtract -VerifyRollback
   ```
   *(สคริปต์จะเก็บไฟล์ `.zip` เวอร์ชันเดิมไว้ใน `Build\Releases\Archive\` ให้อัตโนมัติ หากพบปัญหาฉุกเฉินหลังปล่อยสามารถย้อนกลับได้ใน 1 คำสั่งภายใน < 5 นาที)*
5. **ประกาศ Release Notes & ปิด Milestone:** แจ้งรายการแก้ไขให้ทีมและผู้ทดสอบทุกคน, อัปเดต `docs/DEVELOPMENT_ROADMAP_TH.md` และปิด GitHub Issues + Milestone #16 อย่างสมบูรณ์
