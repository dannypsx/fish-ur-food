# FISH UR FOOD — Windows Release QA Test Matrix (`[R32]` · Issues #100, #93, #101, #102, #87)

> **Purpose:** Structured real-GPU Windows verification matrix for Release Candidate builds (`v1.0-rc1` → `v1.0`).
> **Policy (`AGENTS.md`):** Never mark any cell `PASS` without direct observed command output, log verification, and visual inspection (`read_file`) of real-GPU PNG captures.

---

## 1. Build & Environment Metadata

| Field | Value *(populate during QA run)* |
|---|---|
| **Release Version** | `v1.0-rc1` |
| **Git Commit SHA** | `PENDING_QA` |
| **Build Timestamp (UTC)** | `PENDING_QA` |
| **UE Engine / Config** | Unreal Engine 5.8 · Win64 Development (DX12 SM6) |
| **Release ZIP Path** | `Build\Releases\FISH_UR_FOOD_v1.0-rc1_Win64.zip` |
| **Release ZIP Size (MB)** | `PENDING_QA` |
| **Release ZIP SHA-256** | `PENDING_QA` |
| **Rollback Archive Path** | `PENDING_QA` |
| **Test Machine OS / CPU / GPU** | `PENDING_QA` |
| **QA Executor** | `release-qa` |

---

## 2. Automated Build, Static UI & 20-Suite Smoke Gate

| Gate ID | Check Description | Target / Pass Criteria | Observed Output | Status |
|---|---|---|---|---|
| `G-01` | UE 5.8 `RunUAT BuildCookRun` Win64 | `BUILD_EXIT=0`, zero C4458 shadowing warnings | `PENDING_QA` | `PENDING` |
| `G-02` | Static UI Regression Check | `STATIC_UI_CHECK=ZERO_DRAWCHAMFERPANEL` | `PENDING_QA` | `PENDING` |
| `G-03` | Real-GPU Smoke Test (`-NurserySmoke`) | `SMOKE_EXIT=0`, `SMOKE_SUITES >= 20` | `PENDING_QA` | `PENDING` |
| `G-04` | Diagnostics Export Smoke Assertion (#87) | `diagReport=1` (non-empty `Saved/BugReports/FISHURFOOD_Report_*.txt`) | `PENDING_QA` | `PENDING` |
| `G-05` | Performance & Load-Time Smoke Assertion (#93) | `perfBudget=1`, `loadMs < 10000`, `UsedPhysicalMB > 0` | `PENDING_QA` | `PENDING` |
| `G-06` | Legal / Font Redistribution Guard (#21) | Zero `Leela*.ttf` (`LeelaUIb.ttf` / `LeelawUI.ttf`) in packaged zip; `THIRD_PARTY_NOTICES.txt` bundled | `PENDING_QA` | `PENDING` |

---

## 3. Resolution, Frame Time & Load-Time Performance Matrix (#93 / #100)

> **Release Targets (`#93`):** Frame Time **`<= 16.6 ms` (`>= 60 FPS`)** at High preset on both **`1280×720`** and **`1920×1080`**, World Load Time **`< 10,000 ms` (`< 10s`)**, Memory footprint stable with zero leak across captures.

### 3A. `1280×720` (720p · High Graphics)
| Scene / Capture Target | Language | Target Frame Time / FPS | Observed `frameMs` | Observed `fps` | Observed `loadMs` | Observed `memMB` | Visual Inspection | Status |
|---|---|---|---|---|---|---|---|---|
| Title Sanctuary (`Hub`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Reef Day Gameplay (`ReefDay`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Surface Breach (`SurfaceBreach`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Studio Photo Mode (`StudioPhoto`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Underwater PP (`UnderwaterPP`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Biolum Night (`ReefNight`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Overgrowth Finale (`OvergrowthFinale`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Pause Modal (`Pause` — Bug Report Pill) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Settings Modal (`Access` — Bug Report Pill) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |

### 3B. `1920×1080` (1080p · High Graphics — Reference Media #97)
| Scene / Capture Target | Language | Target Frame Time / FPS | Observed `frameMs` | Observed `fps` | Observed `loadMs` | Observed `memMB` | Visual Inspection | Status |
|---|---|---|---|---|---|---|---|---|
| Title Sanctuary (`Hub`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Surface Breach (`SurfaceBreach`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Studio Photo Mode (`StudioPhoto`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Underwater PP (`UnderwaterPP`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Biolum Night (`ReefNight`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Overgrowth Finale (`OvergrowthFinale`) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Pause Modal (`Pause` — Bug Report Pill) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |
| Settings Modal (`Access` — Bug Report Pill) | EN / TH | `<= 16.6 ms` / `>= 60` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` | `PENDING` |

---

## 4. Controls, Input & UI Navigation Matrix (Keyboard / Mouse / Gamepad)

| Case ID | Test Area | Verification Steps | Pass Criteria | Observed Notes | Status |
|---|---|---|---|---|---|
| `IN-01` | Keyboard + Mouse Swim & Combat | `WASD`, `Space/C`, `Shift`, `LMB` (bite & hold carry), `RMB` (swallow), `E` (ability), `F` (nest/interact) | Responsive 3D swimming, zero stuck input, smooth magnetic bite & swallow | `PENDING_QA` | `PENDING` |
| `IN-02` | Surface Breach & Porpoise Chain | Sprint upward through waves → `2.5–3.8 m` breach → spear re-entry `x2`/`x3` | Breach Whisper appears cleanly; zero beaching near islands | `PENDING_QA` | `PENDING` |
| `IN-03` | Studio Photo Mode `[P]` | Freeze mid-air & underwater; drag 360° orbit, scroll zoom, `[T]` light cycle, `[` / `]` FOV (`32°–92°`), `[D]` Bokeh, `[H]` hide HUD, `[Space]` capture | 1920×1080 PNG saved; pre-photo TimeOfDay restored on exit | `PENDING_QA` | `PENDING` |
| `IN-04` | Key Rebinding & Conflict Check | Rebind keys in Settings → Tab 1; trigger duplicate key warning; Reset Defaults | Custom binds persist across restart; duplicate warning triggers cleanly | `PENDING_QA` | `PENDING` |
| `IN-05` | Gamepad Gameplay & Menu Nav | `Left/Right Stick`, `RT/LT`, `LB`, `X/Y`, `Start`; Menu `D-Pad/Stick` + `A/B/LB/RB` | Pearl-gold focus ring tracks buttons; bottom pill hint visible; zero trap states | `PENDING_QA` | `PENDING` |

---

## 5. Localization & HarfBuzz Typography Matrix (EN ↔ TH)

| Case ID | Test Area | Verification Steps | Pass Criteria | Observed Notes | Status |
|---|---|---|---|---|---|
| `LOC-01` | Live EN ↔ TH Switch | Toggle language on Title Sanctuary and inside Settings | Instant switch with zero restart; preference persists in `NurseryProfile.sav` | `PENDING_QA` | `PENDING` |
| `LOC-02` | Thai HarfBuzz Shaping Integrity | Inspect real-GPU Thai captures (Hub, Loadout, Evolution, Codex, Trophies, Pause, Settings, Death, Dive Report, Photo Mode, Overgrowth Finale) | Zero overlapping Thai vowels/tone marks (`ิ ี ึ ื ุ ู ่ ้ ๊ ๋ ์`); zero `DrawChamferPanel` | `PENDING_QA` | `PENDING` |
| `LOC-03` | Bug Report Export Button & Toast (EN/TH) | Inspect Pause & Settings Tab 2 in EN and TH | Clean Fantasy Soft Ocean pill `"Export Bug Report & Log"` / `"ส่งออก Log รายงานบั๊ก"` + non-clipped toast | `PENDING_QA` | `PENDING` |

---

## 6. Save / Load Persistence & Backup Matrix (Save Schema v5)

| Case ID | Test Area | Verification Steps | Pass Criteria | Observed Notes | Status |
|---|---|---|---|---|---|
| `SV-01` | Core Progression Save | Earn Pearls, buy Evolution tier & Mutation, scan Codex species, quit & relaunch | All values reload identically from `NurseryProfile.sav` | `PENDING_QA` | `PENDING` |
| `SV-02` | Overgrowth & Prestige Persistence | Reach Leviathan Overgrowth (`18.0 m`), trigger **Apex Rebirth Prestige**, quit & relaunch | `BestKaijuLengthMeters`, `TotalOvergrowthEndings`, `ApexPrestigeLevel` (`★ Prestige N`), `HighestBossTierSlain` persist | `PENDING_QA` | `PENDING` |
| `SV-03` | 33 Achievements (`Mask64`) | Verify 64-bit mask persists including #31–#33 (`SkyDiver`, `PorpoiseFlow`, `TooBigForTheSea`) | Trophy Room shows accurate unlocked count out of 33 after restart | `PENDING_QA` | `PENDING` |
| `SV-04` | Backup Recovery (`_Backup`) | Verify `NurseryProfile_Backup.sav` creation & fallback behavior (covered by smoke suite + manual check) | Corrupted/missing primary save recovers cleanly without crash | `PENDING_QA` | `PENDING` |

---

## 7. Portable Packaging, Clean-Folder Extraction & Clean Exit (#100 / #101)

| Case ID | Test Area | Command / Steps | Pass Criteria | Observed Output | Status |
|---|---|---|---|---|---|
| `PK-01` | Release ZIP & SHA-256 Generation | `Tools/package_windows_release.ps1 -Version "v1.0-rc1" -SkipBuild -VerifyCleanExtract -VerifyRollback` | `.zip` + `.sha256` + `Archive\` snapshot created cleanly | `PENDING_QA` | `PENDING` |
| `PK-02` | Clean-Folder Extraction & File Audit | Extract into `Build\Releases\CleanExtractVerify_v1.0-rc1` | `NurseryPreview.exe`, `VERSION.txt`, `README_PLAYER_GUIDE.md`, `THIRD_PARTY_NOTICES.txt`, `Launch_FISH_UR_FOOD.bat`, `Collect_Bug_Report.bat` present; zero stale `Saved/` | `PENDING_QA` | `PENDING` |
| `PK-03` | Clean-Extract Smoke Test | Run `NurseryPreview.exe -NurserySmoke -windowed -ResX=1280 -ResY=720` from clean folder | `CLEAN_EXTRACT_SMOKE_EXIT=0`, `SMOKE_SUITES >= 20` | `PENDING_QA` | `PENDING` |
| `PK-04` | Bug Report Export & Collector Batch | Click `"Export Bug Report & Log"` in-game, then verify `Collect_Bug_Report.bat` target path | `Saved\BugReports\FISHURFOOD_Report_*.txt` generated & located cleanly | `PENDING_QA` | `PENDING` |
| `PK-05` | Clean Exit (Quit Button & `Alt+F4`) | Exit from Title Quit button, Pause Return-to-Title → Quit, and `Alt+F4` mid-dive | Process terminates cleanly (`ExitCode=0`), zero orphan `NurseryPreview.exe`, zero crash dialog | `PENDING_QA` | `PENDING` |

---

## 8. Rollback Archive & Drill Matrix (#102 / R41)

| Case ID | Test Area | Command / Steps | Pass Criteria | Observed Output | Status |
|---|---|---|---|---|---|
| `RB-01` | Archive Snapshot Preservation | Inspect `Build\Releases\Archive\` after packaging | Prior/baseline zip + `.sha256` intact and immutable | `PENDING_QA` | `PENDING` |
| `RB-02` | Rollback Extraction & SHA-256 Check | Extract archived zip into `Build\Releases\RollbackVerify` | SHA-256 matches sidecar; required binaries & `VERSION.txt` intact | `PENDING_QA` | `PENDING` |
| `RB-03` | Rollback Smoke Execution | Run `NurseryPreview.exe -NurserySmoke` from `RollbackVerify` | `ROLLBACK_DRILL_EXIT=0`, `SMOKE_SUITES >= 20`, total rollback time `< 5 min` | `PENDING_QA` | `PENDING` |

---

## 9. Release Sign-Off

| Role | Name / Agent | Decision (`GO / NO-GO`) | Date (UTC) | Notes / Blocking Issues |
|---|---|---|---|---|
| **Release QA Verifier** | `release-qa` | `PENDING` | `PENDING` | Awaiting merged Phase 7 run |
| **Release Ops Owner** | `release-ops` | `READY (Tooling & Matrix Authored)` | `2026-12-06` | Packager, Player Guide, Matrix, Beta Kit & Issue Template ready |
| **Project Owner** | `dannypsx` | `PENDING` | `PENDING` | Final sign-off before tag & public distribution |
