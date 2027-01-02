"""Do any two of the 31 modules overlap? A third, separate check: solid bodies built from layout45.json alone, in a CAD kernel.

  python overlap.py [--check]     writes overlap.json
CALCULATED from the drawn sizes. It shares no code with layout.ts or verify.ts. Every pair is measured, not neighbours only.
Body: the module's outline (one cut corner, the others left sharp, which is the worst case) from its border's face, r = -1, to its back, r = 14.75.
Pocket: the frame's inner outline from r = 2 to the back of the floor, r = 16.35, for reading how much room is left for walls.
"""
import itertools, json, os, sys
sys.dont_write_bytecode = True
import cadquery as cq
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
L = json.load(open(os.path.join(HERE, "layout45.json")))
I = json.load(open(os.path.join(HERE, "../module/interface.json")))
S = L["sockets"]


def solid(s, pts, lo, hi):
    n = cq.Vector(*s["normal"])
    c = cq.Vector(*s["centre"])
    e, b = (np.array(s[k]) for k in ("cutCorner", "contacts"))
    base = np.array(s["centre"]) + np.array(s["normal"]) * lo
    v = [cq.Vector(*(base + e * x + b * y)) for x, y in pts]
    return cq.Solid.extrudeLinear(cq.Wire.makePolygon(v, close=True), [], n * (hi - lo))


D = I["depth"]
body = [solid(s, I["outline"]["points"], D["faceOfBorderAtR"], D["back"]) for s in S]
pocket = [solid(s, I["pocket"]["points"], 2, D["floor"][1]) for s in S]
rows, far = [], 0
for i, j in itertools.combinations(range(len(S)), 2):
    if np.linalg.norm(np.array(S[i]["centre"]) - np.array(S[j]["centre"])) > 75:   # corner to corner is 52, and the backs spread apart
        far += 1
        continue
    g = body[i].distance(body[j])
    v = body[i].intersect(body[j]).Volume() if g < 1e-6 else 0.0
    p = pocket[i].distance(pocket[j])
    rows.append({"pair": [S[i]["id"], S[j]["id"]], "gapMm": round(g, 2), "overlapMm3": round(v, 2), "betweenPocketsMm": round(p, 2)})
rows.sort(key=lambda r: r["gapMm"])
js = {"_generator": "hardware/design/helmet45/structure/overlap.py", "_status": "Calculated from drawn sizes, not measured.",
      "modules": len(S), "pairs": len(rows) + far, "pairsMeasured": len(rows), "pairsOver75MmApart": far,
      "overlapping": sum(r["gapMm"] < 1e-6 for r in rows), "leastGapMm": rows[0]["gapMm"],
      "leastBetweenPocketsMm": min(r["betweenPocketsMm"] for r in rows), "closest": rows[:12]}
text = json.dumps(js, indent=1) + "\n"
f = os.path.join(HERE, "overlap.json")
ok = js["overlapping"] == 0
print("pass" if ok else "FAIL", "no two modules overlap;", js["modules"], "modules,", js["pairs"], "pairs, least gap", js["leastGapMm"], "mm; pockets", js["leastBetweenPocketsMm"])
for r in rows[:6]:
    print(r)
print("pairs closer than 1 mm:", sum(r["gapMm"] < 1 for r in rows), "pockets under 0.7:", sum(r["betweenPocketsMm"] < 0.7 for r in rows))
if "--check" in sys.argv:
    same = open(f).read() == text
    print("pass" if same else "FAIL", "overlap.json reproduces")
    ok = ok and same
else:
    open(f, "w").write(text)
sys.exit(0 if ok else 1)
