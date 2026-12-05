---
name: fish-build-smoke-qa
description: >-
  Executable build, 17-suite real-GPU smoke test, and deterministic EN/TH screenshot capture
  runbook for FISH UR FOOD (Unreal Engine 5.8). Use whenever compiling C++, staging/archiving
  NurseryPreview, running -NurserySmoke, or capturing real-GPU UI/biome verification PNGs.
---

# FISH UR FOOD — UE 5.8 Build, 17-Suite Smoke & GPU Capture QA

Use the bundled PowerShell helper [scripts/build_and_verify.ps1](./scripts/build_and_verify.ps1) instead of manually rewriting long `RunUAT.bat` and screenshot-copy loops.

## Quick Commands

### 1. Fast C++-Only Incremental Build + 17/17 Smoke Test + EN/TH Hub Capture
```powershell
powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" `
  -Captures Hub -Languages English,Thai
```

### 2. Full Build + Smoke Test Only (No Captures)
```powershell
powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1"
```

### 3. Capture Specific Screens Without Rebuilding (Already Compiled Binary)
```powershell
powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" `
  -SkipBuild -SkipSmoke -Captures Hub,Loadout,HUD,Pause -Languages English,Thai
```

### 4. Content / `.uasset` / Texture Changes (Include Full Cook)
Add `-FullCook` whenever modifying maps, materials, textures, or `.uasset` files:
```powershell
powershell -ExecutionPolicy Bypass -File ".agents/skills/fish-build-smoke-qa/scripts/build_and_verify.ps1" -FullCook
```

## Supported `-Captures` Targets
`Hub`, `Loadout`, `Codex`, `Evolution`, `Mutation`, `Trophies`, `Access`, `Report`, `ReefDay` (alias `HUD`), `Pause`, `ReefNight`, `Shipwreck`, `Mangrove`.

## Validation Criteria (All Must Pass Before Commit)
1. **Build:** `BUILD_EXIT=0` (zero compile errors, zero `C4458` member-shadow errors).
2. **Smoke Suites:** `SMOKE_EXIT=0` and `SMOKE_SUITES=17` (all 17 `NURSERY_*` lines present in log).
   - *Note:* If a transient Windows GPU TDR (`ExitCode=777003`) happens during teardown right after heavy UBA/UnrealPak compilation while all 17 suites already logged `NURSERY_WORLD_READY`, re-run once with `-SkipBuild` to confirm clean `SMOKE_EXIT=0`.
3. **Visual Inspection:** Open every captured PNG (`OutDir` defaults to `Build/UnrealNursery/QACaptures` or pass `-OutDir <artifact_scratch>`) with `read_file` and inspect EN + TH renders before reporting success or committing.
4. **Git Hygiene:** Run `git status --short` and stage ONLY clean source, docs, and `.agents/` files — NEVER commit `Unreal/NurseryPreview 5.8/`, `Build/`, or capture PNGs/logs.
