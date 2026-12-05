# Unreal Engine Project Context — FISH UR FOOD (`NurseryPreview`)

This file is automatically consulted by the UE 5.8 engine skills in `.agents/skills/ue-*`.

## Engine & Build Configuration
- **Engine Version:** Unreal Engine **5.8** (`C:\Program Files\Epic Games\UE_5.8`)
- **Project File:** `Unreal/NurseryPreview/NurseryPreview.uproject`
- **Primary Runtime Module:** `NurseryPreview` (`Unreal/NurseryPreview/Source/NurseryPreview/`)
- **Build.cs Dependencies:** `Core`, `CoreUObject`, `Engine`, `InputCore`, `RenderCore`, `Slate`, `SlateCore`, `ProceduralMeshComponent`
- **Enabled Plugins:** `ProceduralMeshComponent` (Runtime), `PythonScriptPlugin` & `EditorScriptingUtilities` (Editor only)
- **Networking / GAS / Blueprints:** Single-player offline game; pure C++ architecture (no GAS plugin, no replication, no Blueprint logic dependencies)
- **Packaged Executable:** `Build/UnrealNursery/Windows/NurseryPreview/Binaries/Win64/NurseryPreview.exe`

## Architecture & Key Classes
| File | Class / Namespace | Responsibility |
|---|---|---|
| `NurseryTypes.h` | `EPlayerSpecies`, `ENurseryMap`, `ENurseryDiveMode`, `ENurseryHubView`, `EEvolutionMutation`, `EApexBossId`, `NurseryRules` | Data models, species balance profiles, biome metadata, 30 achievements |
| `NurserySave.h` | `UNurserySaveGame` | Persistent save (`NurseryProfile.sav`): pearls, unlocks, evolutions, keybinds, accessibility, language, records |
| `NurseryPreviewMode.h/.cpp` | `ANurseryPreviewMode` | Authoritative game loop, procedural reef/kelp/coral/shipwreck/mangrove spawning, 800-fish Mass Boids, Whale Shark, 4 Apex Bosses, dynamic Day/Dusk/Night cycle, 17-suite `-NurserySmoke`, automated screenshot flags |
| `NurserySwimmer.h/.cpp` | `ANurserySwimmer` | Custom 3D aquatic `APawn`, 3 playable species (`CoralHind`, `Clownfish`, `MorayEel`), signature abilities (`AmbushLunge`, `ReefDart`, `CoilStrike`), 360° Hub turntable camera + DOF, underwater post-process grading & Daltonization |
| `NurseryPredatorAI.cpp` | Predator/Boss AI methods on `ANurseryPreviewMode` | Reef sharks, barracudas, 4 zone bosses (`OldScar`, `Phantom`, `Ironjaw`, `MangroveKing`), telegraphed windups, bite/dodge/retreat |
| `NurseryHUD.h/.cpp` | `ANurseryHUD` | Complete Canvas + Slate HarfBuzz UI (`FCanvasShapedTextItem`), mouse + full Gamepad D-pad/LB/RB navigation, Fantasy Title Hub v5, 7 submenus/modals, Gameplay HUD & Photo Mode |
| `NurseryAudio.h/.cpp` | `NurseryAudio` | Procedural `USoundWave` synth SFX, UI hover/click droplets, bite/lunge/boss cues, underwater spatial ambience & reverb |

## Playable Content Matrix
- **3 Species:** `CoralHind` (Skeletal Mesh, 6 clips, Ambush Lunge), `Clownfish` (Anemone Shelter & Brood, Reef Dart), `MorayEel` (Crevice Ambush +35%, Coil Strike).
- **4 Biomes:** `AndamanLagoon` (Old Scar), `AbyssalDropOff` (Phantom), `SunkenShipwreck` (Ironjaw), `MangroveNursery` (Mangrove King).
- **4 Dive Modes:** `FreeSwim`, `Nursery` (Stage 1–4 Campaign), `Timed` (10:00), `Survival` (1 Life).
- **4 Time-of-Day Presets:** `DynamicCycle`, `SunlitDay`, `GoldenDusk`, `BiolumNight` (+25% pearls).

## Verification & Automated CLI Flags
- **17-Suite GPU Smoke Test:** `-NurserySmoke -windowed -ResX=1280 -ResY=720 -abslog="<path>"`
  - Verifies `NURSERY_M1_PLAYTEST`, `NURSERY_ROUND4`, `NURSERY_REEF_AI`, `NURSERY_PREDATOR_AI`, `NURSERY_ABILITIES_MORAY`, `NURSERY_ART_ROUND2`, `NURSERY_MORAY_LEVIATHAN`, `NURSERY_MAP2_APEX_FONT`, `NURSERY_SUBNAUTICA_BIOMECHANICS`, `NURSERY_AAA_POLISH`, `NURSERY_AAA_HUB_V2`, `NURSERY_LAUNCH_ISSUES`, `NURSERY_AAA_RETENTION`, `NURSERY_AAA_VISUALS`, `NURSERY_AAA_CONTENT`, `NURSERY_AAA_PLATFORM`, `NURSERY_WORLD_READY`.
- **Deterministic Language Overrides:** `-NurseryEnglish`, `-NurseryThai`
- **Automated Real-GPU Screenshot Flags:** `-NurseryCaptureHub`, `-NurseryCaptureLoadout`, `-NurseryCaptureCodex`, `-NurseryCaptureEvolution`, `-NurseryCaptureMutation`, `-NurseryCaptureTrophies`, `-NurseryCaptureAccess`, `-NurseryCaptureReport`, `-NurseryCaptureHUD`, `-NurseryCapturePause`, `-NurseryCaptureReefNight`, `-NurseryCaptureShipwreck`, `-NurseryCaptureMangrove`.

## Coding Constraints
- MSVC warning `C4458` (hiding class member) is an error — avoid local names like `Layers`, `Canvas`, `World`, `PlayerOwner`.
- Thai glyphs must always go through `FSlateFontCache::ShapeUnidirectionalText(..., ETextShapingMethod::FullShaping)` + `FCanvasShapedTextItem`.
- Do NOT touch or commit untracked `Unreal/NurseryPreview 5.8/` or `Build/`.
