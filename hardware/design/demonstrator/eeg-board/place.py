#!/usr/bin/env python3
"""Placement study: main board, block board and one bead. Each part gets a target; a small search finds the nearest free
spot. Then the rules that the review asked for are measured. No copper is routed.
Writes np-eeg-demo-placement.kicad_pcb and np-eeg-demo-block-placement.kicad_pcb and np-eeg-demo-bead-placement.kicad_pcb."""
import csv
import math
import os
import sys
import xml.etree.ElementTree as ET
import pcbnew
from pcbnew import FromMM, ToMM, VECTOR2I

HERE = os.path.dirname(os.path.abspath(__file__))
W, H = 116.0, 66.0
GAP = 0.45                                       # least space between the pads of two parts, mm
root = ET.parse(os.path.join(HERE, "np-eeg-demo.net.xml")).getroot()
parts = {c.get("ref"): (c.findtext("value"), c.findtext("footprint") or "") for c in root.find("components")}
NET = {(x.get("ref"), x.get("pin")): n.get("name").lstrip("/") for n in root.find("nets") for x in n.findall("node")}
CAP = {}
with open(os.path.join(HERE, "cap-pins.csv")) as f:
    for row in csv.DictReader(f):
        CAP[row["Capacitor"]] = (row["Chip"], row["Pin"])
plug = [r for r in parts if r[0] == "R" and int(r[1:]) > 100]
skip = {"K1", "X1", "X2", "X3", "P1", "BT1", "F0"} | {r for r in parts if r[0] == "E"} | set(plug)
main = [r for r in parts if r not in skip]


class Board:
    def __init__(self, w, h):
        self.b = pcbnew.BOARD(); self.b.SetCopperLayerCount(4)
        self.w, self.h, self.fp, self.taken, self.nets = w, h, {}, {}, {}
        for a, c in (((0, 0), (w, 0)), ((w, 0), (w, h)), ((w, h), (0, h)), ((0, h), (0, 0))):
            s = pcbnew.PCB_SHAPE(self.b)
            s.SetShape(pcbnew.SHAPE_T_SEGMENT); s.SetLayer(pcbnew.Edge_Cuts); s.SetWidth(FromMM(.1))
            s.SetStart(VECTOR2I(*map(FromMM, a))); s.SetEnd(VECTOR2I(*map(FromMM, c)))
            self.b.Add(s)

    def load(self, ref):
        val, fp = parts[ref]
        d, n = fp.split(":")
        f = pcbnew.FootprintLoad(f"/usr/share/kicad/footprints/{d}.pretty", n)
        f.SetReference(ref); f.SetValue(val); f.Value().SetVisible(False)
        f.Reference().SetTextSize(VECTOR2I(FromMM(.8), FromMM(.8))); f.Reference().SetTextThickness(FromMM(.12))
        self.b.Add(f)
        for p in f.Pads():
            n = NET.get((ref, p.GetNumber()))
            if n:
                if n not in self.nets:
                    self.nets[n] = pcbnew.NETINFO_ITEM(self.b, n); self.b.Add(self.nets[n])
                p.SetNet(self.nets[n])
        self.fp[ref] = f
        return f

    @staticmethod
    def rect(f):
        """Pads and body outline together, relative to nothing."""
        r = [p.GetBoundingBox() for p in f.Pads()]
        x1, y1, x2, y2 = (min(ToMM(q.GetLeft()) for q in r), min(ToMM(q.GetTop()) for q in r), max(ToMM(q.GetRight()) for q in r), max(ToMM(q.GetBottom()) for q in r))
        if f.GetReference()[0] == "J":                    # the shroud stands outside the pads
            y = f.GetBoundingBox(False, False)
            x1, y1, x2, y2 = min(x1, ToMM(y.GetLeft())), min(y1, ToMM(y.GetTop())), max(x2, ToMM(y.GetRight())), max(y2, ToMM(y.GetBottom()))
        return x1, y1, x2, y2

    def fits(self, q):
        return (q[0] > .6 and q[1] > .6 and q[2] < self.w - .6 and q[3] < self.h - .6
                and all(q[0] > t[2] + GAP or q[2] < t[0] - GAP or q[1] > t[3] + GAP or q[3] < t[1] - GAP for t in self.taken.values()))

    def fixed(self, ref, x, y, a=0):
        f = self.load(ref); f.SetOrientationDegrees(a); f.SetPosition(VECTOR2I(FromMM(x), FromMM(y)))
        q = self.rect(f)
        if not self.fits(q):
            bad.append(f"{ref} does not fit at {x}, {y}: {[round(v, 1) for v in q]}")
        self.taken[ref] = q

    def near(self, ref, x, y, pad=None, turns=(0, 90, 180, 270)):
        """Nearest free place that brings the named pad (or the middle) to x, y."""
        f = self.load(ref)
        best = None
        for a in turns:
            f.SetOrientationDegrees(a); f.SetPosition(VECTOR2I(0, 0))
            q = self.rect(f)
            px, py = (0, 0)
            if pad:
                p = next(p for p in f.Pads() if p.GetNumber() == pad).GetPosition(); px, py = ToMM(p.x), ToMM(p.y)
            for i in range(-60, 61):
                for j in range(-60, 61):
                    d = math.hypot(i, j) * .25
                    if best and d >= best[0]:
                        continue
                    cx, cy = x - px + i * .25, y - py + j * .25
                    if self.fits((q[0] + cx, q[1] + cy, q[2] + cx, q[3] + cy)):
                        best = (d, cx, cy, a)
        if not best:
            bad.append(f"{ref}: no free place"); return 99
        d, cx, cy, a = best
        f.SetOrientationDegrees(a); f.SetPosition(VECTOR2I(FromMM(cx), FromMM(cy)))
        self.taken[ref] = self.rect(f)
        return d

    def pad(self, ref, n):
        p = next(p for p in self.fp[ref].Pads() if p.GetNumber() == n).GetPosition()
        return ToMM(p.x), ToMM(p.y)

    def save(self, name):
        self.b.BuildConnectivity(); pcbnew.SaveBoard(os.path.join(HERE, name), self.b)


bad = []
m = Board(W, H)
# left to right: net socket strip, clamps, 1k, converters, digital, ribbon and power. Battery parts at the far right.
m.fixed("J1", 6.5, 20, 0); m.fixed("J7", 6.5, 44, 0)
m.fixed("U1", 45, 17); m.fixed("U2", 45, 48)
m.fixed("J4", 97, 17, 0)
m.fixed("J2", 110.5, 12, 90); m.fixed("J3", 110.5, 21, 90)
caps = sorted(CAP, key=lambda c: (float(parts[c][0].split("u")[0]) if "u" in parts[c][0] else 0.1, CAP[c][1] not in ("24", "28", "55")))
caps.sort(key=lambda c: 0 if "100u" in parts[c][0] else 1 if "100n" in parts[c][0] else 2 if parts[c][0] == "1u" else 3)
caps.sort(key=lambda c: 0 if parts[c][0] == "100n" else 1)
dist = {}
for c in caps:
    chip, pin = CAP[c]
    x, y = m.pad(chip, pin)
    net = NET[(chip, pin)]
    mine = "1" if NET[(c, "1")] == net else "2"
    m.near(c, x, y, mine)
    px, py = m.pad(c, mine)
    dist[c] = math.hypot(px - x, py - y)
for i, (r, a, b) in enumerate([(40 + k, 10 + 2 * k, 11 + 2 * k) for k in range(9)]):
    chip, pin = ("U1", str(16 - 2 * i)) if i < 8 else ("U2", "16")
    x, y = m.pad(chip, pin)
    m.near(f"C{b}", x - 4, y, "1"); m.near(f"C{a}", x - 7, y, "1"); m.near(f"R{r}", x - 14, y + (i - 3.5) * .6 if i < 8 else y, "2", (0,))
x, y = m.pad("U2", "14")
m.near("U3", x - 10, y - 4); m.near("C28", x - 13, y - 3, "1"); m.near("R49", x - 18, y - 4, "2"); m.near("R50", x - 7, y - 7); m.near("C29", *m.pad("U3", "5"), "1")
x, y = m.pad("U2", "12")
m.near("C30", x - 4, y, "1"); m.near("R52", x - 14, y, "2")
x, y = m.pad("U2", "61")
m.near("C90", 27, 37); m.near("R64", 27, 33); m.near("R65", 27, 35); m.near("R53", 24, 41); m.near("R51", 20, 47)
for d, (x, y) in {"D1": (17, 24), "D2": (17, 31), "D3": (17, 38), "D4": (17, 45)}.items():
    m.near(d, x, y)
for i, r in enumerate(("R70", "R71", "R72", "R73")):
    m.near(r, *[v + w for v, w in zip(m.pad("U2", str(8 - 2 * i)), (-4, 0))], "1")
for chip, rr in (("U1", ("R54", "R55", "R56")), ("U2", ("R57", "R58", "R59"))):
    for r, pin in zip(rr, ("52", "44", "37")):
        x, y = m.pad(chip, pin); m.near(r, x + (4 if pin != "52" else 0), y - (4 if pin == "52" else 0), "1")
m.near("JP1", 60, 6)
for i in range(10):
    m.near(f"R{12 + i}", 84, 19 + i * 2.6, None, (0,))
for i in range(8):
    m.near(f"R{22 + i}", 77, 19 + i * 2.6, None, (0,))
for r, x, y in (("R10", 88, 14), ("C7", 80, 13), ("R30", 14, 14), ("R31", 14, 17), ("D6", 110, 28), ("F1", 111, 33), ("Q1", 111, 38), ("R1", 107, 38), ("R2", 107, 40), ("Q2", 108, 56),
                ("Q3", 100, 54), ("D5", 95, 55), ("R11", 91, 53), ("R36", 91, 57), ("R62", 98, 58), ("R63", 95, 59), ("R61", 104, 59), ("R60", 104, 61),
                ("U5", 84, 55), ("C6", 88, 60), ("C2", 80, 58), ("C5", 80, 53), ("R3", 82, 62), ("C1", 77, 61), ("U4", 71, 58), ("C3", 66, 60), ("C4", 67, 55),
                ("R8", 104, 9), ("R9", 104, 7), ("C8", 101, 7), ("J5", 78, 4), ("R32", 84, 4), ("R33", 84, 6), ("J6", 90, 4), ("R34", 96, 4),
                ("TP1", 66, 50), ("TP2", 72, 14), ("TP3", 66, 33), ("TP4", 28, 60), ("TP5", 33, 60), ("TP6", 66, 28), ("TP7", 111, 44), ("TP8", 84, 50)):
    m.near(r, x, y)
bad += [f"{r} has no place" for r in main if r not in m.fp]


def closest(pred1, pred2):
    A = [(p, f.GetReference()) for f in m.fp.values() for p in f.Pads() if pred1(p.GetNetname())]
    B = [(p, f.GetReference()) for f in m.fp.values() for p in f.Pads() if pred2(p.GetNetname())]
    return min((math.hypot(ToMM(p.GetPosition().x - q.GetPosition().x), ToMM(p.GetPosition().y - q.GetPosition().y)), a, b) for p, a in A for q, b in B)


eeg = lambda n: n.startswith(("EEG_", "IN_", "REF_IN", "BIAS_MON"))
batt = lambda n: n.startswith(("BAT", "VBAT", "VIN_")) and n != "BAT_SENSE"
g = closest(eeg, batt)
print(f"battery copper to any electrode line: {g[0]:.0f} mm at the nearest ({g[1]}, {g[2]})")
if g[0] < 30:
    bad.append("battery copper nearer than 30 mm to an electrode line")
g = closest(lambda n: n.startswith(("EEG_", "IN_", "REF_IN")), lambda n: n in ("SCLK", "DIN", "DOUT", "CLK") or n.startswith("K_"))
print(f"clock and data to any electrode line: {g[0]:.0f} mm ({g[1]}, {g[2]})")
for u in ("U1", "U2"):
    print(f"{u}, capacitor to pin, mm:", ", ".join(f"{CAP[c][1]} {parts[c][0].split()[0]} {d:.1f}" for c, d in sorted(dist.items(), key=lambda k: int(CAP[k[0]][1])) if CAP[c][0] == u))
for c, d in dist.items():
    if d > (5 if "100n" in parts[c][0] else 9):
        bad.append(f"{c} is {d:.1f} mm from {CAP[c]}")
m.save("np-eeg-demo-placement.kicad_pcb")

# ------------------------------------------------ block: tails left, box side right. Then one bead
p = Board(42, 40)
for i in range(10):
    for k in range(3):
        p.fixed(f"R{101 + 10 * i + k}", 10.5 + 10.5 * k, 3 + 2.9 * i)
for r, x, y in (("R201", 10.5, 32), ("R202", 21, 32), ("R203", 31.5, 32), ("R204", 31.5, 34.9), ("R205", 21, 34.9), ("R206", 31.5, 37.4)):
    p.fixed(r, x, y)
b = Board(26, 5)
for k in range(3):
    b.fixed(f"R{301 + k}", 5 + 8 * k, 2.5)


def apart(board, one, two):
    at = lambda s: [(ToMM(q.GetPosition().x), ToMM(q.GetPosition().y)) for f in board.fp.values() for q in f.Pads() if q.GetNetname().startswith(s)]
    return min(math.dist(a, c) for a in at(one) for c in at(two))


d, e = apart(p, "MD_", "EEG_"), apart(b, "SK_", "MD_")
print(f"block board 42 x 40 mm: tail copper to box copper {d:.0f} mm at the nearest; bead board 26 x 5 mm: skin copper to tail copper {e:.0f} mm")
if d < 15 or e < 15:
    bad.append("copper on the two sides of a sealed place is nearer than 15 mm")
p.save("np-eeg-demo-block-placement.kicad_pcb"); b.save("np-eeg-demo-bead-placement.kicad_pcb")
used = sum((q[2] - q[0]) * (q[3] - q[1]) for q in m.taken.values())
print(f"{len(m.fp)} parts on {W:g} x {H:g} mm, {100 * used / W / H:.0f} % covered; {len(p.fp)} on the block board, 3 on each of 11 beads")
print("\n".join(sorted(set(bad))) or "All placed, no overlap, nothing outside the boards")
sys.exit(bool(bad))
