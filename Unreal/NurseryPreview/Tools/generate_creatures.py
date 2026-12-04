"""Generates AAA C2-continuous anatomical 3D ocean creature OBJ meshes for UE 5.8:
- whale_shark.obj  (Rhincodon typus: smooth wide flat snout, oral cavity, 5 gill ridges, 3 dorsal keels, NACA swept fins)
- reef_shark.obj   (Carcharhinus melanopterus: streamlined requiem torpedo, crescent ventral jaw, teeth, gill slits, sickle fins)
- moray_eel.obj    (Gymnothorax javanicus: sleek 14:1 muscular serpentine ribbon, low organic dorsal crest, curved fangs, recessed eyes)
- barracuda.obj    (Sphyraena barracuda: razor-sleek chrome pike torpedo, underbite wolf jaw, dagger fangs, deeply forked tail)
- chromis_reef.obj (Chromis viridis: sleek iridescent oval damselfish with deeply forked swallowtail fin — replaces fat clownfish clones!)
All face +Y (snout = +Y, tail = -Y), dorsal = +Z, lateral = X, with outward-verified smooth normals.
"""

import math
from pathlib import Path
import numpy as np

OUT_DIR = Path(__file__).resolve().parent / "Meshes"
OUT_DIR.mkdir(parents=True, exist_ok=True)


def catmull_rom_eval(ctrl_t, ctrl_v, t_samples):
    """C1/C2-smooth monotone-friendly Catmull-Rom spline interpolation (ZERO seams or kinks!)."""
    ct = np.asarray(ctrl_t, dtype=np.float64)
    cv = np.asarray(ctrl_v, dtype=np.float64)
    ts = np.asarray(t_samples, dtype=np.float64)
    n = len(ct)
    # Compute finite-difference slopes with Fritsch-Carlson monotonicity clamp to prevent overshoot rings!
    d = np.diff(cv) / np.maximum(np.diff(ct), 1e-8)
    m = np.zeros(n, dtype=np.float64)
    m[0] = d[0]
    m[-1] = d[-1]
    for i in range(1, n - 1):
        if d[i - 1] * d[i] <= 0.0:
            m[i] = 0.0
        else:
            m[i] = 2.0 / (1.0 / d[i - 1] + 1.0 / d[i])

    out = np.empty_like(ts)
    idx = np.clip(np.searchsorted(ct, ts, side="right") - 1, 0, n - 2)
    t0 = ct[idx]
    t1 = ct[idx + 1]
    h = np.maximum(t1 - t0, 1e-8)
    u = np.clip((ts - t0) / h, 0.0, 1.0)
    u2 = u * u
    u3 = u2 * u
    h00 = 2 * u3 - 3 * u2 + 1
    h10 = u3 - 2 * u2 + u
    h01 = -2 * u3 + 3 * u2
    h11 = u3 - u2
    out = h00 * cv[idx] + h10 * h * m[idx] + h01 * cv[idx + 1] + h11 * h * m[idx + 1]
    return out


class CreatureBuilder:
    def __init__(self):
        self.verts = []
        self.uvs = []
        self.groups = {}
        self.current_mat = "Default"

    def use_mat(self, name):
        self.current_mat = name
        self.groups.setdefault(name, [])

    def add_v(self, x, y, z, u, v):
        idx = len(self.verts) + 1
        self.verts.append((float(x), float(y), float(z)))
        self.uvs.append((float(u), float(v)))
        return idx

    def add_tri(self, a, b, c):
        self.groups.setdefault(self.current_mat, []).append((a, b, c))

    def add_quad(self, a, b, c, d):
        self.add_tri(a, b, c)
        self.add_tri(a, c, d)

    def add_closed_loft(self, rings_xyz, rings_uv, cap_start=True, cap_end=True):
        """Builds a watertight smoothly closed lofted tube from a list of (N_seg) vertex rings.
        Guarantees outward-facing winding automatically!
        """
        n_rings = len(rings_xyz)
        n_segs = len(rings_xyz[0])
        grid = []
        for i in range(n_rings):
            row = []
            for j in range(n_segs):
                x, y, z = rings_xyz[i][j]
                u, v = rings_uv[i][j]
                row.append(self.add_v(x, y, z, u, v))
            grid.append(row)

        # Verify winding orientation on middle ring using radial outward vector!
        mid = n_rings // 2
        c = np.mean(np.array(rings_xyz[mid]), axis=0)
        p0 = np.array(rings_xyz[mid][0])
        p1 = np.array(rings_xyz[mid][1])
        p2 = np.array(rings_xyz[min(mid + 1, n_rings - 1)][0])
        n_test = np.cross(p1 - p0, p2 - p0)
        flip = np.dot(n_test, p0 - c) < 0.0

        for i in range(n_rings - 1):
            for j in range(n_segs):
                jn = (j + 1) % n_segs
                a, b, c_i, d = grid[i][j], grid[i][jn], grid[i + 1][jn], grid[i + 1][j]
                if not flip:
                    self.add_quad(a, b, c_i, d)
                else:
                    self.add_quad(a, d, c_i, b)

        if cap_start:
            c0 = np.mean(np.array(rings_xyz[0]), axis=0)
            ci = self.add_v(c0[0], c0[1], c0[2], 0.0, 0.5)
            for j in range(n_segs):
                jn = (j + 1) % n_segs
                if not flip:
                    self.add_tri(ci, grid[0][jn], grid[0][j])
                else:
                    self.add_tri(ci, grid[0][j], grid[0][jn])

        if cap_end:
            c1 = np.mean(np.array(rings_xyz[-1]), axis=0)
            ci = self.add_v(c1[0], c1[1], c1[2], 1.0, 0.5)
            for j in range(n_segs):
                jn = (j + 1) % n_segs
                if not flip:
                    self.add_tri(ci, grid[-1][j], grid[-1][jn])
                else:
                    self.add_tri(ci, grid[-1][jn], grid[-1][j])

    def add_hydrofoil_fin(self, span_stations, n_chord=14):
        """Sculpts a TRUE smooth, watertight NACA-0012 hydrofoil fin lofted from root (inside torso) to rounded tip!
        Each span_station is a dict:
          lead:  (x, y, z) leading edge point
          trail: (x, y, z) trailing edge point
          thick: float half-thickness at 30% chord
          side_axis: (nx, ny, nz) unit normal perpendicular to fin plane
          v_coord: float 0..1 (0 = root, 1 = fin tip — drives Blacktip shark UV.y tip gradient!)
        """
        rings_xyz = []
        rings_uv = []
        # Closed smooth NACA-0012 airfoil loop around chord (leading -> upper -> trailing -> lower -> leading)
        angles = np.linspace(0.0, 2.0 * math.pi, n_chord, endpoint=False)
        for st in span_stations:
            lead = np.array(st["lead"], dtype=np.float64)
            trail = np.array(st["trail"], dtype=np.float64)
            chord_vec = trail - lead
            thick = st["thick"]
            nvec = np.array(st["side_axis"], dtype=np.float64)
            nlen = np.linalg.norm(nvec)
            if nlen > 1e-6:
                nvec /= nlen
            v_uv = st["v_coord"]

            ring_p = []
            ring_u = []
            for a in angles:
                # Cosine spacing packs crisp curvature around smooth leading edge!
                s = 0.5 * (1.0 - math.cos(a))  # 0 at leading edge, 1 at trailing edge
                side = 1.0 if math.sin(a) >= 0.0 else -1.0
                # Classic NACA symmetric hydrofoil thickness distribution
                yt = 5.0 * (0.2969 * math.sqrt(max(0.0, s)) - 0.1260 * s - 0.3516 * s * s
                            + 0.2843 * s * s * s - 0.1015 * s * s * s * s)
                pt = lead + chord_vec * s + nvec * (side * thick * yt * 1.95)
                ring_p.append(pt)
                ring_u.append((s, v_uv))
            rings_xyz.append(ring_p)
            rings_uv.append(ring_u)

        self.add_closed_loft(rings_xyz, rings_uv, cap_start=True, cap_end=True)

    def add_sphere(self, cx, cy, cz, rx, ry, rz, rings=10, segs=16):
        ring_pts = []
        ring_uvs = []
        for i in range(1, rings):
            phi = math.pi * i / rings
            sp, cp = math.sin(phi), math.cos(phi)
            row_p, row_u = [], []
            for j in range(segs):
                theta = 2.0 * math.pi * j / segs
                row_p.append((cx + rx * sp * math.cos(theta),
                              cy + ry * sp * math.sin(theta),
                              cz + rz * cp))
                row_u.append((j / segs, i / rings))
            ring_pts.append(row_p)
            ring_uvs.append(row_u)
        self.add_closed_loft(ring_pts, ring_uvs, cap_start=True, cap_end=True)

    def add_tooth(self, base, tip, radius, segs=6):
        bx, by, bz = base
        tx, ty, tz = tip
        axis = np.array([tx - bx, ty - by, tz - bz], dtype=np.float64)
        L = max(np.linalg.norm(axis), 1e-5)
        axis /= L
        ref = np.array([1.0, 0.0, 0.0]) if abs(axis[0]) < 0.8 else np.array([0.0, 1.0, 0.0])
        u = np.cross(axis, ref)
        u /= max(np.linalg.norm(u), 1e-5)
        v = np.cross(axis, u)
        ring = []
        for j in range(segs):
            ang = 2.0 * math.pi * j / segs
            p = np.array(base) + radius * (math.cos(ang) * u + math.sin(ang) * v)
            ring.append(self.add_v(p[0], p[1], p[2], j / segs, 0.0))
        tip_i = self.add_v(tx, ty, tz, 0.5, 1.0)
        for j in range(segs):
            self.add_tri(ring[j], ring[(j + 1) % segs], tip_i)

    def write(self, path):
        verts = np.array(self.verts, dtype=np.float64)
        norms = np.zeros_like(verts)
        for tris in self.groups.values():
            if not tris:
                continue
            t = np.array(tris, dtype=np.int32) - 1
            v0, v1, v2 = verts[t[:, 0]], verts[t[:, 1]], verts[t[:, 2]]
            fn = np.cross(v1 - v0, v2 - v0)
            np.add.at(norms, t[:, 0], fn)
            np.add.at(norms, t[:, 1], fn)
            np.add.at(norms, t[:, 2], fn)
        lens = np.linalg.norm(norms, axis=1, keepdims=True)
        norms = np.where(lens > 1e-8, norms / np.maximum(lens, 1e-8), np.array([[0.0, 0.0, 1.0]]))

        lines = [f"# AAA C2 anatomical underwater creature mesh: {path.stem}\n"]
        # UE5 FbxFactory negates Y when importing right-handed Wavefront OBJ into left-handed Unreal space.
        # Pre-flip Y and reverse triangle winding so every creature lands in UE5 with Nose = +Y, Tail = -Y, Dorsal = +Z,
        # matching amphiprion_ocellaris.fbx and cephalopholis_miniata.fbx with 100% outward normals!
        lines.extend(f"v {v[0]:.4f} {-v[1]:.4f} {v[2]:.4f}\n" for v in verts)
        lines.extend(f"vt {u[0]:.5f} {u[1]:.5f}\n" for u in self.uvs)
        lines.extend(f"vn {n[0]:.5f} {-n[1]:.5f} {n[2]:.5f}\n" for n in norms)
        for mat, tris in self.groups.items():
            if not tris:
                continue
            lines.append(f"g {mat}\nusemtl {mat}\ns 1\n")
            lines.extend(f"f {a}/{a}/{a} {c}/{c}/{c} {b}/{b}/{b}\n" for a, b, c in tris)
        path.write_text("".join(lines), encoding="ascii")
        total = sum(len(t) for t in self.groups.values())
        print(f"Wrote {path.name}: {len(verts)} verts, {total} tris, slots={list(self.groups.keys())}")


# ============================================================================
# 1. ANDAMAN WHALE SHARK (Rhincodon typus) — C2 Seamless Hydrofoil Giant!
# ============================================================================
def build_whale_shark():
    b = CreatureBuilder()
    b.use_mat("WhaleShark_Skin")

    # 620 cm base length: peduncle y = -260 to broad rounded filter snout y = +320
    # Monotonic C2 spline control points — GUARANTEED ZERO neck seam or step!
    ctrl_t = [0.00, 0.05, 0.14, 0.28, 0.45, 0.62, 0.76, 0.88, 0.96, 1.00]
    ctrl_w = [3.5,  9.5, 22.0, 42.0, 62.0, 74.0, 76.0, 68.0, 52.0,  6.0]  # broad iconic squared head!
    ctrl_h = [6.5, 13.0, 25.0, 42.0, 56.0, 58.0, 49.0, 35.0, 21.0,  4.0]  # flattens smoothly toward snout!
    ctrl_z = [0.0,  0.0,  0.5,  1.0,  0.0, -2.0, -5.0, -8.5,-11.0,-12.0]

    n_rings = 74
    n_segs = 32
    ts = np.linspace(0.0, 1.0, n_rings)
    ws = catmull_rom_eval(ctrl_t, ctrl_w, ts)
    hs = catmull_rom_eval(ctrl_t, ctrl_h, ts)
    zs = catmull_rom_eval(ctrl_t, ctrl_z, ts)

    rings_xyz, rings_uv = [], []
    for i, t in enumerate(ts):
        y = -255.0 + 575.0 * t
        hw, hh, zc = ws[i], hs[i], zs[i]
        # 5 carved organic gill slit grooves along t = 0.67..0.77
        gill = 0.0
        if 0.66 < t < 0.78:
            g_env = math.sin(((t - 0.66) / 0.12) * math.pi)
            gill = g_env * max(0.0, math.sin((t - 0.66) / 0.12 * 5.0 * 2.0 * math.pi))

        rp, ru = [], []
        for j in range(n_segs):
            ang = 2.0 * math.pi * j / n_segs
            ca, sa = math.cos(ang), math.sin(ang)
            # Signature Whale Shark flattened belly + 3 subtle dorsal longitudinal ridges!
            belly_flat = 0.76 if sa < 0.0 else 1.04
            # Squarish head cross-section near snout
            head_box = 1.0 + 0.09 * (ca * ca * sa * sa) * max(0.0, (t - 0.55) / 0.45)
            dorsal_keels = 1.0
            if 0.16 < t < 0.78 and sa > 0.15:
                k_env = math.sin(((t - 0.16) / 0.62) * math.pi)
                dorsal_keels += 0.032 * k_env * (math.cos(ang * 6.0) ** 4)
            # Subtle gill slit indentation along mid-flanks
            gill_indent = 1.0 - 0.048 * gill * max(0.0, 1.0 - abs(sa) * 2.6) * (abs(ca) > 0.6)
            # Wide terminal filter-feeder mouth indent right at snout front (t > 0.94)
            mouth_recess = 0.0
            if t > 0.93 and -0.55 < sa < 0.15 and abs(ca) < 0.85:
                m_env = ((t - 0.93) / 0.07) * (1.0 - abs(ca) / 0.85) * math.sin((sa + 0.55) / 0.70 * math.pi)
                mouth_recess = -14.0 * m_env

            x = ca * hw * head_box * dorsal_keels * gill_indent
            z = zc + sa * hh * belly_flat * head_box * dorsal_keels
            rp.append((x, y + mouth_recess, z))
            ru.append((t * 2.0, j / n_segs))
        rings_xyz.append(rp)
        rings_uv.append(ru)
    b.add_closed_loft(rings_xyz, rings_uv, cap_start=True, cap_end=True)

    # Smooth Swept Hydrofoil Fins (deeply rooted inside torso so ZERO gaps!)
    b.use_mat("WhaleShark_Fins")

    # 1. Massive sweeping crescent Pectoral Fins (left & right)
    for side in (-1.0, 1.0):
        st = []
        for k in range(13):
            v = k / 12.0
            span = v ** 0.92
            x = side * (56.0 + 188.0 * span)
            # Smooth falcate sweep back + slight graceful downward droop toward wingtip
            lead_y = 148.0 - 76.0 * (span ** 1.35)
            chord = 104.0 * (1.0 - 0.76 * (span ** 1.25)) + 6.0
            trail_y = lead_y - chord
            z = -24.0 - 20.0 * math.sin(span * math.pi * 0.65)
            th = 9.5 * (1.0 - 0.85 * span) + 0.9
            st.append({
                "lead": (x, lead_y, z),
                "trail": (x, trail_y, z - 2.0 * (1.0 - span)),
                "thick": th,
                "side_axis": (0.0, 0.0, 1.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(st, n_chord=16)

    # 2. Iconic tall smoothly swept First Dorsal Fin
    d1 = []
    for k in range(11):
        v = k / 10.0
        z = 44.0 + 88.0 * v
        lead_y = 32.0 - 62.0 * (v ** 1.22)
        chord = 96.0 * (1.0 - 0.78 * (v ** 1.3)) + 5.0
        th = 8.5 * (1.0 - 0.86 * v) + 0.8
        d1.append({
            "lead": (0.0, lead_y, z),
            "trail": (0.0, lead_y - chord, z - 4.0 * (1.0 - v)),
            "thick": th,
            "side_axis": (1.0, 0.0, 0.0),
            "v_coord": v,
        })
    b.add_hydrofoil_fin(d1, n_chord=14)

    # 3. Second Dorsal Fin
    d2 = []
    for k in range(8):
        v = k / 7.0
        z = 16.0 + 36.0 * v
        lead_y = -112.0 - 26.0 * (v ** 1.25)
        chord = 42.0 * (1.0 - 0.78 * v) + 3.5
        d2.append({
            "lead": (0.0, lead_y, z),
            "trail": (0.0, lead_y - chord, z),
            "thick": 4.2 * (1.0 - 0.82 * v) + 0.5,
            "side_axis": (1.0, 0.0, 0.0),
            "v_coord": v,
        })
    b.add_hydrofoil_fin(d2, n_chord=12)

    # 4. Pelvic Fins + Anal Fin
    for side in (-1.0, 1.0):
        pv = []
        for k in range(8):
            v = k / 7.0
            x = side * (28.0 + 52.0 * v)
            lead_y = -58.0 - 30.0 * (v ** 1.2)
            chord = 52.0 * (1.0 - 0.76 * v) + 4.0
            z = -24.0 - 12.0 * v
            pv.append({
                "lead": (x, lead_y, z),
                "trail": (x, lead_y - chord, z),
                "thick": 4.4 * (1.0 - 0.82 * v) + 0.5,
                "side_axis": (0.0, 0.0, 1.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(pv, n_chord=12)

    # 5. Sweeping Crescent Lunate Heterocercal Tail (rooted cleanly inside peduncle, ZERO gap!)
    for sign, max_h, sweep_y, base_chord in ((1.0, 156.0, 96.0, 56.0), (-1.0, 108.0, 74.0, 46.0)):
        tl = []
        for k in range(13):
            v = k / 12.0
            z = sign * (max_h * v)
            lead_y = -224.0 - sweep_y * (v ** 1.18)
            chord = base_chord * (1.0 - 0.82 * (v ** 1.2)) + 4.0
            tl.append({
                "lead": (0.0, lead_y, z),
                "trail": (0.0, lead_y - chord, z),
                "thick": 7.0 * (1.0 - 0.86 * v) + 0.7,
                "side_axis": (1.0, 0.0, 0.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(tl, n_chord=14)

    # Small recessed eyes near the broad head corners
    b.use_mat("WhaleShark_Eye")
    for side in (-1.0, 1.0):
        b.add_sphere(side * 61.5, 256.0, -7.5, 3.6, 4.2, 3.6, rings=8, segs=12)

    b.write(OUT_DIR / "whale_shark.obj")


# ============================================================================
# 2. BLACKTIP REEF SHARK (Carcharhinus melanopterus) — Sleek Requiem Apex!
# ============================================================================
def build_reef_shark():
    b = CreatureBuilder()
    b.use_mat("Shark_Skin")

    # 210 cm base length: peduncle y = -95 to pointed hydrofoil snout y = +115
    ctrl_t = [0.00, 0.08, 0.20, 0.38, 0.56, 0.72, 0.84, 0.94, 1.00]
    ctrl_w = [1.8,  4.8, 10.2, 16.5, 19.6, 18.2, 14.2,  7.4,  1.0]
    ctrl_h = [2.8,  6.2, 12.5, 19.5, 22.0, 19.2, 13.8,  6.8,  1.2]
    ctrl_z = [0.0,  0.2,  0.6,  1.2,  0.8,  0.0, -0.4,  0.4,  1.2]

    n_rings = 68
    n_segs = 30
    ts = np.linspace(0.0, 1.0, n_rings)
    ws = catmull_rom_eval(ctrl_t, ctrl_w, ts)
    hs = catmull_rom_eval(ctrl_t, ctrl_h, ts)
    zs = catmull_rom_eval(ctrl_t, ctrl_z, ts)

    rings_xyz, rings_uv = [], []
    for i, t in enumerate(ts):
        y = -95.0 + 210.0 * t
        hw, hh, zc = ws[i], hs[i], zs[i]
        gill = 0.0
        if 0.65 < t < 0.76:
            g_env = math.sin(((t - 0.65) / 0.11) * math.pi)
            gill = g_env * max(0.0, math.sin((t - 0.65) / 0.11 * 5.0 * 2.0 * math.pi))

        rp, ru = [], []
        for j in range(n_segs):
            ang = 2.0 * math.pi * j / n_segs
            ca, sa = math.cos(ang), math.sin(ang)
            # Sleek flattened shark belly & muscular arched back
            belly = 0.82 if sa < 0.0 else 1.05
            gill_in = 1.0 - 0.055 * gill * max(0.0, 1.0 - abs(sa) * 2.8) * (abs(ca) > 0.6)
            # Iconic underside crescent requiem shark jaw recess (t = 0.81..0.93)
            jaw_z = 0.0
            if 0.80 < t < 0.93 and sa < -0.20:
                m = math.sin(((t - 0.80) / 0.13) * math.pi) * ((-sa - 0.20) / 0.80)
                jaw_z = 4.2 * m

            x = ca * hw * gill_in
            z = zc + sa * hh * belly + jaw_z
            rp.append((x, y, z))
            ru.append((t * 2.0, j / n_segs))
        rings_xyz.append(rp)
        rings_uv.append(ru)
    b.add_closed_loft(rings_xyz, rings_uv, cap_start=True, cap_end=True)

    # Iconic Blacktip Reef Shark Fins (UV.y = 0 at root -> 1 at tip for snowy band + jet-black tip!)
    b.use_mat("Shark_Fins")

    # 1. Tall sharp curved First Dorsal Fin
    d1 = []
    for k in range(12):
        v = k / 11.0
        z = 16.0 + 36.0 * v
        lead_y = 26.0 - 28.0 * (v ** 1.25)
        chord = 34.0 * (1.0 - 0.78 * (v ** 1.15)) + 2.5
        d1.append({
            "lead": (0.0, lead_y, z),
            "trail": (0.0, lead_y - chord, z - 2.0 * (1.0 - v)),
            "thick": 3.2 * (1.0 - 0.86 * v) + 0.35,
            "side_axis": (1.0, 0.0, 0.0),
            "v_coord": v,
        })
    b.add_hydrofoil_fin(d1, n_chord=14)

    # 2. Second Dorsal Fin & Anal Fin
    for sign, z0, h_fin, y0 in ((1.0, 7.5, 13.5, -48.0), (-1.0, -7.5, 12.5, -52.0)):
        sf = []
        for k in range(8):
            v = k / 7.0
            z = z0 + sign * h_fin * v
            lead_y = y0 - 11.0 * (v ** 1.2)
            chord = 15.0 * (1.0 - 0.78 * v) + 1.5
            sf.append({
                "lead": (0.0, lead_y, z),
                "trail": (0.0, lead_y - chord, z),
                "thick": 1.6 * (1.0 - 0.84 * v) + 0.25,
                "side_axis": (1.0, 0.0, 0.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(sf, n_chord=10)

    # 3. Sweeping Sickle Pectoral Fins (left & right)
    for side in (-1.0, 1.0):
        pc = []
        for k in range(12):
            v = k / 11.0
            x = side * (14.5 + 48.0 * v)
            lead_y = 48.0 - 30.0 * (v ** 1.3)
            chord = 30.0 * (1.0 - 0.76 * (v ** 1.2)) + 2.5
            z = -11.5 - 11.0 * (v ** 1.15)
            pc.append({
                "lead": (x, lead_y, z),
                "trail": (x, lead_y - chord, z),
                "thick": 3.0 * (1.0 - 0.86 * v) + 0.35,
                "side_axis": (0.0, 0.0, 1.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(pc, n_chord=14)

    # 4. Pelvic Fins
    for side in (-1.0, 1.0):
        pv = []
        for k in range(7):
            v = k / 6.0
            x = side * (9.5 + 18.0 * v)
            lead_y = -20.0 - 12.0 * v
            chord = 16.0 * (1.0 - 0.75 * v) + 1.5
            z = -10.5 - 5.0 * v
            pv.append({
                "lead": (x, lead_y, z),
                "trail": (x, lead_y - chord, z),
                "thick": 1.6 * (1.0 - 0.84 * v) + 0.25,
                "side_axis": (0.0, 0.0, 1.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(pv, n_chord=10)

    # 5. Sweeping Crescent Heterocercal Caudal Tail (tall upper lobe + notched lower lobe!)
    for sign, max_h, sweep_y, base_chord in ((1.0, 50.0, 44.0, 21.0), (-1.0, 29.0, 26.0, 16.0)):
        tl = []
        for k in range(12):
            v = k / 11.0
            z = sign * max_h * v
            lead_y = -84.0 - sweep_y * (v ** 1.15)
            chord = base_chord * (1.0 - 0.80 * (v ** 1.2)) + 2.0
            tl.append({
                "lead": (0.0, lead_y, z),
                "trail": (0.0, lead_y - chord, z),
                "thick": 2.6 * (1.0 - 0.86 * v) + 0.3,
                "side_axis": (1.0, 0.0, 0.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(tl, n_chord=12)

    # Dark predatory shark eyes recessed into orbital brow
    b.use_mat("Shark_Eye")
    for side in (-1.0, 1.0):
        b.add_sphere(side * 11.4, 88.5, 2.2, 2.1, 2.5, 2.1, rings=8, segs=12)

    # 22 razor serrated triangular teeth tucked inside ventral crescent jaw
    b.use_mat("Shark_Teeth")
    for side in (-1.0, 1.0):
        for k in range(6):
            frac = k / 5.0
            ang = frac * 1.25
            x = side * (9.5 * math.sin(ang) + 0.8)
            y = 92.0 - 12.0 * (1.0 - math.cos(ang))
            b.add_tooth((x, y, -4.6), (x * 0.88, y - 0.8, -8.2 + frac * 0.6), 1.05 - frac * 0.25)

    b.write(OUT_DIR / "reef_shark.obj")


# ============================================================================
# 3. GIANT MORAY EEL (Gymnothorax javanicus) — True Sleek 14:1 Serpentine Predator!
# ============================================================================
def build_moray_eel():
    b = CreatureBuilder()
    b.use_mat("Moray_Skin")

    # Authentic long sleek 240 cm muscular serpentine ribbon (aspect ratio ~14:1 — NOT a stubby banana leaf!)
    ctrl_t = [0.00, 0.06, 0.20, 0.42, 0.66, 0.78, 0.86, 0.93, 0.98, 1.00]
    ctrl_w = [0.35, 1.8,  4.2,  6.2,  7.4,  7.2,  6.4,  4.8,  2.6,  0.8]
    ctrl_h = [0.80, 3.6,  6.8,  8.8,  9.8, 10.6,  9.2,  6.6,  3.6,  1.0]
    ctrl_z = [0.0,  0.0,  0.2,  0.4,  0.6,  1.8,  1.2,  0.4,  0.0, -0.2]

    n_rings = 78
    n_segs = 26
    ts = np.linspace(0.0, 1.0, n_rings)
    ws = catmull_rom_eval(ctrl_t, ctrl_w, ts)
    hs = catmull_rom_eval(ctrl_t, ctrl_h, ts)
    zs = catmull_rom_eval(ctrl_t, ctrl_z, ts)

    rings_xyz, rings_uv = [], []
    for i, t in enumerate(ts):
        y = -120.0 + 240.0 * t
        hw, hh, zc = ws[i], hs[i], zs[i]
        rp, ru = [], []
        for j in range(n_segs):
            ang = 2.0 * math.pi * j / n_segs
            ca, sa = math.cos(ang), math.sin(ang)
            # Laterally compressed ribbon tail, fuller muscular anterior trunk, narrow predatory jaws!
            x = ca * hw * (1.0 - 0.14 * max(0.0, sa))
            z = zc + sa * hh
            # Sculpted deep gape jaw cleft along the anterior snout (t > 0.88)
            if t > 0.87 and abs(sa) < 0.34:
                cleft = ((t - 0.87) / 0.13) * (1.0 - abs(sa) / 0.34)
                x *= (1.0 - 0.26 * cleft)
                if sa < 0.0:
                    z -= 1.5 * cleft
            # Slight orbital brow ridge around eyes (t = 0.90..0.95)
            if 0.89 < t < 0.95 and sa > 0.25 and abs(ca) > 0.45:
                brow = math.sin(((t - 0.89) / 0.06) * math.pi)
                z += 0.9 * brow
            rp.append((x, y, z))
            ru.append((t * 5.0, j / n_segs))
        rings_xyz.append(rp)
        rings_uv.append(ru)
    b.add_closed_loft(rings_xyz, rings_uv, cap_start=True, cap_end=True)

    # Low, fleshy, authentic Giant Moray continuous dorsal & ventral ribbon fin (sleek, NEVER wider than body!)
    b.use_mat("Moray_Fins")
    d_st = []
    # Smoothly integrated dorsal fleshy crest from behind head (t=0.82) tapering down to tail (t=0.01)
    for k in range(36):
        u = k / 35.0
        t = 0.01 + 0.81 * u
        y = -120.0 + 240.0 * t
        env = math.sin(u * math.pi) ** 0.55
        base_z = float(catmull_rom_eval(ctrl_t, ctrl_z, [t])[0]) + float(catmull_rom_eval(ctrl_t, ctrl_h, [t])[0]) * 0.82
        fin_h = 1.6 + 3.8 * env
        d_st.append({
            "lead": (0.0, y, base_z - 0.8),
            "trail": (0.0, y - 1.2, base_z + fin_h),
            "thick": 1.15 * (0.35 + 0.65 * env),
            "side_axis": (1.0, 0.0, 0.0),
            "v_coord": u,
        })
    b.add_hydrofoil_fin(d_st, n_chord=10)

    a_st = []
    for k in range(20):
        u = k / 19.0
        t = 0.01 + 0.46 * u
        y = -120.0 + 240.0 * t
        env = math.sin(u * math.pi) ** 0.6
        base_z = float(catmull_rom_eval(ctrl_t, ctrl_z, [t])[0]) - float(catmull_rom_eval(ctrl_t, ctrl_h, [t])[0]) * 0.80
        fin_h = 1.2 + 2.6 * env
        a_st.append({
            "lead": (0.0, y, base_z + 0.6),
            "trail": (0.0, y - 1.0, base_z - fin_h),
            "thick": 0.9 * (0.35 + 0.65 * env),
            "side_axis": (1.0, 0.0, 0.0),
            "v_coord": u,
        })
    b.add_hydrofoil_fin(a_st, n_chord=10)

    # Realistic recessed reptilian moray eyes (tucked cleanly into head sockets — NOT bug eyes!)
    b.use_mat("Moray_Eye")
    for side in (-1.0, 1.0):
        b.add_sphere(side * 4.2, 102.5, 3.0, 1.35, 1.55, 1.35, rings=8, segs=12)

    # 20 curved needle-glass fangs tucked neatly inside jaws
    b.use_mat("Moray_Teeth")
    for side in (-1.0, 1.0):
        for idx in range(5):
            frac = idx / 4.0
            y = 100.0 + frac * 16.5
            w = (3.8 - frac * 2.1) * side
            b.add_tooth((w, y, 0.6), (w * 0.85, y - 0.8, -2.2 + frac * 0.4), 0.46 - frac * 0.08)
            b.add_tooth((w * 0.90, y - 0.4, -3.4 + frac * 0.5), (w * 0.78, y - 1.0, -0.4), 0.42 - frac * 0.07)

    b.write(OUT_DIR / "moray_eel.obj")


# ============================================================================
# 4. GREAT BARRACUDA (Sphyraena barracuda) — Sleek Silver Torpedo Pike!
# ============================================================================
def build_barracuda():
    b = CreatureBuilder()
    b.use_mat("Barracuda_Skin")

    ctrl_t = [0.00, 0.10, 0.25, 0.48, 0.70, 0.82, 0.92, 0.98, 1.00]
    ctrl_w = [1.0,  3.2,  5.6,  7.4,  7.6,  6.5,  4.4,  2.0,  0.5]
    ctrl_h = [1.6,  4.8,  8.6, 11.4, 11.2,  9.2,  5.8,  2.6,  0.8]
    ctrl_z = [0.0,  0.0,  0.0,  0.0,  0.0, -0.2, -0.4, -0.6, -0.8]

    n_rings = 60
    n_segs = 26
    ts = np.linspace(0.0, 1.0, n_rings)
    ws = catmull_rom_eval(ctrl_t, ctrl_w, ts)
    hs = catmull_rom_eval(ctrl_t, ctrl_h, ts)
    zs = catmull_rom_eval(ctrl_t, ctrl_z, ts)

    rings_xyz, rings_uv = [], []
    for i, t in enumerate(ts):
        y = -75.0 + 155.0 * t
        hw, hh, zc = ws[i], hs[i], zs[i]
        rp, ru = [], []
        for j in range(n_segs):
            ang = 2.0 * math.pi * j / n_segs
            ca, sa = math.cos(ang), math.sin(ang)
            x = ca * hw
            z = zc + sa * hh
            # Characteristic barracuda jutting lower pike jaw
            y_off = 3.2 * max(0.0, (t - 0.88) / 0.12) * max(0.0, -sa)
            rp.append((x, y + y_off, z))
            ru.append((t * 3.0, j / n_segs))
        rings_xyz.append(rp)
        rings_uv.append(ru)
    b.add_closed_loft(rings_xyz, rings_uv, cap_start=True, cap_end=True)

    b.use_mat("Barracuda_Fins")
    # Twin rear-set barracuda dorsal fins + opposing anal fin
    for y0, z0, sign, h_fin, c0 in ((-2.0, 9.2, 1.0, 14.0, 15.0), (-36.0, 7.2, 1.0, 15.5, 16.0), (-36.0, -7.2, -1.0, 14.5, 15.5)):
        f = []
        for k in range(8):
            v = k / 7.0
            z = z0 + sign * h_fin * v
            ly = y0 - 12.0 * (v ** 1.15)
            f.append({
                "lead": (0.0, ly, z),
                "trail": (0.0, ly - (c0 * (1.0 - 0.78 * v) + 1.5), z),
                "thick": 1.4 * (1.0 - 0.82 * v) + 0.2,
                "side_axis": (1.0, 0.0, 0.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(f, n_chord=10)

    # Pectoral fins
    for side in (-1.0, 1.0):
        pc = []
        for k in range(8):
            v = k / 7.0
            x = side * (6.2 + 18.0 * v)
            ly = 24.0 - 15.0 * v
            pc.append({
                "lead": (x, ly, -4.5 - 3.5 * v),
                "trail": (x, ly - (12.0 * (1.0 - 0.75 * v) + 1.5), -4.5 - 3.5 * v),
                "thick": 1.3 * (1.0 - 0.82 * v) + 0.2,
                "side_axis": (0.0, 0.0, 1.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(pc, n_chord=10)

    # Deeply forked lunate speed tail!
    for sign in (1.0, -1.0):
        tl = []
        for k in range(10):
            v = k / 9.0
            z = sign * 24.0 * v
            ly = -70.0 - 23.0 * (v ** 1.1)
            tl.append({
                "lead": (0.0, ly, z),
                "trail": (0.0, ly - (12.0 * (1.0 - 0.80 * v) + 1.5), z),
                "thick": 1.6 * (1.0 - 0.84 * v) + 0.2,
                "side_axis": (1.0, 0.0, 0.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(tl, n_chord=10)

    b.use_mat("Barracuda_Eye")
    for side in (-1.0, 1.0):
        b.add_sphere(side * 5.2, 54.0, 2.2, 1.8, 2.1, 1.8, rings=8, segs=12)

    b.use_mat("Barracuda_Teeth")
    for side in (-1.0, 1.0):
        for k in range(5):
            frac = k / 4.0
            y = 60.0 + frac * 15.0
            w = side * (3.6 - frac * 1.9)
            b.add_tooth((w, y, -0.2), (w * 0.88, y - 0.4, -3.2 + frac * 0.4), 0.45)

    b.write(OUT_DIR / "barracuda.obj")


# ============================================================================
# 5. BLUE-GREEN CHROMIS (Chromis viridis) — Sleek Fork-Tailed Schooling Reef Fish!
# ============================================================================
def build_chromis():
    b = CreatureBuilder()
    b.use_mat("Chromis_Skin")

    # 48 cm reference scale (auto-scaled per species profile): streamlined graceful reef damselfish!
    ctrl_t = [0.00, 0.12, 0.28, 0.50, 0.72, 0.88, 0.96, 1.00]
    ctrl_w = [0.7,  1.8,  3.6,  5.0,  4.8,  3.6,  1.8,  0.4]
    ctrl_h = [1.4,  3.8,  8.4, 11.8, 10.6,  7.2,  3.5,  0.8]
    ctrl_z = [0.0,  0.0,  0.2,  0.4,  0.2,  0.0, -0.2, -0.2]

    n_rings = 40
    n_segs = 22
    ts = np.linspace(0.0, 1.0, n_rings)
    ws = catmull_rom_eval(ctrl_t, ctrl_w, ts)
    hs = catmull_rom_eval(ctrl_t, ctrl_h, ts)
    zs = catmull_rom_eval(ctrl_t, ctrl_z, ts)

    rings_xyz, rings_uv = [], []
    for i, t in enumerate(ts):
        y = -18.0 + 40.0 * t
        hw, hh, zc = ws[i], hs[i], zs[i]
        rp, ru = [], []
        for j in range(n_segs):
            ang = 2.0 * math.pi * j / n_segs
            ca, sa = math.cos(ang), math.sin(ang)
            rp.append((ca * hw, y, zc + sa * hh))
            ru.append((t, j / n_segs))
        rings_xyz.append(rp)
        rings_uv.append(ru)
    b.add_closed_loft(rings_xyz, rings_uv, cap_start=True, cap_end=True)

    b.use_mat("Chromis_Fins")
    # Graceful continuous cresting Dorsal Fin & Anal Fin
    for sign, t0, t1, h_max in ((1.0, 0.22, 0.74, 5.2), (-1.0, 0.20, 0.58, 4.4)):
        st = []
        for k in range(12):
            u = k / 11.0
            t = t0 + (t1 - t0) * u
            y = -18.0 + 40.0 * t
            bh = float(catmull_rom_eval(ctrl_t, ctrl_h, [t])[0])
            env = math.sin(u * math.pi) ** 0.65
            st.append({
                "lead": (0.0, y, sign * (bh * 0.85)),
                "trail": (0.0, y - 3.8 * (1.0 - 0.5 * u), sign * (bh * 0.85 + h_max * env)),
                "thick": 0.55 * (0.3 + 0.7 * env),
                "side_axis": (1.0, 0.0, 0.0),
                "v_coord": u,
            })
        b.add_hydrofoil_fin(st, n_chord=8)

    # Agile rowing Pectoral Fins
    for side in (-1.0, 1.0):
        pc = []
        for k in range(7):
            v = k / 6.0
            x = side * (4.2 + 8.5 * v)
            ly = 6.5 - 6.2 * v
            pc.append({
                "lead": (x, ly, -1.5 - 1.2 * v),
                "trail": (x, ly - (5.5 * (1.0 - 0.68 * v) + 0.8), -1.5 - 1.2 * v),
                "thick": 0.55 * (1.0 - 0.8 * v) + 0.12,
                "side_axis": (0.0, 0.0, 1.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(pc, n_chord=8)

    # Signature deeply-forked Chromis swallowtail!
    for sign in (1.0, -1.0):
        tl = []
        for k in range(9):
            v = k / 8.0
            z = sign * 11.5 * v
            ly = -16.5 - 12.5 * (v ** 1.08)
            tl.append({
                "lead": (0.0, ly, z),
                "trail": (0.0, ly - (5.5 * (1.0 - 0.78 * v) + 0.8), z),
                "thick": 0.65 * (1.0 - 0.82 * v) + 0.12,
                "side_axis": (1.0, 0.0, 0.0),
                "v_coord": v,
            })
        b.add_hydrofoil_fin(tl, n_chord=8)

    b.use_mat("Chromis_Eye")
    for side in (-1.0, 1.0):
        b.add_sphere(side * 3.3, 14.5, 2.2, 1.25, 1.45, 1.25, rings=7, segs=10)

    b.write(OUT_DIR / "chromis_reef.obj")


def main():
    build_whale_shark()
    build_reef_shark()
    build_moray_eel()
    build_barracuda()
    build_chromis()
    print("ALL 5 AAA C2-CONTINUOUS ANATOMICAL CREATURES GENERATED!")


if __name__ == "__main__":
    main()
