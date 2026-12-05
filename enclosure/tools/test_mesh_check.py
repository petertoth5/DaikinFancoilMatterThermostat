"""Host test for mesh_check.py with a synthetic 3MF (hollow cube, one hole).

Run from the repo root:  python3 -m unittest enclosure/tools/test_mesh_check.py
"""
import contextlib
import os
import sys
import tempfile
import unittest
import zipfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import mesh_check  # noqa: E402

OUTER = 20.0   # outer cube edge, mm
WALL = 2.0     # wall thickness, mm
HOLE = 4.0     # square hole edge in the +x wall, mm


def box_faces(lo, hi):
    """12 triangles of an axis-aligned box, outward normals."""
    (x0, y0, z0), (x1, y1, z1) = lo, hi
    v = [(x0, y0, z0), (x1, y0, z0), (x1, y1, z0), (x0, y1, z0),
         (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1)]
    t = [(0, 2, 1), (0, 3, 2), (4, 5, 6), (4, 6, 7), (0, 1, 5), (0, 5, 4),
         (1, 2, 6), (1, 6, 5), (2, 3, 7), (2, 7, 6), (3, 0, 4), (3, 4, 7)]
    return v, t


def hollow_cube_with_hole():
    """Hollow cube as 9 closed, non-overlapping boxes (6 walls, the +x wall
    as 4 boxes framing a square hole). Each box is closed on its own.
    """
    c = OUTER / 2
    i = c - WALL
    h = HOLE / 2
    boxes = [
        ((-c, -c, -c), (c, c, -i)),            # bottom
        ((-c, -c, i), (c, c, c)),              # top
        ((-c, -c, -i), (c, -i, i)),            # -y wall
        ((-c, i, -i), (c, c, i)),              # +y wall
        ((-c, -i, -i), (-i, i, i)),            # -x wall
        # +x wall (x from i to c) as four boxes framing a hole |y|,|z| < h
        ((i, -i, -i), (c, -h, i)),
        ((i, h, -i), (c, i, i)),
        ((i, -h, -i), (c, h, -h)),
        ((i, -h, h), (c, h, i)),
    ]
    verts, tris = [], []
    for lo, hi in boxes:
        v, t = box_faces(lo, hi)
        base = len(verts)
        verts += v
        tris += [(base + a, base + b, base + cc) for a, b, cc in t]
    return verts, tris


def write_3mf(path, verts, tris, unit="millimeter", item_transform=None):
    vx = "".join('<vertex x="%r" y="%r" z="%r"/>' % v for v in verts)
    tx = "".join('<triangle v1="%d" v2="%d" v3="%d"/>' % t for t in tris)
    tr = ' transform="%s"' % item_transform if item_transform else ""
    xml = ('<?xml version="1.0" encoding="utf-8"?>'
           '<model unit="%s" xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02">'
           '<resources><object id="1" name="Cube" type="model"><mesh>'
           '<vertices>%s</vertices><triangles>%s</triangles></mesh></object></resources>'
           '<build><item objectid="1"%s/></build></model>' % (unit, vx, tx, tr))
    with zipfile.ZipFile(path, "w") as z:
        z.writestr("3D/3dmodel.model", xml)


class MeshCheckTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.verts, self.tris = hollow_cube_with_hole()
        self.path = os.path.join(self.tmp.name, "cube.3mf")
        write_3mf(self.path, self.verts, self.tris)

    def obj(self, path=None):
        return mesh_check.load_3mf(path or self.path)[0]

    def test_bbox_and_count(self):
        o = self.obj()
        self.assertEqual(o["name"], "Cube")
        self.assertEqual(len(o["triangles"]), 9 * 12)
        box = mesh_check.bbox(o["vertices"])
        for lo, hi in box:
            self.assertAlmostEqual(lo, -OUTER / 2)
            self.assertAlmostEqual(hi, OUTER / 2)

    def test_closed_then_open(self):
        o = self.obj()
        self.assertTrue(mesh_check.is_closed(o["triangles"]))
        self.assertFalse(mesh_check.is_closed(o["triangles"][1:]))

    def test_probe_through_hole_has_no_crossing_at_holed_wall(self):
        o = self.obj()
        # along x through the hole centre: the whole line crosses -x wall only
        hits = mesh_check.probe(o["vertices"], o["triangles"], 0, 0, 0, "x")
        self.assertEqual(len(hits), 2)
        self.assertAlmostEqual(hits[0], -OUTER / 2)
        self.assertAlmostEqual(hits[1], -OUTER / 2 + WALL)

    def test_probe_through_solid_wall_gives_thickness(self):
        o = self.obj()
        # along x at z=7, y=0: outside the hole, both x walls are solid
        hits = mesh_check.probe(o["vertices"], o["triangles"], 0, 0, 7, "x")
        self.assertEqual(len(hits), 4)
        self.assertAlmostEqual(hits[3] - hits[2], WALL)
        self.assertAlmostEqual(hits[1] - hits[0], WALL)

    def test_unit_and_transform(self):
        path = os.path.join(self.tmp.name, "cm.3mf")
        write_3mf(path, self.verts, self.tris, unit="centimeter",
                  item_transform="1 0 0 0 1 0 0 0 1 5 0 0")
        box = mesh_check.bbox(self.obj(path)["vertices"])
        self.assertAlmostEqual(box[0][0], (-OUTER / 2 + 5) * 10)
        self.assertAlmostEqual(box[0][1], (OUTER / 2 + 5) * 10)

    def test_cli_exit_codes(self):
        missing = os.path.join(self.tmp.name, "none.3mf")
        bad = os.path.join(self.tmp.name, "bad.3mf")
        with open(bad, "w") as f:
            f.write("not a zip")
        with open(os.devnull, "w") as null, \
                contextlib.redirect_stdout(null), contextlib.redirect_stderr(null):
            self.assertEqual(mesh_check.main([self.path, "--probe", "0,0,7,x"]), 0)
            self.assertEqual(mesh_check.main([self.path, "--probe", "0,0,7,q"]), 2)
            self.assertEqual(mesh_check.main([missing]), 2)
            self.assertEqual(mesh_check.main([bad]), 2)


if __name__ == "__main__":
    unittest.main()
