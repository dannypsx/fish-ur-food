# FISH UR FOOD — Player Guide / คู่มือผู้เล่น (Windows PC)

> **Release Handbook (TH / EN)** · Unreal Engine 5.8 (DirectX 12 · Single-Player Offline)
> อ่านคู่กับไฟล์ `VERSION.txt` ในโฟลเดอร์เกมเพื่อตรวจสอบเลขเวอร์ชันและรหัสบิลด์ล่าสุด

---

## 1. System Requirements / ความต้องการของระบบ

| รายการ / Spec | ขั้นต่ำ (Minimum) | แนะนำ (Recommended — 1080p 60+ FPS) |
|---|---|---|
| **OS / ระบบปฏิบัติการ** | Windows 10 64-bit (22H2+) | Windows 10 / Windows 11 64-bit |
| **CPU / หน่วยประมวลผล** | Quad-core x64 (Intel i5-9400 / Ryzen 5 3600) | 6-core+ x64 (Intel i5-12400 / Ryzen 5 5600) |
| **GPU / การ์ดจอ** | DirectX 12 SM6 GPU (GTX 1660 / RX 5600 XT · 6 GB VRAM) | DirectX 12 SM6 GPU (RTX 3060 / RX 6700 XT · 8 GB+ VRAM) |
| **RAM / หน่วยความจำ** | 8 GB | 16 GB |
| **Storage / พื้นที่ว่าง** | SSD แนะนำ (เผื่อพื้นที่แตกไฟล์และภาพถ่ายหน้าจอ) | NVMe SSD |
| **Input / การควบคุม** | Keyboard + Mouse (ปรับปุ่มได้ 15 ปุ่ม) | Keyboard + Mouse หรือ Xbox / XInput Gamepad |
| **Network / อินเทอร์เน็ต** | ไม่ต้องต่อเน็ต (Offline 100% · ไม่มี DRM) | ไม่ต้องต่อเน็ต |

---

## 2. Quick Launch / วิธีติดตั้งและเปิดเล่น

1. **แตกไฟล์ ZIP ทั้งหมดก่อนเล่น / Extract the full ZIP first:**
   - คลิกขวาที่ `FISH_UR_FOOD_<Version>_Win64.zip` → เลือก **Extract All...** ไปยังโฟลเดอร์สะอาด เช่น `C:\Games\FISH_UR_FOOD\`
   - **ห้าม** กดรันเกมจากหน้าต่างพรีวิวในไฟล์ `.zip` โดยตรง เพราะเกมจะโหลดไฟล์และเขียนเซฟไม่ได้
2. **เปิดเกม / Launch the game:**
   - ดับเบิลคลิก **`Launch_FISH_UR_FOOD.bat`** (แนะนำ) หรือเปิด `NurseryPreview.exe` ในโฟลเดอร์หลัก
   - รองรับพารามิเตอร์เสริมเมื่อรันผ่าน Command Line เช่น:
     - `Launch_FISH_UR_FOOD.bat -NurseryThai` (บังคับเปิดเป็นภาษาไทย)
     - `Launch_FISH_UR_FOOD.bat -NurseryEnglish` (บังคับเปิดเป็นภาษาอังกฤษ)
     - `Launch_FISH_UR_FOOD.bat -windowed -ResX=1920 -ResY=1080` (เปิดโหมดหน้าต่าง 1080p)
3. **เปลี่ยนภาษา EN / ไทย:**
   - สลับภาษาได้ทันทีที่มุมหน้า **Title Sanctuary** หรือใน **Settings** โดยภาษาไทยแสดงผลคมชัดผ่าน **HarfBuzz FullShaping**
4. **ตำแหน่งไฟล์เซฟและภาพถ่าย (Portable Build):**
   - เซฟเกม: `NurseryPreview\Saved\SaveGames\NurseryProfile.sav` (มีระบบสำรองอัตโนมัติ `NurseryProfile_Backup.sav`)
   - ภาพถ่าย Photo Mode: `NurseryPreview\Saved\Screenshots\Windows\`
   - รายงานบั๊กและ Log: `NurseryPreview\Saved\BugReports\`

---

## 3. Controls / การควบคุม (Keyboard, Mouse & Gamepad)

> ปุ่มคีย์บอร์ดและเมาส์ทั้ง **15 ปุ่ม** ปรับแต่งได้ใน **Settings → Keybinds** (พร้อมระบบเตือนปุ่มซ้ำอัตโนมัติ)

### Keyboard & Mouse (ค่าเริ่มต้น)
| Action / คำสั่ง | Key / ปุ่ม | หมายเหตุ / Notes |
|---|---|---|
| Swim Forward / Backward (ว่ายหน้า / ถอยหลัง) | `W` / `S` | ขับเคลื่อน 3 มิติตามทิศกล้อง |
| Steer Left / Right & 3D Aim (เลี้ยว / หันกล้อง) | `A` / `D` + Mouse | ลากเมาส์หันรอบทิศ (ปรับ Invert Y / Sensitivity ใน Settings) |
| Swim Up / Dive Down (ว่ายขึ้น / ดำลง) | `Space` / `C` | พุ่งขึ้นผิวน้ำเพื่อกระโดด Breach |
| Sprint / Boost (พุ่งเร่งความเร็ว) | `Left Shift` | ใช้ Stamina; ชาร์จเร็วขึ้นเมื่อลื่นผิวน้ำ |
| Bite / Carry Prey (กัด / กดค้างคาบเหยื่อ) | `Left Click` | ฉีกซากเหยื่อ หรือกดค้างคาบเหยื่อกระโดดพ้นน้ำได้ |
| Swallow / Eat Plankton (กลืนอาหาร) | `Right Click` | กินเหยื่อขนาดเล็กทั้งตัวหรือชิ้นเนื้อ/แพลงก์ตอน |
| Species Ability (สกิลประจำสายพันธุ์) | `E` | Ambush Lunge / Reef Dart / Coil Strike |
| Interact / Tend Nest (โต้ตอบรัง / โพรง) | `F` | ดูแลรังในโหมด Nursery หรือใช้ที่กำบัง |
| Studio Photo Mode (สตูดิโอถ่ายภาพ) | `P` | หยุดเวลาได้ทั้งใต้น้ำและกลางอากาศ! |
| Controls Help / FPS Counter (คู่มือ / เฟรมเรต) | `H` / `F3` | เปิด-ปิดคำใบ้ปุ่ม หรือแสดงตัวเลข FPS |
| Pause Menu (เมนูพักเกม) | `Esc` | พักเกม, เข้า Settings, หรือส่งออก Bug Report |

### Gamepad (Xbox / XInput)
| Context / บริบท | Control / ปุ่มจอย | Action / คำสั่ง |
|---|---|---|
| **Swimming / ดำน้ำ** | `Left Stick` / `Right Stick` | ว่ายเคลื่อนที่ / หมุนกล้อง 3 มิติ |
| | `RT` / `LT` | กัด (กดค้างคาบเหยื่อ) / กลืนอาหาร |
| | `LB` (Hold) | พุ่งเร่งความเร็ว (Sprint) |
| | `Y` / `X` | สกิลประจำสายพันธุ์ / โต้ตอบรัง-โพรง |
| | `Menu (Start)` | เปิดเมนูพักเกม (Pause) |
| **Menus / เมนู** | `D-Pad` หรือ `Left Stick` | เลื่อนเลือกปุ่ม (มีวงแหวนแสงสีทองมุก) |
| | `A` / `B` | ยืนยัน / ย้อนกลับ (หรือออกจาก Photo Mode) |
| | `LB` / `RB` | สลับแท็บในหน้า Settings / เมนู |
| | `Y` (หน้า Title) | สลับสายพันธุ์ปลาโชว์เคสทันที |

### Accessibility / ตัวช่วยการเข้าถึง (Settings → Tab 2)
- โหมดตาบอดสี 3 แบบ (`Protanopia` / `Deuteranopia` / `Tritanopia`), ปรับขนาดตัวอักษร UI (`Small / Normal / Large`), ลดการเคลื่อนไหว (`Reduced Motion`), คำบรรยายเสียงบอกทิศทาง (`Audio Subtitles`), แรงสั่นจอย (`Gamepad Haptics`) และเปิด-ปิด Screen Shake / Hit Stop

---

## 4. Playable Species & 4 Andaman Biomes / สายพันธุ์และแผนที่

### 3 Playable Species / 3 สายพันธุ์ที่เล่นได้
1. **Coral Hind Grouper (ปลากะรังจุดฟ้า)** — สกิล **`Ambush Lunge`**: พุ่งฉกแรง สมดุลทั้งพลังกัดและความอึด เหมาะกับผู้เล่นใหม่และสายล่าบอส
2. **Ocellaris Clownfish (ปลาการ์ตูนส้มขาว)** — สกิล **`Reef Dart`**: คล่องแคล่วสูง ย่อยอาหารไว มุดช่องแคบดอกไม้ทะเลหลบนักล่าได้
3. **Giant Moray Eel (ปลาไหลมอเรย์ยักษ์)** — สกิล **`Coil Strike`**: ลำตัวยาว พุ่งฉกความเร็วสูงพร้อมโบนัสซุ่มโจมตีจากซอกหิน

### 4 Andaman Ocean Biomes & Named Apex Bounties / 4 แผนที่และบอสค่าหัว
| Biome / แผนที่ | สภาพแวดล้อม / Environment | บอสประจำโซน / Named Apex Boss |
|---|---|---|
| **Andaman Lagoon (อ่าวปะการัง)** | อ่าวเปิดน้ำใส 260×260 ม., ซุ้มหินปูน, หมู่เกาะพีพีและสันทรายเหนือน้ำ | **Old Scar** |
| **Abyssal Drop-Off (ร่องน้ำลึก)** | หุบเหวหินบะซอลต์, ฉลามและปลาสากลาดตระเวน, เสาหินบะซอลต์เหนือน้ำ | **Phantom** |
| **Sunken Shipwreck (ซากเรืออับปาง)** | ซากเรือสินค้าจมว่ายลอดท้องเรือได้, เสากระโดงและใบเรือสะบัดลมเหนือน้ำ | **Ironjaw** |
| **Mangrove Nursery (ป่าชายเลนอนุบาล)** | รากโกงกางโค้งลอดได้, น้ำตื้นแสงแดดลอดเรือนยอดโกงกาง | **Mangrove King** |

- **4 Modes:** `Free Swim` (ว่ายล่าอิสระไม่จำกัดเวลา), `Nursery Campaign` (สร้างรังและปกป้องลูกปลา), `Timed 10:00` (ทำคะแนน 10 นาที), `Survival` (เอาตัวรอดต่อเนื่อง)
- **3 Difficulties:** `Chill`, `Normal`, `Apex` · **4 Time Presets:** `Dynamic Cycle`, `Sunlit Day`, `Golden Dusk`, `Biolum Night` (**+25% Pearls**)
- **Progression:** สะสม **Pearls (ไข่มุก)** อัปเกรดใน **Evolution Lab** (4 สาย × 5 ขั้น + ปลดล็อก 3 ชุดกลายพันธุ์ `Bio-Luminous`, `Armored Bone`, `Abyss Shadow`), สแกนสัตว์ 7 ชนิดใน **Ocean Codex**, และปลดล็อก **33 Achievements** ใน **Trophy Room**
- **Living Ocean Cycle:** เหตุการณ์ในมหาสมุทรหมุนเวียนอัตโนมัติ (`Chromis Migration`, `Giant Carcass`, `Shark Raid`) และบอสเกิดใหม่ตามระดับความแกร่ง

---

## 5. Surface Breach & Porpoise Chain / การกระโดดพ้นน้ำและคอมโบพุ่งดำน้ำ

- **Surface Skim (ลื่นผิวน้ำ):** ว่ายชิดแนวคลื่นผิวน้ำเพื่อฟื้นฟู **Stamina เร็วขึ้น +25%**
- **Pure Momentum Surface Breach (กระโดดพ้นผิวน้ำ):** เร่งความเร็ว (`Shift`) แล้วเงยหัวพุ่งทะลุผิวน้ำเพื่อทะยานขึ้นฟ้าสูง **2.5–3.8 เมตร**!
  - สามารถ **คาบเหยื่อกระโดดกลางอากาศ** และ **สะบัดหลุดการล็อกเป้าของนักล่า** ได้
  - ระบบป้องกันเกยตื้นอัตโนมัติรอบเกาะและสันทราย (100% Anti-Beaching) พร้อมกระแสน้ำอุ่นพากลับอ่าวเมื่อว่ายสุดขอบ 260 ม.
- **Spear Re-Entry & Porpoise Chain (`x2` / `x3`):** พุ่งหัวปักกลับลงน้ำอย่างต่อเนื่องเพื่อรับแรงส่งใต้น้ำและ **ยืดเวลา Feeding Frenzy Combo** พร้อมข้อความ Breach Whisper (`✦ 3.1m BREACH · PORPOISE x2` / `✦ กระโดดพ้นน้ำ 3.1 ม. · พุ่งดำน้ำ x2`)

---

## 6. Leviathan Overgrowth & Apex Rebirth Prestige / โหมดยักษ์ใหญ่ไร้เพดาน & จุติราชาทะเล

- เมื่อคุณโตทะลุ **Stage 4** ในการดำน้ำ ปลานักล่าของคุณจะเข้าสู่โหมด **Leviathan Overgrowth (Stage 5 → 8+)** โตต่อเนื่องไร้เพดานจนตัวยาวระดับไคจู!
  - นักล่าและบอสจะแตกตื่นหนีเมื่อเห็นตัวคุณ กล้องซูมออกอัตโนมัติ และเสียงเบสใต้น้ำจะทุ้มทรงพลังตามขนาดตัว
- เมื่อตัวยาวแตะ **18.0 เมตร** (สูงสุดได้ถึง 22.0 ม.) จะปลดล็อกฉากจบสุดฮา **"TOO BIG FOR THE ANDAMAN SEA!" / "ใหญ่คับทะเลอันดามัน!"** พร้อมโบนัสไข่มุกและถ้วยรางวัลลับ (`TooBigForTheSea`)
- กดปุ่ม **"Apex Rebirth Prestige" / "จุติราชาทะเล (Prestige)"** เพื่อรีเซ็ตกลับขั้น 1 พร้อมรับตราดาวถาวร **`★ Prestige N`** และปลุกบอส Tier ที่โหดและคุ้มค่ากว่าเดิม (บันทึกถาวรในเซฟ v5)

---

## 7. Studio Photo Mode `[P]` / โหมดสตูดิโอถ่ายภาพ `[P]`

กด **`P`** ได้ทุกเมื่อระหว่างดำน้ำ — รวมถึง **หยุดเวลากลางอากาศตอนกระโดดพ้นน้ำ (Mid-Air Breach Freeze)** เพื่อเก็บช็อตกระเซ็นน้ำและหมู่เกาะอันดามัน!

| ปุ่ม / Action | คำสั่ง / Function |
|---|---|
| `P` หรือ `Esc` / `B` | เปิด / ปิด Studio Photo Mode |
| ลากเมาส์ซ้าย (LMB Drag) | หมุนกล้องรอบตัวปลา 360° (เงย-ก้ม ±68°) |
| ลูกกลิ้งเมาส์ (Scroll Wheel) | ซูมเข้า-ออก (ขยายระยะอัตโนมัติสำหรับร่างยักษ์ Overgrowth) |
| `Space` หรือ `F12` | **Shutter Capture** — บันทึกภาพ PNG 1920×1080 ลง `Saved\Screenshots\Windows\` |
| `T` หรือปุ่ม Light | สลับแสงสด **Day / Golden Dusk / Biolum Night** (ไม่ทับค่าที่ตั้งไว้ในโปรไฟล์) |
| `[` / `-` และ `]` / `=` | ปรับมุมกล้อง **FOV - / FOV +** ทีละ 6° (ช่วง `32°–92°`, ค่าเริ่มต้น `56°`) |
| `D` หรือปุ่ม Bokeh | เปิด / ปิด ฉากหลังเบลอชัดตื้น (**DOF Bokeh**) |
| `H` หรือปุ่ม Hide HUD | ซ่อน / แสดงแถบเครื่องมือสตูดิโอเพื่อภาพโล่ง 100% |

---

## 8. Bug Report & Crash Log Submission / วิธีส่งรายงานบั๊กและ Crash Log

หากพบบั๊ก ปัญหาภาพ/เสียง เฟรมเรตตก หรือเกมเด้งปิดตัวเอง กรุณาส่งรายงานพร้อมไฟล์ Log ตาม 3 ขั้นตอนสั้นๆ ดังนี้:

### ขั้นตอนที่ 1 — สร้างไฟล์รายงานอัตโนมัติ (Export Bug Report Bundle)
- **กรณีเกมยังเปิดอยู่:** กด **`Esc`** (Pause Menu) หรือเปิด **Settings → แท็บ 2 (Accessibility & Support)** → คลิกปุ่ม **"Export Bug Report & Log" / "ส่งออก Log รายงานบั๊ก"**
  - เกมจะบันทึกไฟล์รายงานฉบับสมบูรณ์ (เวอร์ชัน, สเปกเครื่อง, หน่วยความจำ, แผนที่/สายพันธุ์/FPS และท้าย Log) ลงที่:
    `NurseryPreview\Saved\BugReports\FISHURFOOD_Report_<YYYYMMDD_HHMMSS>.txt`
- **กรณีเกมเด้งปิดตัวเอง (Crash):** ระบบตรวจจับ Crash อัตโนมัติจะสร้างไฟล์สรุปไว้ที่:
  `NurseryPreview\Saved\BugReports\FISHURFOOD_Crash_<timestamp>.txt`

### ขั้นตอนที่ 2 — เปิดโฟลเดอร์ไฟล์รายงานแบบคลิกเดียว
- ดับเบิลคลิก **`Collect_Bug_Report.bat`** ในโฟลเดอร์เกม — หน้าต่าง Windows Explorer จะเปิดไปที่โฟลเดอร์ `Saved\BugReports\` ให้ทันที

### ขั้นตอนที่ 3 — แนบไฟล์ส่งใน GitHub Issues
1. เปิดหน้า GitHub Issues ของโปรเจกต์แล้วเลือกแบบฟอร์ม **Bug Report / รายงานบั๊ก**
2. แนบไฟล์ **`FISHURFOOD_Report_*.txt`** (หรือ `FISHURFOOD_Crash_*.txt`) ล่าสุด + ไฟล์ **`VERSION.txt`** (และภาพหน้าจอถ้ามี)
3. ระบุขั้นตอนสั้นๆ ให้ทีมจำลองปัญหาซ้ำได้ (แผนที่, สายพันธุ์, โหมด, ภาษา EN/TH)

---

*Thank you for diving into the Andaman Sea with FISH UR FOOD! / ขอบคุณที่ร่วมดำดิ่งสู่ทะเลอันดามันไปกับ FISH UR FOOD!*
