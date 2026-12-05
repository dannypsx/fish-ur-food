---
name: fish-gameplay-ocean
description: >-
  Domain skill for FISH UR FOOD underwater gameplay, ecosystem AI, biomechanics, 3D reef
  lighting/post-process, procedural audio, and progression in Unreal Engine 5.8 C++.
  Use when modifying swimming controls, species abilities, predator/boss AI, Mass Boids,
  procedural biomes (Lagoon, Abyss, Shipwreck, Mangrove), underwater color grading,
  spatial audio, evolution/mutations, savegames, or adding new smoke-test assertions.
---

# FISH UR FOOD — Underwater Gameplay, AI, Visuals & Audio Skill

Consult `.agents/ue-project-context.md` and pair with the relevant engine reference skill in `.agents/skills/ue-*` (`ue-cpp-foundations`, `ue-materials-rendering`, `ue-ai-navigation`, `ue-physics-collision`, `ue-audio-system`, `ue-serialization-savegames`).

## System Ownership Map
| System | Primary Files | Key Invariants (NEVER Break) |
|---|---|---|
| **Player Swimmer & Camera** | `NurserySwimmer.h/.cpp` | 3 species (`CoralHind` skeletal 6 clips, `Clownfish`, `MorayEel`); smooth 3/4 Hub orbit + shallow DOF (`IsHubDofActive()` TRUE on Title, FALSE during live play); screen shake respects `IsScreenShakeEnabled()` and `0.25x` under `IsReducedMotionEnabled()`. |
| **Underwater Post-Process & Lighting** | `NurserySwimmer.cpp` (`UpdateShowcase`, `UpdateUnderwaterGrade`) | Title screen (`ShowcaseBlend > 0`) uses dreamy soft fantasy grading (lower contrast, aquamarine shadows, warm honey key-fill `ShowcaseLight`); gameplay (`ShowcaseBlend == 0`) stays crisp & biome-authentic; Daltonization colorblind modes multiply `ColorGain` + `ColorSaturation`. |
| **Ecosystem, Biomes & Progression** | `NurseryPreviewMode.h/.cpp`, `NurseryTypes.h` | 4 biomes (`AndamanLagoon`, `AbyssalDropOff`, `SunkenShipwreck`, `MangroveNursery`), 4 dive modes (`FreeSwim`, `Nursery`, `Timed`, `Survival`), Day/Dusk/Night (`+25%` pearls at night), 800-fish Mass Boids ribbon, solid Whale Shark with slipstream, hollow Karst Arch (`archPass=1, archSolid=1`), 4 mutations, 30 achievements. |
| **Predator & Apex Boss AI** | `NurseryPredatorAI.cpp` | Distinct telegraph windup before strikes (`windup=1`), dodgeable bites (`dodge=1`), retreat behavior (`retreat=1`), scent pursuit (`scent=1`), 4 zone bosses (`OldScar`, `Phantom`, `Ironjaw`, `MangroveKing`), Clownfish anemone shelter drops aggro (`ignoredClownfish=1`). |
| **Procedural Spatial Audio** | `NurseryAudio.h/.cpp` | Runtime-generated `USoundWave` synth cues (UI hover/click droplets, bite, lunge, coil strike, boss roars, underwater spatial ambience & reverb) respecting Master/Ambience/SFX volumes in `UNurserySaveGame`. |
| **Save Persistence** | `NurserySave.h`, `NurseryPreviewMode.cpp` | `NurseryProfile.sav` persists pearls, unlocks, evolutions, keybinds, language, accessibility, and records. Always preserve backward-compatible defaults when adding new `UPROPERTY` fields. |

## Engineering Workflow for Gameplay / Ecosystem Changes
1. **Check Existing Invariants:** Before changing physics, collision, camera, AI, or spawning, read the corresponding smoke-test assertions in `NurseryPreviewMode.cpp` (`RunNurserySmoke`) so you preserve all 17 suites.
2. **Add Smoke Coverage:** Any new gameplay mechanic, boss, biome prop, or setting should add a deterministic assertion to `RunNurserySmoke` without increasing runtime significantly.
3. **Preserve Title vs Gameplay Lighting Separation:** Any tweak to `UpdateUnderwaterGrade()` must guard Title-only softness with `SoftTitle` (`ShowcaseBlend`) so active diving visibility (especially Shipwreck, Abyss, and Night dives with `BioDiveLight`) stays sharp.
4. **Verify on Real GPU:** Run `fish-build-smoke-qa` (`build_and_verify.ps1`) and confirm `SMOKE_EXIT=0` with all **17/17** suites passing; capture biome PNGs (`-Captures @('HUD','Shipwreck','Mangrove','ReefNight')`) when visuals/lighting change and inspect them via `read_file`.
