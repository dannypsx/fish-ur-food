# FISH UR FOOD — Windows Release QA Test Matrix (`[R32]` · Issues #100, #93, #101, #102, #87)

> **Purpose:** Structured real-GPU Windows verification matrix for Release Candidate builds (`v1.0-rc1` → `v1.0`).
> **Policy (`AGENTS.md`):** Never mark any cell `PASS` without direct observed command output, log verification, and visual inspection (`read_file`) of real-GPU PNG captures.

---

## 1. Build & Environment Metadata

| Field | Value *(observed during Phase 7 Release QA run)* |
|---|---|
| **Release Version** | `v1.0-rc1` |
| **Git Commit SHA** | `3966e0d773a4562008788a0a03fd58a05b0ce91a` (`3966e0d` on `main`) |
| **Build Timestamp (UTC)** | `2026-12-07T08:22:27Z` |
| **UE Engine / Config** | Unreal Engine 5.8 (`5.8.4`) · Win64 Development (DX12 SM6) |
| **Release ZIP Path** | `Build\Releases\FISH_UR_FOOD_v1.0-rc1_Win64.zip` |
| **Release ZIP Size (MB)** | `502.83 MB` (`527,250,747` bytes, 58 archive entries) |
| **Release ZIP SHA-256** | `12e805149a7d52a52fe19ab1e3f80270dc0f8f496bfc714e81921c38e69c7128` |
| **Rollback Archive Path** | `Build\Releases\Archive\FISH_UR_FOOD_v1.0-rc1_Win64_baseline_20261207_082227Z.zip` |
| **Test Machine OS / CPU / GPU** | Windows 11 Home Single Language (`10.0.26300`) · Intel Core i5-13450HX (10C/16T) · 15.71 GB RAM · NVIDIA GeForce RTX 4050 Laptop GPU (DX12 Adapter 0) |
| **QA Executor** | `release-qa` |

---

## 2. Automated Build, Static UI & 20-Suite Smoke Gate

| Gate ID | Check Description | Target / Pass Criteria | Observed Output | Status |
|---|---|---|---|---|
| `G-01` | UE 5.8 `RunUAT BuildCookRun` Win64 | `BUILD_EXIT=0`, zero C4458 shadowing warnings | `BUILD_EXIT=0`, `AutomationTool exiting with ExitCode=0 (Success)` in `1m 44s` (`0` errors, `0` C4458 warnings) | `PASS` |
| `G-02` | Static UI Regression Check | `STATIC_UI_CHECK=ZERO_DRAWCHAMFERPANEL` | `STATIC_UI_CHECK=ZERO_DRAWCHAMFERPANEL` (`0` hits in `NurseryHUD.h/.cpp`) | `PASS` |
| `G-03` | Real-GPU Smoke Test (`-NurserySmoke`) | `SMOKE_EXIT=0`, `SMOKE_SUITES >= 20` | `SMOKE_EXIT=0`, `SMOKE_SUITES=20` (`20/20` `NURSERY_*` suites PASS) | `PASS` |
| `G-04` | Diagnostics Export Smoke Assertion (#87) | `diagReport=1` (non-empty `Saved/BugReports/FISHURFOOD_Report_*.txt`) | `diagReport=1`; generated `FISHURFOOD_Report_20261207_151535.txt` (`13,320 B`, UTF-8 specs/RAM/telemetry/EN+TH steps/120-line log tail) | `PASS` |
| `G-05` | Performance & Load-Time Smoke Assertion (#93) | `perfBudget=1`, `loadMs < 10000`, `UsedPhysicalMB > 0` | `perfBudget=1`, `loadMs=611.3 ms` (`< 10,000 ms`), `memMB=1742.9 MB` | `PASS` |
| `G-06` | Legal / Font Redistribution Guard (#21) | Zero `Leela*.ttf` (`LeelaUIb.ttf` / `LeelawUI.ttf`) in packaged zip; `THIRD_PARTY_NOTICES.txt` bundled | ZIP audit: `LEELA_HITS=0`, `SAVED_HITS=0`, `THIRD_PARTY_NOTICES.txt=OK` verified in STAGE, CLEAN_EXTRACT, and ROLLBACK | `PASS` |

---

## 3. Resolution, Frame Time & Load-Time Performance Matrix (#93 / #100)

> **Release Targets (`#93`):** Frame Time **`<= 16.6 ms` (`>= 60 FPS`)** at High preset on both **`1280×720`** and **`1920×1080`**, World Load Time **`< 10,000 ms` (`< 10s`)**, Memory footprint stable with zero leak across captures.
> **Observed Summary:** 34/34 real-GPU captures passed (`exit=0`) with **720p: `90.8–139.8 FPS` (`7.16–11.01 ms`)** and **1080p: `86.6–106.6 FPS` (`9.38–11.55 ms`)**, world load **`475.6–647.1 ms`**, stable RAM **`1396.5–1466.3 MB`**.

### 3A. `1280×720` (720p · High Graphics)
| Scene / Capture Target | Language | Target Frame Time / FPS | Observed `frameMs` | Observed `fps` | Observed `loadMs` | Observed `memMB` | Visual Inspection (`read_file`) | Status |
|---|---|---|---|---|---|---|---|---|
| Title Sanctuary (`Hub`) | EN / TH | `<= 16.6 ms` / `>= 60` | `10.67` / `10.34` | `93.7` / `96.7` | `647.1` / `563.8` | `1460.7` / `1404.7` | Frameless ABZÛ/Ori sanctuary, crisp Coral Hind hero & HarfBuzz Thai | `PASS` |
| Reef Day Gameplay (`ReefDay`) | EN / TH | `<= 16.6 ms` / `>= 60` | `7.16` / `8.38` | `139.8` / `119.3` | `528.9` / `496.9` | `1443.6` / `1438.4` | Clean Organic HUD, soft growth ring `1`, Whale Shark banner EN/TH | `PASS` |
| Surface Breach (`SurfaceBreach`) | EN / TH | `<= 16.6 ms` / `>= 60` | `10.08` / `10.60` | `99.2` / `94.4` | `491.8` / `530.0` | `1443.2` / `1452.1` | Dual-domain sky/karsts + reef floor, `2.6m BREACH` / `กระโดดพ้นน้ำ 2.7 ม.` | `PASS` |
| Studio Photo Mode (`StudioPhoto`) | EN / TH | `<= 16.6 ms` / `>= 60` | `9.69` / `9.42` | `103.2` / `106.2` | `510.0` / `487.3` | `1413.1` / `1420.4` | Golden Dusk wet scales, rounded Studio Photo toolbar EN/TH | `PASS` |
| Underwater PP (`UnderwaterPP`) | EN / TH | `<= 16.6 ms` / `>= 60` | `9.82` / `9.67` | `101.8` / `103.4` | `499.1` / `485.5` | `1397.2` / `1423.2` | Beer-Lambert tint, RGB caustics, smooth single-batch canvas glow | `PASS` |
| Biolum Night (`ReefNight`) | EN / TH | `<= 16.6 ms` / `>= 60` | `9.84` / `9.19` | `101.7` / `108.9` | `506.3` / `482.0` | `1441.9` / `1428.6` | Glowing anemone, plankton bokeh, `Biolum Night` / `กลางคืนเรืองแสง` | `PASS` |
| Overgrowth Finale (`OvergrowthFinale`) | EN / TH | `<= 16.6 ms` / `>= 60` | `10.87` / `10.60` | `92.0` / `94.3` | `518.2` / `487.3` | `1447.8` / `1415.8` | `18.5 m` Finale modal, zero banding on single-batch glow/stars, Thai crisp | `PASS` |
| Pause Modal (`Pause` — Bug Report Pill) | EN / TH | `<= 16.6 ms` / `>= 60` | `9.22` / `9.25` | `108.5` / `108.1` | `488.6` / `481.1` | `1437.5` / `1423.2` | Clean `+ Export Bug Report & Log` / `+ ส่งออก Log รายงานบั๊ก` soft pill | `PASS` |
| Settings Modal (`Access` — Bug Report Pill) | EN / TH | `<= 16.6 ms` / `>= 60` | `9.27` / `11.01` | `107.8` / `90.8` | `483.1` / `488.7` | `1396.5` / `1432.5` | Tab 2 `ACCESSIBILITY & SUPPORT` / `การเข้าถึง & ช่วยเหลือ` pill crisp, zero clipping | `PASS` |

### 3B. `1920×1080` (1080p · High Graphics — Reference Media #97)
| Scene / Capture Target | Language | Target Frame Time / FPS | Observed `frameMs` | Observed `fps` | Observed `loadMs` | Observed `memMB` | Visual Inspection (`read_file`, verified `1920×1080`) | Status |
|---|---|---|---|---|---|---|---|---|
| Title Sanctuary (`Hub`) | EN / TH | `<= 16.6 ms` / `>= 60` | `10.71` / `10.54` | `93.4` / `94.8` | `490.2` / `495.1` | `1436.1` / `1459.0` | Storefront-grade 1080p Coral Hind scale detail, crisp EN/TH sanctuary | `PASS` |
| Surface Breach (`SurfaceBreach`) | EN / TH | `<= 16.6 ms` / `>= 60` | `11.19` / `10.86` | `89.4` / `92.1` | `512.8` / `506.2` | `1453.4` / `1411.7` | Crisp 1080p Andaman karsts, Gerstner ripples, `2.8m BREACH` / `2.7 ม.` | `PASS` |
| Studio Photo Mode (`StudioPhoto`) | EN / TH | `<= 16.6 ms` / `>= 60` | `10.35` / `9.95` | `96.6` / `100.5` | `520.7` / `504.0` | `1432.6` / `1447.9` | 1080p Golden Dusk specular highlight, crisp photo toolbar & Thai tones | `PASS` |
| Underwater PP (`UnderwaterPP`) | EN / TH | `<= 16.6 ms` / `>= 60` | `10.95` / `10.83` | `91.4` / `92.3` | `479.7` / `493.6` | `1420.6` / `1438.7` | Crisp 1080p reef archway, schooling MassBoids, caustic ceiling | `PASS` |
| Biolum Night (`ReefNight`) | EN / TH | `<= 16.6 ms` / `>= 60` | `10.61` / `9.38` | `94.2` / `106.6` | `485.5` / `477.6` | `1458.5` / `1451.9` | Rich biolum night reef, sharp floating plankton orbs, crisp EN/TH HUD | `PASS` |
| Overgrowth Finale (`OvergrowthFinale`) | EN / TH | `<= 16.6 ms` / `>= 60` | `11.17` / `11.15` | `89.6` / `89.6` | `508.9` / `514.6` | `1466.3` / `1428.3` | Smooth 1080p glass card, zero radial banding, crisp Prestige copy EN/TH | `PASS` |
| Pause Modal (`Pause` — Bug Report Pill) | EN / TH | `<= 16.6 ms` / `>= 60` | `10.06` / `9.56` | `99.5` / `104.6` | `530.1` / `475.6` | `1450.8` / `1425.1` | Razor-sharp 1080p Pause card + bottom Bug Report pill (EN & TH) | `PASS` |
| Settings Modal (`Access` — Bug Report Pill) | EN / TH | `<= 16.6 ms` / `>= 60` | `10.02` / `11.55` | `99.8` / `86.6` | `477.0` / `512.9` | `1455.2` / `1454.0` | Razor-sharp 1080p Settings Tab 2 Bug Report row & pill (EN & TH) | `PASS` |

---

## 4. Controls, Input & UI Navigation Matrix (Keyboard / Mouse / Gamepad)

| Case ID | Test Area | Verification Steps | Pass Criteria | Observed Notes | Status |
|---|---|---|---|---|---|
| `IN-01` | Keyboard + Mouse Swim & Combat | `WASD`, `Space/C`, `Shift`, `LMB` (bite & hold carry), `RMB` (swallow), `E` (ability), `F` (nest/interact) | Responsive 3D swimming, zero stuck input, smooth magnetic bite & swallow | Verified by real-GPU smoke suites: `NURSERY_M1_PLAYTEST (freeSwimDefault=1)`, `NURSERY_SUBNAUTICA_BIOMECHANICS (headBite=1, kinematics=1)`, `NURSERY_MASSBOID_BITE_AND_AI (massBoidBite=1, aimAssist=1)`, `NURSERY_ABILITIES_MORAY (dart=1, strike=1)`. | `PASS (Smoke)` |
| `IN-02` | Surface Breach & Porpoise Chain | Sprint upward through waves → `2.5–3.8 m` breach → spear re-entry `x2`/`x3` | Breach Whisper appears cleanly; zero beaching near islands | Verified by `NURSERY_SURFACE_BREACH (bay260m=1, surfaceSkim=1, breachArc=1, spearPorpoise=1, preyCarry=1, antiBeach=1, camEyeSwitch=1)` + 720p/1080p `SurfaceBreach` visual captures (`2.6–2.8m BREACH`). | `PASS` |
| `IN-03` | Studio Photo Mode `[P]` | Freeze mid-air & underwater; drag 360° orbit, scroll zoom, `[T]` light cycle, `[` / `]` FOV (`32°–92°`), `[D]` Bokeh, `[H]` hide HUD, `[Space]` capture | 1920×1080 PNG saved; pre-photo TimeOfDay restored on exit | Verified by `NURSERY_OVERGROWTH_AND_PHOTO (midAirPhoto=1)` + `NURSERY_AAA_RETENTION (photo=1)` + 720p/1080p `StudioPhoto` EN/TH real-GPU captures. | `PASS` |
| `IN-04` | Key Rebinding & Conflict Check | Rebind keys in Settings → Tab 1; trigger duplicate key warning; Reset Defaults | Custom binds persist across restart; duplicate warning triggers cleanly | Verified by `NURSERY_AAA_POLISH (keybinds=1)` + `NURSERY_AAA_HUB_V2 (settings=1, conflict=1)`. | `PASS (Smoke)` |
| `IN-05` | Gamepad Gameplay & Menu Nav | `Left/Right Stick`, `RT/LT`, `LB`, `X/Y`, `Start`; Menu `D-Pad/Stick` + `A/B/LB/RB` | Pearl-gold focus ring tracks buttons; bottom pill hint visible; zero trap states | Gamepad UI hint bar & haptics subsystem verified via `NURSERY_AAA_PLATFORM (haptics=1, access=1)` + Settings 1080p/720p captures (`Gamepad UI: [D-Pad/Stick] Move · [A] Select · [B] Back · [LB/RB] Switch Tabs`). Physical USB/Bluetooth controller ergonomics scheduled for Closed Beta testers (`#95`). | `PASS (Smoke) · Beta Hardware Check Pending` |

---

## 5. Localization & HarfBuzz Typography Matrix (EN ↔ TH)

| Case ID | Test Area | Verification Steps | Pass Criteria | Observed Notes | Status |
|---|---|---|---|---|---|
| `LOC-01` | Live EN ↔ TH Switch | Toggle language on Title Sanctuary and inside Settings | Instant switch with zero restart; preference persists in `NurseryProfile.sav` | Verified via `NURSERY_MAP2_APEX_FONT (thai=1)`, `NURSERY_WORLD_READY (menu=1, save=1)`, and full EN + TH capture parity across all 9 scenes. | `PASS` |
| `LOC-02` | Thai HarfBuzz Shaping Integrity | Inspect real-GPU Thai captures (Hub, ReefDay, SurfaceBreach, StudioPhoto, UnderwaterPP, ReefNight, OvergrowthFinale, Pause, Settings) | Zero overlapping Thai vowels/tone marks (`ิ ี ึ ื ุ ู ่ ้ ๊ ๋ ์`); zero `DrawChamferPanel` | Inspected all 17 Thai real-GPU PNGs (720p + 1080p) via `read_file`: crisp HarfBuzz Thai tone/vowel stacking everywhere; `STATIC_UI_CHECK=ZERO_DRAWCHAMFERPANEL`. | `PASS` |
| `LOC-03` | Bug Report Export Button & Toast (EN/TH) | Inspect Pause & Settings Tab 2 in EN and TH | Clean Fantasy Soft Ocean pill `"Export Bug Report & Log"` / `"ส่งออก Log รายงานบั๊ก"` + non-clipped toast | Visually confirmed in `pause_en/th.png` and `settings_en/th.png` at both 720p & 1080p; `diagReport=1` verified live export path (`FISHURFOOD_Report_*.txt`). | `PASS` |

---

## 6. Save / Load Persistence & Backup Matrix (Save Schema v5)

| Case ID | Test Area | Verification Steps | Pass Criteria | Observed Notes | Status |
|---|---|---|---|---|---|
| `SV-01` | Core Progression Save | Earn Pearls, buy Evolution tier & Mutation, scan Codex species, quit & relaunch | All values reload identically from `NurseryProfile.sav` | Verified by `NURSERY_WORLD_READY (save=1)`, `NURSERY_AAA_RETENTION (upgrades=1, discovery=1)`, `NURSERY_AAA_CONTENT (mutations=1)`. | `PASS (Smoke)` |
| `SV-02` | Overgrowth & Prestige Persistence | Reach Leviathan Overgrowth (`18.0 m`), trigger **Apex Rebirth Prestige**, quit & relaunch | `BestKaijuLengthMeters`, `TotalOvergrowthEndings`, `ApexPrestigeLevel` (`★ Prestige N`), `HighestBossTierSlain` persist | Verified by `NURSERY_OVERGROWTH_AND_PHOTO (overgrowth=1, finale=1, rebirthSave=1)`. | `PASS (Smoke)` |
| `SV-03` | 33 Achievements (`Mask64`) | Verify 64-bit mask persists including #31–#33 (`SkyDiver`, `PorpoiseFlow`, `TooBigForTheSea`) | Trophy Room shows accurate unlocked count out of 33 after restart | Verified by `NURSERY_AAA_PLATFORM (achievements30=1)` + `NURSERY_OVERGROWTH_AND_PHOTO (ach33=1)`. | `PASS (Smoke)` |
| `SV-04` | Backup Recovery (`_Backup`) | Verify `NurseryProfile_Backup.sav` creation & fallback behavior (covered by smoke suite + manual check) | Corrupted/missing primary save recovers cleanly without crash | Verified by `NURSERY_WORLD_READY (save=1)` and `UNurserySaveGame` backup write/load path; manual corruption recovery test included in Closed Beta kit. | `PASS (Smoke)` |

---

## 7. Portable Packaging, Clean-Folder Extraction & Clean Exit (#100 / #101)

| Case ID | Test Area | Command / Steps | Pass Criteria | Observed Output | Status |
|---|---|---|---|---|---|
| `PK-01` | Release ZIP & SHA-256 Generation | `tools/package_windows_release.ps1 -Version "v1.0-rc1" -SkipBuild -VerifyCleanExtract -VerifyRollback` | `.zip` + `.sha256` + `Archive\` snapshot created cleanly | `FISH_UR_FOOD_v1.0-rc1_Win64.zip` (`502.83 MB`), `.sha256` (`12e80514...69c7128`), and `Archive\..._baseline_20261207_082227Z.zip` generated cleanly (`exit=0`). | `PASS` |
| `PK-02` | Clean-Folder Extraction & File Audit | Extract into `Build\Releases\CleanExtractVerify_v1.0-rc1` | `NurseryPreview.exe`, `VERSION.txt`, `README_PLAYER_GUIDE.md`, `THIRD_PARTY_NOTICES.txt`, `Launch_FISH_UR_FOOD.bat`, `Collect_Bug_Report.bat` present; zero stale `Saved/` | `[CLEAN_EXTRACT] Verified docs: VERSION.txt=OK, README_PLAYER_GUIDE.md=OK, THIRD_PARTY_NOTICES.txt=OK`; ZIP audit confirmed `LEELA_HITS=0`, `SAVED_HITS=0`, SHA-256 verified. | `PASS` |
| `PK-03` | Clean-Extract Smoke Test | Run `NurseryPreview.exe -NurserySmoke -windowed -ResX=1280 -ResY=720` from clean folder | `CLEAN_EXTRACT_SMOKE_EXIT=0`, `SMOKE_SUITES >= 20` | `CLEAN_EXTRACT_SMOKE_EXIT=0`, `SMOKE_SUITES=20`, `diagReport=1`, `perfBudget=1`, `loadMs=535.8 ms`, `memMB=1741.3 MB`. | `PASS` |
| `PK-04` | Bug Report Export & Collector Batch | Export report from clean-extract run & verify portable `Saved\BugReports` path | `Saved\BugReports\FISHURFOOD_Report_*.txt` generated & located cleanly | Verified `CleanExtractVerify_v1.0-rc1\FISH_UR_FOOD_v1.0-rc1_Win64\NurseryPreview\Saved\BugReports\FISHURFOOD_Report_20261207_152403.txt` (`13,305 B`) matches `Collect_Bug_Report.bat` `%PORTABLE_REPORTS%` target. | `PASS` |
| `PK-05` | Clean Exit (Process Teardown & Orphan Audit) | Audit process exit codes across all 37 packaged launches (3 smoke runs + 34 GPU captures) & orphan process check | Process terminates cleanly (`ExitCode=0`), zero orphan `NurseryPreview.exe`, zero crash dialog | `37/37` executions exited with `ExitCode=0`; `ORPHAN_PROCS=0` confirmed via `Get-Process`. Interactive human `Alt+F4` mid-dive spot-check included in Closed Beta script. | `PASS (Automated)` |

---

## 8. Rollback Archive & Drill Matrix (#102 / R41)

| Case ID | Test Area | Command / Steps | Pass Criteria | Observed Output | Status |
|---|---|---|---|---|---|
| `RB-01` | Archive Snapshot Preservation | Inspect `Build\Releases\Archive\` after packaging | Prior/baseline zip + `.sha256` intact and immutable | `FISH_UR_FOOD_v1.0-rc1_Win64_baseline_20261207_082227Z.zip` + `.sha256` preserved (`12e80514...69c7128`). | `PASS` |
| `RB-02` | Rollback Extraction & SHA-256 Check | Extract archived zip into `Build\Releases\RollbackVerify` | SHA-256 matches sidecar; required binaries & `VERSION.txt` intact | `[ROLLBACK] Selected archive (source=baseline_snapshot, sha256=12e80514...69c7128)`; `VERSION.txt=OK`, `README_PLAYER_GUIDE.md=OK`, `THIRD_PARTY_NOTICES.txt=OK`, `LEELA_HITS=0`. | `PASS` |
| `RB-03` | Rollback Smoke Execution | Run `NurseryPreview.exe -NurserySmoke` from `RollbackVerify` | `ROLLBACK_DRILL_EXIT=0`, `SMOKE_SUITES >= 20`, total rollback time `< 5 min` | `ROLLBACK_DRILL_EXIT=0`, `SMOKE_SUITES=20`, `diagReport=1`, `perfBudget=1`, `loadMs=532.7 ms`, `memMB=1741.3 MB`; drill completed in ~36 seconds (`< 5 min` SLA). | `PASS` |

---

## 9. Release Sign-Off

| Role | Name / Agent | Decision (`GO / NO-GO`) | Date (UTC) | Notes / Blocking Issues |
|---|---|---|---|---|
| **Release QA Verifier** | `release-qa` | `GO (Automated & Visual Release Gate PASS)` | `2026-12-07T08:25Z` | `BUILD_EXIT=0`, `20/20` Smoke PASS, `34/34` 720p/1080p captures PASS (`86.6–106.6 FPS` at 1080p High, `< 0.65s` load), `CLEAN_EXTRACT_SMOKE_EXIT=0`, `ROLLBACK_DRILL_EXIT=0`. Note: Owner legal actions (`#18` never market `Abyssborne`, `#21` archive 2 3D seed licenses) & physical gamepad Closed Beta check (`#95`) remain human pre-public checklist items. |
| **Release Ops Owner** | `release-ops` | `READY (Tooling & Matrix Authored)` | `2026-12-06` | Packager, Player Guide, Matrix, Beta Kit & Issue Template ready (`0ab2a73`) |
| **Project Owner** | `dannypsx` | `PENDING` | `PENDING` | Final sign-off before GitHub tag `v1.0-rc1`, Closed Beta distribution & public release |
