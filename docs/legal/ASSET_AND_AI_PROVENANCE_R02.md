# Asset, Font, Engine & AI Provenance Registry — `[R02]`

- **GitHub Issue:** `#21` (`[R02]`) — Milestone `v1.0 · Phase 7` (Beta, Legal & Windows Release)
- **Project:** **FISH UR FOOD** (Unreal Engine 5.8 · Pure C++ Runtime Module `NurseryPreview`)
- **Audit Date:** `2026-12-07` (`UTC+7 / ICT`, `2026-12-06 UTC`)
- **Audited Roots:**
  - `ArtSource/` (Blender `.blend`, exported `.fbx`, creature textures, `build_reef.py`, `Asset_Notes.md`)
  - `Unreal/NurseryPreview/Tools/` (34 procedural `.obj` meshes, 20 PNG textures/UI icons, 4 Python generator/import scripts, `Build-Preview.ps1`)
  - `Unreal/NurseryPreview/Source/` (17 pure C++ source/build files, including `NurseryHUD.cpp` font loader and `NurseryPreviewMode.cpp` runtime `UProceduralMeshComponent` / `UNiagaraComponent`)
  - `Unreal/NurseryPreview/NurseryPreview.uproject` & `Config/*.ini`
  - `tools/blender/` (3 Blender export/LOD scripts)

---

## 0. Executive Provenance Risk Summary & Action Flags for `@dannypsx`

Before commercial distribution (Steam / itch.io / Epic Games Store), **four specific legal/provenance items** require owner verification or enforcement:

| Priority | Flag | Affected Assets | Required Action Before Commercial Sale |
|---|---|---|---|
| **P0 (Hard Legal Rule)** | **Windows System Fonts (`LeelaUIb.ttf` & `LeelawUI.ttf`) Must NEVER Be Redistributed** | `NurseryHUD.cpp:78, 110` | **NEVER** copy, cook, or bundle `C:/Windows/Fonts/LeelaUIb.ttf` or `C:/Windows/Fonts/LeelawUI.ttf` into the Windows Release ZIP or `.pak`. Ship only UE-bundled **Roboto** (Apache 2.0) and **Noto Sans Thai** (SIL OFL 1.1) with `THIRD_PARTY_NOTICES.txt`. |
| **P0 (Provenance Proof)** | **Clownfish Seed File Origin (`Ocellaris_Clownfish.blend`)** | `ArtSource/Creatures/amphiprion_ocellaris/*` & `ArtSource/ImportedSources/Creatures/amphiprion_ocellaris/*` | `Asset_Notes.md:3` notes the model was built from a starting file `Ocellaris_Clownfish.blend` whose original creator/license is not archived in Git. Verify whether it was an in-house sculpt, CC0, or licensed marketplace asset and archive proof/receipt before commercial sale. |
| **P0 (License Verification)** | **Coral Hind Base 3D Scan (`OKINAWA207-W08-1-2`)** | `ArtSource/Creatures/cephalopholis_miniata/*` & `ArtSource/ImportedSources/Creatures/cephalopholis_miniata/*` | `Asset_Notes.md:9` notes the mesh was re-sculpted from 3D scan `OKINAWA207-W08-1-2` (*Neptune grouper*, reported as CC0 — consistent with *ffish.asia / floraZia.com* Sketchfab specimens). Archive the exact source URL and confirm whether the license is strictly **CC0 1.0** (no attribution required) or **CC-BY 4.0** (add credit to `THIRD_PARTY_NOTICES.txt`). |
| **P1 (Storefront Compliance)** | **Steam Pre-Generated AI Disclosure & Unused `T_UI_Logo.png`** | `Tools/Textures/T_{Sand,Rock,Coral,Kelp}_*.png` (12 files) · `Tools/UI/T_UI_Icon_*.png` (3 files) · `Tools/UI/T_UI_Logo.png` (1 unused file) | Disclose Pre-Generated AI-assisted base albedos and ability icons in Steamworks Content Survey (see Section 3.3), **OR** replace them with pure procedural / hand-authored textures if targeting zero AI disclosure. Consider deleting unused `T_UI_Logo.png` (loaded at `NurseryHUD.cpp:70` but never drawn since Phase 0 switched to vector HarfBuzz Title typography). |

---

## 1. Imported 3D Creature Models & ReefKit FBX Assets (`ArtSource/`)

### 1.1 Hero Creatures (`amphiprion_ocellaris` & `cephalopholis_miniata`)

| Asset Path | Type / Details | Provenance & Creation History | Commercial Status | Pre-Sale Verification Needed |
|---|---|---|---|---|
| `ArtSource/Creatures/amphiprion_ocellaris/amphiprion_ocellaris.blend` | Blender 5.3 source (14,588 tris, 9-bone rig `Ocellaris`, `Swim_Loop`, 7 packed textures) | Committed in `1ec28b9` (`kuroko-street`, co-authored with Claude) as reworked model from seed file `Ocellaris_Clownfish.blend` (per `Asset_Notes.md:3, 51`). Anatomical visual reference: Australian Museum species page (public educational reference; no photo pixels copied). | **NEEDS OWNER VERIFICATION** | Confirm & archive origin/license of initial `Ocellaris_Clownfish.blend` (in-house vs CC0 vs purchased commercial license). |
| `ArtSource/ImportedSources/Creatures/amphiprion_ocellaris/amphiprion_ocellaris.fbx` | Static FBX exported via `tools/blender/export_creature.py` -> `/Game/Imported/Fish/amphiprion_ocellaris` | Derived directly from `amphiprion_ocellaris.blend`. | **NEEDS OWNER VERIFICATION** (inherits `.blend` status) | Same as `amphiprion_ocellaris.blend`. |
| `ArtSource/ImportedSources/Creatures/amphiprion_ocellaris/Ocellaris_{Eye,Fins,Pectoral,Skin}_Albedo.png` & `Ocellaris_{Fins,Pectoral,Skin}_Normal.png` (7 PNGs) | 1024×512 to 2048×2048 PBR Albedo/Normal textures | SHA-256 identical to images packed inside `amphiprion_ocellaris.blend` (per `Asset_Notes.md:47`). | **NEEDS OWNER VERIFICATION** (inherits `.blend` status) | Confirm original texture creation in `Ocellaris_Clownfish.blend` is clean for commercial distribution. |
| `ArtSource/Creatures/cephalopholis_miniata/cephalopholis_miniata.blend` | Blender 5.3 source (17,926 tris, 17-bone `Armature`, 6 animation clips, 8 packed textures) | Committed in `331e528` & `3db03eb` (`kuroko-street`, Antigravity + Claude). `Asset_Notes.md:9` states re-sculpted from 3D scan `OKINAWA207-W08-1-2` (*Neptune grouper*, reported CC0 by team), with **zero copied pixels** from scan or reference photos. `BLENDER_GROUPER_PROMPT.md:156` notes a watermarked stock photo was viewed strictly as an open-mouth anatomy reference and **never** copied into textures. | **NEEDS LICENSE RECEIPT ARCHIVE** | Archive exact download URL & license snapshot of `OKINAWA207-W08-1-2` (likely *ffish.asia / floraZia.com* on Sketchfab; confirm strictly **CC0 1.0** vs **CC-BY 4.0**). Confirm zero pixels from reference photos exist in the 8 PNGs. |
| `ArtSource/Creatures/cephalopholis_miniata/export/cephalopholis_miniata_skeletal.fbx` | Rigged Skeletal Mesh + 6 animations (`Swim_Slow`, `Swim_Fast`, `Turn_L`, `Turn_R`, `Bite`, `Idle_Hover`) -> `/Game/Imported/Fish/Skeletal/` | Exported via `tools/blender/export_skeletal.py` from `cephalopholis_miniata.blend`; rigged in-house (Antigravity + Claude). | **NEEDS LICENSE RECEIPT ARCHIVE** (inherits `.blend` status) | Same as `cephalopholis_miniata.blend`. |
| `ArtSource/ImportedSources/Creatures/cephalopholis_miniata/cephalopholis_miniata{,_LOD1,_LOD2}.fbx` (3 FBX) | Static LOD0 (`17,926` tris), LOD1 (`8,948` tris), LOD2 (`4,472` tris) -> `/Game/Imported/Fish/` & `/Game/Imported/Fish/LODs/` | Exported via `tools/blender/export_creature.py` & `make_creature_lod.py` from `cephalopholis_miniata.blend`. | **NEEDS LICENSE RECEIPT ARCHIVE** (inherits `.blend` status) | Same as `cephalopholis_miniata.blend`. |
| `ArtSource/ImportedSources/Creatures/cephalopholis_miniata/Grouper_{Eye,Fins,Pectoral,Skin}_{Albedo,Normal}.png` (8 PNGs) | 1024×1024 to 4096×2048 PBR Albedo/Normal textures | Hand/AI-assisted painted from scratch in Blender workflow (per `Asset_Notes.md:9`: *"ไม่ได้คัดลอกพิกเซลจากสแกนหรือรูปถ่าย"*). | **CLEAN** (verify AI-assisted painting disclosure if applicable) | Confirm whether any generative image tool painted base layers; if purely procedural/hand-painted in Blender, mark Non-AI. |
| `ArtSource/ImportedSources/Creatures/cephalopholis_miniata/motion_spec.json` | JSON numeric biomechanics telemetry (`0.75 Hz`, `0.18 BL`, jaw hinge) | Derived by frame-measuring 3 local reference MP4 clips (not in repo, not shipped). Numeric biomechanical facts are non-copyrightable; reference MP4s are excluded from repo/builds. | **CLEAR (In-House Data)** | None (do not commit external MP4 videos). |
| `ArtSource/Creatures/*/{Ocellaris_Views,Coral_Hind_Views,Coral_Hind_Nursery}.jpg` & `Asset_Notes.md` | Internal preview renders & documentation | Not imported into UE 5.8 (`import_nursery.py` ignores them); not shipped in packaged Windows build. | **CLEAR (Internal Dev Docs Only)** | Keep excluded from Windows Release ZIP. |

### 1.2 Legacy ReefKit FBX Assets (`ArtSource/ImportedSources/ReefKit/`)

| Asset Path | Generator / Origin | Import Target | Commercial Status |
|---|---|---|---|
| `ArtSource/build_reef.py` & `ArtSource/NurseryReef.blend` | **100% Original In-House Blender Python Procedural Script** (`7efe1e5`, RNG seed `7328`) | Source generator for 7 ReefKit FBX files | **CLEAR — 100% In-House Proprietary** |
| `ArtSource/ImportedSources/ReefKit/LimestoneBoulder.fbx` | Generated procedurally by `ArtSource/build_reef.py::limestone()` | `/Game/Imported/Reef/LimestoneBoulder` (Nanite) | **CLEAR — 100% In-House Proprietary** |
| `ArtSource/ImportedSources/ReefKit/LimestoneShelf.fbx` | Generated procedurally by `ArtSource/build_reef.py::limestone()` | `/Game/Imported/Reef/LimestoneShelf` (Nanite) | **CLEAR — 100% In-House Proprietary** |
| `ArtSource/ImportedSources/ReefKit/Staghorn.fbx` | Generated procedurally by `ArtSource/build_reef.py::staghorn()` | `/Game/Imported/Reef/Staghorn` (Nanite) | **CLEAR — 100% In-House Proprietary** |
| `ArtSource/ImportedSources/ReefKit/PlateCoral.fbx` | Generated procedurally by `ArtSource/build_reef.py::plates()` | `/Game/Imported/Reef/PlateCoral` (Nanite) | **CLEAR — 100% In-House Proprietary** |
| `ArtSource/ImportedSources/ReefKit/TubeSponges.fbx` | Generated procedurally by `ArtSource/build_reef.py::sponges()` | `/Game/Imported/Reef/TubeSponges` (Nanite) | **CLEAR — 100% In-House Proprietary** |
| `ArtSource/ImportedSources/ReefKit/Seagrass.fbx` | Generated procedurally by `ArtSource/build_reef.py::seagrass()` | `/Game/Imported/Reef/Seagrass` (Nanite) | **CLEAR — 100% In-House Proprietary** |
| `ArtSource/ImportedSources/ReefKit/Kelp.fbx` | Generated procedurally by `ArtSource/build_reef.py::kelp()` | `/Game/Imported/Reef/Kelp` (Nanite) | **CLEAR — 100% In-House Proprietary** |

---

## 2. Procedurally Generated 3D Meshes, Materials & Niagara VFX (`Unreal/NurseryPreview/Tools/`)

### 2.1 All 34 Procedural 3D Meshes (`.obj`) — 100% Mathematical Python/NumPy Geometry

Zero external 3D models, zero photogrammetry scans, and zero AI 3D generators were used for any of the **34 `.obj` meshes** below. All geometry is deterministically computed via in-house NumPy math (`Catmull-Rom` splines, `NACA-0012` hydrofoil equations, `fBM` / ridged noise, parametric tubes & concentric grids).

#### A. Procedural Anatomical Creatures — `generate_creatures.py` (5 Meshes)
| File (`Unreal/NurseryPreview/Tools/Meshes/`) | Vertices | Triangles | UE Destination | Provenance / License |
|---|---:|---:|---|---|
| `whale_shark.obj` (*Rhincodon typus*) | 3,780 | 7,516 | `/Game/Imported/Fish/whale_shark` | 100% In-House Python/NumPy Procedural · Proprietary |
| `reef_shark.obj` (*Carcharhinus melanopterus*) | 3,408 | 6,672 | `/Game/Imported/Fish/reef_shark` | 100% In-House Python/NumPy Procedural · Proprietary |
| `moray_eel.obj` (*Gymnothorax javanicus*) | 2,906 | 5,632 | `/Game/Imported/Fish/moray_eel` | 100% In-House Python/NumPy Procedural · Proprietary |
| `barracuda.obj` (*Sphyraena barracuda*) | 2,418 | 4,716 | `/Game/Imported/Fish/barracuda` | 100% In-House Python/NumPy Procedural · Proprietary |
| `chromis_reef.obj` (*Chromis viridis*) | 1,466 | 2,896 | `/Game/Imported/Fish/chromis_reef` | 100% In-House Python/NumPy Procedural · Proprietary |

#### B. Underwater Reef, Biome & Ocean Surface Meshes — `generate_reef_kit.py` (17 Meshes)
| File (`Unreal/NurseryPreview/Tools/Meshes/`) | Vertices | Triangles | UE Destination (Nanite / Collision) | Provenance / License |
|---|---:|---:|---|---|
| `reef_boulder_craggy.obj` | 3,888 | 7,632 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `reef_shelf_overhang.obj` | 3,952 | 7,752 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `reef_arch_karst.obj` | 2,304 | 4,536 | `/Game/Imported/Reef/` (Complex Concave) | 100% In-House Python/NumPy Procedural · Proprietary |
| `coral_table_tiered.obj` | 4,218 | 8,016 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `coral_staghorn_lush.obj` | 4,840 | 8,928 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `coral_brain_ribbed.obj` | 3,456 | 6,768 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `coral_tube_cluster.obj` | 2,149 | 4,158 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `kelp_frond_stalk.obj` | 2,670 | 4,200 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `seagrass_tuft.obj` | 624 | 728 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `pebble_cluster.obj` | 1,600 | 2,880 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `anemone_cluster.obj` | 3,294 | 6,144 | `/Game/Imported/Reef/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `plankton_cluster.obj` | 600 | 960 | `/Game/Imported/Reef/` (Non-Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `sunbeam_shaft.obj` | 192 | 336 | `/Game/Imported/Reef/` (Non-Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `shipwreck_hull.obj` | 2,130 | 3,960 | `/Game/Imported/Reef/` (Complex Concave) | 100% In-House Python/NumPy Procedural · Proprietary |
| `shipwreck_ribs.obj` | 364 | 676 | `/Game/Imported/Reef/` (Complex Concave) | 100% In-House Python/NumPy Procedural · Proprietary |
| `mangrove_root_cluster.obj` | 1,738 | 3,392 | `/Game/Imported/Reef/` (Complex Concave) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_OceanSurfaceGrid.obj` *(Phase 3 `#165`, 550 m concentric radial grid)* | 12,033 | 23,936 | `/Game/Imported/Reef/SM_OceanSurfaceGrid` (No Collision) | 100% In-House Python/NumPy Procedural · Proprietary |

#### C. Phase 4 Above-Water Andaman Archipelago & 4-Biome Skyline — `generate_reef_kit.py` (11 Meshes)
| File (`Unreal/NurseryPreview/Tools/Meshes/`) | Vertices | Triangles | UE Destination | Provenance / License |
|---|---:|---:|---|---|
| `SM_KarstIslandStack_A.obj` | 3,121 | 6,180 | `/Game/Imported/Surface/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_KarstIslandStack_B.obj` | 3,121 | 6,180 | `/Game/Imported/Surface/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_KarstIslandStack_C.obj` | 3,121 | 6,180 | `/Game/Imported/Surface/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_TidalSandbar.obj` | 1,801 | 3,444 | `/Game/Imported/Surface/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_BasaltSeaPillar.obj` | 549 | 1,026 | `/Game/Imported/Surface/` (Nanite) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_TropicalPalm_A.obj` | 778 | 1,216 | `/Game/Imported/Surface/` (WPO, No Collision) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_TropicalPalm_B.obj` | 878 | 1,360 | `/Game/Imported/Surface/` (WPO, No Collision) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_CliffFoliage.obj` | 2,644 | 4,572 | `/Game/Imported/Surface/` (WPO, No Collision) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_ShipwreckBrokenMast.obj` | 438 | 790 | `/Game/Imported/Surface/` (WPO, No Collision) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_MangroveCanopy.obj` | 1,530 | 2,760 | `/Game/Imported/Surface/` (WPO, No Collision) | 100% In-House Python/NumPy Procedural · Proprietary |
| `SM_Seabird.obj` | 128 | 198 | `/Game/Imported/Surface/` (ISM WPO, No Collision) | 100% In-House Python/NumPy Procedural · Proprietary |

#### D. Phase 5 GPU Plankton Sprite Card & Runtime Procedural Terrain
| Asset | Geometry | UE Destination / Runtime | Provenance / License |
|---|---|---|---|
| `SM_PlanktonCard.obj` (`generate_reef_kit.py::gen_plankton_card`) | 4 verts / 2 tris (1×1 cm unit quad for 2,048+ GPU ISM Plankton) | `/Game/Imported/VFX/SM_PlanktonCard` | 100% In-House Python/NumPy Procedural · Proprietary |
| Runtime Seabed Terrain (`NurseryPreviewMode.cpp:290`) | Dynamic heightfield mesh built at runtime via `UProceduralMeshComponent` | Runtime actor (`Ground`) | 100% In-House C++ Procedural · Proprietary |

### 2.2 Procedural Unreal Materials, MPC & Niagara VFX Systems (`import_nursery.py`)

All **75 Unreal Materials**, **1 MaterialParameterCollection**, and **6 GPU Stateless Niagara Systems** are built programmatically via `Unreal/NurseryPreview/Tools/import_nursery.py` (3,824 lines) with custom in-house HLSL nodes:

| Asset Group | Count | Exact Asset Names (`/Game/Imported/Materials/` & `/Game/Imported/VFX/`) | Provenance / License |
|---|---:|---|---|
| **Global Environment MPC** | 1 | `MPC_NurseryEnvironment` (15 scalar parameters: `NightFactor`, `SunElevation`, `CausticBoost`, `BiolumBoost`, `WaveTime`, `CameraAboveWater`, `WetLensAlpha`, `DepthMeters`, `BiomeId`, `DuskFactor`, `StormFactor`, `PlayerScaleFactor`, `PlayerPosX/Y/Z`) | 100% In-House Python/HLSL · Proprietary |
| **Dual-Domain Ocean, Sky, Lighting & PP** | 5 | `M_NurseryWaterReef` (Gerstner + Snell's Window + Fresnel), `M_CausticsLightFunction`, `M_UnderwaterPostProcess` (Beer-Lambert + Wet Lens), `M_NurseryVolumetricCloud`, `M_NurseryGodRay` | 100% In-House Python/HLSL · Proprietary |
| **Underwater Reef & Biome Shaders** | 12 | `M_NurseryReefSand`, `M_NurseryLimestone`, `M_NurseryCoralWarm`, `M_NurseryCoralViolet`, `M_NurseryCoralAqua`, `M_NurseryCoralGold`, `M_NurseryAnemone`, `M_NurseryKelp`, `M_NurseryBoidsSchool`, `M_NurseryShipwreckHull`, `M_NurseryShipwreckLantern`, `M_NurseryMangroveBark` | In-House HLSL graphs (sample PBR textures audited in Section 3) |
| **Above-Water Archipelago Shaders (Phase 4)** | 8 | `M_SurfaceKarstCliff`, `M_SurfaceTidalSand`, `M_SurfaceTropicalPalm`, `M_SurfaceCliffFoliage`, `M_SurfaceShipwreckMast`, `M_SurfaceMangroveCanopy`, `M_SurfaceBasaltPillar`, `M_SurfaceSeabird` | In-House HLSL graphs (sample PBR textures audited in Section 3) |
| **Hero Creature Static & Skeletal Shaders** | 12 | `M_Ocellaris{Skin,Fins,Pectoral,Eye}`, `M_Grouper{Skin,Fins,Pectoral,Eye}`, `M_GrouperSkel{Skin,Fins,Pectoral,Eye}` (Lighthill WPO + Evolution Mutations + WetSheen) | In-House HLSL graphs (sample creature textures audited in Section 1.1) |
| **Procedural Creature & AI Fish Shaders** | 20 | `M_Moray{Skin,Fins,Eye,Teeth}`, `M_WhaleShark{Skin,Fins,Eye}`, `M_Barracuda{Skin,Fins,Eye,Teeth}`, `M_Shark{Skin,Fins,Eye,Teeth}`, `M_NurseryChromis`, `M_Chromis{Fins,Eye}`, `M_NurseryCoralHind`, `M_NurseryRival` | 100% In-House Procedural HLSL · Proprietary |
| **Apex Boss Shaders** | 4 | `M_BossOldScar`, `M_BossPhantom`, `M_BossIronjaw`, `M_BossMangroveKing` | 100% In-House Procedural HLSL · Proprietary |
| **Legacy VFX & Gameplay Prop Shaders** | 8 | `M_NurseryBubble`, `M_NurseryBloodMist`, `M_NurseryPlankton`, `M_NurseryMarineSnow`, `M_NurseryFlesh`, `M_NurseryBeacon`, `M_NurseryDenBeacon`, `M_NurseryEgg` | 100% In-House Procedural HLSL · Proprietary |
| **Phase 5 Niagara VFX Shaders** | 6 | `M_VfxBreachSpray`, `M_VfxAirDroplet`, `M_VfxSplashCrown`, `M_VfxTailBubble`, `M_VfxPlankton`, `M_VfxBloodScale` | 100% In-House Procedural HLSL · Proprietary |
| **Phase 5 GPU Stateless Niagara Systems** | 6 | `NS_SurfaceBreachBurst`, `NS_AirborneDropletTrail`, `NS_SplashReentryCrown`, `NS_TailBubbleRibbon`, `NS_MarineSnowPlankton`, `NS_CombatBloodScaleBurst` | Duplicated from UE 5.8 built-in engine templates (`/Niagara/DefaultAssets/Templates/Systems/{DirectionalBurst,Fountain}Lightweight`) + In-House Custom HLSL sprite renderers · Covered by **Unreal Engine 5.8 EULA** |

---

## 3. Textures, UI Art & Steam AI-Generated Content Disclosure Matrix

### 3.1 Complete Texture & UI Raster Asset Audit (`Tools/Textures/` & `Tools/UI/` — 20 PNGs)

| Asset Path | Resolution | Pipeline / Origin | AI Involvement | Runtime Usage |
|---|---|---|---|---|
| `Tools/Textures/T_Sand_Albedo.png`, `T_Sand_Normal.png`, `T_Sand_ORM.png` | 1024×1024 RGB | Base albedo JPG (`andaman_coral_sand_albedo_v3_*.jpg`) generated via AI image tool during dev, then mathematically converted to seamless periodic tile, Scharr normal map & ORM in `generate_pbr_textures.py`. | **Pre-Generated AI Base + Procedural PBR** | Active (`/Game/Imported/Reef/Textures/`) |
| `Tools/Textures/T_Rock_Albedo.png`, `T_Rock_Normal.png`, `T_Rock_ORM.png` | 1024×1024 RGB | Base albedo JPG (`tropical_karst_limestone_albedo_*.jpg`) generated via AI image tool, then post-processed into seamless Albedo/Normal/ORM in `generate_pbr_textures.py`. | **Pre-Generated AI Base + Procedural PBR** | Active (`/Game/Imported/Reef/Textures/`) |
| `Tools/Textures/T_Coral_Albedo.png`, `T_Coral_Normal.png`, `T_Coral_ORM.png` | 1024×1024 RGB | Base albedo JPG (`coral_albedo_seamless_v2_*.jpg`) generated via AI image tool, then post-processed into seamless Albedo/Normal/ORM in `generate_pbr_textures.py`. | **Pre-Generated AI Base + Procedural PBR** | Active (`/Game/Imported/Reef/Textures/`) |
| `Tools/Textures/T_Kelp_Albedo.png`, `T_Kelp_Normal.png`, `T_Kelp_ORM.png` | 1024×1024 RGB | Base albedo JPG (`kelp_frond_albedo_v3_*.jpg`) generated via AI image tool, then post-processed into seamless Albedo/Normal/ORM in `generate_pbr_textures.py`. | **Pre-Generated AI Base + Procedural PBR** | Active (`/Game/Imported/Reef/Textures/`) |
| `Tools/Textures/T_WaterCaustics.png` | 1024×1024 RGB | `generate_pbr_textures.py::generate_voronoi_caustics()` — dual-layer periodic Voronoi cell boundary math (`seed=2026`). | **NONE (100% Math/Procedural)** | Active (`/Game/Imported/Reef/Textures/`) |
| `Tools/Textures/T_WaterWave_Normal.png` | 1024×1024 RGB | `generate_pbr_textures.py::generate_water_wave_normal()` — 2D FFT Phillips/JONSWAP ocean wave spectrum (`seed=777`). | **NONE (100% Math/Procedural)** | Active (`/Game/Imported/Reef/Textures/`) |
| `Tools/Textures/T_SharkDenticles_Normal.png` | 512×512 RGB | `generate_pbr_textures.py::generate_shark_denticles_normal()` — trigonometric diamond ridges + periodic Gaussian grain (`seed=303`). | **NONE (100% Math/Procedural)** | Active (`/Game/Imported/Fish/Textures/`) |
| `Tools/UI/T_FishScales_Normal.png` | 512×512 RGB | `generate_pbr_textures.py::generate_fish_scales_normal()` — mathematical overlapping cycloid scale dome + Scharr normal. | **NONE (100% Math/Procedural)** | Active (`/Game/Imported/Fish/Textures/`) |
| `Tools/UI/T_UI_Icon_Lunge.png` | 256×256 RGBA | Stylized raster ability icon (committed `54b1a9a`, AI-assisted 2D art with alpha cutout). | **Pre-Generated AI-Assisted 2D Art** | Active — drawn in Loadout & Gameplay HUD (`NurseryHUD.cpp:2086, 4283`) |
| `Tools/UI/T_UI_Icon_Dart.png` | 256×256 RGBA | Stylized raster ability icon (committed `54b1a9a`, AI-assisted 2D art with alpha cutout). | **Pre-Generated AI-Assisted 2D Art** | Active — drawn in Loadout & Gameplay HUD (`NurseryHUD.cpp:2085, 4282`) |
| `Tools/UI/T_UI_Icon_CoilStrike.png` | 256×256 RGBA | Stylized raster ability icon (committed `f92ff24`, AI-assisted 2D art with alpha cutout). | **Pre-Generated AI-Assisted 2D Art** | Active — drawn in Loadout & Gameplay HUD (`NurseryHUD.cpp:2086, 4283`) |
| `Tools/UI/T_UI_Logo.png` | 512×472 RGBA | Stylized raster game logo badge (committed `54b1a9a`, AI-assisted 2D art). | **Pre-Generated AI-Assisted 2D Art** | **LEGACY / UNUSED ON SCREEN** — still imported into `/Game/Imported/UI/T_UI_Logo` and loaded into `LogoTexture` (`NurseryHUD.cpp:70`), but **never drawn** since Phase 0 replaced it with frameless HarfBuzz vector typography. *Recommend removing prior to release if unused.* |

### 3.2 Steamworks AI-Generated Content Disclosure Table (Ready for Steam Content Survey)

Under Valve's **Steamworks Content Survey** rules, generative AI usage is split into **Pre-Generated** (shipped static assets created with AI tools during development) and **Live-Generated** (AI generating content dynamically during gameplay).

| Category | Used in FISH UR FOOD? | Exact Scope & Honest Explanation |
|---|---|---|
| **Pre-Generated AI Content (Shipped Static Assets)** | **YES** *(as of v0.7 build)* | **1.** Four seamless surface environment base albedo textures (`T_Sand_Albedo`, `T_Rock_Albedo`, `T_Coral_Albedo`, `T_Kelp_Albedo`) were pre-generated using AI image tools during development and subsequently transformed via in-house Python scripts (`generate_pbr_textures.py`) into periodic seamless tiles, Scharr normal maps, and packed ORM maps.<br>**2.** Three stylized 2D species ability icons (`T_UI_Icon_Lunge`, `T_UI_Icon_Dart`, `T_UI_Icon_CoilStrike`) — and currently the legacy unused `T_UI_Logo` asset if retained in `/Game/Imported/UI/` — were created with AI-assisted 2D image generation and edited with alpha transparency.<br>**3.** AI coding/modeling assistants (Antigravity / Claude) were used as developer productivity tools during C++ engineering, Blender asset iteration, and bilingual documentation. |
| **Non-AI Procedural / In-House Shipped Assets** | **YES (Majority of Game)** | **100% of Audio** (6 looping channels + 32 SFX synthesized mathematically in C++ PCM); **all 34 procedural `.obj` meshes** (creatures, reefs, 550 m ocean grid, 11 above-water archipelago islands/palms/masts/seabirds, plankton card) + runtime `UProceduralMeshComponent` terrain + 7 `ArtSource/build_reef.py` FBXs; **all 75 HLSL shaders & 6 Niagara VFX systems**; **4 procedural textures** (`T_WaterCaustics`, `T_WaterWave_Normal`, `T_SharkDenticles_Normal`, `T_FishScales_Normal`); **all C++ gameplay, AI, physics, savegame, and Canvas/HarfBuzz UI systems**. |
| **Live-Generated AI Content (At Runtime)** | **NO (ZERO)** | **FISH UR FOOD contains ZERO live generative AI at runtime.** The game runs 100% offline with deterministic C++ simulation, finite-state marine AI, and fixed localized EN/TH strings. No LLM APIs, no runtime image/audio synthesis models, and no external generative network endpoints exist in the packaged executable. |

> [!TIP]
> **Suggested Public Steam Store AI Disclosure Copy (if shipping current textures/icons):**
> *"AI-assisted image generation tools were used during development to help create a small subset of pre-generated static environment base textures (sand, limestone rock, coral, and kelp, further processed via custom procedural PBR pipelines) and three 2D ability HUD icons. All 3D shaders, procedural ocean/archipelago geometry, procedural C++ audio/music, gameplay systems, and UI rendering run entirely offline with zero live-generated AI content at runtime."*

---

## 4. Typography & Font Licensing Audit — CRITICAL REDISTRIBUTION RULES

Audited directly from `Unreal/NurseryPreview/Source/NurseryPreview/NurseryHUD.cpp:75–134`. Zero font files are committed inside the repository itself; at runtime, `ANurseryHUD::EnsureUITextures()` loads font files from two distinct locations:

| Font File | Referenced Path in `NurseryHUD.cpp` | Copyright / Foundry | License | Safe to Redistribute in Release ZIP / `.pak`? | Action / Compliance Rule |
|---|---|---|---|---|---|
| **`Roboto-Black.ttf`** | `FPaths::EngineContentDir() / "Slate/Fonts/Roboto-Black.ttf"` (`L75`) | Google LLC / Christian Robertson | **Apache License 2.0** | **YES — SAFE TO SHIP** (staged automatically by UE 5.8) | Include Apache 2.0 notice in `THIRD_PARTY_NOTICES.txt`. |
| **`Roboto-Bold.ttf`** | `FPaths::EngineContentDir() / "Slate/Fonts/Roboto-Bold.ttf"` (`L76`) | Google LLC / Christian Robertson | **Apache License 2.0** | **YES — SAFE TO SHIP** (staged automatically by UE 5.8) | Include Apache 2.0 notice in `THIRD_PARTY_NOTICES.txt`. |
| **`Roboto-Regular.ttf`** | `FPaths::EngineContentDir() / "Slate/Fonts/Roboto-Regular.ttf"` (`L107`) | Google LLC / Christian Robertson | **Apache License 2.0** | **YES — SAFE TO SHIP** (staged automatically by UE 5.8) | Include Apache 2.0 notice in `THIRD_PARTY_NOTICES.txt`. |
| **`Roboto-Light.ttf`** | `FPaths::EngineContentDir() / "Slate/Fonts/Roboto-Light.ttf"` (`L108`) | Google LLC / Christian Robertson | **Apache License 2.0** | **YES — SAFE TO SHIP** (staged automatically by UE 5.8) | Include Apache 2.0 notice in `THIRD_PARTY_NOTICES.txt`. |
| **`NotoSansThai-Regular.ttf`** | `FPaths::EngineContentDir() / "Slate/Fonts/NotoSansThai-Regular.ttf"` (`L79`) | Google LLC | **SIL Open Font License (OFL) 1.1** | **YES — SAFE TO SHIP** (staged automatically by UE 5.8) | Preserve full SIL OFL 1.1 copyright & license text in `THIRD_PARTY_NOTICES.txt`; never sell the font standalone. |
| **`LeelaUIb.ttf`** *(Leelawadee UI Bold)* | `C:/Windows/Fonts/LeelaUIb.ttf` (`L78`) | **Microsoft Corporation** (Proprietary Windows System Font) | **Microsoft Windows EULA — NO REDISTRIBUTION PERMITTED** | **NO — STRICTLY FORBIDDEN TO BUNDLE OR REDISTRIBUTE** | **NEVER copy, cook, embed, or ship `LeelaUIb.ttf` inside the game build, `.pak`, or release ZIP!** Current code only probes the user's local OS directory (`FileExists`) at runtime and falls back to OFL `NotoSansThai-Regular.ttf` if absent. |
| **`LeelawUI.ttf`** *(Leelawadee UI Regular)* | `C:/Windows/Fonts/LeelawUI.ttf` (`L110`) | **Microsoft Corporation** (Proprietary Windows System Font) | **Microsoft Windows EULA — NO REDISTRIBUTION PERMITTED** | **NO — STRICTLY FORBIDDEN TO BUNDLE OR REDISTRIBUTE** | **NEVER copy, cook, embed, or ship `LeelawUI.ttf` inside the game build, `.pak`, or release ZIP!** Same runtime-only local fallback posture as `LeelaUIb.ttf`. |

> [!CAUTION]
> **Packaging & QA Release Gate Check for Fonts:**
> 1. Before zipping any Windows Release build (`Build/UnrealNursery/Windows/`), verify via file scan that **ZERO** `Leela*.ttf` (or other Microsoft Windows fonts) exist inside the staged output directory or `.pak` archive.
> 2. **Optional Engineering Enhancement (Post-v1.0 / Proton / Steam Deck Compatibility):** Because Steam Deck (Proton/Linux) or minimal Windows installations without Thai font packs do not have `C:/Windows/Fonts/LeelaUIb.ttf`, the game cleanly falls back to UE 5.8's packaged `NotoSansThai-Regular.ttf`. If you want identical Bold vs Regular Thai weight across every OS without ever probing `C:/Windows/Fonts/`, bundle open-licensed `NotoSansThai-Bold.ttf` (SIL OFL 1.1) alongside `NotoSansThai-Regular.ttf` in a future update.

---

## 5. Game Engine, Plugins, Runtime Libraries & C++ Codebase

Audited from `Unreal/NurseryPreview/NurseryPreview.uproject`, `Unreal/NurseryPreview/Source/NurseryPreview/NurseryPreview.Build.cs`, and `Unreal/NurseryPreview/Source/`.

| Component | Version / Path | License / Terms | Ships in Windows Build? | Obligations / Notes |
|---|---|---|---|---|
| **Unreal Engine 5.8** | `EngineAssociation: "5.8"` (`NurseryPreview.uproject`) | **Unreal Engine End User License Agreement (EULA)** — Epic Games, Inc. | **Yes** (Win64 Runtime) | Mandatory trademark & copyright notices in credits & `THIRD_PARTY_NOTICES.txt`. Standard commercial royalty: **5% of gross revenue exceeding USD $1,000,000** per product lifetime (**0%** on Epic Games Store sales; submit Epic Games Release Notification Form upon commercial launch). |
| **Niagara Plugin** | Built-in UE 5.8 (`NurseryPreview.uproject:37`) | Unreal Engine 5.8 EULA | **Yes** | Runtime GPU Stateless VFX (`UNiagaraComponent`, `UNiagaraSystem`). |
| **ProceduralMeshComponent Plugin** | Built-in UE 5.8 (`NurseryPreview.uproject:33`) | Unreal Engine 5.8 EULA | **Yes** | Runtime seabed procedural geometry (`UProceduralMeshComponent`). |
| **Slate / SlateCore / RenderCore** | Built-in UE 5.8 (`NurseryPreview.Build.cs:8`) | Unreal Engine 5.8 EULA | **Yes** | UI font measurement, glyph cache, Canvas rendering. |
| **HarfBuzz** | Bundled inside UE 5.8 Slate (`ETextShapingMethod::FullShaping` in `NurseryHUD.cpp`) | **"Old MIT" License** (HarfBuzz / Behdad Esfahbod & contributors) | **Yes** (via UE 5.8) | Reproduce copyright & Old MIT license notice in `THIRD_PARTY_NOTICES.txt`. |
| **FreeType** | Bundled inside UE 5.8 Slate font rasterizer | **FreeType License (FTL)** / GPLv2 dual-licensed | **Yes** (via UE 5.8) | Reproduce FTL attribution notice (`www.freetype.org`) in `THIRD_PARTY_NOTICES.txt`. |
| **PythonScriptPlugin & EditorScriptingUtilities** | `TargetAllowList: ["Editor"]` (`NurseryPreview.uproject:14–27`) | Unreal Engine 5.8 EULA | **No** (Editor-only) | Used only during offline asset import (`import_nursery.py`); excluded from packaged Win64 shipping builds. |
| **Python Offline Tooling (`numpy`, `Pillow`, `Blender 5.3` Python API)** | `Unreal/NurseryPreview/Tools/*.py`, `ArtSource/build_reef.py`, `tools/blender/*.py` | BSD-3-Clause (`NumPy`), MIT-CMU (`Pillow`), GPL-3.0 (`Blender` — applies only to Blender binary/scripts, **NOT** to exported `.obj`/`.fbx`/`.png` artwork outputs!) | **No** (Offline Dev Pipeline Only) | None of these Python/Blender runtimes ship in the Windows game build. Exported meshes and PNGs remain 100% owned by the project. |
| **`NurseryPreview` Pure C++ Source (17 files)** | `Unreal/NurseryPreview/Source/NurseryPreview/*` + `*.Target.cs` | **Proprietary / All Rights Reserved** (In-House Original C++) | **Yes** (compiled Win64 binary) | 100% in-house module (`NurseryAudio`, `NurseryHUD`, `NurseryPreviewMode`, `NurserySwimmer`, `NurseryPredatorAI`, `NurseryPhotoStudio`, `NurseryFishAnimInstance`, `NurseryTypes`, `NurserySave`). |

---

## 6. Commercial Release Provenance Sign-Off Checklist (`@dannypsx`)

> **Action Required by Project Owner (`dannypsx`) to close GitHub Issue `#21` (`[R02]`):**

- [ ] **Verify Clownfish Seed (`Ocellaris_Clownfish.blend`):** Confirmed commercial rights and archived source proof/receipt for the seed file used in `ArtSource/Creatures/amphiprion_ocellaris/amphiprion_ocellaris.blend`.
- [ ] **Verify Coral Hind Base Scan (`OKINAWA207-W08-1-2`):** Archived original URL/license screenshot confirming **CC0 1.0** (or added mandatory attribution to `THIRD_PARTY_NOTICES.txt` if CC-BY).
- [ ] **Verify Zero Watermarked Reference Pixels:** Confirmed zero pixels from reference stock photos or videos were copied into `Grouper_*.png` or `Ocellaris_*.png`.
- [ ] **Enforce Font Non-Redistribution Rule:** Verified staged Windows Release package contains **zero** `LeelaUIb.ttf` / `LeelawUI.ttf` files, ships only UE-packaged Apache/OFL fonts (`Roboto`, `NotoSansThai`), and bundles `docs/legal/THIRD_PARTY_NOTICES.txt` at the release zip root.
- [ ] **Finalize Steam AI Disclosure Decision:** Either submit the Pre-Generated AI disclosure in Section 3.2 (and remove unused `T_UI_Logo.png` if desired) OR replace the 4 AI-assisted environment base albedos + 3 UI icons prior to Steam launch.
- [ ] **Unreal Engine Release Filing:** File Epic Games' Unreal Engine Release Form upon commercial release and include the required Unreal® trademark/copyright notice in-game and in `THIRD_PARTY_NOTICES.txt`.

| Field | Value |
|---|---|
| **Project Owner** | `dannypsx` |
| **Sign-Off Date** | `____-__-__` |
| **Status** | `[ ] Cleared for Closed Beta` / `[ ] Cleared for Commercial Release` |
