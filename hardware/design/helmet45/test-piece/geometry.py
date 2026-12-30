"""Sizes, socket places and solids of the 45 mm test piece. make.py writes the files, checks.py tests them.

Every size of the module and its socket is read from ../module/interface.json; the three places from ../structure/layout45.json.
A size marked D comes from the constants of ../module/geometry.ts, which interface.json does not repeat. T is chosen here, for the test piece only (J).

FRAME OF ONE MODULE, right-handed: x toward the contacts, y toward the cut corner, z = r, the depth away from the head.
interface.json lists points as (toward the cut corner, toward the contacts), so its (a, b) is (b, a) here. No mirror image is made: see handed().
The test piece stands head side up. Units mm, N, g.
"""
import json
import math
import os

import cadquery as cq
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
load = lambda *p: json.load(open(os.path.join(HERE, "..", *p)))
I, LAYOUT = load("module", "interface.json"), load("structure", "layout45.json")
assert I["version"].startswith("2"), "interface.json has changed: read it again"
IDS = (23, 24, 29)  # T: 24 has the least catch room of all sockets, and both its catches face one of the other two
S3, HALF, KEY = math.sqrt(3), I["outline"]["acrossFlats"] / 2, I["key"]["cutFromMiddle"]
PHALF, PKEY = I["pocket"]["insideAcrossFlats"] / 2, I["key"]["pocketFromMiddle"]
FACE, BACK, PLAY = I["depth"]["faceOfBorderAtR"], I["depth"]["back"], I["depth"]["playOnHooks"]
MOUTH, HOOKR = I["pocket"]["mouthAtR"], I["catches"]["hookFaceAtR"]
FIN = BACK + PLAY  # 14.85: with the module on its hooks the floor stands 0.1 behind its back. interface.json gives 14.75, see test-piece45.md
FOUT = FIN + I["backFloor"]["thick"]  # 16.35
SHELL = I["heatPost"]["pressesOnShellInsideAtR"]  # 21.5
HOOK_OUT, LEDGE = HALF + I["catches"]["hookStandsOut"], HALF + I["pocket"]["clearAtHooks"]
PADS = BACK + I["contacts"]["padsProudOfBack"]  # 15.0
SEATPAD = PADS - I["contacts"]["seat"]["padSetBack"]
TIP = FOUT - I["contacts"]["pinHeightAboveBoard"]  # 14.19, free pin tips
PINS = [(p["y"], p["x"]) for p in I["contacts"]["pads"]]
SEAT = (I["contacts"]["seat"]["y"], I["contacts"]["seat"]["x"])
RETURN = (I["contacts"]["seatReturn"]["y"], I["contacts"]["seatReturn"]["x"])
HOLE, POST, CAP = I["heatPost"]["holeInFrameAndControllerBoard"], I["heatPost"]["post"], I["heatPost"]["cap"]
OPEN = (*I["backFloor"]["openingOverContacts"]["y"], I["backFloor"]["openingOverContacts"]["x"][1])  # x0, x1, half length
LEAFW, ROOT, CAPR = I["catches"]["leafWide"], 11.8, I["catches"]["capFrom"]  # ROOT: D
ROOTT, TIPT, LEAD, HOOKTIP, LEAF_OUT = 1.2, 0.5, 35, 1.1, HALF - 0.1  # D
SKIRT_OUT, WALL_FOOT, WALL_TOP = 20.2, 20.7, 20.8  # D: what a squeezed leaf passes: window skirt, module wall at its foot and top
PIN_BELOW, STROKE = 3.05, 1.27  # D
WALL, ROUND, SHIMS = 1.6, I["outline"]["otherCornersRoundedAtMost"], 0.5  # T: frame wall outward of the pocket; shims under the carrier when it stands as drawn
E_POM, E_PA, MU = 2600.0, 1700.0, 0.2  # MPa, as geometry.ts and the 40 mm test piece
DENS = {"PA12": 1.01, "Resin": 1.18, "POM": 1.41, "Al": 2.70, "FR4": 1.85, "steel": 7.85}
LEAVES = {"leaf-printed": (1.15, 0.72, 1.0, E_PA, 0.7), "leaf-acetal": (ROOTT, TIPT, 0.8, E_POM, 0.5)}  # root and tip thickness, front of the finger lip, stiffness, least wall
UN = lambda v: v / np.linalg.norm(v)


# ── places ───────────────────────────────────────────────────────────────────────────────────────────────────────────
def sockets():
    """The three places turned as one body, so that the mean outward direction points down. x, y, z in layout45.json is right-handed, and so is this."""
    out = []
    for i in IDS:
        s = next(q for q in LAYOUT["sockets"] if q["id"] == i)
        n, k, c = (np.array(s[q], float) for q in ("normal", "cutCorner", "contacts"))
        n = UN(n)
        k = UN(k - n * k.dot(n))
        x = np.cross(k, n)  # the rule of both files
        assert np.linalg.norm(x - c) < 5e-4, "contacts and key of layout45.json disagree"
        out.append({"id": i, "p": np.array(s["centre"], float), "x": x, "y": k, "n": n})
    up = UN(-sum(s["n"] for s in out))
    e = out[2]["p"] - out[0]["p"]
    e = UN(e - up * e.dot(up))
    R, o = np.array([e, np.cross(up, e), up]), sum(s["p"] for s in out) / 3
    assert abs(np.linalg.det(R) - 1) < 1e-9
    for s in out:
        s["P"], s["X"], s["Y"], s["N"] = R @ (s["p"] - o), R @ s["x"], R @ s["y"], R @ s["n"]
    return out


SOCK = sockets()
handed = lambda s: float(np.linalg.det(np.array([s["X"], s["Y"], s["N"]])))  # +1: no mirror image
loc = lambda s, d=0.0: cq.Plane(origin=tuple(s["P"] + s["N"] * d), xDir=tuple(s["X"]), normal=tuple(s["N"])).location
place = lambda w, s, d=0.0: cq.Workplane(obj=w.val().moved(loc(s, d)))
pt = lambda s, x, y, r: s["P"] + s["X"] * x + s["Y"] * y + s["N"] * r


# ── small helpers, all in the frame of one module ────────────────────────────────────────────────────────────────────
def corners(half, cut):
    """The seven corners, the two of the cut first. Flats face 0, 60, 120 ... degrees; the cut faces 90."""
    c = half * 2 / S3
    w = (c - cut) * S3
    return [(w, cut), (-w, cut)] + [(c * math.cos(math.radians(a)), c * math.sin(math.radians(a))) for a in (150, 210, 270, 330, 30)]


def keyed(half, r0, r1, cut=None, rnd=0.0):
    """The module's outline as a prism. Without `cut` it is moved by the same amount all round."""
    cut = KEY + half - HALF if cut is None else cut
    v, w = corners(half, cut), cq.Workplane("XY", origin=(0, 0, r0))
    if not rnd:
        return w.polyline(v).close().extrude(r1 - r0)
    t = rnd * math.tan(math.radians(30))
    w = w.moveTo(*v[0]).lineTo(*v[1])
    for i in range(2, 7):
        p, a, b = np.array(v[i]), np.array(v[i - 1]), np.array(v[(i + 1) % 7])
        w = w.lineTo(*(p + UN(a - p) * t)).threePointArc(tuple(p * (1 - (rnd * 2 / S3 - rnd) / np.linalg.norm(p))), tuple(p + UN(b - p) * t))
    return w.close().extrude(r1 - r0)


def box(x0, x1, y0, y1, r0, r1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, r1 - r0, centered=False).translate((x0, y0, r0))


def cyl(d, r0, r1, x=0.0, y=0.0):
    return cq.Workplane("XY", origin=(x, y, r0)).circle(d / 2).extrude(r1 - r0)


def cone(d0, d1, r0, r1, x=0.0, y=0.0):
    return cq.Workplane("XY", origin=(x, y, r0)).circle(d0 / 2).workplane(offset=r1 - r0).circle(d1 / 2).loft()


def prof(points, half):
    """Profile in (x, r), carried from y = -half to +half."""
    return cq.Workplane("XZ", origin=(0, half, 0)).polyline(points).close().extrude(2 * half)


def both(w):
    return w.union(w.rotate((0, 0, 0), (0, 0, 1), 180))


def union(a):
    out = a[0]
    for x in a[1:]:
        out = out.union(x)
    return out


def bundle(vs):
    return cq.Workplane(obj=cq.Compound.makeCompound([v.val() for v in vs]))


# ── the catch leaf: unit-load method of module/geometry.ts ───────────────────────────────────────────────────────────
def leaf(name):
    root, tip, _, E, _ = LEAVES[name]
    L, h = ROOT - CAPR, ROOT - HOOKR
    t = lambda s: root + (tip - root) * s / L
    inertia = lambda s: LEAFW * t(s) ** 3 / 12

    def flex(at, read):
        m = min(at, read)
        s = (np.arange(4000) + 0.5) / 4000 * m
        return float(np.mean((at - s) * (read - s) / (E * inertia(s))) * m)

    out, a = HOOK_OUT - HALF, math.radians(LEAD)
    F = (out + 0.05) / flex(L, h)
    snap = (out - (LEDGE - HALF)) / flex(h, h)
    rs = np.linspace(CAPR, ROOT, 60)
    vs = np.array([F * flex(L, max(1e-6, ROOT - r)) for r in rs])
    s = np.linspace(0, L, 400)
    return {"squeezeN": F, "capMoves": F * flex(L, L), "strainPct": 100 * float(np.max(F * (L - s) * t(s) / 2 / (E * inertia(s)))), "bucklesN": math.pi ** 2 * 1800 * (E / E_POM) * inertia(h / 2) / (4 * h * h),
            "pressBothN": 2 * snap * (math.tan(a) + MU) / (1 - MU * math.tan(a)), "travel": lambda r: float(np.interp(r, rs, vs)) if r < ROOT else 0.0, "t": lambda r: t(min(L, max(0, ROOT - r)))}


LEAF_SCREWS = [(20.1, 3.6), (20.1, -3.6)]  # T


def leaf_part(name, squeezed=False):
    m, front = leaf(name), -LEAVES[name][2]
    v = m["travel"] if squeezed else (lambda r: 0.0)
    ht = HOOKR + HOOKTIP
    top = ht + (HOOK_OUT - LEAF_OUT) / math.tan(math.radians(LEAD))
    p = [(LEAF_OUT - v(r), r) for r in (ROOT, 10, 8, top)] + [(HOOK_OUT - v(ht), ht), (HOOK_OUT - v(HOOKR), HOOKR)]
    p += [(LEAF_OUT - v(r), r) for r in (HOOKR, 2, 0.05)] + [(HALF - v(0), 0), (HALF - v(front), front), (HALF - 2 - v(front), front), (HALF - 2 - v(-0.3), -0.3)]
    p += [(LEAF_OUT - m["t"](r) - v(r), r) for r in (-0.3, 0.5, 1, 2, 3.5, 5, 7, 9, 10.5)] + [(LEAF_OUT - LEAVES[name][0], ROOT)]
    p += [(18.7, ROOT), (18.7, 13.65), (22.0, 13.65), (22.0, 11.9), (LEAF_OUT, 11.9)]
    w = prof(p, LEAFW / 2)
    for x, y in LEAF_SCREWS:
        w = w.cut(cyl(1.3, 11.7, 13.7, x, y))
    return w


# ── module side ──────────────────────────────────────────────────────────────────────────────────────────────────────
RECESS = 0.15  # T: the pad plate is 0.4 thick and must stand 0.25 proud
CORD = [(0, 13), (0, -13)]  # T


def catch_seats(b):
    """Slots, inner walls and feet for the two leaves. The outer face of each inner wall is that of the real window skirt and module wall."""
    b = b.cut(both(box(19.2, 24, -6.5, 6.5, -3, ROOT)))
    side = prof([(19.2, 0), (SKIRT_OUT, 0), (SKIRT_OUT, 3.2), (WALL_FOOT, 3.2), (WALL_TOP, 8.6), (WALL_TOP, ROOT), (19.2, ROOT)], 7.7)
    cheek = box(19.2, 24, 6.5, 7.7, 0, ROOT)
    foot = box(17.9, LEAF_OUT, -7.7, 7.7, ROOT, BACK)
    b = b.union(both(side.union(cheek).union(cheek.mirror("XZ")).union(foot)).intersect(keyed(HALF, FACE, BACK, rnd=ROUND)))
    b = b.cut(both(box(18.65, 24, -6.05, 6.05, ROOT - 0.01, 13.7)))
    for x, y in LEAF_SCREWS:
        b = b.cut(both(cyl(1.8, 13, 15, x, y).union(cone(1.8, 3.2, 13.8, 14.5, x, y)).union(cyl(3.2, 14.5, 15.5, x, y))))
    return b


def body():
    """The dummy module, open at the front for the ballast. Outline, border, catches, back and pad place are the real ones; the inside is not."""
    b = keyed(HALF, FACE, BACK, rnd=ROUND).cut(keyed(20, -2, 1.5)).cut(keyed(18.5, 1, 4)).cut(keyed(21, 3, BACK - 2))
    b = catch_seats(b).cut(cyl(15, 10, 20))  # the cap's sleeve is 14 across and slides in the hole
    return b.cut(box(10.8, 19.2, -9.1, 9.1, BACK - RECESS, 20))


def face_plate():
    """Stands for the window. The post is glued into its ring; a cord goes through its two holes for the pull test."""
    p = keyed(19.85, 0, 1.5).cut(both(box(19.05, 25, -7.9, 7.9, -1, 3)))
    a = I["heatPost"]["startsAtR"]
    p = p.union(cyl(15.6, 1.4, a + 3).cut(cyl(POST + 0.3, a, a + 4)))
    for x, y in CORD:
        p = p.cut(cyl(3, -1, 3, x, y))
    return p


def blank():
    """A one-piece blank: same outline, border and catches, nothing inside."""
    return catch_seats(keyed(HALF, FACE, BACK, rnd=ROUND).cut(keyed(20, -2, 0)).cut(keyed(21, 1.2, 20)))


def pad_plate():
    """0.4 board with copper over its whole outer face; the hole leaves room for the seat pad, which lies 0.15 deeper."""
    return box(10.95, 18.5, -8.95, 8.95, BACK - RECESS, PADS).cut(cyl(2.4, 0, 20, *SEAT))


def seat_disc():
    return cyl(2.0, BACK - RECESS, SEATPAD, *SEAT)


POST0 = I["heatPost"]["startsAtR"]
POST1 = POST0 + I["heatPost"]["postLength"]  # 18.6
STOP, BORE_TO = 17.4, 8.0  # T: stop pins; bottom of the bore for a plain coil spring


def post():
    """12 across. T: a 6.6 bore for a stock spring, in place of the special ring spring, and two short stop pins in place of one long pin."""
    p = cyl(POST, POST0, POST1).cut(cyl(6.6, BORE_TO, 30))
    return p.cut(both(cq.Workplane("YZ", origin=(4.1, 0, STOP)).circle(0.5).extrude(10)))


def stop_pins():
    return bundle([w for w in (cq.Workplane("YZ", origin=(4.1, 0, STOP)).circle(0.5).extrude(2.8),)] + [cq.Workplane("YZ", origin=(-6.9, 0, STOP)).circle(0.5).extrude(2.8)])


def cap(bore):
    top = I["heatPost"]["capTopAtR"]
    c = cyl(14, top - 6.4, top).union(cyl(CAP, top - 1, top)).cut(cyl(bore, 0, top - 1))
    lo, hi = STOP - I["heatPost"]["capTravelOut"], STOP + I["heatPost"]["capTravelIn"]
    slot = box(-9, 9, -0.6, 0.6, lo, hi)
    for r in (lo, hi):
        slot = slot.union(cq.Workplane("YZ", origin=(-9, 0, r)).circle(0.6).extrude(18))
    return c.cut(slot.intersect(cyl(16, 0, top - 1.2)))


def soft_pad():
    return cyl(CAP, SHELL - I["heatPost"]["capPad"], SHELL)


# ── socket side ──────────────────────────────────────────────────────────────────────────────────────────────────────
CARRIER_SCREWS, BRIDGE_SCREWS = [(15, 13.5), (15, -13.5)], [(-14, 9), (-14, -9)]  # T
pocket = lambda r0, r1, more=0.0: keyed(PHALF + more, r0, r1, PKEY + more)


def frame():
    wall, skin = keyed(PHALF + WALL, MOUTH, FOUT), keyed(PHALF + 6, MOUTH, MOUTH + 1.6)
    solid = [place(wall, s) for s in SOCK] + [place(skin, s) for s in SOCK]
    for i, j in ((0, 1), (1, 2)):  # solid webs between neighbours
        w = keyed(PHALF + 6, MOUTH, 12)
        solid.append(place(w, SOCK[i]).intersect(place(w, SOCK[j])))
    feet, z = foot_points()
    ring = cq.Workplane("XY", origin=(0, 0, z)).polyline([tuple(p[:2]) for p in feet]).close()
    ring = ring.offset2D(4.5).extrude(4).cut(cq.Workplane("XY", origin=(0, 0, z - 1)).polyline([tuple(p[:2]) for p in feet]).close().offset2D(-4.5).extrude(9))
    solid += [ring] + [cq.Workplane("XY", origin=(p[0], p[1], z)).circle(4.0).extrude(p[2] - z) for p in feet]
    f = union(solid)
    ledge = both(prof([(LEDGE, MOUTH), (PHALF + 0.5, MOUTH), (PHALF + 0.5, HOOKR), (LEDGE, HOOKR)], 6.6))
    for s in SOCK:
        c = pocket(-25, FIN).union(cyl(HOLE, 10, 27)).union(box(OPEN[0], OPEN[1], -OPEN[2], OPEN[2], 10, 27)).union(box(-18.5, 21, -17, 17, FOUT, 25))
        for x, y in CARRIER_SCREWS + BRIDGE_SCREWS:
            c = c.union(cyl(2.3, 10, 27, x, y)).union(cone(4.4, 2.3, FIN - 0.001, FIN + 1.05, x, y))
        f = f.cut(place(c, s))
    for s in SOCK:
        rec = prof([(HALF, HOOKR), (PHALF + 0.65, HOOKR), (PHALF + 0.65, 5.9), (PHALF, 6.5), (HALF, 6.5)], 6.6)
        d = I["key"]["dotForTheFinger"]
        f = f.union(place(ledge, s)).cut(place(both(rec), s)).union(place(cyl(d["across"], MOUTH - d["high"], MOUTH + 0.5, 0, d["onFrameSkinAtX"] + 0.4), s))
    return f


def foot_points():
    """Six legs under outer corners. T: the ring stands 3 below the deepest landing bridge."""
    q = [(s, *c) for s in SOCK for c in corners(PHALF + 1.6, PKEY + 1.6)]
    p = np.array([pt(s, x, y, 7) for s, x, y in q])
    from scipy.spatial import ConvexHull

    h = [int(i) for i in ConvexHull(p[:, :2]).vertices]
    while len(h) > 6:  # drop the leg that stands closest to its neighbours
        k = min(range(len(h)), key=lambda i: np.linalg.norm(p[h[i], :2] - p[h[i - 1], :2]) + np.linalg.norm(p[h[i], :2] - p[h[(i + 1) % len(h)], :2]))
        h.pop(k)
    low = min(pt(s, 12 * math.cos(a), 12 * math.sin(a), SHELL + 3)[2] for s in SOCK for a in np.linspace(0, 6.28, 24))
    return p[h], round(low - 3, 1)


def carrier():
    """Holds the 20 contacts. It sits 0.5 too far in, and 0.1 sheets under it set the contact travel from 1.31 down to 0.31."""
    c = box(10.2, 20.6, -16.5, 16.5, FOUT, FOUT + 1.7).cut(cyl(HOLE + 0.6, 0, 40)).union(box(OPEN[0] + 0.25, OPEN[1] - 0.25, -OPEN[2] + 0.25, OPEN[2] - 0.25, FOUT - SHIMS, FOUT + 1.7))
    for x, y in PINS:
        c = c.cut(cyl(1.8, 0, 40, x, y))
    for x, y in CARRIER_SCREWS:
        c = c.cut(cyl(2.4, 0, 40, x, y))
    return c


def shim():
    s = box(10.2, 20.6, -16.5, 16.5, FOUT, FOUT + 0.1).cut(cyl(HOLE + 0.6, 0, 40)).cut(box(OPEN[0], OPEN[1], -OPEN[2], OPEN[2], 0, 40)).cut(box(5, OPEN[0] + 1, -OPEN[2], OPEN[2], 0, 40))
    for x, y in CARRIER_SCREWS:
        s = s.cut(cyl(2.4, 0, 40, x, y))
    return s


def contacts(tip=None):
    """Envelopes of the 20 pins, at their working height, or all at one height."""
    out = []
    for p in PINS:
        t = tip if tip is not None else SEATPAD if p == SEAT else PADS
        out.append(cyl(1.0, t, FOUT, *p).union(cyl(1.98, FOUT - 0.76, FOUT, *p)).union(cyl(1.7, FOUT, FOUT + PIN_BELOW, *p)))
    return bundle(out)


WITNESS = TIP - 1.0  # T: the inked face stands 1.0 before the free pin tips


def witness():
    c = box(10.2, 20.6, -16.5, 16.5, FOUT, FOUT + 1.7).cut(cyl(HOLE + 0.6, 0, 40)).union(box(OPEN[0] + 0.25, OPEN[1] - 0.25, -OPEN[2] + 0.25, OPEN[2] - 0.25, WITNESS, FOUT + 1.7))
    c = c.cut(box(OPEN[0] + 1.75, OPEN[1] - 1.75, -OPEN[2] + 1.75, OPEN[2] - 1.75, WITNESS + 1.5, 40))
    for x, y in CARRIER_SCREWS:
        c = c.cut(cyl(2.4, 0, 40, x, y))
    return c


def bridge():
    """Stands for the inside of the shell behind one socket: a flat face at r = 21.5, open toward the contacts."""
    b = box(-18, -10.2, -12.8, 12.8, FOUT, FOUT + 2).cut(cyl(HOLE + 0.6, 0, 40)).union(box(-18, -16, -12.8, 12.8, FOUT, SHELL + 3)).union(cyl(24, SHELL, SHELL + 3)).union(box(-18, 0, -12.8, 12.8, SHELL, SHELL + 3))
    for x, y in BRIDGE_SCREWS:
        b = b.cut(cyl(2.4, 0, 40, x, y).union(cyl(5.5, FOUT + 2, 40, x, y)))
    return b


# ── gauges ───────────────────────────────────────────────────────────────────────────────────────────────────────────
def plug():
    """The largest module the drawing allows, and 0.05 a side more. It must drop to the floor of every pocket."""
    return keyed(HALF + 0.1, FACE, BACK, KEY + 0.1, rnd=0.3).cut(keyed(HALF - 2, FACE - 1, BACK - 2)).cut(cyl(26, 0, 20))


def room_gauge():
    """A strip 14 wide: 2.5 thick at one end, 0.9 at the other."""
    w = I["catches"]["fingerRoomToNextModuleAtR3p5"]
    return box(0, 34, 0, w["over"], 0, w["wanted"]).union(box(33, 44, 0, w["over"], 0, 0.9))


def old40():
    """Outline of the 40 mm module, 14 deep, as a hollow puck. The cut corner stands 20.6 from the middle."""
    return keyed(20, FACE, BACK, 20.6, rnd=ROUND).cut(keyed(18.6, 0.5, 20, 19.2))
