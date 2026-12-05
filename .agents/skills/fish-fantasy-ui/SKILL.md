---
name: fish-fantasy-ui
description: >-
  Game-native Impeccable UI/UX design, critique, audit, and polish skill for FISH UR FOOD
  (Unreal Engine 5.8 Canvas/Slate HUD). Use whenever designing, redesigning, critiquing,
  auditing, softening ('quieter'), amplifying ('bolder'), distilling, polishing, clarifying
  Thai/English copy, or hardening any screen in NurseryHUD.cpp (Title Sanctuary, Loadout,
  Evolution Lab, Ocean Codex, Trophies, Settings, Gameplay HUD, Pause, Photo Mode, Dive Report)
  or tuning Title showcase lighting/post-process in NurserySwimmer.cpp.
---

# FISH UR FOOD — Fantasy Ocean UI & Impeccable Craft Skill

Design and refine **FISH UR FOOD** UI with award-level craft tailored for Unreal Engine 5.8 `ANurseryHUD` (Canvas + Slate HarfBuzz), anchored strictly to [DESIGN.md](../../../DESIGN.md) (*ABZÛ × Ori × Endless Ocean Luminous*).

## Mandatory Pre-Edit Setup
1. Read `DESIGN.md` at the repo root before making any UI, palette, typography, or Title lighting change.
2. Load [references/impeccable-game-rubric.md](./references/impeccable-game-rubric.md) when performing a `critique`, `audit`, `polish`, `quieter`, `distill`, or full screen redesign.
3. Inspect the current real-GPU render(s) (both English and Thai) via `read_file` BEFORE editing so every decision reacts to rendered visual truth, never guesswork.

## Supported Design Verbs (Impeccable-Style Game Workflow)
- **`critique` / `audit`**: Score a rendered screen (EN + TH) using the 8-item Cognitive Load Checklist, Nielsen's 10 Heuristics (0–4), and Game Craft Floor in `references/impeccable-game-rubric.md`. Report P0–P3 findings before editing.
- **`quieter` / `distill`**: Strip ARK-like sci-fi clutter, nested cards, heavy borders, eyebrow/kicker noise, and redundant numbers. Push toward 80%+ visible living ocean on sanctuary screens.
- **`polish` / `delight`**: Upgrade stepped 3-ring glows to 8-layer Gaussian orbs (`DrawSoftGlowOrb`), refine pill cushion gradients (`DrawSoftPill`), add subtle 4-point celestial sparkles (`DrawFantasyStar`), smooth radial corner mist (zero rectangular seams), and refine hover/gamepad-focus glide.
- **`colorize`**: Harmonize warm champagne-pearl UI & warm hero fish against luminous cool aquamarine-turquoise ocean water; verify Daltonization colorblind modes still differentiate threats/vitals.
- **`typeset` / `clarify`**: Verify clean hierarchy, concise natural Thai & English copy (zero machine-translated awkwardness), and zero clipped 3-tier Thai stacks (`เริ่มดำน้ำ`, `แผนที่`, `ตั้งค่า`).
- **`harden`**: Stress-test both `-NurseryEnglish` and `-NurseryThai`, `CachedTextScale` scaling, `bReducedMotion`, long Thai strings, gamepad D-pad/LB/RB focus rings, and zero-overlap against bright sunlit corals or dark passing fish schools.

## Canonical `ANurseryHUD` Primitives (Use These — Never Regress!)
| Primitive | File | Purpose |
|---|---|---|
| `DrawSoftPill` | `NurseryHUD.cpp` | True circular-end organic pill (zero 45° sci-fi chamfers) |
| `DrawSoftGlowOrb` | `NurseryHUD.cpp` | 8-layer seamless Gaussian radial glow & borderless corner mist |
| `DrawFantasyStar` | `NurseryHUD.cpp` | Delicate 4-point tapered celestial sparkle (`✦`) |
| `DrawSoftVecText` | `NurseryHUD.cpp` | HarfBuzz-shaped text with airy translucent teal shadow (no thick black stroke) |
| `DrawFlatVecText` | `NurseryHUD.cpp` | HarfBuzz-shaped crisp ink text inside bright `PearlGold` / `OpalFoam` pills |
| `DrawVecText` | `NurseryHUD.cpp` | HarfBuzz-shaped outlined text — reserve `bOutline=true` for high-speed gameplay HUD over bright caustics |
| `DrawHGrad` / `DrawVGrad` | `NurseryHUD.cpp` | Smooth band-free full-edge watercolor veils (never use partial boxes that leave a visible seam!) |

## Hard Engineering Guards
1. **HarfBuzz Thai Mandatory:** All three text helpers route through `FSlateFontCache::ShapeUnidirectionalText(..., ETextShapingMethod::FullShaping)` + `FCanvasShapedTextItem`. Never switch back to raw `FCanvasTextItem`.
2. **Pause Capture Gotcha:** `ANurseryPreviewMode::Tick` returns early when `SessionState == Paused`; keep automated pause-capture triggers inside that early-return block.
3. **Never Shadow `AActor` Members:** Avoid local variable names like `Layers`, `Canvas`, or `PlayerOwner` (MSVC `C4458` fails the build).
4. **Reduced Motion Respect:** Gate firefly motes, sunbeam sway, breathing pulses, and sweep animations behind `!bReducedMotion`.

## Mandatory Visual Verification Loop
Never finish or commit a UI edit without completing one batched verification pass using `fish-build-smoke-qa`:
1. Build (`-skipcook` for C++-only changes) & pass **17/17** `-NurserySmoke` (`SMOKE_EXIT=0`).
2. Capture BOTH `-NurseryEnglish` and `-NurseryThai` real-GPU PNGs for every modified surface.
3. Open EVERY captured PNG with `read_file` (zoom-crop Thai 3-tier stacks when modifying Thai text/sizing) and confirm zero clipping, zero seams, zero ring banding, and effortless contrast before committing.
