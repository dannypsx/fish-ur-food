# FISH UR FOOD · แผนยกระดับสู่เกมระดับ AAA (AAA Master Plan)

> เอกสารนี้เทียบเกมเรากับเกมดังแนวเดียวกัน วิเคราะห์ช่องว่าง (Gap) ของแผนเดิม ([DEVELOPMENT_ROADMAP_TH.md](DEVELOPMENT_ROADMAP_TH.md)) แล้วแตกเป็นงานที่มีเลข GitHub Issue ชัดเจน
> สถานะอ้างอิงบิลด์ UE 5.8 `NurseryPreview` หลังคอมมิต `ac74597`

---

## 1. เกมอ้างอิงและ "สิ่งที่ทำให้เขาดัง"

| เกม | แนว | จุดขายที่ผู้เล่นจำได้ | สิ่งที่เราควรยืม |
|---|---|---|---|
| **Feed and Grow: Fish** | Sandbox กิน-โต | กินแล้วโตเห็นชัด, ปลาหลายสิบชนิด, ห่วงโซ่อาหารวุ่นวาย | ความรู้สึก "โตแล้วไล่กินคนที่เคยไล่เรา", ปลดล็อกสายพันธุ์ |
| **Maneater** | Shark RPG | วิวัฒนาการอวัยวะ (Bio-Electric/Bone/Shadow), ค่าโภชนาการเป็นเงิน, Apex Bounty บอสมีชื่อ, ผู้บรรยาย | **ระบบอัปเกรดถาวร + บอสมีชื่อ + เป้าหมายรายพื้นที่** |
| **Hungry Shark World** | Arcade | Gold Rush/Frenzy, Missions 3 ข้อต่อรอบ, เงินสะสม, ปลดล็อกฉลาม | **Frenzy Combo + Contracts 3 ข้อ + สกุลเงินต่อรอบ** |
| **Subnautica / Subnautica 2** | Survival สำรวจ | บรรยากาศน่ากลัวใต้น้ำลึก, Leviathan, สแกนสัตว์ลง PDA, ไบโอมแยกชัด, เสียงประกอบระดับโลก | **สแกน/ค้นพบสัตว์ลง Codex, ความกลัวความลึก, ไบโอมมีเอกลักษณ์** |
| **ABZÛ** | Art/Chill | ฝูงปลานับพัน (Boids), สี art-direction ชัด, เพลง Austin Wintory ปรับตามสถานการณ์, ไม่มี HUD รก | **Adaptive Music, ฝูงปลามหาศาล, Photo/Meditation moment** |
| **Endless Ocean Luminous / Beyond Blue** | Discovery | สารานุกรมให้สะสม, โหมดถ่ายรูป, ชีววิทยาจริง | **Codex completion %, Photo Mode** |
| **Dave the Diver** | Dive loop + Meta | ดำ → ได้ของ → อัปเกรด → ดำลึกขึ้น, Daily goals, ความหลากหลายรายวัน | **Meta loop "ดำ-รายงาน-อัปเกรด" + Daily rotation** |
| **Depth** | Asymmetric PvP | ฉลามผู้เล่น vs นักดำน้ำ, ความตึงเครียดจากเสียง | (อนาคต) โหมดออนไลน์/ความตึงเครียดจาก audio cue |

### บทเรียนที่ได้ (Design Pillars ของ FISH UR FOOD)
1. **"กินเพื่อโต โตเพื่อครอง"** — ทุกการกัดต้องรู้สึกหนักแน่น (Hit-stop, shake, เลือด, เสียง) และการโตต้องเห็นผลทันที
2. **"ทุกการดำมีความหมาย"** — ทุกรอบต้องได้ของกลับ Hub (Pearls, Codex, Contracts) แม้จะตาย
3. **"ทะเลที่มีชีวิต"** — ฝูงปลาจำนวนมาก, เหตุการณ์สุ่ม, ไบโอมที่ต่างกันจริง, ความลึกที่น่ากลัว
4. **"สวยแบบมีเอกลักษณ์"** — Art direction อันดามัน (น้ำเทอร์ควอยซ์, หินปูนคาสต์, แสงลอดผิวน้ำ) ไม่ใช่ realistic เปล่าๆ
5. **"ฟังแล้วรู้สถานการณ์"** — เพลงเปลี่ยนตามอันตราย/Frenzy, เสียงเตือนนักล่า, ducking

---

## 2. เทียบสถานะปัจจุบัน (Scorecard 0–10)

| ด้าน | เกม AAA อ้างอิง | ของเราก่อนรอบนี้ | ช่องว่างหลัก |
|---|---|---|---|
| **Core Feel (กัด/ว่าย)** | 9 | **7** | มี Hit-stop/Shake/Biomechanics แล้ว แต่ยังไม่มี combo/flow state |
| **Progression / Retention** | 9 | **2** | ❌ ไม่มีระบบถาวร ตายแล้วไม่ได้อะไรกลับ — ปัญหาใหญ่ที่สุด |
| **Content (ปลา/แมพ/บอส)** | 8 | **4** | 3 สายพันธุ์, 2 แมพ, ไม่มีบอสมีชื่อ |
| **Discovery / Codex** | 8 | **3** | Codex เป็นแค่หน้าอ่าน ไม่มีการค้นพบ |
| **Graphics (สภาพแวดล้อม)** | 9 | **4** | ปลาดีขึ้นแล้ว แต่ **พื้นทราย/หิน/หญ้ายังดูเป็นของ placeholder** (หญ้าดำ หินก้อนกลม เนินทรายเรียบ) |
| **Lighting / Water** | 9 | **6** | Snell's window, god rays มีแล้ว ขาด volumetric/caustics คุณภาพสูง |
| **Audio / Music** | 9 | **4** | เพลงมีแค่ Hub, ในเกมเงียบ ไม่มี adaptive |
| **UX / Onboarding** | 8 | **6** | Hub สวยแล้ว แต่ไม่มี Tutorial, ไม่มีหน้าสรุปผลหลังดำ |
| **Tech / Perf / QA** | 8 | **7** | Smoke suite 13 ชุดดีมาก ขาด perf budget ทางการ |

### คำตัดสิน: แผนเดิม "ยังไม่พอ" สำหรับ AAA
แผน M0–M7 เดิมเน้น **ฝึกทีม + ส่งบิลด์ทดสอบ** ซึ่งดีสำหรับกระบวนการ แต่ **ไม่มีเสาหลักด้าน Retention และ Discovery เลย** (ไม่มี meta progression, ไม่มี contracts, ไม่มี adaptive music, ไม่มี codex discovery) และงานกราฟิกยังผูกกับ Unity pipeline ที่เลิกใช้แล้ว → ต้องเพิ่มชุดงาน **AAA Track** ด้านล่าง

---

## 3. AAA Track — งานที่เพิ่ม (เปิดเป็น GitHub Issues ป้าย `AAA`)

### Phase A · Retention Core (ทำในรอบนี้ทันที ✅)
| รหัส | Issue | งาน | แรงบันดาลใจ | ผลต่อผู้เล่น |
|---|---|---|---|---|
| AAA-01 | `#132` | **Feeding Frenzy Combo** — กัดต่อเนื่องสะสมคอมโบ ครบ 6 แต้มเข้า FRENZY 8 วิ (+50% ดาเมจ, +30% ความเร็ว, สตามินาไม่ลด) | Hungry Shark Gold Rush | flow state, ความมันตอนไล่ล่า |
| AAA-02 | `#133` | **Pearls + Evolution Lab** — สกุลเงินถาวร อัปเกรด 4 สายต่อสายพันธุ์ (Vitality / Jaw / Fins / Gills) สายละ 5 ขั้น | Maneater Evolutions, Dave the Diver | เหตุผลให้กลับมาเล่น |
| AAA-03 | `#134` | **Dive Contracts** — สัญญา 3 ข้อต่อรอบ (สุ่มตามวัน+สายพันธุ์) ให้ Pearls | Hungry Shark Missions | เป้าหมายระยะสั้นชัดเจน |
| AAA-04 | `#135` | **Dive Report** — หน้าสรุปหลังดำ: เวลา, ล่า, Stage สูงสุด, คอมโบสูงสุด, Pearls ที่ได้, Contracts | Dave the Diver, Subnautica | รู้สึก "ได้อะไรกลับมา" |
| AAA-05 | `#136` | **Codex Discovery** — ต้องว่ายเข้าใกล้สัตว์ก่อนถึงจะปลดล็อกข้อมูลใน Codex (+Pearls, แบนเนอร์ค้นพบ, % ความสมบูรณ์) | Subnautica Scanner, Endless Ocean | การสำรวจมีรางวัล |
| AAA-06 | `#137` | **Adaptive Music** — 3 เลเยอร์ (Explore / Danger / Frenzy) crossfade ตามสถานการณ์ + duck เมื่อมีนักล่า (ปิด `#61`, `#92`) | ABZÛ, Subnautica | อารมณ์ตามสถานการณ์ |
| AAA-07 | `#138` | **Interactive Tutorial** การดำครั้งแรก 6 ขั้น (ปิด `#49`) | มาตรฐาน AAA | ผู้เล่นใหม่กินได้ใน 2 นาที |
| AAA-08 | `#139` | **Photo Mode** — หยุดเวลา, กล้องอิสระ, ซ่อน HUD, ถ่ายภาพ | ABZÛ, Endless Ocean | แชร์ภาพ = การตลาดฟรี |

### Phase B · Visual Overhaul (ทำเสร็จและทดสอบบน GPU แล้ว ✅)
| รหัส | Issue | งาน | สถานะ |
|---|---|---|---|
| AAA-09 | `#140` | **Seabed Terrain Overhaul** — พื้นทะเล `181×181` (64,800 tris) ปั้นร่องน้ำ/หลุมกัดเซาะฐานหิน + VertexColor 3 เลเยอร์ (ทราย/เศษปะการัง/หินผา) | ✅ เสร็จแล้ว |
| AAA-10 | `#141` | **Hero Rock, Coral & Living Anemone Kit (Nanite)** — หินคาสต์ปัดฝุ่นทรายปะการัง + ปะการังเรืองแสงกลางคืน + ดอกไม้ทะเลขยับหนวดได้ (`anemone_cluster`) | ✅ เสร็จแล้ว |
| AAA-11 | `#142` | **Seagrass & Kelp Foliage** — แก้หญ้าดำ 100% เป็นหญ้าทะเลเขียวมรกต `TwoSidedFoliage` โปร่งแสง ไหวตามกระแสน้ำ (`UV.y` root-to-tip) | ✅ เสร็จแล้ว |
| AAA-12 | `#143` | **Volumetric Water Lighting & MPC** — `MPC_NurseryEnvironment` คุมแสงลำน้ำ Volumetric, Caustics, Snell's Window และ Marine Snow ตามความลึก/เวลา/คุณภาพ | ✅ เสร็จแล้ว |
| AAA-13 | `#144` | **Mass Boids Schools (800 ตัว)** — ฝูงปลา 800 ตัวใน 1 Draw Call (4 สายน้ำ ABZÛ) แหวกหลบผู้เล่นและฉลามได้แบบเรียลไทม์ + ปรับตาม Quality (300/550/800) | ✅ เสร็จแล้ว |
| AAA-14 | `#145` | **Day / Night + Bioluminescence** — รอบกลางวัน -> เย็นสีทอง -> กลางคืนเรืองแสง (ปะการัง/ดอกไม้ทะเล/หญ้า/ฝูงปลา/หิมะทะเลเรืองแสง + นักล่าดุขึ้น + โบนัสไข่มุก `+25%`) | ✅ เสร็จแล้ว |

### Phase C · Content & Depth (ทำเสร็จและทดสอบบน GPU แล้ว ✅)
| รหัส | Issue | งาน | สถานะ |
|---|---|---|---|
| AAA-15 | `#146` | **Apex Bounties (4 บอสประจำโซน)** — Old Scar (ฉลามแผลเป็น), Phantom (มอเรย์เรืองแสง), Ironjaw (บาราคูดาเกราะเหล็ก), Mangrove King (กะรังยักษ์) พร้อมเฉดเดอร์เฉพาะตัว, แพทเทิร์นโจมตี Multi-Dash, โหมดคลั่ง Enraged `<50% HP`, Boss HP Bar และรางวัล 150–250 Pearls + ส่วนลด Mutation `-25%` | ✅ เสร็จแล้ว |
| AAA-16 | `#147` | **New Biomes: Sunken Shipwreck & Mangrove Nursery** — แมพ 3 ซากเรืออับปาง 15.5ม. ว่ายลอดท้องเรือได้ + ตะเกียงเรือเรืองแสง + ไฟฉายชีวภาพใต้น้ำ และ แมพ 4 ป่าชายเลนอนุบาลรากโกงกางโค้งลอดได้ + ฝูงปลาวัยอ่อนหนาแน่น | ✅ เสร็จแล้ว |
| AAA-17 | `#148` | **Evolution Mutations (Cosmetic + Perk Sets)** — ชุดกลายพันธุ์ 3 แบบต่อสายพันธุ์ (Bio-Luminous / Armored Bone / Abyss Shadow) เปลี่ยนรูปลักษณ์สดบน GPU Shader พร้อมสกิลติดตัวเฉพาะทาง | ✅ เสร็จแล้ว |

### Phase D · Polish & Platform (ทำเสร็จและทดสอบบน GPU ครบ 17/17 ชุด — ปิดงาน AAA Track 21/21 สมบูรณ์ ✅ · commit `191be4b`)
| รหัส | Issue | งาน | สถานะ |
|---|---|---|---|
| AAA-18 | `#149` | **3D Spatial Audio + Biome Reverb** — ระบบเสียงสเตอริโอ 3 มิติพร้อมระยะห่าง/ITD ซ้าย-ขวา + เสียงก้อง 4 ไบโอม (Open Lagoon / Abyssal Trench / Shipwreck Cavern / Mangrove Shallows) + เสียงคำรามบอส | ✅ เสร็จแล้ว |
| AAA-19 | `#150` | **Full Gamepad UI Navigation + Haptics** — นำทางทุกเมนู (Hub / Loadout / Evolution / Codex / Trophy Room / Settings / Pause) ด้วย D-Pad/Stick/A/B/LB/RB + กรอบโฟกัสสีทอง + ระบบสั่นจอย Force Feedback ตอนกัด/ฆ่า/Frenzy/ปะทะบอส | ✅ เสร็จแล้ว |
| AAA-20 | `#151` | **Accessibility Options** — แท็บ Accessibility ใน Settings: โหมดตาบอดสี 3 แบบ (Protanopia / Deuteranopia / Tritanopia) จูนกล้องเรียลไทม์, ขนาดตัวอักษร UI (`90% / 100% / 116%`), ลดแสงกระพริบ/สั่นจอ 75%, และคำบรรยายเสียงเตือนทิศทาง `[< LEFT] / [RIGHT >]` | ✅ เสร็จแล้ว |
| AAA-21 | `#152` | **30 Achievements & Lifetime Career Stats** — ถ้วยรางวัล 30 รายการ (+20 Pearls/ถ้วย + Toast แจ้งเตือน) พร้อมหน้า Trophy Room & Career Stats 12 ช่อง และระบบเซฟสำรองอัตโนมัติ (`#47`) | ✅ เสร็จแล้ว |

---

## 4. ลำดับและเป้าหมายวัดผล

```mermaid
flowchart LR
    A["Phase A · Retention Core ✅"] --> B["Phase B · Visual Overhaul ✅"]
    B --> C["Phase C · Content and Bosses ✅"]
    C --> D["Phase D · Polish and Platform ✅"]
    D --> R["Playtest / Closed Beta (#40 #72 #95)"]
```

| KPI | เป้า |
|---|---|
| ผู้เล่นใหม่กินได้ครั้งแรก | ≤ 2 นาที (Tutorial) |
| เวลาเล่นต่อ session | ≥ 25 นาที (Meta loop + Contracts) |
| อยากกลับมาเล่นอีก | ≥ 4/5 คน (Playtest M1) |
| FPS | 60 @ 1080p เครื่องขั้นต่ำ (#93) |
| Codex completion เฉลี่ยหลัง 1 ชม. | ≥ 70% |
