#!/usr/bin/env python3
"""Placement study for the EEG amplifier board: loads every footprint and net, sets positions, and checks that
nothing overlaps or leaves the board. No copper is routed. Writes np-eeg-demo-placement.kicad_pcb."""
import os
import sys
import xml.etree.ElementTree as ET
import pcbnew
from pcbnew import FromMM, ToMM, VECTOR2I

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 118.0, 62.0
root = ET.parse(os.path.join(HERE, "np-eeg-demo.net.xml")).getroot()
b = pcbnew.BOARD()
b.SetCopperLayerCount(4)
parts = {c.get("ref"): (c.findtext("value"), c.findtext("footprint")) for c in root.find("components")}
POS = {}
# signal runs left to right: socket, clamps, resistors, converters, digital, kit
POS["J1"] = (6, 23, 0)
for i, d in enumerate(("D1", "D2", "D3")):
    POS[d] = (15, 24 + i * 8, 0)
rows = [(26, 27, 6, 7), (28, 29, 8, 9), (30, 31, 10, 11), (32, 33, 12, 13), (34, 35, 14, 15), (36, 37, 16, 17), (38, 39, 18, 19), (40, 41, 20, 21), (42, 43, 22, 23)]
for i, (r1, r2, c1, c2) in enumerate(rows):
    y = 4 + i * 4.4
    POS[f"R{r1}"], POS[f"R{r2}"] = (21.5, y, 0), (26, y, 0)
    POS[f"C{c1}"], POS[f"C{c2}"] = (30.5, y, 0), (35, y, 0)
for i, (r1, r2, c1) in enumerate(((44, 45, 24), (48, 49, 26), (50, 51, 27))):
    y = 44.5 + i * 4.4
    POS[f"R{r1}"], POS[f"R{r2}"], POS[f"C{c1}"] = (21.5, y, 0), (26, y, 0), (30.5, y, 0)
POS.update({"R52": (21.5, 57.7, 0), "R53": (26, 57.7, 0), "U3": (36, 45, 0), "R46": (41, 44, 0), "R47": (41, 46.5, 0), "C25": (36, 48.6, 0)})
POS.update({"U1": (52, 17, 0), "U2": (52, 45, 0)})


def ring(cs, x, y):
    spots = [(-7, -9.4), (-2.6, -9.4), (1.8, -9.4), (6.2, -9.4), (11, -8), (11, -5), (11, -2.4), (11, .2), (11, 2.6), (6.6, 10.4), (2.6, 9.4), (-1.8, 9.4), (-6.2, 9.4), (11, 5)]
    for n, (dx, dy) in zip(cs, spots):
        POS[f"C{n}"] = (x + dx, y + dy, 0)


# order puts each capacitor on the side of the pins it serves (17 to 32 below, 33 to 48 right, 49 to 64 above)
o = [2, 1, 11, 3, 5, 6, 12, 4, 10, 9, 13, 7, 0, 8]
ring([28 + k for k in o], 52, 17)
ring([42 + k for k in o], 52, 45)

POS.update({"R54": (68.5, 9, 0), "R55": (68.5, 11.5, 0), "R56": (68.5, 14, 0), "JP1": (68.5, 17, 0), "R57": (68.5, 37, 0), "R58": (68.5, 39.5, 0), "R59": (68.5, 42, 0),
            "R60": (41, 52, 0), "C56": (41, 54.5, 0)})
POS["J4"] = (75.5, 7.7, 0)
for i in range(10):
    POS[f"R{3 + i}"] = (100 if i % 2 else 95, 19 + (i // 2) * 2.6, 0)
for i in range(5):
    POS[f"R{13 + i}"] = (90 if i % 2 else 85, 19 + (i // 2) * 2.6, 0)
POS.update({"J2": (74.5, 5, 0), "J3": (74.5, 57, 0), "F1": (83, 5, 0), "Q1": (88.5, 5, 0), "R1": (93, 5, 0), "R2": (80, 11, 0), "C1": (84.8, 11, 0), "U4": (90, 11, 0), "C2": (95, 11, 0),
            "C3": (99.7, 11, 0), "D4": (106, 8, 90), "R18": (85, 30, 0), "C4": (90, 30, 0), "D5": (97, 31, 0), "R19": (85, 34, 0), "R20": (85, 36.5, 0), "C5": (90, 36, 0),
            "J5": (76, 47, 0), "R21": (84, 45, 0), "R22": (84, 47.5, 0), "J6": (76, 52, 0), "R23": (84, 50, 0), "R24": (89, 45, 0), "R25": (89, 47.5, 0),
            "TP1": (80, 18, 0), "TP2": (80, 22, 0), "TP3": (80, 26, 0), "TP4": (41, 40, 0), "TP5": (41, 58, 0), "TP6": (74, 21, 0), "TP7": (102, 5, 0)})
for r, (x, y, a) in list(POS.items()):       # the kit's two header rows run along y = 7.7 and y = 56
    if x > 71 and r not in ("J4", "J3", "J5", "J6", "TP5"):
        POS[r] = (x, y + 7, a)
POS.update({"J2": (73, 13, 0), "J3": (73, 50, 0), "J5": (73, 41, 0), "J6": (73, 45.5, 0), "TP7": (102, 13, 0), "D5": (105, 42, 0), "R21": (84, 46.5, 0), "R22": (84, 48.6, 0), "R23": (84, 50.7, 0), "R24": (89, 46.5, 0), "R25": (89, 48.6, 0)})
nets = {}
for n in root.find("nets"):
    ni = pcbnew.NETINFO_ITEM(b, n.get("name").lstrip("/"))
    b.Add(ni)
    for x in n.findall("node"):
        nets[(x.get("ref"), x.get("pin"))] = ni
fps = {}
for ref, (val, fp) in parts.items():
    d, n = fp.split(":")
    f = pcbnew.FootprintLoad(f"/usr/share/kicad/footprints/{d}.pretty", n)
    f.SetReference(ref); f.SetValue(val)
    f.Value().SetVisible(False)
    x, y, a = POS.get(ref, (-20, 0, 0))
    b.Add(f)
    f.SetOrientationDegrees(a)
    f.SetPosition(VECTOR2I(FromMM(x), FromMM(y)))
    f.Reference().SetTextSize(VECTOR2I(FromMM(.8), FromMM(.8))); f.Reference().SetTextThickness(FromMM(.12))
    for p in f.Pads():
        if (ref, p.GetNumber()) in nets:
            p.SetNet(nets[(ref, p.GetNumber())])
    fps[ref] = f
for a, c in (((0, 0), (W, 0)), ((W, 0), (W, H)), ((W, H), (0, H)), ((0, H), (0, 0))):
    s = pcbnew.PCB_SHAPE(b)
    s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(FromMM(.1))
    s.SetStart(VECTOR2I(*map(FromMM, a))); s.SetEnd(VECTOR2I(*map(FromMM, c)))
    b.Add(s)


def pads(f):
    """Pad rectangles; bodies of the two large parts count as well."""
    r = [p.GetBoundingBox() for p in f.Pads()]
    r = [(ToMM(q.GetLeft()), ToMM(q.GetTop()), ToMM(q.GetRight()), ToMM(q.GetBottom())) for q in r]
    if f.GetReference() in ("J4",):
        return r
    return [(min(q[0] for q in r), min(q[1] for q in r), max(q[2] for q in r), max(q[3] for q in r))]


bad = [f"{r} has no position" for r in parts if r not in POS]
L = [(r, q) for r, f in fps.items() for q in pads(f)]
for i, (r, a) in enumerate(L):
    if a[0] < 0.5 or a[1] < 0.5 or a[2] > W - 0.5 or a[3] > H - 0.5:
        bad.append(f"{r} leaves the board {tuple(round(v, 1) for v in a)}")
    for s, c in L[i + 1:]:
        if r != s and a[0] < c[2] + .3 and c[0] < a[2] + .3 and a[1] < c[3] + .3 and c[1] < a[3] + .3:
            bad.append(f"{r} and {s} closer than 0.3 mm")
b.BuildConnectivity()
out = os.path.join(HERE, "np-eeg-demo-placement.kicad_pcb")
pcbnew.SaveBoard(out, b)
used = sum((q[2] - q[0]) * (q[3] - q[1]) for _, q in L)
print(f"{len(fps)} parts on {W:g} x {H:g} mm; pads and their spans cover {100 * used / W / H:.0f} %")
print("\n".join(sorted(set(bad))) or "No overlap, nothing outside the board")
sys.exit(bool(bad))
