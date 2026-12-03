"""Generates high-detail UV-mapped multi-material 3D creature OBJ meshes for UE 5.8 import:
- moray_eel.obj   (Giant Moray Eel: muscular serpentine body, dorsal ribbon crest, openable jaw, 24 fangs, golden eyes)
- whale_shark.obj (Andaman Whale Shark: broad flat snout, dorsal ridges, sweeping pectorals, dorsal & lunate tail fins)
Both face +Y with dorsal +Z and lateral X, matching amphiprion_ocellaris & cephalopholis_miniata conventions.
"""

import math
from pathlib import Path

OUT_DIR = Path(__file__).resolve().parent / "Meshes"
OUT_DIR.mkdir(parents=True, exist_ok=True)


class ObjBuilder:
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
        self.verts.append((x, y, z))
        self.uvs.append((u, v))
        return idx

    def add_tri(self, a, b, c):
        self.groups.setdefault(self.current_mat, []).append((a, b, c))

    def add_quad(self, a, b, c, d):
        self.add_tri(a, b, c)
        self.add_tri(a, c, d)

    def add_sphere(self, cx, cy, cz, rx, ry, rz, rings=10, segs=14):
        grid = []
        for i in range(rings + 1):
            phi = math.pi * i / rings
            sp, cp = math.sin(phi), math.cos(phi)
            row = []
            for j in range(segs + 1):
                theta = 2.0 * math.pi * j / segs
                x = cx + rx * sp * math.cos(theta)
                y = cy + ry * sp * math.sin(theta)
                z = cz + rz * cp
                row.append(self.add_v(x, y, z, j / segs, i / rings))
            grid.append(row)
        for i in range(rings):
            for j in range(segs):
                self.add_quad(grid[i][j], grid[i + 1][j], grid[i + 1][j + 1], grid[i][j + 1])

    def add_cone_tooth(self, base, tip, radius, segs=6):
        bx, by, bz = base
        tx, ty, tz = tip
        dx, dy, dz = tx - bx, ty - by, tz - bz
        length = max(math.sqrt(dx * dx + dy * dy + dz * dz), 1e-5)
        ax, ay, az = dx / length, dy / length, dz / length
        # Orthonormal basis around tooth axis
        ref = (1.0, 0.0, 0.0) if abs(ax) < 0.8 else (0.0, 1.0, 0.0)
        ux = ay * ref[2] - az * ref[1]
        uy = az * ref[0] - ax * ref[2]
        uz = ax * ref[1] - ay * ref[0]
        ul = max(math.sqrt(ux * ux + uy * uy + uz * uz), 1e-5)
        ux, uy, uz = ux / ul, uy / ul, uz / ul
        vx = ay * uz - az * uy
        vy = az * ux - ax * uz
        vz = ax * uy - ay * ux

        ring = []
        for j in range(segs):
            ang = 2.0 * math.pi * j / segs
            ca, sa = math.cos(ang), math.sin(ang)
            px = bx + radius * (ca * ux + sa * vx)
            py = by + radius * (ca * uy + sa * vy)
            pz = bz + radius * (ca * uz + sa * vz)
            ring.append(self.add_v(px, py, pz, j / segs, 0.0))
        tip_idx = self.add_v(tx, ty, tz, 0.5, 1.0)
        for j in range(segs):
            k = (j + 1) % segs
            self.add_tri(ring[j], ring[k], tip_idx)

    def add_lofted_fin(self, root_pts, tip_pts, thickness_fn):
        """Builds a solid two-sided streamlined fin loft between root_pts and tip_pts."""
        n = len(root_pts)
        # 5 cross-section stations from root -> mid -> tip
        layers = []
        for i in range(n):
            rx, ry, rz = root_pts[i]
            tx, ty, tz = tip_pts[i]
            u = i / max(n - 1, 1)
            th = thickness_fn(u)
            # Fin normal approximately perpendicular to chord + span
            if i < n - 1:
                cx, cy, cz = root_pts[i + 1][0] - rx, root_pts[i + 1][1] - ry, root_pts[i + 1][2] - rz
            else:
                cx, cy, cz = rx - root_pts[i - 1][0], ry - root_pts[i - 1][1], rz - root_pts[i - 1][2]
            sx, sy, sz = tx - rx, ty - ry, tz - rz
            nx = cy * sz - cz * sy
            ny = cz * sx - cx * sz
            nz = cx * sy - cy * sx
            nl = max(math.sqrt(nx * nx + ny * ny + nz * nz), 1e-5)
            nx, ny, nz = nx / nl, ny / nl, nz / nl

            row = []
            # 6 points around airfoil section: root -> midL -> tip -> midR
            profile = (
                (0.00, 0.35),
                (0.35, 1.00),
                (0.75, 0.55),
                (1.00, 0.08),
                (0.75, -0.55),
                (0.35, -1.00),
                (0.00, -0.35),
            )
            for s, side in profile:
                px = rx + sx * s + nx * (th * side)
                py = ry + sy * s + ny * (th * side)
                pz = rz + sz * s + nz * (th * side)
                row.append(self.add_v(px, py, pz, u, s))
            layers.append(row)

        m = len(layers[0])
        for i in range(n - 1):
            for j in range(m):
                k = (j + 1) % m
                self.add_quad(layers[i][j], layers[i + 1][j], layers[i + 1][k], layers[i][k])

    def write(self, path):
        # Compute smooth vertex normals per vertex
        n_verts = len(self.verts)
        norms = [[0.0, 0.0, 0.0] for _ in range(n_verts)]
        for tris in self.groups.values():
            for a, b, c in tris:
                ax, ay, az = self.verts[a - 1]
                bx, by, bz = self.verts[b - 1]
                cx, cy, cz = self.verts[c - 1]
                ux, uy, uz = bx - ax, by - ay, bz - az
                vx, vy, vz = cx - ax, cy - ay, cz - az
                nx = uy * vz - uz * vy
                ny = uz * vx - ux * vz
                nz = ux * vy - uy * vx
                for idx in (a - 1, b - 1, c - 1):
                    norms[idx][0] += nx
                    norms[idx][1] += ny
                    norms[idx][2] += nz

        lines = ["# Generated procedural high-detail underwater creature mesh\n"]
        for x, y, z in self.verts:
            lines.append(f"v {x:.5f} {y:.5f} {z:.5f}\n")
        for u, v in self.uvs:
            lines.append(f"vt {u:.5f} {v:.5f}\n")
        for nx, ny, nz in norms:
            l = math.sqrt(nx * nx + ny * ny + nz * nz)
            if l > 1e-6:
                nx, ny, nz = nx / l, ny / l, nz / l
            else:
                nx, ny, nz = 0.0, 0.0, 1.0
            lines.append(f"vn {nx:.5f} {ny:.5f} {nz:.5f}\n")

        for mat, tris in self.groups.items():
            lines.append(f"g {mat}\nusemtl {mat}\ns 1\n")
            for a, b, c in tris:
                lines.append(f"f {a}/{a}/{a} {b}/{b}/{b} {c}/{c}/{c}\n")

        path.write_text("".join(lines), encoding="utf-8")
        total_tris = sum(len(t) for t in self.groups.values())
        print(f"Wrote {path.name}: {n_verts} verts, {total_tris} tris, slots={list(self.groups.keys())}")


def build_moray_eel():
    obj = ObjBuilder()
    obj.use_mat("Moray_Skin")

    # 200 cm Giant Moray Eel along Y: tail at -100, snout tip at +100.
    rings = 54
    segs = 22
    grid = []
    for i in range(rings + 1):
        t = i / rings  # 0 = tail tip (-100), 1 = snout tip (+100)
        y = -100.0 + 200.0 * t

        # Muscular eel cross-section profile (tall ribbon tail -> thick trunk -> muscular arched head -> sharp snout)
        if t < 0.08:
            k = t / 0.08
            half_w = 0.25 + 2.8 * (k ** 0.75)
            half_h = 0.50 + 6.2 * (k ** 0.7)
            z_off = 0.0
        elif t < 0.72:
            k = (t - 0.08) / 0.64
            belly = math.sin(k * math.pi * 0.85)
            half_w = 3.05 + 5.8 * belly
            half_h = 6.70 + 6.2 * belly
            z_off = 0.4 * math.sin(k * math.pi)
        elif t < 0.86:
            # Iconic muscular arched nape / forehead crest of Giant Moray!
            k = (t - 0.72) / 0.14
            arch = math.sin(k * math.pi)
            half_w = 8.4 - 1.4 * k
            half_h = 12.2 + 2.6 * arch - 2.2 * k
            z_off = 1.8 * arch
        else:
            # Long ferocious predatory snout tapering toward jaws
            k = (t - 0.86) / 0.14
            taper = max(0.04, 1.0 - k ** 1.15)
            half_w = 7.0 * (0.28 + 0.72 * taper)
            half_h = 10.0 * (0.18 + 0.82 * taper)
            z_off = 0.6 * (1.0 - k)

        row = []
        for j in range(segs + 1):
            ang = 2.0 * math.pi * j / segs
            ca, sa = math.cos(ang), math.sin(ang)
            # Slight lateral flattening & subtle dorsal ridge
            x = ca * half_w * (1.0 - 0.08 * max(0.0, sa))
            z = z_off + sa * half_h
            # Slight mouth cleft indent on snout sides so jaws read clearly even before opening
            if t > 0.85 and abs(sa) < 0.28:
                cleft = (t - 0.85) / 0.15 * (1.0 - abs(sa) / 0.28)
                x *= (1.0 - 0.18 * cleft)
                if sa < 0.0:
                    z -= 1.2 * cleft
            row.append(obj.add_v(x, y, z, t * 4.0, j / segs))
        grid.append(row)

    for i in range(rings):
        for j in range(segs):
            obj.add_quad(grid[i][j], grid[i][j + 1], grid[i + 1][j + 1], grid[i + 1][j])

    # Continuous iconic Giant Moray dorsal ribbon crest fin (from nape t=0.80 all the way to tail tip t=0.0)
    obj.use_mat("Moray_Fins")
    dorsal_root = []
    dorsal_tip = []
    for k in range(38):
        t = 0.01 + 0.79 * (k / 37.0)
        y = -100.0 + 200.0 * t
        env = math.sin(((t - 0.01) / 0.79) * math.pi) ** 0.55
        fin_h = 2.5 + 8.8 * env
        base_z = 5.0 + 7.5 * math.sin(min(1.0, t / 0.82) * math.pi * 0.75)
        dorsal_root.append((0.0, y, base_z - 1.2))
        dorsal_tip.append((0.0, y - 2.2, base_z + fin_h))
    obj.add_lofted_fin(dorsal_root, dorsal_tip, lambda u: 0.75 * (0.4 + 0.6 * math.sin(u * math.pi)))

    # Ventral/anal ribbon fin on posterior half (t=0.01..0.48)
    anal_root = []
    anal_tip = []
    for k in range(22):
        t = 0.01 + 0.46 * (k / 21.0)
        y = -100.0 + 200.0 * t
        env = math.sin(((t - 0.01) / 0.46) * math.pi) ** 0.6
        fin_h = 1.8 + 5.8 * env
        base_z = -(4.5 + 6.5 * (t / 0.5))
        anal_root.append((0.0, y, base_z + 1.0))
        anal_tip.append((0.0, y - 1.8, base_z - fin_h))
    obj.add_lofted_fin(anal_root, anal_tip, lambda u: 0.60 * (0.4 + 0.6 * math.sin(u * math.pi)))

    # Ferocious golden-yellow reptilian eyes forward on the snout
    obj.use_mat("Moray_Eye")
    for side in (-1.0, 1.0):
        obj.add_sphere(side * 5.2, 81.5, 4.4, 2.0, 2.2, 2.0, rings=8, segs=12)

    # 24 razor-sharp curved needle fangs lining upper & lower jaws!
    obj.use_mat("Moray_Teeth")
    for side in (-1.0, 1.0):
        for idx in range(6):
            frac = idx / 5.0
            y = 78.0 + frac * 18.5
            w = (5.4 - frac * 2.9) * side
            # Upper fang pointing down & slightly back
            obj.add_cone_tooth((w, y, 0.8), (w * 0.88, y - 0.9, -3.4 + frac * 0.6), 0.72 - frac * 0.14)
            # Lower fang pointing up & slightly back
            obj.add_cone_tooth((w * 0.92, y - 0.5, -4.6 + frac * 0.6), (w * 0.80, y - 1.2, -0.4), 0.65 - frac * 0.12)

    obj.write(OUT_DIR / "moray_eel.obj")


def build_whale_shark():
    obj = ObjBuilder()
    obj.use_mat("WhaleShark_Skin")

    # 600 cm base Whale Shark mesh along Y: tail tip at -300, wide flat snout at +300.
    rings = 48
    segs = 24
    grid = []
    for i in range(rings + 1):
        t = i / rings  # 0 = caudal peduncle (-210), 1 = broad snout (+300)
        y = -210.0 + 510.0 * t

        # Authentic whale shark silhouette: slender peduncle -> broad flat-headed torpedo -> wide squared filter snout!
        if t < 0.12:
            k = t / 0.12
            half_w = 5.5 + 16.0 * k
            half_h = 8.0 + 18.0 * k
            z_off = 0.0
        elif t < 0.68:
            k = (t - 0.12) / 0.56
            swell = math.sin(k * math.pi * 0.82)
            half_w = 21.5 + 54.0 * swell
            half_h = 26.0 + 36.0 * swell
            z_off = -2.0 * swell
        elif t < 0.92:
            # Broad flattened head tapering horizontally much slower than vertically (iconic whale shark box snout!)
            k = (t - 0.68) / 0.24
            half_w = 72.0 - 16.0 * (k ** 1.3)
            half_h = 54.0 - 28.0 * (k ** 1.1)
            z_off = -4.0 - 5.0 * k
        else:
            k = (t - 0.92) / 0.08
            cap = math.sqrt(max(0.002, 1.0 - k * k))
            half_w = 56.0 * (0.18 + 0.82 * cap)
            half_h = 26.0 * (0.12 + 0.88 * cap)
            z_off = -9.0

        row = []
        for j in range(segs + 1):
            ang = 2.0 * math.pi * j / segs
            ca, sa = math.cos(ang), math.sin(ang)
            # Flattened ventral belly + 3 subtle dorsal longitudinal ridges (whale shark signature!)
            ridge = 1.0
            if 0.20 < t < 0.80 and sa > 0.15:
                ridge += 0.045 * (math.cos(ang * 6.0) ** 2) * math.sin((t - 0.20) / 0.60 * math.pi)
            flat_belly = 0.78 if sa < 0.0 else 1.0
            x = ca * half_w * ridge
            z = z_off + sa * half_h * flat_belly * ridge
            row.append(obj.add_v(x, y, z, t * 2.0, j / segs))
        grid.append(row)

    for i in range(rings):
        for j in range(segs):
            obj.add_quad(grid[i][j], grid[i][j + 1], grid[i + 1][j + 1], grid[i + 1][j])

    obj.use_mat("WhaleShark_Fins")

    # Sweeping massive pectoral fins (left & right)
    for side in (-1.0, 1.0):
        pec_root = []
        pec_tip = []
        for k in range(10):
            u = k / 9.0
            ry = 155.0 - u * 105.0
            rx = side * (62.0 - u * 10.0)
            rz = -26.0 - u * 4.0
            sweep = math.sin(u * math.pi) ** 0.75
            tx = side * (64.0 + 185.0 * sweep)
            ty = ry - 65.0 * sweep - u * 25.0
            tz = rz - 22.0 * sweep
            pec_root.append((rx, ry, rz))
            pec_tip.append((tx, ty, tz))
        obj.add_lofted_fin(pec_root, pec_tip, lambda u: 4.5 * math.sin(u * math.pi) + 0.8)

    # Tall iconic First Dorsal Fin
    d1_root, d1_tip = [], []
    for k in range(9):
        u = k / 8.0
        ry = 48.0 - u * 92.0
        rz = 52.0 - u * 10.0
        h = 84.0 * (math.sin(u * math.pi) ** 0.7)
        d1_root.append((0.0, ry, rz - 6.0))
        d1_tip.append((0.0, ry - 36.0 * (1.0 - u * 0.5), rz + h))
    obj.add_lofted_fin(d1_root, d1_tip, lambda u: 4.0 * math.sin(u * math.pi) + 0.7)

    # Second smaller Dorsal Fin
    d2_root, d2_tip = [], []
    for k in range(7):
        u = k / 6.0
        ry = -98.0 - u * 44.0
        rz = 26.0 - u * 6.0
        h = 34.0 * (math.sin(u * math.pi) ** 0.75)
        d2_root.append((0.0, ry, rz - 4.0))
        d2_tip.append((0.0, ry - 18.0, rz + h))
    obj.add_lofted_fin(d2_root, d2_tip, lambda u: 2.2 * math.sin(u * math.pi) + 0.5)

    # Pelvic fins
    for side in (-1.0, 1.0):
        pv_root, pv_tip = [], []
        for k in range(7):
            u = k / 6.0
            ry = -45.0 - u * 52.0
            rx = side * (32.0 - u * 8.0)
            rz = -26.0
            sw = math.sin(u * math.pi) ** 0.8
            pv_root.append((rx, ry, rz))
            pv_tip.append((side * (34.0 + 54.0 * sw), ry - 26.0 * sw, rz - 14.0 * sw))
        obj.add_lofted_fin(pv_root, pv_tip, lambda u: 2.4 * math.sin(u * math.pi) + 0.5)

    # Huge majestic lunate heterocercal Shark Tail (upper lobe taller than lower lobe!)
    tu_root, tu_tip = [], []
    for k in range(11):
        u = k / 10.0
        ry = -195.0 - u * 35.0
        rz = 6.0 - u * 10.0
        span = 148.0 * (math.sin(u * math.pi) ** 0.65)
        tu_root.append((0.0, ry, rz))
        tu_tip.append((0.0, ry - 82.0 * (0.4 + 0.6 * u), rz + span))
    obj.add_lofted_fin(tu_root, tu_tip, lambda u: 4.5 * math.sin(u * math.pi) + 0.8)

    tl_root, tl_tip = [], []
    for k in range(9):
        u = k / 8.0
        ry = -198.0 - u * 28.0
        rz = -4.0
        span = 98.0 * (math.sin(u * math.pi) ** 0.65)
        tl_root.append((0.0, ry, rz))
        tl_tip.append((0.0, ry - 64.0 * (0.4 + 0.6 * u), rz - span))
    obj.add_lofted_fin(tl_root, tl_tip, lambda u: 3.8 * math.sin(u * math.pi) + 0.7)

    # Small side-set eyes near the broad corners of the whale shark's head
    obj.use_mat("WhaleShark_Eye")
    for side in (-1.0, 1.0):
        obj.add_sphere(side * 55.0, 244.0, -4.0, 4.5, 5.0, 4.5, rings=8, segs=12)

    obj.write(OUT_DIR / "whale_shark.obj")


if __name__ == "__main__":
    build_moray_eel()
    build_whale_shark()
