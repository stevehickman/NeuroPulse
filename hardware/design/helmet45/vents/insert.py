"""The snap-in air insert, one shape for all four openings. Writes insert.step, insert.stl and insert.json.

  python insert.py [--check]
CALCULATED; nothing is printed. Nothing is to be printed or ordered before the principal releases purchases.
FRAME: mm. z out of the head, 0 on the shell's outside at the middle of the hole; x toward the crown; y across.
"""
import json, math, os, sys
sys.dont_write_bytecode = True
import cadquery as cq
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
R = 110.0            # curve of the shell under the flange; the shell's own is 90 to 150, a soft gasket takes the rest
HOLE, BODY, FIELD, FLANGE = 20.0, 19.7, 18.4, 23.5
TOP, DEEP = 2.6, 6.0  # flat top and depth of the slots
WIDE, WALL, BULGE = 2.83, 0.9, 3.2   # slot along the face (2.0 across the stream at 45 degrees), wall, sideways bulge
CELL, WEB = 8.0, 0.8
sag = lambda r: r * r / (2 * R)

UNDER = -sag(21) - 3.1  # just under the carbon, film and cloth, 3.0 in all
ring = (cq.Workplane("XZ").moveTo(0, TOP).lineTo(19.2, TOP).lineTo(FLANGE, -sag(FLANGE) + 1.5).lineTo(FLANGE, -sag(FLANGE) + 0.6)
        .lineTo(BODY, -sag(BODY) + 0.6).lineTo(BODY, UNDER - 1.0).lineTo(BODY - 1.2, UNDER - 1.0).lineTo(BODY - 1.2, TOP - DEEP).lineTo(0, TOP - DEEP).close().revolve(360, (0, 0, 0), (0, 1, 0)))
# three lugs that pass notches in the hole, then turn 20 degrees under the carbon
for a in (90, 210, 330):
    lug = cq.Workplane("XY").box(2.6, 6, 1.0).translate((BODY + 0.5, 0, UNDER - 0.5)).rotate((0, 0, 0), (0, 0, 1), a)
    ring = ring.union(lug)
# two notches for the blades of the module tool: 45.5 over the blades, 5 wide
for s in (1, -1):
    ring = ring.cut(cq.Workplane("XY").box(3.0, 5.4, 6).translate((0, 0, 0)).translate((s * 23.0, 0, 1.0)))
shift = lambda z: BULGE * (1 - math.cos(2 * math.pi * z / DEEP)) / 2   # z: depth from the top
zs = np.linspace(0, DEEP, 13)
cut, cells, pitch = None, 0, WIDE + WALL
clear = 0.0
for i in range(-6, 7):
    x0 = (i + 0.5) * pitch - WIDE / 2 - BULGE / 2
    edge = max(abs(x0), abs(x0 + WIDE + BULGE))
    if edge >= FIELD - 1:
        continue
    chord = 2 * math.sqrt(FIELD ** 2 - edge ** 2)
    n = max(1, math.ceil((chord + WEB) / (CELL + WEB)))
    long = (chord - (n - 1) * WEB) / n   # cells of 8 or less, for the radio shield
    if long < 2.5:
        continue
    pts = [(x0 + shift(min(max(z, 0), DEEP)), TOP - z) for z in zs]
    for j in range(n):
        c = cq.Workplane("XZ").moveTo(*pts[0]).spline(pts[1:], tangents=[(0, -1), (0, -1)], includeCurrent=True).lineTo(pts[-1][0] + WIDE, pts[-1][1]).spline([(x + WIDE, z) for x, z in reversed(pts[:-1])], tangents=[(0, 1), (0, 1)], includeCurrent=True).close().extrude(-long).translate((0, -chord / 2 + j * (long + WEB), 0))
        cut = c if cut is None else cut.add(c)
        cells += 1
        clear += long
for c in cut.vals():
    ring = ring.cut(cq.Workplane(obj=c))
solid = ring.val()
bb = solid.BoundingBox()
js = {"_generator": "hardware/design/helmet45/vents/insert.py",
      "_status": "Calculated. Nothing is to be printed or ordered before the principal releases purchases.",
      "shellHoleR": HOLE, "bodyR": BODY, "flangeR": FLANGE, "deepMm": DEEP,
      "standsProudMm": {"middle": TOP, "atEdgeOfFlatTop": round(TOP + sag(19.2), 1)},
      "slot": {"clearMm": 2.0, "alongTheFaceMm": WIDE, "wallMm": WALL, "bulgeMm": BULGE, "cellMm": CELL}, "cells": cells, "reachesBehindTheShellMm": round(1.0 + 0.1, 1),
      "clearCm2": round(clear * 2.0 / 100, 2), "openAtTheFaceCm2": round(clear * WIDE / 100, 2),
      "volumeCm3": round(solid.Volume() / 1000, 2), "solids": len(ring.solids().vals()), "valid": solid.isValid(),
      "size": [round(v, 1) for v in (bb.xlen, bb.ylen, bb.zlen)]}
text = json.dumps(js, indent=1) + "\n"
path = os.path.join(HERE, "insert.json")
ok = js["solids"] == 1 and js["valid"]
print("pass" if ok else "FAIL", "one valid solid", js["cells"], "cells", js["clearCm2"], "cm2", js["volumeCm3"], "cm3", js["size"])
if "--check" in sys.argv:
    same = open(path).read() == text
    print("pass" if same else "FAIL", "insert.json reproduces")
    sys.exit(0 if ok and same else 1)
open(path, "w").write(text)
cq.exporters.export(ring, os.path.join(HERE, "insert.step"))
cq.exporters.export(ring, os.path.join(HERE, "insert.stl"), tolerance=0.1, angularTolerance=0.6)
