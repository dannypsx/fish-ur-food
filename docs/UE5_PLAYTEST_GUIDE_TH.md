# FISH UR FOOD · คู่มือเล่นบิลด์ Unreal Engine 5.8 (AAA Hub V2)

บิลด์สำหรับทดสอบบน Windows PC: `Build/UnrealNursery/Windows/NurseryPreview/Binaries/Win64/NurseryPreview.exe`

## ระบบหน้า Sanctuary Hub (2-Layer Mouse-Driven UI)
- **Layer 1 · Sanctuary Home:** พื้นที่ชมปลาในแนวปะการังแบบโล่ง 70% พร้อมฉากชัดตื้น (Bokeh DOF), เพลงแอมเบียนต์ใต้น้ำ, ป้ายถ้วยรางวัล `APEX X/3 · BEST · HUNTED`, และเมนูหลัก 5 ปุ่ม (`DIVE NOW`, `FISH & REEF PREP`, `REEF CODEX`, `SETTINGS & KEYBINDS`, `LANGUAGE`)
- **Layer 2 · Fish & Reef Prep:** เลือกสายพันธุ์ แมพ โหมด ความยาก พร้อม **กราฟพลังเปรียบเทียบ 4 ค่า** (`VITALITY`, `BITE POWER`, `TOP SPEED`, `AGILITY & BITE RATE`) และสามารถ **ลากเมาส์หมุนดูปลา 360° + เลื่อนลูกกลิ้งซูม** ได้ทันที
- **Reef Codex:** คู่มือสัตว์ทะเลอันดามัน 7 ชนิด (รองรับไทย/อังกฤษ) แสดงความเร็ว ความอันตราย และกลยุทธ์การล่าหรือหลบหลีก
- **Settings & Keybinds:** แบ่งเป็น 2 แท็บ (แท็บตั้งปุ่ม 14 ปุ่มพร้อมตรวจจับปุ่มชนกัน + แท็บปรับเสียง Master/Ambience/SFX, ความไวเมาส์, Invert Y, โหมดหน้าจอ, คุณภาพกราฟิก Low/Medium/High, Screen Shake, Hit Stop และภาษา)

## สายพันธุ์ แมพ โหมด และความยาก
- **3 สายพันธุ์ที่เล่นได้:**
  1. **Coral Hind Grouper** (*Ambush Lunge*) — นักล่าแนวปะการัง ล่าฝูง Chromis และครองโพรง
  2. **Ocellaris Clownfish** (*Reef Dart*) — หลบในดอกไม้ทะเล เก็บแพลงก์ตอน วางไข่ และเลี้ยงลูกปลา
  3. **Giant Moray Eel** (*Coil Strike*) — นักล่าซุ่มโจมตีในโพรง (ปลดล็อกที่ 150 แต้ม หรือใช้โหมดฝึก)
- **2 แมพทะเลอันดามัน:**
  1. **Andaman Lagoon** — อ่าวอนุบาลน้ำใส ซุ้มหินปูนลอดได้ (Hollow Karst Arch) ดอกไม้ทะเล ฝูง Chromis และฉลามครีบดำ 1 ตัว
  2. **Abyssal Drop-Off** — ขอบแนวปะการังน้ำลึก ฉลามครีบดำ 2 ตัว ปลาน้ำดอกไม้ (Barracuda) 3 ตัว และฉลามวาฬยักษ์
- **4 โหมดการเล่น:** `Free Swim`, `Nursery Campaign` (โต Stage 1–4 ครองรัง/โพรง), `Timed 10:00` (ทำคะแนนสูงสุดใน 10 นาที), และ `Survival (1 Life)` (ชีวิตเดียวไม่เกิดใหม่ อันตรายทวีคูณตามเวลา บันทึกสถิติเวลาที่ดีที่สุด)
- **3 ระดับความยาก:** `Chill`, `Normal`, `Apex`
- **เหตุการณ์พลวัตใต้น้ำ (Dynamic Ocean Events):** ฝูง Chromis อพยพ (`Chromis Migration`), ซากสัตว์ใหญ่ (`Giant Carcass`), และฉลามบุก (`Shark Raid`)

## ปุ่มควบคุมเริ่มต้น (ปรับแก้ได้ทั้ง 14 ปุ่มใน Settings)
- **W / S:** ว่ายไปข้างหน้า / ถอยหลัง
- **A / D:** หันซ้าย / หันขวา (หรือใช้เมาส์เล็ง)
- **Space / Left Ctrl:** ว่ายขึ้น / ดำลง
- **Left Shift:** พุ่งเร่งความเร็ว (Boost)
- **คลิกซ้าย:** กัด / ฉีกซาก (พร้อม Hit Stop & Screen Shake)
- **คลิกขวา:** กลืนอาหาร
- **E:** ใช้สกิลประจำสายพันธุ์
- **F:** โต้ตอบรัง / โพรง / ดอกไม้ทะเล
- **Esc:** เปิดเมนูพักเกม (`RESUME`, `RESTART CURRENT DIVE`, `SETTINGS`, `RETURN TO MAIN HUB`, `QUIT`) — ล็อกการเปลี่ยนสายพันธุ์/แมพ/โหมดระหว่างเล่น ต้องออกกลับ Main Hub เท่านั้น
