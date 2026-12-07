# FISH UR FOOD — Real-Build Reference Media Pack (`[R34]` · Issue #97)

> **Policy (`[R34]` / `TRADEMARK_NAME_CHECK_R01.md`):** Every storefront, press-kit, and release showcase asset in this pack is captured directly from the live packaged **Unreal Engine 5.8** Win64 binary (`v1.0-rc1`) at native **`1920×1080` High Graphics (DX12 SM6)** — zero mocked concepts, zero post-edited HUD overlays, and strictly branded as **FISH UR FOOD** (never use the internal repo folder name `Abyssborne` on external marketing or store pages due to USPTO Reg. No. `8231551`).

---

## 1. Reference Build Provenance

| Field | Value |
|---|---|
| **Product Title** | **FISH UR FOOD** |
| **Release Version** | `v1.0-rc1` |
| **Verified Build Commit SHA** | `3966e0d773a4562008788a0a03fd58a05b0ce91a` (`3966e0d` on `main`) |
| **Capture Timestamp (UTC)** | `2026-12-07T08:19:19Z` – `2026-12-07T08:21:33Z` |
| **Engine / Renderer** | Unreal Engine 5.8 (`5.8.4`) · DirectX 12 SM6 · High Preset |
| **Capture Hardware** | Windows 11 (`10.0.26300`) · Intel Core i5-13450HX · 15.71 GB RAM · NVIDIA GeForce RTX 4050 Laptop GPU |
| **Output Resolution** | Native `1920×1080` PNG (lossless `HighResShot 1920x1080`, verified pixel dimensions) |
| **Local Archive Folder *(gitignored)*** | `Build/UnrealNursery/QACaptures/Phase7/1080p/` |
| **Portable Release Zip SHA-256** | `12e805149a7d52a52fe19ab1e3f80270dc0f8f496bfc714e81921c38e69c7128` |

---

## 2. Verified `1920×1080` Showcase Reference Captures (EN & TH)

All 16 `1920×1080` captures were generated deterministically from `Build\UnrealNursery\Windows\NurseryPreview\Binaries\Win64\NurseryPreview.exe` on commit `3966e0d` and individually inspected via `read_file`. Every frame exceeded the `60 FPS` (`<= 16.6 ms`) release target by a wide margin (`86.6–106.6 FPS`).

### 2A. Primary Storefront & Press Showcase Shots (6 Core Scenes)

| ID | Scene | Languages | Pixel Size | File Size (EN / TH) | Observed `frameMs` (EN / TH) | Observed `fps` (EN / TH) | Observed `loadMs` (EN / TH) | Visual Highlights & Storefront Usage |
|---|---|---|---|---|---|---|---|---|
| `M-01` | **Title Sanctuary (`Hub`)** | `hub_en.png` / `hub_th.png` | `1920×1080` | `3.19 MB` / `3.21 MB` | `10.71 ms` / `10.54 ms` | `93.4` / `94.8 FPS` | `490.2` / `495.1 ms` | Hero key-art shot: frameless *ABZÛ × Ori* Andaman sanctuary, detailed *Cephalopholis miniata* (Coral Hind), volumetric light shafts, limestone karst spires, schooling reef fish, crisp EN/TH HarfBuzz typography. |
| `M-02` | **Surface Breach (`SurfaceBreach`)** | `surfacebreach_en.png` / `surfacebreach_th.png` | `1920×1080` | `3.06 MB` / `3.09 MB` | `11.19 ms` / `10.86 ms` | `89.4` / `92.1 FPS` | `512.8` / `506.2 ms` | Signature dual-medium showcase: leaping `2.7–2.8 m` above shimmering Gerstner ocean waves framed by Andaman limestone archipelagos & palm islets while the coral reef remains visible below the surface. |
| `M-03` | **Studio Photo Mode (`StudioPhoto`)** | `studiophoto_en.png` / `studiophoto_th.png` | `1920×1080` | `2.93 MB` / `2.90 MB` | `10.35 ms` / `9.95 ms` | `96.6` / `100.5 FPS` | `520.7` / `504.0 ms` | Creative feature showcase: mid-air frozen freeze-frame at **Golden Dusk** (`FOV 48°`, `Bokeh: ON`), glossy wet fish scales catching warm sunset specular highlights, Fantasy Soft Ocean studio toolbar (`[Space]` shutter, `[H]` hide HUD). |
| `M-04` | **Underwater Reef & Caustics (`UnderwaterPP`)** | `underwaterpp_en.png` / `underwaterpp_th.png` | `1920×1080` | `4.37 MB` / `4.41 MB` | `10.95 ms` / `10.83 ms` | `91.4` / `92.3 FPS` | `479.7` / `493.6 ms` | Core Free Swim atmosphere: sun-drenched Andaman Lagoon archways, Beer-Lambert depth grading, RGB caustic ceiling, lively schooling `MassBoids`, organic minimal HUD (`Stage 1` bottom ring + ability orb). |
| `M-05` | **Bioluminescent Night Reef (`ReefNight`)** | `reefnight_en.png` / `reefnight_th.png` | `1920×1080` | `4.13 MB` / `3.83 MB` | `10.61 ms` / `9.38 ms` | `94.2` / `106.6 FPS` | `485.5` / `477.6 ms` | Living Ocean Cycle showcase: deep indigo night reef lit by glowing violet anemones, luminous seagrass, and GPU Niagara bioluminescent plankton orbs. |
| `M-06` | **Leviathan Overgrowth Finale (`OvergrowthFinale`)** | `overgrowthfinale_en.png` / `overgrowthfinale_th.png` | `1920×1080` | `1.97 MB` / `2.01 MB` | `11.17 ms` / `11.15 ms` | `89.6` / `89.6 FPS` | `508.9` / `514.6 ms` | Endgame & replayability showcase: `18.5 m` *"TOO BIG FOR THE ANDAMAN SEA!"* / *"ใหญ่คับทะเลอันดามัน!"* celebration card with **Apex Rebirth Prestige**, secret trophy unlock, and soft radial starlight framing. |

### 2B. Support, Accessibility & Localization Reference Shots (UI Verification)

| ID | Scene | Languages | Pixel Size | Observed `frameMs` / `fps` (EN / TH) | Purpose |
|---|---|---|---|---|---|
| `M-07` | **Pause Modal + Bug Report Pill (`Pause`)** | `pause_en.png` / `pause_th.png` | `1920×1080` | `10.06 ms (99.5)` / `9.56 ms (104.6)` | Documents clean Pause navigation and 1-click `+ Export Bug Report & Log` / `+ ส่งออก Log รายงานบั๊ก` pill (`#87`). |
| `M-08` | **Settings Support Tab (`Settings`)** | `settings_en.png` / `settings_th.png` | `1920×1080` | `10.02 ms (99.8)` / `11.55 ms (86.6)` | Documents Colorblind Daltonization, UI Text Scale, Reduced Flash/Motion, Directional Audio Subtitles, Gamepad Haptics, and Bug Report export (`#87`). |

---

## 3. Deterministic 1-Command Re-Capture Instructions

To regenerate this exact `1920×1080` reference media pack on any DX12 Windows machine from commit `3966e0d` (or future release candidates):

```powershell
powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" `
  -SkipBuild -SkipSmoke -ResX 1920 -ResY 1080 `
  -OutDir "Build/UnrealNursery/QACaptures/Phase7/1080p" `
  -Captures Hub,SurfaceBreach,StudioPhoto,UnderwaterPP,ReefNight,OvergrowthFinale,Pause,Settings `
  -Languages English,Thai
```

> **Clean HUD-Free Photo Captures for Store Capsules:** Inside the game, press **`[P]`** (Studio Photo Mode) → **`[H]`** (Hide HUD) → **`[T]`** (cycle lighting: Dawn / Sunlit Day / Golden Dusk / Biolum Night) → **`[Space]`** to save crisp `1920×1080` HUD-free PNGs directly into `Saved/Screenshots/Windows/`.

---

## 4. Recommended 60-Second Real-Build Gameplay Reel Shot List (Store / Beta Page)

When recording the 1080p60 trailer or Steam/itch.io preview clip from `FISH_UR_FOOD_v1.0-rc1_Win64.zip`:

1. **`0:00 – 0:08` Title Sanctuary & Dive Transition** — Hold 3s on Title Sanctuary (`M-01`), click **Dive In** smoothly into sunlit Andaman Lagoon (`M-04`).
2. **`0:08 – 0:20` Free Swim Hunt & Schooling MassBoids** — Magnetic head-bite into a blue-green chromis school, carry & swallow prey (`RMB`), trigger growth Stage 1 → 2 pulse.
3. **`0:20 – 0:32` Surface Breach & Porpoise Chain** — Sprint upward through the Gerstner waves (`M-02`), soar `3 m` past limestone karsts & circling seabirds, spear re-entry `x2`/`x3` with splash VFX & dual-medium audio relief.
4. **`0:32 – 0:42` Studio Photo Mode & Day-to-Biolum Transition** — Freeze mid-air breach (`[P]`), orbit 360° under Golden Dusk (`M-03`), resume into Bioluminescent Night Reef (`M-05`).
5. **`0:42 – 0:54` Apex Predator & Leviathan Overgrowth** — Dodge telegraphed predator strike across Shipwreck/Abyss, grow past `18.0 m` Kaiju scale (`M-06`), trigger **Apex Rebirth Prestige**.
6. **`0:54 – 1:00` Title End-Card** — **FISH UR FOOD** logo lockup over calm Andaman reef (100% original C++ procedural soundtrack — zero DMCA risk per `AUDIO_REGISTRY_A01.md`).
