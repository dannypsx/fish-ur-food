# FISH UR FOOD — Agent Project Rules (`AGENTS.md`)

**FISH UR FOOD** is a single-player 3D underwater predator/ecosystem action game built in **Unreal Engine 5.8 (pure C++ Runtime module `NurseryPreview`)**.

## Repository Map
- **Active Unreal 5.8 project:** `Unreal/NurseryPreview/NurseryPreview.uproject`
- **C++ source (`NurseryPreview` module):** `Unreal/NurseryPreview/Source/NurseryPreview/`
  - `NurseryTypes.h` — Species, biomes, mutations, achievements, rule tables (`NurseryRules`)
  - `NurserySave.h` — `UNurserySaveGame` (`NurseryProfile.sav`)
  - `NurseryPreviewMode.h/.cpp` — GameMode, ecosystem spawner, 4 biomes, Mass Boids, bosses, progression, 17-suite `-NurserySmoke`, and automated GPU capture flags
  - `NurserySwimmer.h/.cpp` — Player 3D swimmer pawn, 3 species, abilities, showcase turntable camera, DOF, and underwater post-process grading
  - `NurseryPredatorAI.cpp` — Predator/boss steering, telegraph windups, ambush & retreat AI
  - `NurseryHUD.h/.cpp` — Full Canvas + Slate HarfBuzz UI (Frameless Title Sanctuary, Organic Contextual Gameplay HUD, Death Modal, Loadout, Evolution, Codex, Trophies, Settings, Pause, Photo Mode, Dive Report)
  - `NurseryAudio.h/.cpp` — Procedural WebAudio/USoundWave synth SFX, ocean ambience & spatial reverb
- **Raw 3D/Texture Art Sources:** `ArtSource/Creatures/` and `ArtSource/ImportedSources/` (imported via `Unreal/NurseryPreview/Tools/import_nursery.py`)
- **Packaged output (DO NOT commit):** `Build/UnrealNursery/Windows/NurseryPreview/Binaries/Win64/NurseryPreview.exe`
- **Design System Authority:** Read `DESIGN.md` before any UI, HUD, lighting, or visual change.
- **Active Roadmap & Milestones:** `docs/DEVELOPMENT_ROADMAP_TH.md` (`v0.1 · Phase 0` → `v1.0 · Phase 7` on GitHub Milestones).
- **Engine Context for UE 5.8 Skills:** `.agents/ue-project-context.md`

## Mandatory Engineering & Quality Laws
1. **UE 5.8 C++ Clean Compile:** Never shadow `AActor` / `AHUD` members (e.g., `Layers`, `Canvas`, `PlayerOwner`) — MSVC treats `C4458` as an error. Keep `#include "*.generated.h"` last in every UObject header.
2. **HarfBuzz Thai Typography (NEVER Regress):** Always draw Canvas text via `ANurseryHUD::DrawAiryText`, `DrawSoftVecText`, `DrawFlatVecText`, or `DrawVecText`, which shape text through `FSlateFontCache::ShapeUnidirectionalText(..., ETextShapingMethod::FullShaping)` + `FCanvasShapedTextItem`. Never apply non-zero `LetterSpacing` to Thai codepoints (`0x0E00–0x0E7F`) and never bypass with raw `FCanvasTextItem` for Thai strings.
3. **Art Direction Lock (`DESIGN.md`):** Follow the **Fantasy Soft Ocean Sanctuary (*ABZÛ × Ori × Endless Ocean*)** language. Never reintroduce harsh sci-fi 45° chamfer boxes, neon cyan grids, thick black text outlines, or 4-corner spreadsheet clutter on frontend/sanctuary surfaces.
4. **Mandatory Real-GPU Verification:** After any C++ change, compile via UE 5.8 `RunUAT.bat BuildCookRun` and run `-NurserySmoke` until `SMOKE_EXIT=0` with all **17/17** smoke suites passing. After any UI/HUD/lighting change, capture real-GPU PNGs (`-NurseryCaptureHub` / `-NurseryCaptureHUD` / etc., both `-NurseryEnglish` and `-NurseryThai`) and visually inspect them with `read_file` before committing.
5. **Honest Reporting Only:** Never claim a build, smoke test, or visual fix passed unless directly observed in command output and inspected screenshots.
6. **Strict Git Hygiene:** NEVER stage or commit `Unreal/NurseryPreview 5.8/` (untracked legacy backup), `Build/`, `Saved/`, `Intermediate/`, or scratch PNGs/logs. Only stage clean source, docs, and `.agents/` files.

## Workspace Skills (`.agents/skills/`)
- **Project-Specific:** `fish-fantasy-ui` (Impeccable-grade UI critique/polish), `fish-gameplay-ocean` (ecosystem/AI/lighting/audio), `fish-build-smoke-qa` (1-command UE 5.8 build + 17-suite smoke + GPU capture script).
- **UE 5.8 Engine Reference (16 systems):** `ue-cpp-foundations`, `ue-actor-component-architecture`, `ue-gameplay-framework`, `ue-gameplay-cameras`, `ue-input-system`, `ue-physics-collision`, `ue-ai-navigation`, `ue-animation-system`, `ue-materials-rendering`, `ue-niagara-effects`, `ue-audio-system`, `ue-ui-umg-slate`, `ue-serialization-savegames`, `ue-procedural-generation`, `ue-module-build-system`, `ue-testing-debugging`.
