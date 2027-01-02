"""The piece with the FINGER catch, for comparison by hand only: one socket, one dummy, and beside its catch a fixed copy of the nearest neighbour.

Everything comes from the two frozen files in finger-catch/ (interface version 3 and the layout of that time). Marks D, T and J as in geometry.py.
"""
import json
import os

import geometry as g
from geometry import BACK, FACE, FIN, FOUT, HALF, KEY, MOUTH, PHALF, PKEY, ROUND, WALL, box, both, cone, cyl, keyed, math, np, place, prof

load = lambda n: json.load(open(os.path.join(g.HERE, "finger-catch", n)))
I3, OLD = load("interface-v3.json"), load("layout45-before.json")
assert I3["version"].startswith("3")
for k in ("outline", "pocket"):
    assert I3[k]["points"] == g.I[k]["points"], "the outline of module or pocket differs between the two catches"
ID = 25  # the same place as the tool catch's socket 25; with the old turn its catch has the least room at the face, 1.3
HOOKR, LEDGE, HOOK_OUT = I3["catches"]["hookFaceAtR"], HALF + I3["pocket"]["clearAtHooks"], HALF + I3["catches"]["hookStandsOut"]
LEAFW, ROOT, CAPR = I3["catches"]["leafWide"], 11.8, I3["catches"]["capFrom"]  # ROOT: D
LEAD, HOOKTIP, LEAF_OUT = 35, 1.1, HALF - 0.1  # D
SKIRT_OUT, WALL_FOOT, WALL_TOP = 20.2, 20.7, 20.8  # D: what a squeezed leaf passes
ROOTT, TIPT, FRONT, REAR, E = 1.15, 0.72, -1.0, -0.2, 2000.0  # T: thicknesses a printer can make; E of a tough resin (J)
GROOVE = 0.3  # T: the design has 0.4 in a cap only 0.6 thick, which leaves 0.2; no printer makes that


def leaf():
    """The unit-load method of the frozen design, with the printed leaf's own sizes."""
    L, h = ROOT - CAPR, ROOT - HOOKR
    t = lambda s: ROOTT + (TIPT - ROOTT) * s / L
    inertia = lambda s: LEAFW * t(s) ** 3 / 12

    def flex(at, read):
        m = min(at, read)
        s = (np.arange(4000) + 0.5) / 4000 * m
        return float(np.mean((at - s) * (read - s) / (E * inertia(s))) * m)

    F = (HOOK_OUT - HALF + 0.05) / flex(L, h)
    rs = np.linspace(CAPR, ROOT, 60)
    vs = np.array([F * flex(L, max(1e-6, ROOT - r)) for r in rs])
    return {"squeezeN": F, "capMoves": F * flex(L, L), "travel": lambda r: float(np.interp(r, rs, vs)) if r < ROOT else 0.0, "t": lambda r: t(min(L, max(0, ROOT - r)))}


SCREWS = [(20.1, 3.6), (20.1, -3.6)]


def leaf_part(squeezed=False):
    m, c = leaf(), I3["catches"]["cap"]
    v = m["travel"] if squeezed else (lambda r: 0.0)
    ht = HOOKR + HOOKTIP
    top = ht + (HOOK_OUT - LEAF_OUT) / math.tan(math.radians(LEAD))
    p = [(LEAF_OUT - v(r), r) for r in (ROOT, 10, 8, top)] + [(HOOK_OUT - v(ht), ht), (HOOK_OUT - v(HOOKR), HOOKR)]
    p += [(LEAF_OUT - v(r), r) for r in (HOOKR, 2, 0.05)] + [(HALF - v(0), 0), (HALF - v(FRONT), FRONT), (HALF - 2.5 - v(FRONT), FRONT), (HALF - 2.5 - v(REAR), REAR)]
    p += [(LEAF_OUT - m["t"](r) - v(r), r) for r in (REAR, 0.5, 1, 2, 3.5, 5, 7, 9, 10.5)] + [(LEAF_OUT - ROOTT, ROOT)]
    p += [(18.7, ROOT), (18.7, 13.65), (22.0, 13.65), (22.0, 11.9), (LEAF_OUT, 11.9)]
    a, l = c["groove"]["y"], c["groove"]["long"] / 2
    w = prof(p, LEAFW / 2).cut(box(a[0] - v(FRONT), a[1] - v(FRONT), -l, l, FRONT - 1, FRONT + GROOVE))
    for x, y in SCREWS:
        w = w.cut(cyl(1.3, 11.7, 13.7, x, y))
    return w


def body():
    b = keyed(HALF, FACE, BACK, rnd=ROUND).cut(keyed(20, -2, 1.5)).cut(keyed(18.5, 1, 4)).cut(keyed(21, 3, BACK - 2))
    b = b.cut(both(box(19.2, 24, -6.5, 6.5, -3, ROOT)))
    side = prof([(19.2, 0), (SKIRT_OUT, 0), (SKIRT_OUT, 3.2), (WALL_FOOT, 3.2), (WALL_TOP, 8.6), (WALL_TOP, ROOT), (19.2, ROOT)], 7.7)
    cheek = box(19.2, 24, 6.5, 7.7, 0, ROOT)
    foot = box(17.9, LEAF_OUT, -7.7, 7.7, ROOT, BACK)
    b = b.union(both(side.union(cheek).union(cheek.mirror("XZ")).union(foot)).intersect(keyed(HALF, FACE, BACK, rnd=ROUND)))
    b = b.cut(both(box(18.65, 24, -6.05, 6.05, ROOT - 0.01, 13.7)))
    for x, y in SCREWS:
        b = b.cut(both(cyl(1.8, 13, 15, x, y).union(cone(1.8, 3.2, 13.8, 14.5, x, y)).union(cyl(3.2, 14.5, 15.5, x, y))))
    return b.cut(cyl(15, 10, 20)).cut(box(10.8, 19.2, -9.1, 9.1, BACK - g.RECESS, 20))


def face_plate():
    return keyed(19.85, 0, 1.5).cut(both(box(19.05, 25, -7.9, 7.9, -1, 3))).cut(cyl(3, -1, 3, 0, 13)).cut(cyl(3, -1, 3, 0, -13))


def _sock(i):
    s = next(q for q in OLD["sockets"] if q["id"] == i)
    n, k = g.UN(np.array(s["normal"], float)), np.array(s["cutCorner"], float)
    k = g.UN(k - n * k.dot(n))
    x = np.cross(k, n)
    assert np.linalg.norm(x - np.array(s["contacts"], float)) < 5e-4
    return np.array(s["centre"], float), x, k, n, s


def neighbours():
    """The neighbours' places in the frame of socket 25, as geometry.place() wants them."""
    p, x, y, n, s = _sock(ID)
    R, out = np.array([x, y, n]), {}
    for j in s["neighbours"]:
        q, a, b, c, _ = _sock(j)
        out[j] = {"P": R @ (q - p), "X": R @ a, "Y": R @ b, "N": R @ c}
    return out


NEAR = neighbours()
ROOM_SAID = next(s for s in OLD["sockets"] if s["id"] == ID)["catchRoomAtFaceMm"]
STAND_IN = 20  # the neighbour in front of the tight catch; checks.py confirms it


def stand_in(depth=8.0):
    return keyed(HALF, FACE, depth, KEY, rnd=ROUND).cut(keyed(HALF - 2, 1, depth + 1, KEY - 2))


def frame():
    """One pocket with the old ledges, and the fixed neighbour. Stands on six feet at its corners, head side up."""
    f = keyed(PHALF + WALL, MOUTH, FOUT).union(keyed(PHALF + 6, MOUTH, MOUTH + 1.6)).union(place(stand_in(), NEAR[STAND_IN]))
    ring = keyed(PHALF + WALL, FOUT - 1, 26, PKEY + WALL).cut(keyed(PHALF - 0.6, FOUT - 2, 27, PKEY - 0.6))
    feet = [ring.intersect(cyl(13, 0, 30, x, y)) for x, y in g.corners(PHALF, PHALF * 2 / g.S3 - 1e-6)[2:]] + [ring.intersect(box(-7, 7, 15, 40, 0, 30))]
    f = f.union(g.union(feet)).cut(g.socket_cut())
    ledge = both(prof([(LEDGE, MOUTH), (PHALF + 0.5, MOUTH), (PHALF + 0.5, HOOKR), (LEDGE, HOOKR)], 6.6))
    rec = both(prof([(HALF, HOOKR), (PHALF + 0.65, HOOKR), (PHALF + 0.65, 5.9), (PHALF, 6.5), (HALF, 6.5)], 6.6))
    return f.union(ledge).cut(rec).union(g.dot())
