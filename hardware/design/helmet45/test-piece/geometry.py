"""Sizes, socket places and solids of the 45 mm test piece with the tool catch. make.py writes the files, checks.py tests them.

Every size of the module and its socket is read from ../module/interface.json; the three places from ../structure/layout45.json.
The catch is read from catchSizes in ../module/module.json. A size marked D comes from ../module/geometry.ts, which neither file repeats. T is chosen here, for the test piece only (J).

FRAME OF ONE MODULE, right-handed: x toward the contacts, y toward the cut corner, z = r, the depth away from the head.
interface.json lists points as (toward the cut corner, toward the contacts), so its (a, b) is (b, a) here. No mirror image is made: see handed().
The test piece stands head side up. finger.py holds the piece with the finger catch. Units mm, N, g.
"""
import json
import math
import os

import cadquery as cq
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
load = lambda *p: json.load(open(os.path.join(HERE, "..", *p)))
I, LAYOUT, MODULE = load("module", "interface.json"), load("structure", "layout45.json"), load("module", "module.json")
K = MODULE["catchSizes"]
assert I["version"].startswith("4.2"), "interface.json has changed: read it again"
IDS = (27, 25, 30)  # named by the structure session: 25 has the least room for the tool; all three are neighbours of each other
S3, HALF, KEY = math.sqrt(3), I["outline"]["acrossFlats"] / 2, I["key"]["cutFromMiddle"]
PHALF, PKEY = I["pocket"]["insideAcrossFlats"] / 2, I["key"]["pocketFromMiddle"]
FACE, BACK, PLAY = I["depth"]["faceOfBorderAtR"], I["depth"]["back"], I["depth"]["playOnHooks"]
MOUTH, HOOKR = I["pocket"]["mouthAtR"], I["catches"]["hookFaceAtR"]
FIN, FOUT = I["depth"]["floor"]  # 14.85, 16.35
assert abs(FIN - BACK - PLAY) < 1e-9
SHELL = I["heatPost"]["pressesOnShellInsideAtR"]  # 21.5
HOOK_OUT, LEDGE = HALF + I["catches"]["hookStandsOut"], I["pocket"]["ledge"]["atY"]
PADS = BACK + I["contacts"]["padsProudOfBack"]  # 15.0
SEATPAD = PADS - I["contacts"]["seat"]["padSetBack"]
TIP = FOUT - I["contacts"]["pinHeightAboveBoard"]  # 14.19, free pin tips
PINS = [(p["y"], p["x"]) for p in I["contacts"]["pads"]]
SEAT = (I["contacts"]["seat"]["y"], I["contacts"]["seat"]["x"])
RETURN = (I["contacts"]["seatReturn"]["y"], I["contacts"]["seatReturn"]["x"])
HOLE, POST, CAP = I["heatPost"]["holeInFrameAndControllerBoard"], I["heatPost"]["post"], I["heatPost"]["cap"]
OPEN = (*I["backFloor"]["openingOverContacts"]["y"], I["backFloor"]["openingOverContacts"]["x"][1])  # x0, x1, half length
LEAFW, ROOT, WALL_OUT, WALL_IN = K["leafW"], K["rootR"], 20.15, 19.35  # the module's own wall behind the leaf, 0.8 thick: D
assert abs(K["hookTip"] - HOOK_OUT) < 1e-9 and K["hookR"] == HOOKR and K["ledge"] == LEDGE and K["pocket"] == PHALF, "module.json and interface.json disagree"
PIN_BELOW, STROKE = 3.05, 1.27  # D
WALL, ROUND, SHIMS = 1.6, I["outline"]["otherCornersRoundedAtMost"], 0.5  # T: frame wall outward of the pocket; shims under the carrier when it stands as drawn
E_POM, E_PA = 2600.0, 1700.0  # MPa, as geometry.ts and the 40 mm test piece
DENS = {"PA12": 1.01, "Resin": 1.18, "POM": 1.41, "Al": 2.70, "FR4": 1.85, "steel": 7.85, "316": 7.98}
# T: a 0.4 tip and nose cannot be printed, so the printed leaf is thicker there and thinner at its foot. root, tip, nose front, nose thickness, stiffness, least wall
LEAVES = {"leaf-printed": (1.0, 0.72, 5.35, 0.75, E_PA, 0.7), "leaf-acetal": (K["root"], K["tip"], K["noseR"], K["noseOut"] - K["noseIn"], E_POM, 0.2)}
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


# ── the catch leaf: the method of bend() and fold() in module/geometry.ts ────────────────────────────────────────────
def leaf_t(name, d):
    """Thickness at a distance d from the foot."""
    return LEAVES[name][0] + (LEAVES[name][1] - LEAVES[name][0]) * d / (ROOT - HOOKR)


def bend(name, at, reads, n=2000):
    """Movement at each distance in `reads`, and the largest strain, for 1 N at the distance `at`."""
    s, ds = (np.arange(n) + 0.5) * at / n, at / n
    t = leaf_t(name, s)
    k = (at - s) / (LEAVES[name][4] * LEAFW * t ** 3 / 12)
    return [float(np.sum(k * np.clip(r - s, 0, None)) * ds) for r in reads], float(np.max(k * t / 2))


def fold(name, soft=1.0):
    """Load along the leaf at which it folds, foot held and tip free."""
    n, L = 1000, ROOT - HOOKR
    ds = L / n
    c = 1 / (LEAVES[name][4] * soft * LEAFW * leaf_t(name, (np.arange(n) + 0.5) * ds) ** 3 / 12)

    def goes(P):
        u, v = 1.0, 0.0
        for x in c:
            v -= P * u * x * ds
            u += v * ds
            if u <= 0:
                return True
        return False

    a, b = 0.0, 1000.0
    for _ in range(24):
        a, b = (a, (a + b) / 2) if goes((a + b) / 2) else ((a + b) / 2, b)
    return a


def leaf(name, thick=None):
    """The leaf opened by a tool of this thickness that lies on the pocket wall."""
    thick, L, h = thick or K["blade"], ROOT - K["ridgeR"], ROOT - HOOKR
    (ridge, hook), strain = bend(name, L, [L, h])
    move = K["ridge"] - (PHALF - thick)
    F = move / ridge
    (snap,), _ = bend(name, h, [h])
    rs = np.linspace(4.9, ROOT, 80)
    vs = np.array(bend(name, L, ROOT - rs)[0]) * F
    return {"ridgeMoves": move, "forceN": F, "strainPct": 100 * F * strain, "hookMoves": F * hook, "hookClears": F * hook - (HOOK_OUT - LEDGE), 
            "foldsAtN": fold(name), "foldsSlowlyAtN": fold(name, 1800 / E_POM), "snapEachN": (HOOK_OUT - LEDGE) / snap, "travel": lambda r: float(np.interp(r, rs, vs)) if r < ROOT else 0.0}


def swap(name, mu):
    """Largest push on the U tool, and push past both hooks, at this friction: the method of ../easy-swap. The blade's back rubs on the wall, and its nib lifts the ridge a little further."""
    m = leaf(name)
    w = lambda deg: (math.tan(math.radians(deg)) + mu) / (1 - mu * math.tan(math.radians(deg)))
    return {"letGo": round(2 * m["forceN"] * (1 + K["nib"] / m["ridgeMoves"]) * (w(K["rampDeg"]) + mu), 1), "pastTheHooks": round(2 * m["snapEachN"] * max((1 - K["hookSlope"] / (HOOK_OUT - LEDGE)) * w(K["leadDeg"]), w(math.degrees(math.atan(K["hookSlope"] / K["hookLand"])))), 1)}


HOOK_IN = K["hookIn"]
LEAF_SCREWS = [(20.1, 4.2), (20.1, -4.2)]  # T: the real leaf is glued or clipped in; here two screws M1.6 hold it, so that it can be changed


def leaf_part(name, opened=False, thick=None):
    m, (root, tip, noseR, noseT, _, _) = leaf(name, thick), LEAVES[name]
    v = m["travel"] if opened else (lambda r: 0.0)
    out, slope = K["leafOut"], (K["ridge"] - K["noseOut"]) / (K["ridgeR"] - K["noseR"])
    front = lambda r: K["noseOut"] + (r - K["noseR"]) * slope  # the slanted nose
    inner = lambda r: out - leaf_t(name, ROOT - r)
    M = lambda pts: [(x - v(r), r) for x, r in pts]
    rs = [11.5, 11, 10.5, 10, 9.5, 9, 8.5, 8, 7.5, 7, 6.6] if opened else [9]
    at = K["noseR"] + (out - K["noseOut"]) / slope  # where the nose meets the leaf's outer face
    base = M([(front(noseR), noseR), (out, at)] + [(out, r) for r in rs[::-1]] + [(out, ROOT)]) + [(out, 13.65), (18.7, 13.65), (18.7, ROOT)]
    base += M([(inner(ROOT), ROOT)] + [(inner(r), r) for r in rs] + [(inner(HOOKR + 0.2), HOOKR + 0.2), (front(noseR) - noseT, noseR)])
    w = prof(base, LEAFW / 2)
    top = HOOK_OUT - K["hookSlope"]  # the hook's tip slopes back, because an open hook leans
    end = HOOKR + K["hookLand"] + (top - out) / math.tan(math.radians(K["leadDeg"]))
    x0 = out - 0.25
    hook = prof(M([(x0, HOOKR), (HOOK_OUT, HOOKR), (top, HOOKR + K["hookLand"]), (out, end), (x0, end)]), LEAFW / 2).cut(box(15, 30, -HOOK_IN, HOOK_IN, 0, 20))
    ridge = prof(M([(x0, front_r(x0, slope)), (K["ridge"], K["ridgeR"]), (K["ridge"], K["ridgeR"] + 0.1), (out, K["ridgeR"] + 0.2), (x0, K["ridgeR"] + 0.2)]), RIDGEW / 2)
    w = w.union(hook).union(ridge)
    for x, y in LEAF_SCREWS:
        w = w.cut(cyl(1.3, ROOT - 0.1, 14, x, y))
    return w


front_r = lambda x, slope: K["noseR"] + (x - K["noseOut"]) / slope
RIDGEW = 5  # D, from the mass line of module/geometry.ts


# ── module side ──────────────────────────────────────────────────────────────────────────────────────────────────────
RECESS = 0.15  # T: the pad plate is 0.4 thick and must stand 0.25 proud
CORD = [(0, 13), (0, -13)]  # T


def catch_seats(b, r0=1.5):
    """Slots, the wall behind each leaf, the space for dirt and the leaf's foot, as in the real module. The space is 17 wide, so 1.5 stays open at each end of the leaf (T)."""
    k = K
    solid = box(WALL_IN, 24, -9.3, 9.3, r0, BACK).union(box(17.9, 24, -9.3, 9.3, ROOT, BACK))
    b = b.union(both(solid).intersect(keyed(HALF, FACE, BACK, rnd=ROUND)))
    cuts = box(WALL_OUT, 24, -8.5, 8.5, k["slotEnd"], ROOT).union(box(18.65, 24, -7.05, 7.05, ROOT - 0.001, 13.7))
    cuts = cuts.union(box(k["slotTo"], 24, -k["slotWide"] / 2, k["slotWide"] / 2, -3, k["slotEnd"] + 0.01)).union(box(k["slotTo"] - k["nibGroove"], 24, -k["nibGrooveWide"] / 2, k["nibGrooveWide"] / 2, -3, k["slotEnd"] + 0.01))
    for x, y in LEAF_SCREWS:
        cuts = cuts.union(cyl(1.8, 13, 15, x, y)).union(cone(1.8, 3.2, 13.8, 14.5, x, y)).union(cyl(3.2, 14.5, 15.5, x, y))
    return b.cut(both(cuts))


def body():
    """The dummy module, open at the front for the ballast. Outline, border, catches, back and pad place are the real ones; the inside is not."""
    b = keyed(HALF, FACE, BACK, rnd=ROUND).cut(keyed(20, -2, 1.5)).cut(keyed(18.5, 1, 4)).cut(keyed(21, 3, BACK - 2))
    b = catch_seats(b).cut(cyl(15, 10, 20))  # the cap's sleeve is 14 across and slides in the hole
    return b.cut(box(10.8, 19.2, -9.1, 9.1, BACK - RECESS, 20))


def face_plate():
    """Stands for the window. The post is glued into its ring; a cord goes through its two holes for the pull test."""
    p = keyed(19.85, 0, 1.5)
    a = I["heatPost"]["startsAtR"]
    p = p.union(cyl(15.6, 1.4, a + 3).cut(cyl(POST + 0.3, a, a + 4)))
    for x, y in CORD:
        p = p.cut(cyl(3, -1, 3, x, y))
    return p


def blank():
    """A one-piece blank: same outline, border and catches, nothing inside."""
    return catch_seats(keyed(HALF, FACE, BACK, rnd=ROUND).cut(keyed(20, -2, 0)).cut(keyed(21, 1.2, 20)), 0.0)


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


def catch_wall(half, wall):
    """Outside of the wall at one catch flat as interface.json gives it: 0.7, and 1.5 beside the hooks, so 0.85 behind the recess."""
    p, x = I["pocket"], PHALF + I["pocket"]["wall"]
    t, (r0, r1), end = x + p["wallThickerAtHooksBy"], p["wallThickerAtHooksR"], p["thickeningEndsAtR"]
    return wall.cut(both(prof([(t, r0), (t, r1), (x, end), (x, FIN - 0.6), (40, FIN - 0.6), (40, r0)], half)))


def ledges():
    """What the hooks rest on, open in the middle for the tool."""
    g = I["pocket"]["ledge"]
    return both(prof([(LEDGE, g["r"][0]), (PHALF + 0.3, g["r"][0]), (PHALF + 0.3, g["r"][1]), (LEDGE, g["r"][1])], g["wide"] / 2).cut(box(15, 30, -g["openInTheMiddle"] / 2, g["openInTheMiddle"] / 2, 0, 20)))


def recesses():
    q, m = I["pocket"]["hookRecess"], I["pocket"]["ledge"]["openInTheMiddle"] / 2
    return both(prof([(HALF, q["r"][0]), (q["atY"], q["r"][0]), (q["atY"], q["r"][1]), (PHALF, q["slopesBackToWallAtR"]), (HALF, q["slopesBackToWallAtR"])], q["wide"] / 2).cut(box(15, 30, -m, m, 0, 20)))


def dot():
    d = I["key"]["dotForTheFinger"]
    return cyl(d["across"], MOUTH - d["high"], MOUTH + 0.5, 0, d["onFrameSkinAtX"])


def socket_cut():
    c = pocket(-25, FIN).union(cyl(HOLE, 10, 27)).union(box(OPEN[0], OPEN[1], -OPEN[2], OPEN[2], 10, 27)).union(box(-18.5, 21, -17, 17, FOUT, 25))
    for x, y in CARRIER_SCREWS + BRIDGE_SCREWS:
        c = c.union(cyl(2.3, 10, 27, x, y)).union(cone(4.4, 2.3, FIN - 0.001, FIN + 1.05, x, y))
    return c


CATCH_WALL = 9.3  # T: half width of the true thin wall; the other flats stay 1.6 thick


def frame():
    wall, skin = catch_wall(CATCH_WALL, keyed(PHALF + WALL, MOUTH, FOUT)), keyed(PHALF + 6, MOUTH, MOUTH + 1.6)
    solid = [place(wall, s) for s in SOCK] + [place(skin, s) for s in SOCK]
    feet, z = foot_points()
    ring = cq.Workplane("XY", origin=(0, 0, z)).polyline([tuple(p[:2]) for p in feet]).close()
    ring = ring.offset2D(4.5).extrude(4).cut(cq.Workplane("XY", origin=(0, 0, z - 1)).polyline([tuple(p[:2]) for p in feet]).close().offset2D(-4.5).extrude(9))
    solid += [ring] + [cq.Workplane("XY", origin=(p[0], p[1], z)).circle(4.0).extrude(p[2] - z) for p in feet]
    f = union(solid)
    for s in SOCK:
        f = f.cut(place(socket_cut(), s))
    for s in SOCK:
        f = f.union(place(ledges(), s)).cut(place(recesses(), s)).union(place(dot(), s))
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


def old40():
    """Outline of the 40 mm module, 14 deep, as a hollow puck. The cut corner stands 20.6 from the middle."""
    return keyed(20, FACE, BACK, 20.6, rnd=ROUND).cut(keyed(18.6, 0.5, 20, 19.2))


# ── the tool ─────────────────────────────────────────────────────────────────────────────────────────────────────────
TOOL = I["tool"]
OUTER = TOOL["outerFacesApart"] / 2  # 22.75
HANDLE0, HANDLE1, EMBED = TOOL["handle"]["fromR"], TOOL["handle"]["toR"], -24.0  # EMBED, T: how far the blade reaches into the handle
BLADE_SCREW = -17.0  # T: one M2 screw through each blade into the handle


def blade_t(r):
    """Thickness of the blade's middle behind the nib: one slope to the end, as bladeAt() in module/geometry.ts."""
    return K["blade"] + K["nib"] - max(0, r - K["nibR"][1]) * math.tan(math.radians(K["rampDeg"]))


TRIAL_END = math.floor(20 * (K["nibR"][1] + (K["blade"] + K["nib"] - 0.5) / math.tan(math.radians(K["rampDeg"])))) / 20  # T: the printed tool ends where its tip is 0.5 thick; a printer cannot make the rest


def blade(out=OUTER, trial=False):
    """One blade, the profile of toolSheet() in module/drawings.ts. trial: for the one-piece printed tool, thick down to the step."""
    k, i, y = K, out - K["blade"], K["bladeWide"] / 2
    end = TRIAL_END if trial else k["bladeEnd"]
    p = [(out, HANDLE0 if trial else EMBED), (out, end), (out - blade_t(end), end), (i, k["fullTo"]), (i, 5), (out - k["shank"], 4.2), (out - k["shank"], -1), (20, -1)]
    p += [(20, HANDLE0)] if trial else [(20, -2.2), (out - k["shank"], -2.2), (out - k["shank"], EMBED)]
    n0, n1 = k["nibR"]
    b = prof(p, y).union(prof([(i + 0.1, n0), (i - k["nib"], n0), (i - k["nib"], n1), (i, k["fullTo"]), (i + 0.1, k["fullTo"])], k["nibWide"] / 2))
    for s in (1, -1):
        b = b.cut(cq.Workplane("YZ", origin=(15, 0, 0)).polyline([(s * y, end - 0.6), (s * 1.9, end), (s * 1.9, end + 1), (s * 3, end + 1), (s * 3, end - 0.6)]).close().extrude(10))
    return b if trial else b.cut(cq.Workplane("YZ", origin=(15, 0, BLADE_SCREW)).circle(1.1).extrude(10))


def handle_block():
    x, y = 22.8, TOOL["handle"]["wide"] / 2
    p = [(-x, HANDLE0), (x, HANDLE0), (x, -23), (19, HANDLE1), (-19, HANDLE1), (-x, -23)]
    h = prof(p, y).intersect(cq.Workplane("YZ", origin=(-30, 0, 0)).polyline([(-y, HANDLE0), (y, HANDLE0), (y, -23), (6, HANDLE1), (-6, HANDLE1), (-y, -23)]).close().extrude(60))
    return h.cut(cq.Workplane("XZ", origin=(0, 20, 0)).center(0, -22).circle(2).extrude(40))  # a cord hole


def tool_handle():
    """Two grooves, open to the outside, that take the blades; the blade's end rests on the groove's end, so the push does not load the glue."""
    g = box(OUTER - K["shank"] - 0.1, 24, -2.6, 2.6, EMBED - 0.05, HANDLE0 + 1)
    g = g.union(cq.Workplane("YZ", origin=(13, 0, BLADE_SCREW)).circle(0.8).extrude(10))
    return handle_block().cut(both(g))


def tool_trial():
    return handle_block().union(both(blade(trial=True)))


def key_blade(tipR):
    """A 0.9 mm hex key in the slot, flat on the pocket wall."""
    d = K["keyAF"]
    return cq.Workplane("XY", origin=(PHALF - d / 2, 0, -20)).transformed(rotate=(0, 0, 30)).polygon(6, d * 2 / S3).extrude(20 + tipR)


def tool_way():
    """All the space that one blade passes, from 14 in front of the window inward."""
    k, out = K, OUTER
    return box(out - k["blade"], out, -2.5, 2.5, -14, k["bladeEnd"]).union(box(out - k["blade"] - k["nib"], out, -k["nibWide"] / 2, k["nibWide"] / 2, -14, k["fullTo"]))


# ── for the bench step ───────────────────────────────────────────────────────────────────────────────────────────────
def pull_plate():
    """Glued on the window; a strong cord goes through the bar."""
    return cyl(36, -4, 0).union(box(-13, 13, -5, 5, -15, -3)).cut(cq.Workplane("XZ", origin=(0, 20, 0)).center(0, -9.5).circle(3.2).extrude(40))


def leaf_block():
    """A bar that fills the space behind one leaf, pushed in from its open end: a stand-in for packed dirt."""
    return box(WALL_OUT + 0.02, WALL_OUT + 1.6, -8, 8, 5.8, 7.2)
