# แผนพัฒนา FISH UR FOOD (`v0.1 → v1.0`)

แผนพัฒนาฉบับนี้เป็นแผนหลักบน **Unreal Engine 5.8 (Pure C++ `NurseryPreview`)** ที่เชื่อมตรงกับ [GitHub Milestones](https://github.com/dannypsx/fish-ur-food/milestones) โดยยึดกติกา **ทำและผ่าน QA Gate ให้จบทีละ Version/Phase 100% ก่อนขยับไป Phase ถัดไป**

> **วิสัยทัศน์หลักของเกม:** ล่า–กิน–เติบโต–สู้บอสเข้มข้น แต่ลงว่ายน้ำชิลๆ ล่าได้เรื่อยๆ ไม่ตันไม่น่าเบื่อหลังจบ (ทั้ง Dynamic Ocean Events, Apex Rebirth Prestige และโหมดสุดฮา **Leviathan Overgrowth** โตไร้เพดานจนตัวใหญ่คับทะเล!) ห่อหุ้มด้วยภาพ แสง และบรรยากาศระดับ ***Subnautica 2 × ABZÛ*** ทั้งใต้น้ำและเหนือน้ำ

---

## ตาราง Milestones (`v0.1 → v1.0`)

| Version / Phase | สถานะ | ขอบเขตงานหลัก | GitHub Milestone & Issues |
|---|---|---|---|
| **v0.1 · Phase 0** — Baseline Checkpoint & Title Polish | ✅ เสร็จแล้ว (`2fa23c3`) | ล้างไฟล์/Branch Unity เก่า 100%, ส่งมอบ Organic Contextual Gameplay HUD + Frameless Title Screen (`0.88` contrast), ตรวจ EN/TH GPU + 17/17 Smoke | [Milestone #9](https://github.com/dannypsx/fish-ur-food/milestone/9) (`#153`–`#154`) |
| **v0.2 · Phase 1** — Core Feel, Biteable MassBoids, Fish Swim & Smart AI | ✅ เสร็จแล้ว (`e28c017`) | กัด `MassBoids` ได้ทุกตัว + Magnetic Aim-Assist, ยกเครื่องแอนิเมชันว่าย (`UNurseryFishAnimInstance` + Burst-and-Coast + WPO ชีววิทยา), AI ปลาตามชีววิทยาจริง (Depth-Stratified + State Machine), AI-vs-AI + Anti-Gank + Stage 1→4 Pacing · **Gate: 18/18 Smoke PASS** | [Milestone #10](https://github.com/dannypsx/fish-ur-food/milestone/10) (`#155`–`#159`) |
| **v0.3 · Phase 2** — 260m Ocean Bay, Pure Momentum Surface Swim & Breach Jump | ✅ เสร็จแล้ว (`7b38809`) | ขยายอ่าวเป็น **`260×260 ม.` (รัศมี 130 ม. · ใหญ่กว่าเดิม 11 เท่า · 3 โซนความลึก 4–28 ม.)** + กระแสน้ำอุ่นแทนกำแพงล่องหน, `SampleWaterSurfaceZ` 3-Wave Gerstner, `SurfaceSkim` (+25% Stamina), กระโดด **Pure Momentum `2.5–3.8 ม.`** (3 สายพันธุ์ + คาบเหยื่อกระโดด + หลุดล็อกนักล่ากลางอากาศ), Spear Re-Entry + Porpoise Chain `x3` (คง Combo Timer), เกราะกันเกยตื้น `FCoastalExclusionZone` 100% · **Gate: 19/19 Smoke PASS** | [Milestone #11](https://github.com/dannypsx/fish-ur-food/milestone/11) (`#160`–`#164`) |
| **v0.4 · Phase 3** — Dual-Sided Ocean Surface, Camera-Eye & *Subnautica 2* Rendering | ✅ เสร็จแล้ว (`241ae81`) | `SM_OceanSurfaceGrid` (ขอบฟ้า 550 ม., 24k tris) + ผิวน้ำ Gerstner 2 ด้าน (Snell's Window + Fresnel เทอร์ควอยซ์ + Sun Glitter + ฟองริมเกาะ), `CameraEyeZ` สลับ 2 โลก (`±6 cm` Hysteresis, `0.08s`), `AVolumetricCloud` 4 บีโอม + `USkyAtmosphere` Day/Dusk/Night, Real RGB Caustics Light Function, Adaptive-Clarity Beer-Lambert PP + Wet Lens, เกล็ดเปียกวาว (`WetSheen`) + Backlit Fin Subsurface + Lumen Biolum · **Gate: 19/19 Smoke + Full Cook PASS** | [Milestone #12](https://github.com/dannypsx/fish-ur-food/milestone/12) (`#165`–`#169`) |
| **v0.5 · Phase 4** — Above-Water Andaman Archipelago & 3-Layer Title Diorama | ✅ เสร็จแล้ว (`595548c`) | สร้าง & Import **9 ประเภท (11 โมเดล Nanite-grade) เหนือน้ำ** + 8 PBR/Wind/Wing WPO Shaders (`/Game/Imported/Surface/`), วงแหวนหมู่เกาะ 360° รอบอ่าว 260 ม. ครบ 4 แผนที่ (Lagoon หมู่เกาะพีพี/สันทราย/มะพร้าว, Abyss เสาหินบะซอลต์, Shipwreck เสากระโดงเรือ+ใบเรือสะบัดลม, Mangrove เรือนยอดโกงกาง) + ซิงก์ `FCoastalExclusionZone` 100% + ฝูงนก `MassSeabirds` 48 ตัว + ฉากหลังหน้า Title แบบ **3-Layer Coral Diorama** · **Gate: 19/19 Smoke (`vista4Biomes=1`) + 4-Biome GPU PASS** | [Milestone #13](https://github.com/dannypsx/fish-ur-food/milestone/13) (`#170`–`#173`) |
| **v0.6 · Phase 5** — Niagara GPU Fluid VFX & Dual-Medium Audio | ✅ เสร็จแล้ว | เปิดปลั๊กอิน **Niagara** สร้าง 6 ระบบ GPU Stateless VFX + 6 Custom Shaders (`/Game/Imported/VFX/`: `NS_SurfaceBreachBurst`, `NS_AirborneDropletTrail`, `NS_SplashReentryCrown`, `NS_TailBubbleRibbon`, `NS_MarineSnowPlankton`, `NS_CombatBloodScaleBurst`) + แพลงก์ตอนเรืองแสง **2,048 GPU Cards** (ปลดระวางลูกบอล Sphere เดิม 100%) + ระบบเสียง 2 โลกแบบ **Dramatic Relief** (Channel 6 คลื่น/ลม/นก + Music LPF เปิดโล่ง `0.18s` + 5 Surface SFX + Dynamic Kaiju Bass Scaling + Haptics/Subtitles EN/TH) · **Gate: 19/19 Smoke (`vfxAudio5=1`) + Real-GPU 65–85 FPS PASS** | [Milestone #14](https://github.com/dannypsx/fish-ur-food/milestone/14) (`#174`–`#177`) |
| **v0.7 · Phase 6** — Leviathan Overgrowth, Studio Photo Mode & Unified Fantasy UI | 🔜 ถัดไป | โหมดฮาไร้เพดาน **Leviathan Overgrowth** (โตทะลุ Stage 4 จนตัวใหญ่คับทะเลตาย!) + Apex Rebirth Prestige, **Studio Photo Mode** (กลางอากาศ + สลับ Day/Dusk/Night + FOV), แปลงเมนูย่อยทุกหน้าเป็น Fantasy Soft Ocean 100% + Breach Whisper · **Final Dev Gate: 20/20 Smoke + 60 FPS High 1280×720** | [Milestone #15](https://github.com/dannypsx/fish-ur-food/milestone/15) (`#178`–`#182`) |
| **v1.0 · Phase 7** — Beta, Legal & Windows Release | ⏳ รอ Phase 6 | ตรวจเครื่องหมายการค้าและทะเบียนสิทธิแอสเซ็ต/AI, Crash log & Bug report, Closed Beta, ปรับบาลานซ์และเฟรมเรตขั้นสุดท้าย, คลิปตัวอย่าง, แพ็กบิลด์ Windows ส่งทีมและแพตช์แรก | [Milestone #16](https://github.com/dannypsx/fish-ur-food/milestone/16) (`#18, #19, #21, #87, #93, #95–#97, #99–#103`) |

---

## กติกา QA Gate ประจำทุก Phase (ห้ามข้าม!)
1. **Clean UE 5.8 Compile:** `BUILD_EXIT=0` ไร้ warning shadowing (`C4458`)
2. **Automated Smoke Suites:** `SMOKE_EXIT=0` ผ่านครบทุก Suite ของเฟสนั้น (`17/17` → `18/18` → `19/19` → `20/20`)
3. **Real-GPU Visual Audit (EN + ไทย):** จับภาพจริง `1280×720` ทั้งภาษาอังกฤษและภาษาไทย ตรวจด้วยตาเปล่าว่าไม่มีสระ/วรรณยุกต์ไทยซ้อน ไม่มี artifact แสง/เงา และเฟรมเรตเข้าเป้า
4. **Git & GitHub Sync:** Commit & Push เฉพาะไฟล์สะอาดขึ้น `main` และปิด Issues + Milestone ของ Phase ปัจจุบันให้ครบก่อนเริ่ม Phase ถัดไป
