"""Generates high-detail Subnautica-2-grade craggy Nanite reef meshes, corals, kelp, plankton clusters, and sunbeams."""

from pathlib import Path
import math
import numpy as np

OUT_DIR = Path(__file__).resolve().parent / "Meshes"
OUT_DIR.mkdir(parents=True, exist_ok=True)


def hash3(x, y, z):
    n = np.sin(x * 127.1 + y * 311.7 + z * 74.7) * 43758.5453123
    return n - np.floor(n)


def value_noise3(x, y, z):
    ix, iy, iz = np.floor(x), np.floor(y), np.floor(z)
    fx, fy, fz = x - ix, y - iy, z - iz
    ux = fx * fx * (3.0 - 2.0 * fx)
    uy = fy * fy * (3.0 - 2.0 * fy)
    uz = fz * fz * (3.0 - 2.0 * fz)

    c000 = hash3(ix, iy, iz)
    c100 = hash3(ix + 1, iy, iz)
    c010 = hash3(ix, iy + 1, iz)
    c110 = hash3(ix + 1, iy + 1, iz)
    c001 = hash3(ix, iy, iz + 1)
    c101 = hash3(ix + 1, iy, iz + 1)
    c011 = hash3(ix, iy + 1, iz + 1)
    c111 = hash3(ix + 1, iy + 1, iz + 1)

    x00 = c000 + (c100 - c000) * ux
    x10 = c010 + (c110 - c010) * ux
    x01 = c001 + (c101 - c001) * ux
    x11 = c011 + (c111 - c011) * ux
    y0 = x00 + (x10 - x00) * uy
    y1 = x01 + (x11 - x01) * uy
    return y0 + (y1 - y0) * uz


def fbm3(x, y, z, octaves=4):
    val = np.zeros_like(x, dtype=np.float64)
    amp = 0.5
    freq = 1.0
    for _ in range(octaves):
        val += amp * (value_noise3(x * freq, y * freq, z * freq) * 2.0 - 1.0)
        freq *= 2.07
        amp *= 0.5
    return val


def ridged3(x, y, z, octaves=4):
    val = np.zeros_like(x, dtype=np.float64)
    amp = 0.55
    freq = 1.0
    for _ in range(octaves):
        n = 1.0 - np.abs(value_noise3(x * freq, y * freq, z * freq) * 2.0 - 1.0)
        val += amp * (n * n)
        freq *= 2.13
        amp *= 0.48
    return val


def compute_normals(verts, tris):
    v0 = verts[tris[:, 0]]
    v1 = verts[tris[:, 1]]
    v2 = verts[tris[:, 2]]
    fn = np.cross(v1 - v0, v2 - v0)
    norms = np.zeros_like(verts)
    np.add.at(norms, tris[:, 0], fn)
    np.add.at(norms, tris[:, 1], fn)
    np.add.at(norms, tris[:, 2], fn)
    lens = np.linalg.norm(norms, axis=1, keepdims=True)
    return norms / np.maximum(lens, 1e-8)


def write_obj(path, verts, uvs, tris, group_name="ReefMesh"):
    verts = np.asarray(verts, dtype=np.float64)
    uvs = np.asarray(uvs, dtype=np.float64)
    tris = np.asarray(tris, dtype=np.int32)
    norms = compute_normals(verts, tris)

    lines = [f"# Subnautica-2 grade Nanite mesh: {group_name}\n", f"o {group_name}\n"]
    lines.extend(f"v {v[0]:.4f} {v[1]:.4f} {v[2]:.4f}\n" for v in verts)
    lines.extend(f"vt {uv[0]:.5f} {uv[1]:.5f}\n" for uv in uvs)
    lines.extend(f"vn {n[0]:.5f} {n[1]:.5f} {n[2]:.5f}\n" for n in norms)
    lines.append(f"g {group_name}\nusemtl {group_name}_Mat\ns 1\n")
    t1 = tris + 1
    lines.extend(
        f"f {a}/{a}/{a} {b}/{b}/{b} {c}/{c}/{c}\n"
        for a, b, c in t1
    )
    path.write_text("".join(lines), encoding="ascii")
    print(f"Wrote {path.name}: {len(verts)} verts, {len(tris)} tris")


def grid_mesh(nu, nv, wrap_u=True):
    """Creates outward-facing triangle indices for an (nu x nv) parametric grid."""
    u_idx = np.arange(nu - 1 if not wrap_u else nu)
    v_idx = np.arange(nv - 1)
    uu, vv = np.meshgrid(u_idx, v_idx, indexing="ij")
    uu = uu.ravel()
    vv = vv.ravel()
    u_next = (uu + 1) % nu if wrap_u else uu + 1
    i00 = uu * nv + vv
    i10 = u_next * nv + vv
    i01 = uu * nv + (vv + 1)
    i11 = u_next * nv + (vv + 1)
    # Outward-facing CCW winding: (+v) x (+u) = +radial!
    t1 = np.stack([i00, i01, i11], axis=1)
    t2 = np.stack([i00, i11, i10], axis=1)
    return np.concatenate([t1, t2], axis=0)


def combine_parts(parts):
    all_v, all_uv, all_t = [], [], []
    offset = 0
    for v, uv, t in parts:
        all_v.append(v)
        all_uv.append(uv)
        all_t.append(t + offset)
        offset += len(v)
    return np.vstack(all_v), np.vstack(all_uv), np.vstack(all_t)


def make_tube(spine_pts, radii, sides=16, cap_start=True, cap_end=True,
              rib_amp=0.0, rib_freq=8.0, ring_amp=0.0, ring_freq=10.0,
              hollow_end_depth=0.0):
    """Builds a smooth organic tube along a 3D spine with optional fluted ribs and hollow osculum rim."""
    pts = np.asarray(spine_pts, dtype=np.float64)
    radii = np.asarray(radii, dtype=np.float64)
    n = len(pts)

    tangents = np.zeros_like(pts)
    tangents[1:-1] = pts[2:] - pts[:-2]
    tangents[0] = pts[1] - pts[0]
    tangents[-1] = pts[-1] - pts[-2]
    tangents /= np.maximum(np.linalg.norm(tangents, axis=1, keepdims=True), 1e-8)

    # Parallel transport frame to avoid twist flips
    normals = np.zeros_like(pts)
    ref = np.array([0.0, 0.0, 1.0])
    if abs(np.dot(tangents[0], ref)) > 0.9:
        ref = np.array([1.0, 0.0, 0.0])
    n0 = np.cross(tangents[0], ref)
    normals[0] = n0 / np.maximum(np.linalg.norm(n0), 1e-8)
    for i in range(1, n):
        v = normals[i - 1] - tangents[i] * np.dot(normals[i - 1], tangents[i])
        ln = np.linalg.norm(v)
        normals[i] = v / ln if ln > 1e-6 else normals[i - 1]
    binormals = np.cross(tangents, normals)

    thetas = np.linspace(0.0, 2.0 * np.pi, sides, endpoint=False)
    cos_t = np.cos(thetas)
    sin_t = np.sin(thetas)

    rings = []
    uvs = []
    for i in range(n):
        t = i / max(1, n - 1)
        r = radii[i]
        for j in range(sides):
            ang = thetas[j]
            mod = 1.0 + rib_amp * math.sin(ang * rib_freq + t * 1.8) + ring_amp * math.sin(t * ring_freq * math.pi)
            rr = max(0.002, r * mod)
            p = pts[i] + (normals[i] * cos_t[j] + binormals[i] * sin_t[j]) * rr
            rings.append(p)
            uvs.append([j / sides, t * 2.0])

    # Optional hollow recessed interior cup for tube sponges!
    extra_rings = 0
    if hollow_end_depth > 0.0:
        for frac, r_mul, z_off in ((1.02, 0.72, 0.0), (0.95, 0.58, -hollow_end_depth * 0.45),
                                   (0.85, 0.25, -hollow_end_depth)):
            p_base = pts[-1] + tangents[-1] * z_off
            rr_base = radii[-1] * r_mul
            for j in range(sides):
                p = p_base + (normals[-1] * cos_t[j] + binormals[-1] * sin_t[j]) * rr_base
                rings.append(p)
                uvs.append([j / sides, 2.0 + frac * 0.3])
            extra_rings += 1

    verts = np.array(rings, dtype=np.float64)
    uvs = np.array(uvs, dtype=np.float64)
    total_rings = n + extra_rings
    tris = []
    for i in range(total_rings - 1):
        for j in range(sides):
            jn = (j + 1) % sides
            a = i * sides + j
            b = i * sides + jn
            c = (i + 1) * sides + jn
            d = (i + 1) * sides + j
            tris.append([a, b, c])
            tris.append([a, c, d])

    if cap_start:
        ci = len(verts)
        verts = np.vstack([verts, [pts[0]]])
        uvs = np.vstack([uvs, [[0.5, 0.0]]])
        for j in range(sides):
            jn = (j + 1) % sides
            tris.append([ci, jn, j])

    if cap_end and hollow_end_depth <= 0.0:
        ci = len(verts)
        tip = pts[-1] + tangents[-1] * (radii[-1] * 0.55)
        verts = np.vstack([verts, [tip]])
        uvs = np.vstack([uvs, [[0.5, 1.0]]])
        base = (total_rings - 1) * sides
        for j in range(sides):
            jn = (j + 1) % sides
            tris.append([ci, base + j, base + jn])

    return verts, uvs, np.array(tris, dtype=np.int32)


def gen_craggy_boulder():
    """Stratified jagged Andaman karst limestone outcrop (NOT a lumpy potato)."""
    nu, nv = 72, 54
    u = np.linspace(0.0, 2.0 * np.pi, nu, endpoint=False)
    v = np.linspace(0.04, np.pi - 0.04, nv)
    uu, vv = np.meshgrid(u, v, indexing="ij")

    sx = np.sin(vv) * np.cos(uu)
    sy = np.sin(vv) * np.sin(uu)
    sz = np.cos(vv)

    # Asymmetric craggy base profile: broad flared footing, stepped middle cliff, weathered plateau top
    rx = 1.18 * (1.0 + 0.18 * np.cos(2.0 * uu + 0.7) + 0.10 * np.sin(3.0 * uu - 0.4))
    ry = 0.96 * (1.0 + 0.16 * np.sin(2.0 * uu - 0.5) + 0.09 * np.cos(4.0 * uu))
    rz = 0.88

    x = sx * rx
    y = sy * ry
    z = sz * rz

    # Flatten weathered upper reef terrace slightly and widen root skirt
    z = np.where(z > 0.42, 0.42 + (z - 0.42) * 0.48, z)
    skirt = np.clip(-sz, 0.0, 1.0)
    x *= (1.0 + 0.24 * skirt * skirt)
    y *= (1.0 + 0.24 * skirt * skirt)

    # Sharp karst limestone strata ledges + vertical fissure cracks + coarse angular crags
    ridge_macro = ridged3(x * 1.45 + 3.1, y * 1.45 - 1.7, z * 1.65 + 0.9, octaves=4)
    cracks = ridged3(x * 3.8 + 7.2, y * 3.8 - 4.1, z * 1.1, octaves=3)
    strata = np.sin(z * 14.0 + fbm3(x * 1.8, y * 1.8, z * 1.2, 3) * 2.4)
    terrace = np.tanh(strata * 2.2) * 0.075
    fine = fbm3(x * 7.5 + 1.3, y * 7.5 - 2.9, z * 7.5 + 5.1, octaves=3)

    disp = 1.0 + (ridge_macro - 0.55) * 0.42 + terrace - (1.0 - cracks) * 0.14 + fine * 0.055
    verts = np.stack([x * disp, y * disp, z * disp], axis=-1).reshape(-1, 3)
    # Seat bottom cleanly at Z = 0, scale to ~240cm wide x 180cm tall
    verts[:, 2] -= verts[:, 2].min()
    verts *= 105.0

    # Triplanar-friendly spherical UVs
    uvs = np.stack([(uu / (2.0 * np.pi)) * 3.0, (vv / np.pi) * 2.0], axis=-1).reshape(-1, 2)
    tris = grid_mesh(nu, nv, wrap_u=True)
    write_obj(OUT_DIR / "reef_boulder_craggy.obj", verts, uvs, tris, "ReefBoulderCraggy")


def gen_limestone_shelf():
    """Sweeping sculpted Andaman karst overhang/shelf terrace with undercut cave lip."""
    nu, nv = 76, 52
    u = np.linspace(0.0, 2.0 * np.pi, nu, endpoint=False)
    v = np.linspace(0.05, np.pi - 0.05, nv)
    uu, vv = np.meshgrid(u, v, indexing="ij")

    sx = np.sin(vv) * np.cos(uu)
    sy = np.sin(vv) * np.sin(uu)
    sz = np.cos(vv)

    # Broad mushrooming overhang ledge: narrow root pedestal, sweeping cantilevered upper shelf!
    cantilever = 0.55 + 0.72 * np.clip((sz + 0.35) / 0.85, 0.0, 1.0) ** 1.35
    lobe = 1.0 + 0.24 * np.cos(uu * 2.0 + 0.5) + 0.14 * np.sin(uu * 3.0 - 0.8) + 0.08 * np.cos(uu * 5.0)
    x = sx * 1.45 * cantilever * lobe
    y = sy * 1.08 * cantilever * lobe
    z = sz * 0.56
    # Flatten top shelf table for corals to perch naturally
    z = np.where(sz > 0.30, 0.18 + (sz - 0.30) * 0.32, z)

    # Stratified eroded overhang ridges & pocked karst underside
    strata = np.tanh(np.sin(z * 22.0 + fbm3(x * 1.5, y * 1.5, z * 1.5, 3) * 2.2) * 2.6) * 0.09
    crag = (ridged3(x * 1.6 + 5.2, y * 1.6 - 3.3, z * 2.4, octaves=4) - 0.5) * 0.32
    micro = fbm3(x * 6.5, y * 6.5, z * 8.0, 3) * 0.05
    d = 1.0 + strata + crag + micro

    verts = np.stack([x * d, y * d, z * (1.0 + crag * 0.4 + micro)], axis=-1).reshape(-1, 3)
    verts[:, 2] -= verts[:, 2].min()
    verts *= 112.0
    uvs = np.stack([(uu / (2.0 * np.pi)) * 3.0, (vv / np.pi) * 2.0], axis=-1).reshape(-1, 2)
    tris = grid_mesh(nu, nv, wrap_u=True)
    write_obj(OUT_DIR / "reef_shelf_overhang.obj", verts, uvs, tris, "ReefShelfOverhang")


def gen_karst_arch():
    """Dramatic eroded underwater karst limestone arch (fish & sharks glide right through!)."""
    nu, nv = 64, 36
    s = np.linspace(0.0, 1.0, nu)
    t = np.linspace(0.0, 2.0 * np.pi, nv, endpoint=False)
    ss, tt = np.meshgrid(s, t, indexing="ij")

    # Sweeping wide horseshoe arch curve: 360cm clear opening wide x 280cm tall so ANY fish glides cleanly through!
    ang = (1.0 - ss) * np.pi
    cx = 265.0 * np.cos(ang)
    cy = 28.0 * np.sin(ang * 2.0)
    cz = 310.0 * np.sin(ang) - 18.0

    # Tangent along arch
    tx = 265.0 * np.sin(ang) * np.pi
    ty = 56.0 * np.cos(ang * 2.0) * np.pi
    tz = -310.0 * np.cos(ang) * np.pi
    tlen = np.sqrt(tx * tx + ty * ty + tz * tz) + 1e-8
    tx, ty, tz = tx / tlen, ty / tlen, tz / tlen

    # Cross-section frame: binormal roughly along Y, normal radial in XZ
    bx, by, bz = np.zeros_like(tx), np.ones_like(ty), np.zeros_like(tz)
    nx = by * tz - bz * ty
    ny = bz * tx - bx * tz
    nz = bx * ty - by * tx
    nlen = np.sqrt(nx * nx + ny * ny + nz * nz) + 1e-8
    nx, ny, nz = nx / nlen, ny / nlen, nz / nlen
    bx = ty * nz - tz * ny
    by = tz * nx - tx * nz
    bz = tx * ny - ty * nx

    # Thick flaring rock legs, narrower weathered keystone bridge at top
    leg_flare = 1.0 + 0.95 * np.power(np.abs(ss - 0.5) * 2.0, 2.1)
    rad_n = 58.0 * leg_flare
    rad_b = 82.0 * leg_flare

    px = cx + (nx * np.cos(tt) * rad_n + bx * np.sin(tt) * rad_b)
    py = cy + (ny * np.cos(tt) * rad_n + by * np.sin(tt) * rad_b)
    pz = cz + (nz * np.cos(tt) * rad_n + bz * np.sin(tt) * rad_b)

    # Apply sharp craggy karst rock strata & vertical cracks in 3D world-ish space
    strata = np.tanh(np.sin(pz * 0.085 + fbm3(px * 0.015, py * 0.015, pz * 0.015, 3) * 2.5) * 2.4) * 14.0
    ridge = (ridged3(px * 0.012 + 2.1, py * 0.012 - 1.4, pz * 0.012 + 4.3, 4) - 0.5) * 44.0
    micro = fbm3(px * 0.055, py * 0.055, pz * 0.055, 3) * 9.0
    offset = ridge + strata + micro

    dx = nx * np.cos(tt) + bx * np.sin(tt)
    dy = ny * np.cos(tt) + by * np.sin(tt)
    dz = nz * np.cos(tt) + bz * np.sin(tt)
    verts = np.stack([px + dx * offset, py + dy * offset, pz + dz * offset], axis=-1).reshape(-1, 3)
    uvs = np.stack([ss * 4.0, (tt / (2.0 * np.pi)) * 2.0], axis=-1).reshape(-1, 2)
    tris = grid_mesh(nu, nv, wrap_u=False)
    # Close along V seamlessly (grid_mesh wraps U; here V wraps around the tube!)
    u_idx = np.arange(nu - 1)
    v_idx = np.arange(nv)
    uu, vv = np.meshgrid(u_idx, v_idx, indexing="ij")
    uu, vv = uu.ravel(), vv.ravel()
    v_next = (vv + 1) % nv
    i00 = uu * nv + vv
    i10 = (uu + 1) * nv + vv
    i01 = uu * nv + v_next
    i11 = (uu + 1) * nv + v_next
    tris = np.concatenate([np.stack([i00, i11, i10], axis=1), np.stack([i00, i01, i11], axis=1)], axis=0)
    write_obj(OUT_DIR / "reef_arch_karst.obj", verts, uvs, tris, "ReefArchKarst")


def gen_table_coral():
    """Lush multi-tiered Acropora plate/table coral with ruffled wavy rims & coralite nodules."""
    parts = []
    # Central stout reef stem
    stem_pts = [[0.0, 0.0, 0.0], [3.0, -2.0, 22.0], [-2.0, 3.0, 48.0], [1.0, 1.0, 72.0]]
    parts.append(make_tube(stem_pts, [24.0, 17.0, 14.0, 11.0], sides=14, rib_amp=0.14, rib_freq=6.0))

    tiers = [
        (0.0, 0.0, 72.0, 88.0, 0.0, 0.08, 0.0),
        (36.0, -28.0, 50.0, 62.0, 0.14, -0.10, 1.4),
        (-38.0, 24.0, 36.0, 56.0, -0.12, 0.12, 2.7),
        (-16.0, -34.0, 22.0, 44.0, 0.10, 0.14, 4.1),
    ]
    for cx, cy, cz, rad, tilt_x, tilt_y, seed in tiers:
        nu, nv = 52, 20
        th = np.linspace(0.0, 2.0 * np.pi, nu, endpoint=False)
        # Closed disk cross-section: top center -> rim -> bottom center
        prof = np.linspace(0.0, np.pi, nv)
        tt, pp = np.meshgrid(th, prof, indexing="ij")
        r_frac = np.sin(pp)
        side = np.cos(pp)  # +1 on top, -1 on underside

        # Organic ruffled floral lobe outline
        lobe = (1.0
                + 0.14 * np.sin(tt * 5.0 + seed)
                + 0.09 * np.cos(tt * 9.0 - seed * 1.7)
                + 0.05 * np.sin(tt * 15.0 + seed * 2.3))
        rr = rad * r_frac * (0.25 + 0.75 * lobe)

        # Curved shallow bowl + ruffled outer edge + coralite surface bumps on top + radial ribs under
        cup = (r_frac ** 1.7) * 14.0
        ruffle = (r_frac ** 2.4) * (5.5 * np.sin(tt * 7.0 + seed) + 3.0 * np.cos(tt * 13.0 - seed))
        thickness = (7.5 * (1.0 - 0.68 * r_frac) + 1.8) * side
        bumps = np.where(side > 0.0,
                         2.4 * ridged3(rr * 0.09 + seed, np.sin(tt) * r_frac * 5.0, np.cos(tt) * r_frac * 5.0, 3),
                         1.6 * np.sin(tt * 24.0) * r_frac)

        lx = rr * np.cos(tt)
        ly = rr * np.sin(tt)
        lz = cup + ruffle + thickness + bumps + lx * tilt_x + ly * tilt_y
        verts = np.stack([lx + cx, ly + cy, lz + cz], axis=-1).reshape(-1, 3)
        uvs = np.stack([0.5 + 0.48 * r_frac * np.cos(tt), 0.5 + 0.48 * r_frac * np.sin(tt)], axis=-1).reshape(-1, 2)
        tris = grid_mesh(nu, nv, wrap_u=True)
        parts.append((verts, uvs, tris))

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "coral_table_tiered.obj", v, uv, t, "CoralTableTiered")


def gen_staghorn_coral():
    """Organic multi-generation branching Acropora staghorn antler coral thicket."""
    rng = np.random.default_rng(42)
    parts = []

    def add_branch(origin, direction, length, r0, r1, depth):
        steps = 8 if depth == 0 else 6
        pts = [origin.copy()]
        cur = origin.copy()
        d = direction / max(np.linalg.norm(direction), 1e-8)
        for i in range(1, steps + 1):
            t = i / steps
            # Gently curve upward toward sunlight like real branching reef corals!
            d = d + np.array([rng.uniform(-0.14, 0.14), rng.uniform(-0.14, 0.14), 0.24])
            d /= np.linalg.norm(d)
            cur = cur + d * (length / steps)
            pts.append(cur.copy())
        radii = np.linspace(r0, r1, len(pts))
        parts.append(make_tube(pts, radii, sides=10 if depth == 0 else 8,
                               cap_start=(depth == 0), cap_end=True,
                               rib_amp=0.10, rib_freq=5.0, ring_amp=0.07, ring_freq=6.0))
        if depth < 2:
            num_kids = 3 if depth == 0 else 2
            for k in range(num_kids):
                idx = int(len(pts) * rng.uniform(0.38, 0.82))
                ang = rng.uniform(0.0, 2.0 * np.pi)
                spread = rng.uniform(0.45, 0.85)
                child_dir = d + np.array([math.cos(ang) * spread, math.sin(ang) * spread, rng.uniform(0.25, 0.65)])
                child_r0 = radii[idx] * 0.78
                add_branch(pts[idx], child_dir, length * rng.uniform(0.55, 0.72),
                           child_r0, max(2.2, child_r0 * 0.42), depth + 1)

    # 8 main trunks fanning out from rocky reef holdfast
    for i in range(8):
        ang = i * (2.0 * np.pi / 8.0) + rng.uniform(-0.22, 0.22)
        base = np.array([math.cos(ang) * rng.uniform(8.0, 24.0),
                         math.sin(ang) * rng.uniform(8.0, 24.0), 0.0])
        dir0 = np.array([math.cos(ang) * rng.uniform(0.35, 0.75),
                         math.sin(ang) * rng.uniform(0.35, 0.75), rng.uniform(0.75, 1.15)])
        add_branch(base, dir0, rng.uniform(68.0, 102.0), rng.uniform(7.5, 10.0), 3.6, 0)

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "coral_staghorn_lush.obj", v, uv, t, "CoralStaghornLush")


def gen_brain_coral():
    """Sculpted labyrinthine grooved brain coral dome (Diploria) with deep winding ridges."""
    nu, nv = 72, 48
    u = np.linspace(0.0, 2.0 * np.pi, nu, endpoint=False)
    v = np.linspace(0.03, np.pi * 0.62, nv)
    uu, vv = np.meshgrid(u, v, indexing="ij")

    sx = np.sin(vv) * np.cos(uu)
    sy = np.sin(vv) * np.sin(uu)
    sz = np.cos(vv)

    # Organic slightly lobed dome silhouette
    lobe = 1.0 + 0.12 * np.cos(2.0 * uu + 0.6) + 0.08 * np.sin(3.0 * uu - 1.1)
    x, y, z = sx * lobe, sy * lobe, sz * 0.82

    # Winding labyrinth meandroid brain grooves via domain-warped sine ridges!
    wx = fbm3(x * 2.6 + 1.1, y * 2.6 - 2.3, z * 2.6 + 0.7, 3)
    wy = fbm3(x * 2.6 - 3.7, y * 2.6 + 4.1, z * 2.6 - 1.5, 3)
    wz = fbm3(x * 2.6 + 5.2, y * 2.6 + 0.9, z * 2.6 + 2.8, 3)
    groove = np.sin((x + wx * 0.42) * 20.0 + np.cos((y + wy * 0.42) * 18.0 + (z + wz * 0.42) * 16.0) * 2.1)
    # Deep U-shaped valleys, rounded puffed ridges
    ridge_disp = np.power(0.5 + 0.5 * groove, 0.55) * 0.11 - 0.055
    fine_septa = np.sin((x * 55.0 + y * 55.0)) * 0.012
    d = 1.0 + ridge_disp + fine_septa

    verts = np.stack([x * d, y * d, z * d], axis=-1).reshape(-1, 3)
    verts[:, 2] -= verts[:, 2].min()
    verts *= 76.0
    uvs = np.stack([(uu / (2.0 * np.pi)) * 3.0, (vv / (np.pi * 0.62)) * 2.0], axis=-1).reshape(-1, 2)
    tris = grid_mesh(nu, nv, wrap_u=True)
    write_obj(OUT_DIR / "coral_brain_ribbed.obj", verts, uvs, tris, "CoralBrainRibbed")


def gen_tube_sponges():
    """Clustered fluted hollow giant tube sponges with flared open osculum mouths."""
    rng = np.random.default_rng(108)
    parts = []
    specs = [
        (0.0, 0.0, 128.0, 17.0, 22.0, 0.0, 0.0),
        (26.0, 12.0, 102.0, 14.0, 18.0, 0.25, 0.12),
        (-24.0, 18.0, 94.0, 13.0, 17.0, -0.28, 0.18),
        (14.0, -25.0, 82.0, 12.0, 15.0, 0.16, -0.26),
        (-22.0, -18.0, 74.0, 11.0, 14.0, -0.24, -0.22),
        (38.0, -8.0, 62.0, 9.5, 12.0, 0.36, -0.06),
        (-34.0, -2.0, 56.0, 9.0, 11.5, -0.35, -0.02),
    ]
    for bx, by, h, r_base, r_top, lean_x, lean_y in specs:
        steps = 14
        pts = []
        rads = []
        for i in range(steps):
            t = i / (steps - 1)
            curve = math.sin(t * math.pi * 0.85)
            pts.append([
                bx + lean_x * h * (t ** 1.25) + math.sin(t * 4.0 + bx) * 3.5,
                by + lean_y * h * (t ** 1.25) + math.cos(t * 3.5 + by) * 3.5,
                t * h,
            ])
            # Organic bulbous middle + graceful flare near mouth rim
            bulge = 1.0 + 0.18 * math.sin(t * math.pi) + 0.14 * max(0.0, (t - 0.78) / 0.22)
            rads.append((r_base + (r_top - r_base) * t) * bulge)
        parts.append(make_tube(
            pts, rads, sides=18, cap_start=True, cap_end=False,
            rib_amp=0.13, rib_freq=9.0, ring_amp=0.06, ring_freq=10.0,
            hollow_end_depth=min(32.0, h * 0.34),
        ))
    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "coral_tube_cluster.obj", v, uv, t, "CoralTubeCluster")


def make_kelp_blade(root_pos, direction, up_vec, length, width, seed):
    """Creates a corrugated undulating ribbon kelp leaf blade."""
    nu, nv = 12, 5
    s = np.linspace(0.0, 1.0, nu)
    w = np.linspace(-1.0, 1.0, nv)
    ss, ww = np.meshgrid(s, w, indexing="ij")

    d = direction / max(np.linalg.norm(direction), 1e-8)
    side = np.cross(d, up_vec)
    if np.linalg.norm(side) < 1e-4:
        side = np.array([1.0, 0.0, 0.0])
    side /= np.linalg.norm(side)
    norm = np.cross(side, d)

    # Lanceolate leaf taper + ruffled wavy edge
    taper = np.sin(np.power(ss, 0.72) * np.pi)
    half_w = width * 0.5 * taper
    droop = -ss * ss * length * 0.22
    wave = np.sin(ss * 11.0 + seed) * 4.5 * ss + np.sin(ss * 20.0 + seed) * 1.8 * np.abs(ww)

    pts = (root_pos[None, None, :]
           + d[None, None, :] * (ss * length)[:, :, None]
           + side[None, None, :] * (ww * half_w)[:, :, None]
           + norm[None, None, :] * wave[:, :, None]
           + np.array([0.0, 0.0, 1.0])[None, None, :] * droop[:, :, None])
    verts = pts.reshape(-1, 3)
    uvs = np.stack([(ww + 1.0) * 0.5, ss], axis=-1).reshape(-1, 2)
    tris = grid_mesh(nu, nv, wrap_u=False)
    return verts, uvs, tris


def gen_kelp_stalk():
    """Billowing multi-stalk giant underwater kelp cluster with flowing undulating leaf blades."""
    rng = np.random.default_rng(77)
    parts = []
    for k in range(5):
        ang = k * (2.0 * np.pi / 5.0) + rng.uniform(-0.3, 0.3)
        ox, oy = math.cos(ang) * rng.uniform(5.0, 18.0), math.sin(ang) * rng.uniform(5.0, 18.0)
        height = rng.uniform(185.0, 265.0)
        steps = 16
        pts = []
        rads = []
        for i in range(steps):
            t = i / (steps - 1)
            pts.append([
                ox + math.sin(t * 4.2 + ang) * 14.0 * t,
                oy + math.cos(t * 3.6 + ang) * 14.0 * t,
                t * height,
            ])
            rads.append(3.6 * (1.0 - 0.55 * t))
        parts.append(make_tube(pts, rads, sides=7, cap_start=True, cap_end=True))

        # Attach lush spiraled fronds along each stipe
        for b in range(7):
            t_idx = int(3 + b * ((steps - 4) / 7.0))
            t_idx = min(steps - 2, t_idx)
            b_ang = ang + b * 2.15
            b_dir = np.array([math.cos(b_ang), math.sin(b_ang), rng.uniform(0.18, 0.55)])
            parts.append(make_kelp_blade(
                np.array(pts[t_idx]), b_dir, np.array([0.0, 0.0, 1.0]),
                length=rng.uniform(48.0, 76.0), width=rng.uniform(14.0, 22.0), seed=k * 5.0 + b
            ))

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "kelp_frond_stalk.obj", v, uv, t, "KelpFrondStalk")


def gen_seagrass_tuft():
    """Dense organic tropical seagrass meadow tuft with gracefully arched blades."""
    rng = np.random.default_rng(314)
    parts = []
    for i in range(26):
        ang = rng.uniform(0.0, 2.0 * np.pi)
        rad = rng.uniform(0.0, 42.0)
        root = np.array([math.cos(ang) * rad, math.sin(ang) * rad, 0.0])
        lean_ang = ang + rng.uniform(-0.8, 0.8)
        height = rng.uniform(44.0, 96.0)
        width = rng.uniform(4.2, 6.8)
        bend = rng.uniform(16.0, 38.0)

        nu, nv = 8, 3
        s = np.linspace(0.0, 1.0, nu)
        w = np.linspace(-1.0, 1.0, nv)
        ss, ww = np.meshgrid(s, w, indexing="ij")

        dir_xy = np.array([math.cos(lean_ang), math.sin(lean_ang), 0.0])
        side_xy = np.array([-math.sin(lean_ang), math.cos(lean_ang), 0.0])
        taper = (1.0 - ss ** 1.45) * width * 0.5
        arch_x = (ss ** 1.75) * bend
        arch_z = ss * height - (ss ** 2.6) * (bend * 0.35)

        pts = (root[None, None, :]
               + dir_xy[None, None, :] * arch_x[:, :, None]
               + side_xy[None, None, :] * (ww * taper)[:, :, None]
               + np.array([0.0, 0.0, 1.0])[None, None, :] * arch_z[:, :, None])
        uvs = np.stack([(ww + 1.0) * 0.5, ss], axis=-1).reshape(-1, 2)
        parts.append((pts.reshape(-1, 3), uvs, grid_mesh(nu, nv, wrap_u=False)))

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "seagrass_tuft.obj", v, uv, t, "SeagrassTuft")


def gen_pebble_cluster():
    """Natural scattered limestone cobbles & coral rubble to ground big rocks cleanly into sand."""
    rng = np.random.default_rng(512)
    parts = []
    for i in range(10):
        ang = i * (2.0 * np.pi / 10.0) + rng.uniform(-0.3, 0.3)
        dist = rng.uniform(18.0, 95.0) if i > 0 else 0.0
        cx, cy = math.cos(ang) * dist, math.sin(ang) * dist
        rx = rng.uniform(14.0, 34.0)
        ry = rng.uniform(11.0, 26.0)
        rz = rng.uniform(7.0, 18.0)
        rot = rng.uniform(0.0, 2.0 * np.pi)
        nu, nv = 16, 10
        u = np.linspace(0.0, 2.0 * np.pi, nu, endpoint=False)
        v = np.linspace(0.08, np.pi - 0.08, nv)
        uu, vv = np.meshgrid(u, v, indexing="ij")
        sx = np.sin(vv) * np.cos(uu)
        sy = np.sin(vv) * np.sin(uu)
        sz = np.cos(vv)
        crag = 0.85 + 0.32 * ridged3(sx * 2.2 + i, sy * 2.2 - i, sz * 2.2, 3)
        lx = sx * rx * crag
        ly = sy * ry * crag
        lz = sz * rz * crag
        wx = lx * math.cos(rot) - ly * math.sin(rot) + cx
        wy = lx * math.sin(rot) + ly * math.cos(rot) + cy
        wz = lz + rz * 0.45
        verts = np.stack([wx, wy, wz], axis=-1).reshape(-1, 3)
        uvs = np.stack([uu / (2.0 * np.pi), vv / np.pi], axis=-1).reshape(-1, 2)
        parts.append((verts, uvs, grid_mesh(nu, nv, wrap_u=True)))

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "pebble_cluster.obj", v, uv, t, "PebbleCluster")


def gen_plankton_cluster():
    """Delicate bioluminescent zooplankton swarm (20 tiny organic specks — replaces ugly giant marble!)."""
    rng = np.random.default_rng(909)
    parts = []
    # Build 20 tiny faceted organic crystal/copepod motes scattered in a soft 18cm cloud
    for i in range(20):
        pos = rng.normal(0.0, 8.5, size=3)
        pos[2] *= 0.72
        rad = rng.uniform(1.1, 2.4)
        stretch = rng.uniform(1.3, 2.1)
        rot = rng.uniform(0.0, 2.0 * np.pi)
        # Compact diamond/teardrop octahedron-like organic copepod mote (16 tris each)
        nu, nv = 6, 5
        u = np.linspace(0.0, 2.0 * np.pi, nu, endpoint=False)
        v = np.linspace(0.12, np.pi - 0.12, nv)
        uu, vv = np.meshgrid(u, v, indexing="ij")
        lx = np.sin(vv) * np.cos(uu) * rad
        ly = np.sin(vv) * np.sin(uu) * rad * stretch
        lz = np.cos(vv) * rad * 0.85
        wx = lx * math.cos(rot) - ly * math.sin(rot) + pos[0]
        wy = lx * math.sin(rot) + ly * math.cos(rot) + pos[1]
        wz = lz + pos[2]
        verts = np.stack([wx, wy, wz], axis=-1).reshape(-1, 3)
        uvs = np.stack([uu / (2.0 * np.pi), vv / np.pi], axis=-1).reshape(-1, 2)
        parts.append((verts, uvs, grid_mesh(nu, nv, wrap_u=True)))

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "plankton_cluster.obj", v, uv, t, "PlanktonCluster")


def gen_anemone_cluster():
    """Lush living Magnificent Sea Anemone (Heteractis magnifica) with bulbous oral base & 44 undulating tentacles."""
    rng = np.random.default_rng(2026)
    parts = []
    # Soft fluted fleshy pedal column & oral disk base
    base_pts = [[0.0, 0.0, 0.0], [0.0, 0.0, 12.0], [0.0, 0.0, 26.0], [0.0, 0.0, 34.0]]
    parts.append(make_tube(base_pts, [38.0, 44.0, 48.0, 32.0], sides=20,
                           cap_start=True, cap_end=True, rib_amp=0.08, rib_freq=10.0))

    # 3 concentric rings of 44 curving bulbous-tipped sea anemone tentacles (UV.y = 0 at base -> 1 at glowing tip!)
    ring_specs = [
        (10, 10.0, 18.0, 52.0, 68.0, 0.22, 0.48),
        (16, 20.0, 32.0, 48.0, 66.0, 0.45, 0.78),
        (18, 30.0, 44.0, 40.0, 58.0, 0.68, 1.05),
    ]
    for count, r_min, r_max, h_min, h_max, spread_min, spread_max in ring_specs:
        for i in range(count):
            ang = i * (2.0 * np.pi / count) + rng.uniform(-0.18, 0.18)
            rad = rng.uniform(r_min, r_max)
            length = rng.uniform(h_min, h_max)
            spread = rng.uniform(spread_min, spread_max)
            ox, oy = math.cos(ang) * rad, math.sin(ang) * rad
            steps = 9
            pts = []
            rads = []
            for s_idx in range(steps):
                t = s_idx / (steps - 1)
                arch = (t ** 1.35) * spread * length * 0.62
                curl = math.sin(t * math.pi * 1.3 + i * 0.9) * 5.5 * t
                pts.append([
                    ox + math.cos(ang) * arch - math.sin(ang) * curl,
                    oy + math.sin(ang) * arch + math.cos(ang) * curl,
                    24.0 + length * (t - 0.18 * t * t * spread),
                ])
                # Iconic bubble-tip anemone slight swell near the luminous tip!
                tip_bulb = 1.0 + 0.35 * math.exp(-((t - 0.88) / 0.12) ** 2)
                rads.append((4.2 * (1.0 - 0.42 * t)) * tip_bulb)
            v_t, uv_t, tr_t = make_tube(pts, rads, sides=8, cap_start=False, cap_end=True)
            # Normalize UV.y cleanly to 0..1 from root to luminous tip for WPO sway + bioluminescent tips!
            uv_t[:, 1] = np.clip(uv_t[:, 1] * 0.5, 0.0, 1.0)
            parts.append((v_t, uv_t, tr_t))

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "anemone_cluster.obj", v, uv, t, "AnemoneCluster")


def gen_sunbeam_shaft():
    """Tapered volumetric underwater god-ray sunbeam cone descending from Snell's window."""
    nu, nv = 24, 8
    u = np.linspace(0.0, 2.0 * np.pi, nu, endpoint=False)
    v = np.linspace(0.0, 1.0, nv)  # 0 = water surface, 1 = seabed fade
    uu, vv = np.meshgrid(u, v, indexing="ij")
    rad = 55.0 + 185.0 * vv
    x = np.cos(uu) * rad
    y = np.sin(uu) * rad
    z = -vv * 880.0
    verts = np.stack([x, y, z], axis=-1).reshape(-1, 3)
    uvs = np.stack([uu / (2.0 * np.pi), vv], axis=-1).reshape(-1, 2)
    tris = grid_mesh(nu, nv, wrap_u=True)
    write_obj(OUT_DIR / "sunbeam_shaft.obj", verts, uvs, tris, "SunbeamShaft")


def make_box_beam(p0, p1, half_w, half_h, up_hint=np.array([0.0, 0.0, 1.0])):
    """Builds a solid weathered timber/iron beam between p0 and p1 for sunken shipwreck architecture."""
    p0 = np.asarray(p0, dtype=np.float64)
    p1 = np.asarray(p1, dtype=np.float64)
    fwd = p1 - p0
    length = max(np.linalg.norm(fwd), 1e-4)
    fwd /= length
    ref = up_hint if abs(np.dot(fwd, up_hint)) < 0.92 else np.array([1.0, 0.0, 0.0])
    right = np.cross(fwd, ref)
    right /= max(np.linalg.norm(right), 1e-6)
    up = np.cross(right, fwd)

    corners = [(-half_w, -half_h), (half_w, -half_h), (half_w, half_h), (-half_w, half_h)]
    verts = []
    uvs = []
    for end_idx, base in enumerate((p0, p1)):
        v_coord = 0.0 if end_idx == 0 else length / 120.0
        for c_idx, (cw, ch) in enumerate(corners):
            verts.append(base + right * cw + up * ch)
            uvs.append([c_idx * 0.25, v_coord])
    verts = np.array(verts, dtype=np.float64)
    uvs = np.array(uvs, dtype=np.float64)
    tris = []
    # 4 longitudinal sides (outward winding)
    for j in range(4):
        jn = (j + 1) % 4
        a, b, c, d = j, jn, 4 + jn, 4 + j
        tris.append([a, c, b])
        tris.append([a, d, c])
    # End caps
    tris.extend([[0, 1, 2], [0, 2, 3], [4, 6, 5], [4, 7, 6]])
    return verts, uvs, np.array(tris, dtype=np.int32)


def gen_shipwreck_hull():
    """Sunken cargo vessel hull (#147) with open swim-through cavernous ribcage, broken stern deck, and fallen mast."""
    parts = []

    # 1. Heavy central keel timber running 1300cm long (X = -650 .. +650), seated solidly at Z = 0
    parts.append(make_box_beam([-640.0, 0.0, 18.0], [660.0, 0.0, 22.0], 34.0, 24.0))

    # 2. 11 curved hull ribs forming a dramatic 460cm-wide x 340cm-tall SWIM-THROUGH cavernous cargo hold!
    # Bow tapers gracefully forward (+X), stern widens and splits open (-X) so fish & sharks swim right inside!
    num_ribs = 11
    for i in range(num_ribs):
        t = i / (num_ribs - 1)  # 0 = stern (-600), 1 = bow (+600)
        x = -580.0 + t * 1160.0
        beam_half = 235.0 * (0.42 + 0.58 * math.sin(min(1.0, t * 0.92 + 0.08) * math.pi))
        height = 315.0 * (0.78 + 0.28 * math.sin(t * math.pi))
        # Leave large dramatic hull breaches on ribs 3, 4, 7 for wide side swim-through entrances!
        for side in (-1.0, 1.0):
            if (i in (3, 4) and side > 0) or (i == 7 and side < 0):
                top_frac = 0.42  # shattered stub rib -> wide side breach entrance!
            else:
                top_frac = 1.0
            steps = 9
            pts = []
            rads = []
            for s in range(steps):
                u = (s / (steps - 1)) * top_frac
                ang = u * math.pi * 0.72
                py = side * beam_half * math.sin(ang) * (1.0 - 0.14 * u * u)
                pz = 22.0 + height * (1.0 - math.cos(ang)) * 0.72 + (u ** 1.8) * 62.0
                pts.append([x, py, pz])
                rads.append(16.5 * (1.0 - 0.30 * u))
            parts.append(make_tube(pts, rads, sides=8, cap_start=True, cap_end=True, rib_amp=0.06, rib_freq=4.0))

    # 3. Longitudinal hull strakes (planks) along lower/mid port & starboard hulls, leaving dramatic open breaches!
    for side in (-1.0, 1.0):
        for band, z_frac, y_scale in ((0, 0.24, 0.72), (1, 0.50, 0.96), (2, 0.76, 0.98)):
            for seg in range(num_ribs - 1):
                # Open breach gaps so light shafts & players flow cleanly in/out of the wreck!
                if side > 0 and seg in (2, 3, 4) and band >= 1:
                    continue
                if side < 0 and seg in (6, 7) and band >= 1:
                    continue
                if band == 2 and seg in (1, 5, 8):
                    continue
                t0 = seg / (num_ribs - 1)
                t1 = (seg + 1) / (num_ribs - 1)
                x0, x1 = -580.0 + t0 * 1160.0, -580.0 + t1 * 1160.0
                w0 = 235.0 * (0.42 + 0.58 * math.sin(min(1.0, t0 * 0.92 + 0.08) * math.pi)) * y_scale
                w1 = 235.0 * (0.42 + 0.58 * math.sin(min(1.0, t1 * 0.92 + 0.08) * math.pi)) * y_scale
                z0 = 40.0 + z_frac * 275.0
                z1 = 40.0 + z_frac * 275.0
                parts.append(make_box_beam([x0, side * w0, z0], [x1, side * w1, z1], 11.0, 26.0))

    # 4. Partial collapsed upper deck beams (overhead cavern roof with gaps for eerie light rays!)
    for idx in (0, 1, 5, 6, 9):
        t = idx / (num_ribs - 1)
        x = -580.0 + t * 1160.0
        w = 210.0 * (0.42 + 0.58 * math.sin(min(1.0, t * 0.92 + 0.08) * math.pi))
        z_top = 310.0 + (22.0 if idx in (0, 1) else 0.0)
        parts.append(make_box_beam([x, -w, z_top], [x, w, z_top], 18.0, 14.0))

    # 5. Iconic tilted broken bowsprit + snapped mainmast & cross-yard leaning dramatically into the current!
    parts.append(make_tube([[580.0, 0.0, 180.0], [740.0, 14.0, 265.0], [890.0, 28.0, 340.0]], [20.0, 14.0, 8.0], sides=10))
    parts.append(make_tube([[60.0, 0.0, 28.0], [95.0, 32.0, 280.0], [148.0, 74.0, 560.0]], [24.0, 19.0, 11.0], sides=12))
    parts.append(make_tube([[115.0, -185.0, 415.0], [128.0, 55.0, 445.0], [142.0, 260.0, 468.0]], [10.0, 14.0, 9.0], sides=10))

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "shipwreck_hull.obj", v, uv, t, "ShipwreckHull")


def gen_shipwreck_ribs():
    """Scattered broken sunken ship ribcage & cargo timber frame for shipwreck graveyard outer zone (#147)."""
    parts = []
    parts.append(make_box_beam([-240.0, 0.0, 14.0], [240.0, 0.0, 16.0], 22.0, 16.0))
    for i in range(5):
        x = -200.0 + i * 100.0
        for side in (-1.0, 1.0):
            h = 190.0 if (i + (1 if side > 0 else 0)) % 2 == 0 else 135.0
            pts = [
                [x, side * 12.0, 18.0],
                [x, side * 95.0, 52.0],
                [x + side * 8.0, side * 145.0, h * 0.65],
                [x + side * 16.0, side * 130.0, h],
            ]
            parts.append(make_tube(pts, [13.0, 12.0, 10.5, 8.0], sides=8))
    # Broken cargo beams resting diagonally across the ribs
    parts.append(make_box_beam([-180.0, -110.0, 95.0], [170.0, -125.0, 115.0], 10.0, 18.0))
    parts.append(make_box_beam([-120.0, 125.0, 82.0], [190.0, 108.0, 130.0], 10.0, 18.0))

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "shipwreck_ribs.obj", v, uv, t, "ShipwreckRibs")


def gen_mangrove_root_cluster():
    """Overarching tropical Rhizophora mangrove prop-root cathedral (#147) with wide swim-through root arches."""
    rng = np.random.default_rng(147)
    parts = []

    # Central elevated mangrove trunk emerging near the sunlit surface (Z = 340..620)
    trunk_pts = [[0.0, 0.0, 320.0], [8.0, -6.0, 420.0], [-10.0, 12.0, 540.0], [14.0, -8.0, 660.0]]
    parts.append(make_tube(trunk_pts, [48.0, 42.0, 36.0, 32.0], sides=14, rib_amp=0.10, rib_freq=6.0))

    # 10 sweeping primary prop-roots arching wide outward and plunging into the sandy nursery floor (Z = -20)
    # Creates wide ~140-220cm open arches underneath so juvenile fish & players dart gracefully through!
    num_roots = 10
    for i in range(num_roots):
        ang = i * (2.0 * np.pi / num_roots) + rng.uniform(-0.18, 0.18)
        start_z = rng.uniform(310.0, 430.0)
        reach = rng.uniform(210.0, 330.0)
        mid_bulge = rng.uniform(0.55, 0.78)
        steps = 12
        pts = []
        rads = []
        for s in range(steps):
            t = s / (steps - 1)
            r = reach * (t ** 0.78)
            swirl = math.sin(t * math.pi * 1.4 + i) * 24.0 * math.sin(t * math.pi)
            px = math.cos(ang) * r - math.sin(ang) * swirl
            py = math.sin(ang) * r + math.cos(ang) * swirl
            # High sweeping arch above seabed -> plunges cleanly vertically into sand!
            pz = start_z * (1.0 - (t ** 1.45)) + math.sin(t * math.pi) * 65.0 * mid_bulge - 24.0 * t
            pts.append([px, py, pz])
            rads.append(16.5 * (1.0 - 0.42 * t))
        parts.append(make_tube(pts, rads, sides=9, cap_start=True, cap_end=True, rib_amp=0.08, rib_freq=5.0))

        # Secondary branching stilt-root splitting halfway down each main prop-root
        branch_idx = 5
        b_start = np.array(pts[branch_idx])
        b_ang = ang + rng.choice([-1.0, 1.0]) * rng.uniform(0.32, 0.62)
        b_reach = rng.uniform(95.0, 165.0)
        b_pts = []
        b_rads = []
        for s in range(8):
            t = s / 7.0
            br = b_reach * t
            b_pts.append([
                b_start[0] + math.cos(b_ang) * br,
                b_start[1] + math.sin(b_ang) * br,
                b_start[2] * (1.0 - t ** 1.25) - 22.0 * t,
            ])
            b_rads.append(10.5 * (1.0 - 0.45 * t))
        parts.append(make_tube(b_pts, b_rads, sides=7, cap_start=True, cap_end=True))

    v, uv, t = combine_parts(parts)
    write_obj(OUT_DIR / "mangrove_root_cluster.obj", v, uv, t, "MangroveRootCluster")


def gen_ocean_surface_grid():
    """Phase 3 (#165): Concentric Radial Ocean Surface Grid (~24k tris, dense 0-55m Gerstner core -> 550m seamless horizon)."""
    n_ang = 128
    # Monotonic concentric rings (cm):
    # - 0..5,500 cm (55m): 44 dense rings (~1.25m step) for crisp 3D Gerstner waves near player/breaches
    # - 5,500..15,000 cm (55..150m): 30 medium rings covering the entire 260m Andaman Bay smoothly
    # - 15,000..55,000 cm (150..550m): 20 geometric horizon rings eliminating any visible ocean edge!
    r_inner = np.linspace(125.0, 5500.0, 44)
    r_mid = np.linspace(5500.0, 15000.0, 31)[1:]
    r_outer = np.geomspace(15000.0, 55000.0, 21)[1:]
    radii = np.concatenate([r_inner, r_mid, r_outer])
    n_rad = len(radii)

    angles = np.linspace(0.0, 2.0 * np.pi, n_ang, endpoint=False)
    cos_a = np.cos(angles)
    sin_a = np.sin(angles)

    # Vertex 0 is exact center (0, 0, 0)
    verts = [[0.0, 0.0, 0.0]]
    uvs = [[0.5, 0.5]]
    for r in radii:
        for a_idx in range(n_ang):
            x = r * cos_a[a_idx]
            y = r * sin_a[a_idx]
            verts.append([x, y, 0.0])
            uvs.append([0.5 + x / 110000.0, 0.5 + y / 110000.0])

    tris = []
    # Center fan -> ring 0 (CCW from +Z -> normal points +Z UP)
    for a_idx in range(n_ang):
        a_next = (a_idx + 1) % n_ang
        tris.append([0, 1 + a_idx, 1 + a_next])

    # Concentric quads between ring ri and ring ri+1
    for ri in range(n_rad - 1):
        base0 = 1 + ri * n_ang
        base1 = 1 + (ri + 1) * n_ang
        for a_idx in range(n_ang):
            a_next = (a_idx + 1) % n_ang
            i00 = base0 + a_idx
            i01 = base0 + a_next
            i10 = base1 + a_idx
            i11 = base1 + a_next
            tris.append([i00, i10, i11])
            tris.append([i00, i11, i01])

    write_obj(OUT_DIR / "SM_OceanSurfaceGrid.obj", verts, uvs, tris, "OceanSurfaceGrid")


# ============================================================================
# Phase 4 (#170): 9 Above-Water Andaman Archipelago & 4-Biome Skyline Meshes
# ============================================================================

def _karst_stack_mesh(filename, group_name, seed, radius_x, radius_y, height_above, depth_below,
                      notch_pinch=0.82, lean_x=0.0, lean_y=0.0, twin_peak=False):
    """Generates authentic Koh Phi Phi vertical craggy limestone karst sea-stack (Z=0 = waterline, smooth craggy spires, zero sawtooth!)."""
    rng = np.random.default_rng(seed)
    nu, nv = 60, 52
    u = np.linspace(0.0, 2.0 * np.pi, nu, endpoint=False)
    v = np.linspace(0.0, 1.0, nv)
    uu, vv = np.meshgrid(u, v, indexing="ij")

    # Smooth elevation from deep seabed (-depth_below) through waterline (0) to craggy asymmetric peak (+height_above)
    z_lin = -depth_below + (depth_below + height_above) * vv
    above_t = np.clip(z_lin / max(height_above, 1.0), 0.0, 1.0)

    # Subtle authentic Andaman tidal undercut notch at waterline (gentle concave groove, NOT mushroom stem!)
    notch = 1.0 - (1.0 - notch_pinch) * np.exp(-((z_lin - 75.0) / 165.0) ** 2)
    # Natural wide submerged reef skirt below Z = -120cm
    apron = 1.0 + 0.42 * np.clip((-z_lin - 100.0) / max(depth_below, 1.0), 0.0, 1.0) ** 0.9
    # Iconic Koh Phi Phi profile: steep dramatic limestone cliff walls tapering gracefully to asymmetric craggy peaks!
    spire_taper = (1.0 - 0.36 * (above_t ** 1.35)) * np.where(above_t > 0.72,
        np.cos(((above_t - 0.72) / 0.28) * (np.pi * 0.49)), 1.0)
    spire_taper = np.clip(spire_taper, 0.04, 1.15)

    # Smooth angular karst buttresses & vertical cliff facets (zero jagged horizontal sawtooth rings!)
    p1 = rng.uniform(0, 6.28)
    p2 = rng.uniform(0, 6.28)
    buttress = 1.0 + 0.19 * np.cos(uu * 3.0 + p1) + 0.11 * np.sin(uu * 5.0 + p2) + 0.06 * np.cos(uu * 7.0 - above_t * 1.4)
    crag = fbm3(np.cos(uu) * 1.4 + seed * 0.31, np.sin(uu) * 1.4, vv * 2.2, octaves=3)
    disp = buttress * (0.94 + 0.16 * crag)

    rad_profile = notch * apron * spire_taper * disp
    lean_t = above_t ** 1.45
    x = np.cos(uu) * radius_x * rad_profile + lean_x * lean_t
    y = np.sin(uu) * radius_y * rad_profile + lean_y * lean_t

    # Asymmetric craggy ridge skyline across summit (authentic Koh Phi Phi twin/triple-shoulder crest!)
    crest_shape = 0.18 * np.cos(uu * 2.0 + p1) + 0.10 * np.sin(uu * 3.0 + p2)
    if twin_peak:
        crest_shape -= 0.24 * np.exp(-((np.sin(uu + 0.35) * 1.8) ** 2))
    z = z_lin + height_above * crest_shape * (above_t ** 1.6)

    verts = np.stack([x.ravel(), y.ravel(), z.ravel()], axis=1)
    uvs = np.stack([(uu / (2.0 * np.pi)).ravel() * 4.0, vv.ravel() * 4.0], axis=1)
    tris = grid_mesh(nu, nv, wrap_u=True)
    # Clean summit cap
    top_ring_z = z[:, nv - 1]
    top_center = np.array([[lean_x, lean_y, float(np.mean(top_ring_z)) + 45.0]])
    top_idx = len(verts)
    verts = np.concatenate([verts, top_center], axis=0)
    uvs = np.concatenate([uvs, [[0.5, 1.0]]], axis=0)
    cap_tris = [[iu * nv + (nv - 1), top_idx, ((iu + 1) % nu) * nv + (nv - 1)] for iu in range(nu)]
    tris = np.concatenate([tris, np.asarray(cap_tris, dtype=np.int32)], axis=0)
    write_obj(OUT_DIR / filename, verts, uvs, tris, group_name)


def gen_karst_island_stacks():
    # A: Towering iconic Koh Phi Phi limestone spire (31m tall, tapered craggy vertical faces!)
    _karst_stack_mesh("SM_KarstIslandStack_A.obj", "KarstIslandStackA", seed=401,
                      radius_x=1180.0, radius_y=860.0, height_above=3150.0, depth_below=1650.0,
                      notch_pinch=0.80, lean_x=190.0, lean_y=-95.0, twin_peak=False)
    # B: Iconic Koh Phi Phi Twin-Peak Cathedral Sea-Stack (26m tall)
    _karst_stack_mesh("SM_KarstIslandStack_B.obj", "KarstIslandStackB", seed=402,
                      radius_x=960.0, radius_y=1380.0, height_above=2650.0, depth_below=1600.0,
                      notch_pinch=0.78, lean_x=-140.0, lean_y=130.0, twin_peak=True)
    # C: Broad sweeping Andaman headland cliff island (22m tall, 39m wide!)
    _karst_stack_mesh("SM_KarstIslandStack_C.obj", "KarstIslandStackC", seed=403,
                      radius_x=1950.0, radius_y=1180.0, height_above=2250.0, depth_below=1550.0,
                      notch_pinch=0.84, lean_x=110.0, lean_y=80.0, twin_peak=True)


def gen_tidal_sandbar():
    """Crescent golden-white tropical Andaman sandbar + half-buried beach boulders (Z=0 = waterline!)."""
    parts = []
    nu, nv = 48, 24
    u = np.linspace(0.0, 2.0 * np.pi, nu, endpoint=False)
    v = np.linspace(0.06, 1.0, nv)
    uu, vv = np.meshgrid(u, v, indexing="ij")

    # Organic crescent-shaped shoal dome rising smoothly from Z=-650cm up to +168cm dry beach crest
    r_x = 1750.0 * vv
    r_y = 920.0 * vv
    x = np.cos(uu) * r_x
    y = np.sin(uu) * r_y + 260.0 * (np.cos(uu) ** 2 - 0.5) * vv
    dome = np.cos(vv * np.pi * 0.5) ** 1.45
    ripple = fbm3(x * 0.0012, y * 0.0012, np.zeros_like(x), octaves=3) * 38.0 * (1.0 - vv * 0.5)
    z = -620.0 * (vv ** 1.8) + 175.0 * dome + ripple

    verts = np.stack([x.ravel(), y.ravel(), z.ravel()], axis=1)
    uvs = np.stack([(x / 3600.0 + 0.5).ravel(), (y / 2400.0 + 0.5).ravel()], axis=1)
    # Winding: outward normal +Z
    tris_raw = grid_mesh(nu, nv, wrap_u=True)
    tris = tris_raw[:, [0, 2, 1]]
    center_v = np.array([[0.0, -110.0, 178.0]])
    c_idx = len(verts)
    verts = np.concatenate([verts, center_v], axis=0)
    uvs = np.concatenate([uvs, [[0.5, 0.5]]], axis=0)
    cap = [[c_idx, iu * nv, ((iu + 1) % nu) * nv] for iu in range(nu)]
    tris = np.concatenate([tris, np.asarray(cap, dtype=np.int32)], axis=0)
    parts.append((verts, uvs, tris))

    # Add 3 weathered shore limestone boulders seated along one edge of the sandbar
    rng = np.random.default_rng(404)
    for bx, by, bz, br in [(-580.0, 140.0, 45.0, 155.0), (-410.0, 220.0, 30.0, 110.0), (620.0, -90.0, 25.0, 130.0)]:
        su, sv = 18, 12
        su_g, sv_g = np.meshgrid(np.linspace(0, 2 * np.pi, su, endpoint=False), np.linspace(0.08, np.pi - 0.08, sv), indexing="ij")
        n = 0.78 + 0.34 * ridged3(np.cos(su_g) * 2.0 + bx * 0.01, np.sin(su_g) * 2.0, np.cos(sv_g) * 2.0, octaves=3)
        rx = bx + np.sin(sv_g) * np.cos(su_g) * br * 1.2 * n
        ry = by + np.sin(sv_g) * np.sin(su_g) * br * 0.95 * n
        rz = bz + np.cos(sv_g) * br * 0.68 * n
        bv = np.stack([rx.ravel(), ry.ravel(), rz.ravel()], axis=1)
        buv = np.stack([(su_g / (2 * np.pi)).ravel(), (sv_g / np.pi).ravel()], axis=1)
        parts.append((bv, buv, grid_mesh(su, sv, wrap_u=True)))

    v_all, uv_all, t_all = combine_parts(parts)
    write_obj(OUT_DIR / "SM_TidalSandbar.obj", v_all, uv_all, t_all, "TidalSandbar")


def _build_palm_frond(origin, yaw, pitch, length, width, droop, seed_idx):
    """Builds a sculpted curved tropical palm frond blade (UV.x in 0.55..0.98 = frond mask, UV.y = 0..1 base->tip)."""
    n_len, n_lat = 10, 5
    verts, uvs = [], []
    cy, sy = math.cos(yaw), math.sin(yaw)
    for i in range(n_len):
        t = i / (n_len - 1)
        # Graceful parabolic arch rising from crown then drooping toward sunlit tip
        along = length * t
        arch_z = math.sin(t * math.pi * 0.78) * (length * 0.24) - droop * (t ** 2.1)
        half_w = width * math.sin(max(0.05, t) ** 0.72 * math.pi) * (1.0 - 0.12 * t)
        for j in range(n_lat):
            s = (j / (n_lat - 1)) * 2.0 - 1.0  # -1..+1 across leaflets
            # V-shaped central spine fold + jagged serrated leaflet notch
            serr = 1.0 - 0.22 * (i % 2) * abs(s)
            lat = s * half_w * serr
            v_fold = -abs(s) * (half_w * 0.28)
            lx = along * math.cos(pitch)
            lz = arch_z + along * math.sin(pitch) + v_fold
            wx = origin[0] + lx * cy - lat * sy
            wy = origin[1] + lx * sy + lat * cy
            wz = origin[2] + lz
            verts.append([wx, wy, wz])
            uvs.append([0.58 + 0.38 * (j / (n_lat - 1)), t])
    tris = []
    for i in range(n_len - 1):
        for j in range(n_lat - 1):
            i00 = i * n_lat + j
            i10 = (i + 1) * n_lat + j
            i01 = i * n_lat + (j + 1)
            i11 = (i + 1) * n_lat + (j + 1)
            tris.append([i00, i10, i11])
            tris.append([i00, i11, i01])
    return np.asarray(verts, dtype=np.float64), np.asarray(uvs, dtype=np.float64), np.asarray(tris, dtype=np.int32)


def _gen_tropical_palm(filename, group_name, seed, height, lean_dist, n_fronds):
    """Curved ringed coconut palm trunk (UV.x < 0.42) + lush arching palm frond crown (UV.x > 0.55) for Wind WPO!"""
    rng = np.random.default_rng(seed)
    parts = []
    steps = 16
    pts, rads = [], []
    for s in range(steps):
        t = s / (steps - 1)
        curve = lean_dist * (t ** 1.45) + math.sin(t * math.pi) * 65.0
        pts.append([curve, math.sin(t * math.pi * 1.1) * 35.0, height * t])
        rads.append(28.0 * (1.0 - 0.58 * t) + (10.0 if s == 0 else 0.0))
    tv, tuv, tt = make_tube(pts, rads, sides=11, cap_start=True, cap_end=True, rib_amp=0.06, rib_freq=22.0)
    # Remap trunk UV.x strictly into [0.02, 0.38] so M_SurfaceTropicalPalm cleanly separates bark vs fronds!
    tuv[:, 0] = 0.02 + (tuv[:, 0] % 1.0) * 0.36
    parts.append((tv, tuv, tt))

    crown = pts[-1]
    for f in range(n_fronds):
        layer = f % 2
        yaw = f * (2.0 * math.pi / n_fronds) + rng.uniform(-0.16, 0.16)
        pitch = 0.48 if layer == 0 else 0.14
        length = rng.uniform(280.0, 380.0) * (0.92 if layer == 0 else 1.08)
        width = rng.uniform(52.0, 74.0)
        droop = rng.uniform(115.0, 175.0)
        parts.append(_build_palm_frond(crown, yaw, pitch, length, width, droop, f))

    v_all, uv_all, t_all = combine_parts(parts)
    write_obj(OUT_DIR / filename, v_all, uv_all, t_all, group_name)


def gen_tropical_palms():
    _gen_tropical_palm("SM_TropicalPalm_A.obj", "TropicalPalmA", seed=410, height=960.0, lean_dist=360.0, n_fronds=12)
    _gen_tropical_palm("SM_TropicalPalm_B.obj", "TropicalPalmB", seed=411, height=1180.0, lean_dist=185.0, n_fronds=14)


def gen_cliff_foliage():
    """Lush tropical cliff-cap ferns, pandanus shrubs & hanging karst jungle foliage cluster."""
    rng = np.random.default_rng(420)
    parts = []
    # Layered billowing jungle foliage bush domes + radiating tropical fern fronds!
    for i in range(9):
        ang = i * (2.0 * math.pi / 9.0) + rng.uniform(-0.2, 0.2)
        dist = 0.0 if i == 0 else rng.uniform(120.0, 310.0)
        cx, cy = math.cos(ang) * dist, math.sin(ang) * dist
        cz = rng.uniform(40.0, 145.0) if i > 0 else 165.0
        rad = rng.uniform(150.0, 245.0)
        su, sv = 18, 12
        su_g, sv_g = np.meshgrid(np.linspace(0, 2 * np.pi, su, endpoint=False), np.linspace(0.08, np.pi * 0.88, sv), indexing="ij")
        puff = 0.72 + 0.36 * fbm3(np.cos(su_g) * 2.5 + i, np.sin(su_g) * 2.5, np.cos(sv_g) * 2.5, octaves=3)
        x = cx + np.sin(sv_g) * np.cos(su_g) * rad * 1.25 * puff
        y = cy + np.sin(sv_g) * np.sin(su_g) * rad * 1.15 * puff
        z = cz + np.cos(sv_g) * rad * 0.72 * puff
        bv = np.stack([x.ravel(), y.ravel(), z.ravel()], axis=1)
        buv = np.stack([(su_g / (2 * np.pi)).ravel(), np.clip(1.0 - sv_g / np.pi, 0.0, 1.0).ravel()], axis=1)
        parts.append((bv, buv, grid_mesh(su, sv, wrap_u=True)))

    # Radiating large tropical fern/pandanus blades draping outward!
    for f in range(14):
        yaw = f * (2.0 * math.pi / 14.0) + rng.uniform(-0.12, 0.12)
        orig = [math.cos(yaw) * 180.0, math.sin(yaw) * 180.0, rng.uniform(50.0, 120.0)]
        parts.append(_build_palm_frond(orig, yaw, rng.uniform(-0.15, 0.28),
                                       rng.uniform(210.0, 310.0), rng.uniform(44.0, 66.0), rng.uniform(120.0, 210.0), f))

    v_all, uv_all, t_all = combine_parts(parts)
    write_obj(OUT_DIR / "SM_CliffFoliage.obj", v_all, uv_all, t_all, "CliffFoliage")


def gen_shipwreck_broken_mast():
    """Weathered tilted shipwreck mast emerging above waves (Z=-900..+1450cm) + cross-yardarm + tattered billowing sail (UV.x > 0.52)!"""
    parts = []
    # Main splintered wooden mast tilted dramatically 14 degrees
    mast_pts = [[-160.0, -40.0, -900.0], [-40.0, -10.0, 0.0], [110.0, 25.0, 720.0], [235.0, 52.0, 1420.0]]
    mv, muv, mt = make_tube(mast_pts, [48.0, 42.0, 34.0, 18.0], sides=12, cap_start=True, cap_end=True, rib_amp=0.06, rib_freq=9.0)
    muv[:, 0] = 0.04 + (muv[:, 0] % 1.0) * 0.36
    parts.append((mv, muv, mt))

    # Crooked broken cross-yardarm spar at Z ~ 920cm
    yard_pts = [[95.0, -460.0, 810.0], [135.0, 25.0, 930.0], [175.0, 440.0, 1020.0]]
    yv, yuv, yt = make_tube(yard_pts, [16.0, 26.0, 12.0], sides=10, cap_start=True, cap_end=True, rib_amp=0.05, rib_freq=8.0)
    yuv[:, 0] = 0.04 + (yuv[:, 0] % 1.0) * 0.36
    parts.append((yv, yuv, yt))

    # Crow's nest ring platform at Z ~ 1120cm
    nest_pts = [[185.0 + math.cos(a) * 85.0, 40.0 + math.sin(a) * 85.0, 1120.0] for a in np.linspace(0, 2 * math.pi, 13)]
    nv_m, nuv_m, nt_m = make_tube(nest_pts, [14.0] * len(nest_pts), sides=8, cap_start=False, cap_end=False)
    nuv_m[:, 0] = 0.04 + (nuv_m[:, 0] % 1.0) * 0.36
    parts.append((nv_m, nuv_m, nt_m))

    # Tattered billowing canvas sailcloth draped down from yardarm (UV.x in [0.56, 0.96] -> cloth shader + wind WPO!)
    nx, nz = 18, 14
    s_verts, s_uvs = [], []
    for iz in range(nz):
        tz = iz / (nz - 1)  # 0 at yardarm top -> 1 at ragged torn lower edge
        for ix in range(nx):
            tx = ix / (nx - 1)  # 0..1 across yardarm
            tear = 0.76 + 0.24 * math.sin(tx * 15.0 + 0.7) * math.cos(tx * 9.0)
            drop = 520.0 * tz * tear
            sy = -390.0 + 780.0 * tx
            sz = (830.0 + 170.0 * tx) - drop
            billow = math.sin(tz * math.pi) * 145.0 * (0.65 + 0.35 * math.sin(tx * math.pi)) + math.sin(tx * 8.0 + tz * 5.0) * 22.0
            sx = (100.0 + 70.0 * tx) + billow
            s_verts.append([sx, sy, sz])
            s_uvs.append([0.56 + 0.40 * tx, tz])
    s_tris = []
    for iz in range(nz - 1):
        for ix in range(nx - 1):
            i00 = iz * nx + ix
            i10 = i00 + 1
            i01 = i00 + nx
            i11 = i01 + 1
            s_tris.append([i00, i10, i11])
            s_tris.append([i00, i11, i01])
    parts.append((np.asarray(s_verts, dtype=np.float64), np.asarray(s_uvs, dtype=np.float64), np.asarray(s_tris, dtype=np.int32)))

    v_all, uv_all, t_all = combine_parts(parts)
    write_obj(OUT_DIR / "SM_ShipwreckBrokenMast.obj", v_all, uv_all, t_all, "ShipwreckBrokenMast")


def gen_mangrove_canopy():
    """Airy dappled tropical Rhizophora mangrove crown (gnarled rising limbs UV.x < 0.40 + spaced emerald leaf clusters UV.x > 0.56)."""
    rng = np.random.default_rng(430)
    parts = []
    # 5 graceful spreading upper woody mangrove branches rising airy above the waterline (Z=-90..+260cm)
    for b in range(5):
        ang = b * (2.0 * math.pi / 5.0) + rng.uniform(-0.22, 0.22)
        reach = rng.uniform(220.0, 340.0)
        pts = [[0.0, 0.0, -90.0],
               [math.cos(ang) * reach * 0.45, math.sin(ang) * reach * 0.45, rng.uniform(95.0, 165.0)],
               [math.cos(ang) * reach, math.sin(ang) * reach, rng.uniform(190.0, 275.0)]]
        bv, buv, bt = make_tube(pts, [22.0, 14.0, 8.0], sides=8, cap_start=True, cap_end=True)
        buv[:, 0] = 0.04 + (buv[:, 0] % 1.0) * 0.34
        parts.append((bv, buv, bt))

        # Airier sunlit emerald mangrove leaf boughs with dappled sky gaps between branches!
        tip = pts[-1]
        for sub in range(2):
            ox = tip[0] + rng.uniform(-65.0, 65.0)
            oy = tip[1] + rng.uniform(-65.0, 65.0)
            oz = tip[2] + rng.uniform(35.0, 95.0)
            rad = rng.uniform(118.0, 168.0)
            su, sv = 14, 10
            su_g, sv_g = np.meshgrid(np.linspace(0, 2 * np.pi, su, endpoint=False), np.linspace(0.08, np.pi - 0.08, sv), indexing="ij")
            puff = 0.72 + 0.36 * fbm3(np.cos(su_g) * 2.8 + b, np.sin(su_g) * 2.8 + sub, np.cos(sv_g) * 2.8, octaves=3)
            x = ox + np.sin(sv_g) * np.cos(su_g) * rad * 1.18 * puff
            y = oy + np.sin(sv_g) * np.sin(su_g) * rad * 1.12 * puff
            z = oz + np.cos(sv_g) * rad * 0.56 * puff
            lv = np.stack([x.ravel(), y.ravel(), z.ravel()], axis=1)
            luv = np.stack([0.56 + 0.40 * (su_g / (2 * np.pi)).ravel(), np.clip(1.0 - sv_g / np.pi, 0.0, 1.0).ravel()], axis=1)
            parts.append((lv, luv, grid_mesh(su, sv, wrap_u=True)))

    v_all, uv_all, t_all = combine_parts(parts)
    write_obj(OUT_DIR / "SM_MangroveCanopy.obj", v_all, uv_all, t_all, "MangroveCanopy")


def gen_basalt_sea_pillar():
    """Towering volcanic hexagonal columnar Basalt Sea-Stack for Abyssal Drop-Off (Z=-2200..+2650cm)."""
    rng = np.random.default_rng(440)
    parts = []
    # Cluster of 9 stepped jagged hexagonal volcanic columns!
    specs = [
        (0.0, 0.0, 420.0, 2650.0, 0.0),
        (360.0, 190.0, 310.0, 1950.0, 0.35),
        (-340.0, 240.0, 330.0, 2180.0, 0.70),
        (290.0, -340.0, 285.0, 1620.0, 1.15),
        (-380.0, -290.0, 305.0, 1840.0, 1.55),
        (610.0, -80.0, 240.0, 1180.0, 2.05),
        (-590.0, 40.0, 255.0, 1320.0, 2.40),
        (70.0, 560.0, 260.0, 1450.0, 2.85),
        (-95.0, -580.0, 235.0, 1040.0, 3.20),
    ]
    for cx, cy, rad, h_top, rot in specs:
        sides = 6
        nv = 10
        angs = np.linspace(0.0, 2.0 * np.pi, sides, endpoint=False) + rot
        v_t = np.linspace(0.0, 1.0, nv)
        uu, vv = np.meshgrid(angs, v_t, indexing="ij")
        z = -2200.0 + (2200.0 + h_top) * vv
        # Crisp hexagonal columns with subtle volcanic joint cracks & flared abyssal base
        taper = 1.0 + 0.25 * (1.0 - vv) ** 2.2 - 0.12 * (vv ** 2)
        crack = 1.0 + 0.06 * np.sin(vv * 22.0 + rot * 3.0)
        x = cx + np.cos(uu) * rad * taper * crack
        y = cy + np.sin(uu) * rad * taper * crack
        # Slightly sloped sheared basalt fracture cap
        z = z + np.cos(uu - rot) * (rad * 0.28) * (vv ** 3)
        cv = np.stack([x.ravel(), y.ravel(), z.ravel()], axis=1)
        cuv = np.stack([(uu / (2 * np.pi)).ravel() * 2.0, vv.ravel() * 5.0], axis=1)
        ct = grid_mesh(sides, nv, wrap_u=True)
        # Flat sheared hexagonal top cap
        top_c = np.array([[cx, cy, h_top + 10.0]])
        tidx = len(cv)
        cv = np.concatenate([cv, top_c], axis=0)
        cuv = np.concatenate([cuv, [[0.5, 1.0]]], axis=0)
        cap = [[iu * nv + (nv - 1), tidx, ((iu + 1) % sides) * nv + (nv - 1)] for iu in range(sides)]
        ct = np.concatenate([ct, np.asarray(cap, dtype=np.int32)], axis=0)
        parts.append((cv, cuv, ct))

    v_all, uv_all, t_all = combine_parts(parts)
    write_obj(OUT_DIR / "SM_BasaltSeaPillar.obj", v_all, uv_all, t_all, "BasaltSeaPillar")


def gen_seabird():
    """Graceful tropical Andaman Sea Eagle / Tern (facing +X, wingspan along +-Y) ready for GPU ISM Wing-Flap WPO!"""
    parts = []
    # Sleek aerodynamic fuselage body along X (-48..+52 cm)
    body_pts = [[-48.0, 0.0, 2.0], [-20.0, 0.0, 0.0], [10.0, 0.0, -1.0], [34.0, 0.0, 4.0], [52.0, 0.0, 3.0]]
    bv, buv, bt = make_tube(body_pts, [2.5, 9.5, 11.5, 6.5, 1.2], sides=10, cap_start=True, cap_end=True)
    buv[:, 0] = 0.15
    parts.append((bv, buv, bt))

    # Swept-back dihedral gull wings along +Y and -Y (wingspan = 210 cm!)
    for side in (-1.0, 1.0):
        n_span, n_chord = 9, 4
        wv, wuv, wt = [], [], []
        for i in range(n_span):
            t = i / (n_span - 1)  # 0 at shoulder -> 1 at wingtip
            y = side * (8.0 + 98.0 * t)
            sweep_x = 12.0 - 24.0 * (t ** 1.35) + 12.0 * math.sin(t * math.pi)
            chord = 26.0 * (1.0 - 0.68 * (t ** 1.25))
            dihedral_z = 11.0 * math.sin(t * math.pi * 0.85) - 6.0 * (t ** 2)
            for j in range(n_chord):
                s = j / (n_chord - 1)  # 0 leading edge -> 1 trailing edge
                x = sweep_x - chord * s
                z = dihedral_z + 2.8 * math.sin(s * math.pi) * (1.0 - 0.5 * t)
                wv.append([x, y, z])
                wuv.append([0.5 + 0.48 * t, s])
        for i in range(n_span - 1):
            for j in range(n_chord - 1):
                i00 = i * n_chord + j
                i10 = (i + 1) * n_chord + j
                i01 = i * n_chord + (j + 1)
                i11 = (i + 1) * n_chord + (j + 1)
                if side > 0:
                    wt.append([i00, i10, i11])
                    wt.append([i00, i11, i01])
                else:
                    wt.append([i00, i11, i10])
                    wt.append([i00, i01, i11])
        parts.append((np.asarray(wv, dtype=np.float64), np.asarray(wuv, dtype=np.float64), np.asarray(wt, dtype=np.int32)))

    # Forked tail fan at rear (-42..-72 cm)
    tv = np.array([
        [-40.0, 0.0, 1.5], [-74.0, -24.0, 3.0], [-58.0, 0.0, 2.0], [-74.0, 24.0, 3.0]
    ], dtype=np.float64)
    tuv = np.array([[0.3, 0.0], [0.85, 1.0], [0.5, 0.6], [0.85, 1.0]], dtype=np.float64)
    tt = np.array([[0, 1, 2], [0, 2, 3]], dtype=np.int32)
    parts.append((tv, tuv, tt))

    v_all, uv_all, t_all = combine_parts(parts)
    write_obj(OUT_DIR / "SM_Seabird.obj", v_all, uv_all, t_all, "Seabird")


def gen_plankton_card():
    """Minimal 2-triangle 1x1 cm unit sprite card (UV 0..1, centered at origin) for 2,048+ GPU camera-facing plankton & marine snow."""
    v = np.array([
        [-0.5, -0.5, 0.0],
        [ 0.5, -0.5, 0.0],
        [ 0.5,  0.5, 0.0],
        [-0.5,  0.5, 0.0],
    ], dtype=np.float64)
    uv = np.array([
        [0.0, 0.0],
        [1.0, 0.0],
        [1.0, 1.0],
        [0.0, 1.0],
    ], dtype=np.float64)
    t = np.array([[0, 1, 2], [0, 2, 3]], dtype=np.int32)
    write_obj(OUT_DIR / "SM_PlanktonCard.obj", v, uv, t, "PlanktonCard")


def main():
    gen_craggy_boulder()
    gen_limestone_shelf()
    gen_karst_arch()
    gen_table_coral()
    gen_staghorn_coral()
    gen_brain_coral()
    gen_tube_sponges()
    gen_kelp_stalk()
    gen_seagrass_tuft()
    gen_pebble_cluster()
    gen_anemone_cluster()
    gen_plankton_cluster()
    gen_sunbeam_shaft()
    gen_shipwreck_hull()
    gen_shipwreck_ribs()
    gen_mangrove_root_cluster()
    gen_ocean_surface_grid()
    gen_karst_island_stacks()
    gen_tidal_sandbar()
    gen_tropical_palms()
    gen_cliff_foliage()
    gen_shipwreck_broken_mast()
    gen_mangrove_canopy()
    gen_basalt_sea_pillar()
    gen_seabird()
    gen_plankton_card()
    print("ALL SUBNAUTICA-2 NANITE REEF, SURFACE ARCHIPELAGO & SKYLINE MESHES GENERATED!")


if __name__ == "__main__":
    main()
