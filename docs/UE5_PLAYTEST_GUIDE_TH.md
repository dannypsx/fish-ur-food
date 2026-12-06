# FISH UR FOOD · คู่มือเล่นบิลด์ Unreal Engine 5.8 (`v0.1`)

บิลด์สำหรับทดสอบบน Windows PC: `Build/UnrealNursery/Windows/NurseryPreview/Binaries/Win64/NurseryPreview.exe`

## หน้า Title Sanctuary & เมนูทั้งหมด (Mouse + Full Gamepad UI Navigation)
- **Frameless *Subnautica 2 × ABZÛ* Title Sanctuary:** หน้าจอเปิดเกมแบบไร้กรอบที่เปิดพื้นที่มหาสมุทรโล่ง >80% พร้อมแสงแดดลอดผิวน้ำ, ชัดตื้น (Bokeh DOF), หมุนชมปลา 360° ด้วยเมาส์, ตัวอักษรเรืองแสงมุก-งาช้างคมชัด (EN/ไทย ผ่าน HarfBuzz) และเมนูหลัก (`Dive In / เริ่มดำน้ำ`, `Fish & Reef`, `Evolution`, `Ocean Codex`, `Trophies`, `Settings`, สลับภาษา, ออกจากเกม) — ควบคุมได้ทั้ง **เมาส์** และ **จอยเกมเต็มรูปแบบ** (`D-Pad/Stick` เลื่อน, `A` ตกลง, `B` ย้อนกลับ, `LB/RB` สลับแท็บ)
- **Fish & Reef Prep:** เลือก 3 สายพันธุ์, 4 แผนที่, 4 โหมด, 3 ความยาก และ 4 ช่วงเวลา พร้อมกราฟพลังเปรียบเทียบ 4 ค่า (อัปเดตตามระดับวิวัฒนาการและชุดกลายพันธุ์จริง) + ลากเมาส์หมุนดูปลา 360° และเลื่อนลูกกลิ้งซูมได้ทันที
- **Evolution Lab & Mutation Sets:** ใช้ **Pearls (ไข่มุก)** อัปเกรดพลังถาวร 4 สาย (Vitality / Jaw / Fins / Gills สายละ 5 ขั้น) และปลดล็อกชุดกลายพันธุ์ 3 แบบต่อสายพันธุ์ (`Bio-Luminous`, `Armored Bone`, `Abyss Shadow`)
- **Ocean Codex + Live Discovery:** สัตว์ทะเลอันดามัน 7 ชนิด เริ่มต้นเป็น `???` ว่ายเข้าใกล้ระหว่างดำน้ำเพื่อสแกนปลดล็อก (+25 ไข่มุกต่อชนิด)
- **Trophy Room & Career Stats:** ถ้วยรางวัล **30 Achievements** + สถิติตลอดชีวิต 12 ช่อง และระบบเซฟสำรองอัตโนมัติ (`NurseryProfile_Backup`)
- **Settings 3 แท็บ + Accessibility:** ตั้งปุ่มได้ทั้ง 15 ปุ่ม (เตือนปุ่มซ้ำอัตโนมัติ), เสียง Master/Ambience/SFX, ความไวเมาส์, โหมดจอ, กราฟิก Low/Med/High, Screen Shake/Hit Stop, โหมดตาบอดสี 3 แบบ, ขนาดตัวอักษร UI, Reduced Motion, คำบรรยายเสียงบอกทิศทาง และ Gamepad Haptics

## Gameplay HUD & การดำน้ำ
- **Bioluminescent Organic Contextual HUD:** ออกแบบให้มหาสมุทรเปิดโล่ง >80% ขณะว่ายสงบ — แถบ Stamina, เลือดเต็ม, Growth EXP และคำใบ้ปุ่มควบคุมจะค่อยๆ จางหลบสายตาอัตโนมัติ และสว่างคมชัดทันทีเมื่อต่อสู้/โดนโจมตี/กินเหยื่อ พร้อม **Zero-Crosshair + Diegetic Bite Teeth**, **Delayed Damage Ghost Trail** และ **Peripheral Threat Arc**
- **Fantasy Ocean Death Screen:** เมื่อพลังชีวิตหมดในทุกโหมด จะขึ้นหน้าจอสรุปสาเหตุการตายพร้อมชื่อผู้ล่า ระยะที่ไปถึง จำนวนที่ล่า และเวลาดำน้ำ ก่อนเลือกเริ่มใหม่หรือกลับหน้าหลัก (ไม่วาร์ปเกิดใหม่ทันทีแบบงงๆ)
- **Named Apex Bounties (4 บอสประจำแผนที่):** บอสมีแถบ HP ด้านบนจอ, ท่า Multi-Dash และโหมดคลั่ง **ENRAGED `<50% HP`** สังหารรับไข่มุกโบนัสและปลดล็อกส่วนลดชุดกลายพันธุ์ `-25%` ถาวร
- **Feeding Frenzy Combo:** กัดโดน +1 / ฆ่า +2 ภายใน 3.5 วิ ครบ 6 แต้มเข้า **FEEDING FRENZY 8 วินาที** (พลังกัด +50%, สปีด +30%, สตามินาไม่ลด)
- **Dive Contracts, Dive Report & First-Dive Tutorial:** ภารกิจ 3 ข้อต่อรอบ, บทสอนการดำครั้งแรก (กด `Tab` ข้ามได้) และหน้าสรุปผลพร้อมฝากไข่มุกเข้าคลังถาวรทุกครั้งที่จบรอบ
- **Photo Mode (`P`):** หยุดเวลา, หมุนกล้อง 360° + ซูม, สลับช่วงเวลา (`T`), สลับ Bokeh DOF (`D`), ซ่อนแถบเครื่องมือ (`H`) และถ่ายภาพ (`Space` / `F12`)
- **Day / Golden Dusk / Bioluminescent Night:** ดำน้ำกลางคืนปะการัง ดอกไม้ทะเล หิมะทะเล และฝูงปลา 3 มิติ **Volumetric Mass Boids** จะเรืองแสงเต็มอ่าวพร้อมโบนัสไข่มุก `+25%`

## สายพันธุ์ 4 แมพ โหมด และความยาก
- **3 สายพันธุ์ที่เล่นได้:** Coral Hind Grouper (*Ambush Lunge*), Ocellaris Clownfish (*Reef Dart*), Giant Moray Eel (*Coil Strike*)
- **4 แมพทะเลอันดามัน:**
  1. **Andaman Lagoon (อ่าวปะการัง):** ซุ้มหินปูนลอดได้, ดอกไม้ทะเล · บอส **Old Scar**
  2. **Abyssal Drop-Off (ร่องน้ำลึก):** หุบเหวหินบะซอลต์, ฉลาม + ปลาสาก · บอส **Phantom**
  3. **Sunken Shipwreck (ซากเรืออับปาง):** เรือสินค้าจมว่ายลอดท้องเรือได้ + ไฟฉายชีวภาพ · บอส **Ironjaw**
  4. **Mangrove Nursery (ป่าชายเลนอนุบาล):** รากโกงกางโค้งลอดได้ + แสงแดดลอดผืนน้ำ · บอส **Mangrove King**
- **4 โหมดการเล่น:** `Free Swim`, `Nursery Campaign`, `Timed 10:00`, `Survival` · **3 ความยาก:** `Chill`, `Normal`, `Apex`
- **Dynamic Ocean Events:** `Chromis Migration`, `Giant Carcass`, `Shark Raid`

## ปุ่มควบคุมเริ่มต้น (ปรับแก้ได้ทั้ง 15 ปุ่มใน Settings)
- **W / S:** ว่ายหน้า / ถอยหลัง · **A / D:** เลี้ยวซ้าย / ขวา · **Space / C:** ขึ้น / ดำลง
- **Left Shift:** พุ่งเร่ง · **คลิกซ้าย:** กัด / กดค้างคาบเหยื่อ · **คลิกขวา:** กลืนอาหาร
- **E:** สกิลประจำสายพันธุ์ · **F:** โต้ตอบรัง / โพรง · **P:** โหมดถ่ายภาพ (Photo Mode)
- **H:** ดูคู่มือปุ่ม · **F3:** แสดง FPS · **Esc:** เมนูพักเกม
