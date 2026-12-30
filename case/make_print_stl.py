#!/usr/bin/env python3
"""Convert assembled-coordinate binary STLs to print orientation ASCII STLs.

bottom: as-is (bottom face down)
mid:    flipped, flat face down, protrusions up
top:    flipped, top face down
All parts rest on z=0.
Usage: make_print_stl.py <src_dir> <dst_dir>
"""
import struct, sys, os

def load(path):
    data = open(path, 'rb').read()
    n = struct.unpack('<I', data[80:84])[0]
    tris = []
    off = 84
    for _ in range(n):
        v = struct.unpack('<12fH', data[off:off+50]); off += 50
        tris.append([v[3:6], v[6:9], v[9:12]])
    return tris

def flip(tris):
    # rotate 180 deg about X axis: (x, y, z) -> (x, -y, -z), then rest on z=0
    out = [[(x, -y, -z) for (x, y, z) in t] for t in tris]
    zmin = min(p[2] for t in out for p in t)
    return [[(x, y, z - zmin) for (x, y, z) in t] for t in out]

def normal(t):
    (ax, ay, az), (bx, by, bz), (cx, cy, cz) = t
    ux, uy, uz = bx-ax, by-ay, bz-az
    vx, vy, vz = cx-ax, cy-ay, cz-az
    nx, ny, nz = uy*vz-uz*vy, uz*vx-ux*vz, ux*vy-uy*vx
    l = (nx*nx + ny*ny + nz*nz) ** 0.5 or 1.0
    return nx/l, ny/l, nz/l

def write_ascii(path, name, tris):
    lines = [f"solid {name}"]
    for t in tris:
        nx, ny, nz = normal(t)
        lines.append(f" facet normal {nx:.6g} {ny:.6g} {nz:.6g}")
        lines.append("  outer loop")
        for x, y, z in t:
            lines.append(f"   vertex {x:.6g} {y:.6g} {z:.6g}")
        lines.append("  endloop"); lines.append(" endfacet")
    lines.append(f"endsolid {name}")
    open(path, 'w').write("\n".join(lines) + "\n")

src, dst = sys.argv[1], sys.argv[2]
os.makedirs(dst, exist_ok=True)
for name in ["bottom", "mid", "top"]:
    tris = load(os.path.join(src, name + ".stl"))
    if name != "bottom":
        tris = flip(tris)
    xs = [p[0] for t in tris for p in t]; ys = [p[1] for t in tris for p in t]; zs = [p[2] for t in tris for p in t]
    print(name, len(tris), "tris bbox",
          round(max(xs)-min(xs),2), round(max(ys)-min(ys),2), round(max(zs)-min(zs),2),
          "zmin", round(min(zs),4))
    assert abs(min(zs)) < 1e-6
    write_ascii(os.path.join(dst, name + ".stl"), name, tris)
