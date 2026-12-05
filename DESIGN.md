# FISH UR FOOD — Design System (`DESIGN.md`)

> **Visual World:** *Enchanted Fantasy Ocean Sanctuary* — **ABZÛ × Ori and the Will of the Wisps × Endless Ocean Luminous**
> **Emotional Target:** Luminous, dreamy, gentle, uncluttered, alive — a warm fairytale reef you want to dive into.

---

## 1. Visual Identity & Anti-Reference (Absolute Bans)

### What We Commit To
- **80%+ Breathing Ocean:** The living 3D reef, sunlit water shafts, drifting plankton, and hero fish are the star. UI recedes like moonlight on water.
- **Organic Softness:** True circular-end pills (`DrawSoftPill`), smooth 8-layer Gaussian glow orbs (`DrawSoftGlowOrb`), delicate 4-point celestial stars (`DrawFantasyStar`), and band-free watercolor edge veils (`DrawHGrad` / `DrawVGrad` / radial mist).
- **Warm-vs-Cool Jewel Harmony:** Cool luminous aquamarine-turquoise ocean water paired with warm champagne-pearl gold UI highlights and vibrant warm-toned reef fish (scarlet-orange Coral Hind, tangerine Clownfish, emerald Giant Moray).
- **Airy Typography:** Clean Title Case (English) and native HarfBuzz-shaped Thai (`LeelaUIb.ttf` / `NotoSansThai-Regular.ttf`). Soft dark-teal drop shadow (`DrawSoftVecText`) — zero harsh black outlines on sanctuary/menu surfaces.

### Absolute Bans (Anti-ARK / Anti-Slop Rules)
1. **NO 45° Sci-Fi Chamfered Metal Boxes** on sanctuary/title or serene menus.
2. **NO Blinding Electric-Cyan Wireframe Borders** or stacked neon rings around buttons.
3. **NO Thick Black Text Strokes (`bOutline = true`)** on serene menu text (reserve crisp outline strictly for high-speed combat readouts over bright caustics).
4. **NO 4-Corner Stat Spreadsheets** on the Title screen — max 1 pearl counter droplet top-right, 1 poetic 2-line species signature bottom-right.
5. **NO Nested Cards inside Cards** and **NO Eyebrow/Kicker Spam** above headings — let the heading carry its own weight.
6. **NO Concentric 2–3 Ring Banding** on halos/glows — every radial glow uses ≥6–8 smooth quadratic/cubic falloff layers so edges dissolve invisibly.
7. **NO Rectangular Corner Mist Seams** — corner readability pads use `DrawSoftGlowOrb`, never sharp-edged partial `DrawHGrad` rectangles.
8. **NO Unshaped Thai Text** — every Thai string MUST render through `FCanvasShapedTextItem` (`ETextShapingMethod::FullShaping`).

---

## 2. Canonical Color Palette Tokens (`FLinearColor`)

| Token | Linear RGBA | Hex Approx | Role |
|---|---|---|---|
| `SeaMist` | `(0.006, 0.048, 0.072, 1.0)` | Deep Lagoon Teal | Left/bottom watercolor veil & radial readability mist (max alpha `0.46–0.56`, never opaque black) |
| `Ivory` | `(0.99, 0.98, 0.94, 1.0)` | Moonlight Ivory | Primary floating menu labels, species title, sparkling star cores |
| `PearlGold` | `(0.99, 0.88, 0.58, 1.0)` | Champagne Pearl | Primary CTA fill, pearl counter, tapered signature filament, rare accents |
| `OpalFoam` | `(0.68, 0.97, 0.91, 1.0)` | Opal Seafoam | Hover bloom, CTA hover state, aquatic accent, logo aura |
| `SoftMint` | `(0.88, 0.97, 0.95, 1.0)` | Seafoam Mist | Secondary captions, species Latin name, journey whisper (never dead neutral gray!) |
| `CoralPeach` | `(1.00, 0.76, 0.66, 1.0)` | Warm Coral | Gentle destructive/quit hover, subtle danger warmth |
| `DeepInk` | `(0.016, 0.062, 0.086, 1.0)` | Abyssal Ink | Text inside luminous `PearlGold` / `OpalFoam` CTA pills |
| `SunbeamCol` | `(0.86, 1.00, 0.96, 1.0)` | Sunlit Aqua | Feathered diagonal surface light shafts (`0.018–0.028` peak alpha) |

### Gameplay Combat Semantics (High-Clarity Diegetic HUD)
- Health: Coral Crimson `(0.90, 0.16, 0.18)`
- Hunger / Growth: Living Reef Green `(0.46, 0.88, 0.14)`
- Stamina / Frenzy: Sunlit Amber-Gold `(0.98, 0.76, 0.12)`
- Ability / Oxygen: Luminous Aqua `(0.24, 0.94, 0.98)`
- Colorblind Modes: Real-time Daltonization camera grading (`Protanopia`, `Deuteranopia`, `Tritanopia`) via `UpdateUnderwaterGrade()`.

---

## 3. Typography & Spacing Scale (1280×720 Baseline × `CachedTextScale`)

- **Font Stack:** `Roboto-Black.ttf` / `Roboto-Bold.ttf` (Latin) + `C:/Windows/Fonts/LeelaUIb.ttf` fallback `NotoSansThai-Regular.ttf` (Thai `0x0E00–0x0E7F`).
- **Shaping:** Mandatory `FSlateFontCache::ShapeUnidirectionalText(..., ETextShapingMethod::FullShaping)` + `FCanvasShapedTextItem`.
- **Title Sanctuary Scale:**
  - Species Signature: `25px` Ivory + `13px` SoftMint Latin
  - Primary CTA Pill (`Dive In` / `เริ่มดำน้ำ`): `20px` EN / `21px` TH (`DeepInk`)
  - Primary Menu Words: `19px` EN / `20px` TH (`Ivory` `0.94` alpha, soft shadow `0.65`)
  - Journey Whisper & Footer: `11–12px` EN / `12–13px` TH
- **Cognitive Load Rules:**
  - ≤5 top-level navigation items on Title Sanctuary.
  - ≤4 sibling choices visible per group on Loadout/Settings before tabbing/chunking.
  - Bilingual Parity: Always verify both English and Thai (`-NurseryEnglish` & `-NurseryThai`) at 1280×720 with zero clipping, overlap, or collapsed Thai tone marks.

---

## 4. 3D Title Showcase & Underwater Atmosphere (`NurserySwimmer.cpp`)

- **Title Lighting (`ShowcaseBlend`):** Warm honey-pearl key-fill `(1.00, 0.93, 0.82)` at `185 lm` (`360 cm` radius) so the hero fish glows warmly against cool water.
- **Title Post-Process Grade:** Lower contrast (`1.12 -> 0.98`), lift shadows to pastel aquamarine `(0.84, 1.04, 1.16)`, gently shift Mangrove olive toward clear turquoise `(0.88, 1.06, 1.15)` on Title only, lower harsh vignette (`-0.11`), boost dreamy bloom (`+0.28`), lift exposure (`+0.24`). **Gameplay grading remains crisp and biome-authentic when `ShowcaseBlend == 0`.**
- **Reduced Motion (`bReducedMotion`):** Suppresses drifting fireflies, sunbeam sway, pill breathing pulse, and camera shake (`0.25x`).

---

## 5. Surface Modes & Target Roadmap

| Surface | Mode | Status |
|---|---|---|
| **Title Sanctuary (`DrawTitleSanctuary`)** | Experience | **Gold Standard (Hub v5)** — Fantasy Soft Ocean benchmark |
| **Gameplay HUD (`DrawGameplayHud`)** | Operate | **AAA Senior HUD v4** — Clean corner clusters, auto-fit Thai boss bar, radial arc indicators |
| **Submenus (`Loadout`, `Evolution`, `Codex`, `Trophies`, `Settings`, `Pause`, `Dive Report`)** | Operate | Next target: migrate remaining `DrawChamferPanel` frames to Fantasy Soft Rounded Glass (`DrawSoftPill` / soft rounded cards) matching Title Hub v5 |
