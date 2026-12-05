# Game-Native Impeccable Craft Floor & Critique Rubric

Adapted from Impeccable's craft floor and critique rubric specifically for **FISH UR FOOD** (Unreal Engine 5.8 Canvas/Slate 16:9 Game UI & HUD).

---

## 1. Game Craft Floor (Verify Together on Every Batched GPU Capture)
- **Contrast over Living 3D Ocean:** Text must read effortlessly over sunlit sand, caustics, coral rock, AND dark passing fish schools. On tinted panels, tint muted secondary text from the palette (`SoftMint` / `OpalFoam`) — never muddy gray.
- **Depth without Banding:** Every glow orb (`DrawSoftGlowOrb`), pill aura (`DrawSoftPill`), and corner readability pad must dissolve seamlessly (≥6–8 quadratic/cubic layers). Zero concentric ring steps and zero rectangular mist seams.
- **Spacing & Breathing Room:** Tight visual groups, generous separation between unrelated regions, 80%+ open living ocean on Sanctuary screens, and 16:9 safe margins (≥24px edges).
- **Typography & Bilingual Parity:**
  - Crisp scale steps (Display ≥24px, Primary CTA 20–21px, Nav 19–20px, Secondary 11–13px).
  - Thai 3-tier stacks (`เริ่ม`, `แผนที่`, `ตั้งค่า`, `น้ำ`, `ฟ้า`) must never collide or clip (HarfBuzz `FullShaping` verified).
  - Auto-fit width guards (`while (Px > MinPx && MeasureVecText(...).X > MaxW) --Px;`) on any dynamic or Thai-translated label.
- **Authored Motion:** One calm focal rhythm (gentle CTA breathing + drifting sea-fireflies + slow sunbeam sway), fully damped when `bReducedMotion` is enabled.
- **Interactive & Gamepad States:** Every control shows unmistakable idle, mouse-hover, selected, disabled, and gamepad-focus states (`RegisterUiItem` + `bGamepadNavActive`).
- **Real Diegetic Copy:** Controls name concrete player actions (`Dive In` / `เริ่มดำน้ำ`, `Fish & Reef` / `เลือกปลา & แผนที่`) — zero dev jargon or placeholder strings.

## 2. Refuse List (Zero-Tolerance Anti-Slop / Anti-ARK Rules)
- **Refuse** 45° sci-fi chamfered metal frames on serene/sanctuary screens.
- **Refuse** nested cards inside cards or 4-corner stat spreadsheets on Title Hub.
- **Refuse** kicker/eyebrow micro-labels stacked above headings when the heading already speaks for itself.
- **Refuse** hard offset block shadows or thick black strokes on calm menu text.
- **Refuse** one-sided thick neon bars glued onto rounded pills (use full delicate rim, soft tint bloom, or leading `✦` star).
- **Refuse** raw unshaped `FCanvasTextItem` for Thai text.
- **Refuse** shipping any UI edit without inspecting both EN & TH real-GPU PNGs via `read_file`.

## 3. Cognitive Load Checklist (8 Items)
Score every screen by counting failed items (**0–1 = Low/Good**, **2–3 = Moderate/Fix Soon**, **4+ = High/P0 Blocker**):
1. **Single focus:** Primary goal (e.g., Dive In, choose species, track vitals) stands out in <1 second.
2. **Chunking:** Related choices are grouped in digestible chunks (≤4 items per group).
3. **Grouping:** Proximity and gentle shared mist group related controls without heavy boxes.
4. **Visual hierarchy:** Exactly 1 primary CTA, 1–2 secondary tiers, everything else quiet.
5. **One decision at a time:** No simultaneous overlapping modals or competing popups.
6. **Minimal choices:** ≤5 top-level navigation items on Title; ≤4 visible options per submenu cluster.
7. **Working memory:** Active species/biome/pearls remain visible where decisions need them.
8. **Progressive disclosure:** Deep stats, mutations, codex lore, and keybinds live inside their dedicated views, never dumped onto Title Hub.

## 4. Severity Bands & Nielsen's 10 Heuristics (0–4 Scale)
Score each relevant heuristic (`0 = Broken`, `1 = Poor`, `2 = Acceptable`, `3 = Strong`, `4 = Craft Benchmark`):
1. Visibility of System Status (vitals, frenzy, cooldowns, active loadout, save state)
2. Match Between System and Ocean World (natural marine metaphors, Thai/EN clarity)
3. User Control & Freedom (instant Esc/B back, Pause, Photo Mode toggle, 360° orbit reset)
4. Consistency & Standards (unified Fantasy Soft Ocean tokens across Title + submenus)
5. Error Prevention (keybind conflict warnings, clear Survival 1-Life risk, affordable pearl checks)
6. Recognition Rather Than Recall (icons + keycap badges + biome boss status inline)
7. Flexibility & Efficiency (mouse + full Gamepad D-pad/LB/RB + keyboard shortcuts)
8. Aesthetic & Minimalist Design (zero extraneous boxes, lines, or numbers)
9. Help Users Recover from Mistakes (reset keybinds, instant Retry Dive / Return to Sanctuary)
10. Contextual Guidance (quiet interactive tutorial & tooltip whispers, zero walls of text)

**Priority Tags:**
- **P0 (Blocker):** Clipped/unreadable text, missing Thai tone marks, unclickable/overlapping controls, crash.
- **P1 (Major):** Visual clutter, broken hierarchy, high cognitive load (4+ failures), style mismatch (ARK sci-fi bleed).
- **P2 (Refinement):** Subtle contrast dips, banding halos, uneven spacing, verbose labels.
- **P3 (Delight):** Extra animation smoothness, sparkle cadence, atmospheric lighting harmony.
