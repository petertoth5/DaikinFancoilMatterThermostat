#!/usr/bin/env python3
"""Check a 3MF case export: bounding box, triangle count, closed mesh, wall probes.

Usage:
  python3 enclosure/tools/mesh_check.py <file.3mf> [--probe x,y,z,axis ...]

Python 3 standard library only. Reads 3D/3dmodel.model from the 3MF zip.
Units are converted to mm; build-item and component transforms are applied.
--probe x,y,z,axis lists the ordered surface crossings along the line through
(x,y,z) parallel to axis (x|y|z), per object, in mm. Crossings are paired
(1-2, 3-4, ...) as solid segments; this assumes a closed mesh. Crossings that
coincide within 1e-6 mm (a ray through a shared edge) are merged.
Exit code: 0 ok, 2 unreadable file or bad arguments.
"""
import argparse
import sys
import xml.etree.ElementTree as ET
import zipfile

MODEL_PATH = "3D/3dmodel.model"
UNIT_MM = {"micron": 0.001, "millimeter": 1.0, "centimeter": 10.0,
           "inch": 25.4, "foot": 304.8, "meter": 1000.0}
AXES = {"x": 0, "y": 1, "z": 2}
MERGE_EPS = 1e-6


def _local(tag):
    return tag.rsplit("}", 1)[-1]


def _matrix(text):
    """3MF transform 'm00 m01 m02 m10 .. m32' -> 4x3 rows (row-vector form)."""
    if not text:
        return None
    v = [float(s) for s in text.split()]
    if len(v) != 12:
        raise ValueError("transform needs 12 numbers")
    return [v[0:3], v[3:6], v[6:9], v[9:12]]


def _apply(m, p):
    if m is None:
        return p
    return tuple(p[0] * m[0][i] + p[1] * m[1][i] + p[2] * m[2][i] + m[3][i]
                 for i in range(3))


def load_3mf(path):
    """Return a list of dicts: name, vertices (mm, build space), triangles."""
    with zipfile.ZipFile(path) as z:
        root = ET.fromstring(z.read(MODEL_PATH))
    scale = UNIT_MM.get(root.get("unit", "millimeter"))
    if scale is None:
        raise ValueError("unknown unit %r" % root.get("unit"))
    objects = {}
    items = []
    for el in root.iter():
        name = _local(el.tag)
        if name == "object":
            objects[el.get("id")] = el
        elif name == "item":
            items.append(el)

    def meshes(obj_id, m_outer, depth=0):
        if depth > 8:
            raise ValueError("component nesting too deep")
        obj = objects[obj_id]
        for child in obj:
            cname = _local(child.tag)
            if cname == "mesh":
                yield obj, child, m_outer
            elif cname == "components":
                for comp in child:
                    sub = _matrix(comp.get("transform"))
                    yield from meshes(comp.get("objectid"),
                                      _compose(sub, m_outer), depth + 1)

    result = []
    for item in items:
        m_item = _matrix(item.get("transform"))
        oid = item.get("objectid")
        verts, tris = [], []
        for obj, mesh, m in meshes(oid, m_item):
            base = len(verts)
            for node in mesh:
                if _local(node.tag) == "vertices":
                    for v in node:
                        p = (float(v.get("x")), float(v.get("y")), float(v.get("z")))
                        p = _apply(m, p)
                        verts.append(tuple(c * scale for c in p))
                elif _local(node.tag) == "triangles":
                    for t in node:
                        tris.append((base + int(t.get("v1")),
                                     base + int(t.get("v2")),
                                     base + int(t.get("v3"))))
        result.append({"name": objects[oid].get("name") or "object " + oid,
                       "vertices": verts, "triangles": tris})
    return result


def _compose(inner, outer):
    """Apply inner, then outer (both 4x3 row-vector matrices or None)."""
    if inner is None:
        return outer
    if outer is None:
        return inner
    rows = []
    for r in inner:
        rows.append([r[0] * outer[0][i] + r[1] * outer[1][i] + r[2] * outer[2][i]
                     for i in range(3)])
    rows[3] = [rows[3][i] + outer[3][i] for i in range(3)]
    return rows


def bbox(vertices):
    if not vertices:
        return None
    return [(min(v[i] for v in vertices), max(v[i] for v in vertices))
            for i in range(3)]


def is_closed(triangles):
    """True when every edge is shared by exactly two triangles."""
    counts = {}
    for a, b, c in triangles:
        for e in ((a, b), (b, c), (c, a)):
            key = (min(e), max(e))
            counts[key] = counts.get(key, 0) + 1
    return bool(counts) and all(n == 2 for n in counts.values())


def probe(vertices, triangles, x, y, z, axis):
    """Sorted crossing coordinates (mm) along the axis line through (x, y, z)."""
    k = AXES[axis]
    u, w = [i for i in range(3) if i != k]
    pt = (x, y, z)
    pu, pw = pt[u], pt[w]
    hits = []
    for ia, ib, ic in triangles:
        a, b, c = vertices[ia], vertices[ib], vertices[ic]
        # 2D barycentric test in the plane perpendicular to the axis
        d = (b[u] - a[u]) * (c[w] - a[w]) - (c[u] - a[u]) * (b[w] - a[w])
        if abs(d) < 1e-12:
            continue  # triangle parallel to the ray
        s = ((pu - a[u]) * (c[w] - a[w]) - (c[u] - a[u]) * (pw - a[w])) / d
        t = ((b[u] - a[u]) * (pw - a[w]) - (pu - a[u]) * (b[w] - a[w])) / d
        if s < -1e-9 or t < -1e-9 or s + t > 1 + 1e-9:
            continue
        hits.append(a[k] + s * (b[k] - a[k]) + t * (c[k] - a[k]))
    hits.sort()
    merged = []
    for h in hits:
        if not merged or h - merged[-1] > MERGE_EPS:
            merged.append(h)
    return merged


def parse_probe(text):
    parts = text.split(",")
    if len(parts) != 4 or parts[3].strip().lower() not in AXES:
        raise ValueError("--probe needs x,y,z,axis with axis x|y|z, got %r" % text)
    return (float(parts[0]), float(parts[1]), float(parts[2]),
            parts[3].strip().lower())


def _fmt_box(box):
    return "  ".join("%s %.3f..%.3f" % (n, lo, hi) for n, (lo, hi) in zip("xyz", box))


def main(argv=None):
    ap = argparse.ArgumentParser(description="Check a 3MF case export (stdlib only).")
    ap.add_argument("file", help="3MF file")
    ap.add_argument("--probe", action="append", default=[], metavar="x,y,z,axis",
                    help="list wall crossings along the line through x,y,z parallel to "
                         "axis (x|y|z); may be repeated")
    try:
        args = ap.parse_args(argv)
    except SystemExit as e:
        return 0 if e.code in (0, None) else 2
    try:
        probes = [parse_probe(p) for p in args.probe]
        objs = load_3mf(args.file)
    except (OSError, KeyError, ValueError, ET.ParseError, zipfile.BadZipFile) as e:
        print("mesh_check: error: %s" % e, file=sys.stderr)
        return 2
    print("file: %s" % args.file)
    for o in objs:
        box = bbox(o["vertices"])
        print("object %s" % o["name"])
        print("  triangles: %d" % len(o["triangles"]))
        if box:
            print("  bbox mm: %s" % _fmt_box(box))
            print("  size mm: %s" % " x ".join("%.3f" % (hi - lo) for lo, hi in box))
        print("  closed mesh: %s" % ("yes" if is_closed(o["triangles"]) else "NO"))
    for (x, y, z, axis) in probes:
        print("probe x=%g y=%g z=%g axis=%s" % (x, y, z, axis))
        for o in objs:
            hits = probe(o["vertices"], o["triangles"], x, y, z, axis)
            listing = ", ".join("%.3f" % h for h in hits) or "none"
            print("  %s: %d crossings: %s" % (o["name"], len(hits), listing))
            for i in range(0, len(hits) - 1, 2):
                print("    solid %.3f..%.3f (%.3f mm)" % (hits[i], hits[i + 1],
                                                          hits[i + 1] - hits[i]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
