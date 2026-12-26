"""Sizes, socket positions and solids of the three-socket test piece. Imported by test_piece.py.

Units mm. Each tile has its own frame: x runs along the pair of flats that carry the catches, contacts on +x; r (the local z)
is distance OUTWARD from the emitting face, as in structure.md. The test piece stands head side up, so r runs downward.
Every size marked J comes from structure.json; D from structure/drawings.ts; T is chosen here for the test piece only.
"""
import json
import math
import os

import cadquery as cq
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
DESIGN = os.path.join(HERE, "..", "..")


def load(*p):
    with open(os.path.join(DESIGN, *p)) as f:
        return json.load(f)


SJ = load("structure", "structure.json")
G = SJ["sizes"]
IDS = SJ["testPiece"]["sockets"]  # J: 9, 12, 19
BACK = G["window"] + G["body"]  # 14.75, J
PLAY = 0.1  # D: tile rests on its hooks 0.1 short of the floor
FLOOR_IN = BACK + PLAY  # 14.85
FLOOR_OUT = FLOOR_IN + G["floor"]  # 16.35
L3AT = BACK + G["floor"] + G["gap"]  # 21.5, inside of the shell
ROOT, CAPR, HOOKR = G["root"], G["cap"], G["hookR"]
LEAFL = ROOT - CAPR  # 12.1
SOURCES = SJ["tileBody"]["mustStayOutside"]["lightSources"]  # 17.85, J
DRIVER = SJ["tileBody"]["mustStayOutside"]["driverBoard"]  # 17.5, J
PLATE = SJ["tileBody"]["mustStayOutside"]["plate"]  # 16.5, J
HOOK_OUT = 20 + G["protrude"]  # 20.65
LEDGE = 20 + G["clearCatch"]  # 20.15
LEAF_OUT = 19.9  # D
LEAD = 35  # degrees from the tile axis: the angle structure.ts uses for the push-in force (its drawing shows about 51)
BZ = -1.0  # D: border stands 1.0 proud of the window
VARIANTS = {"soft": 1.0, "nominal": G["leafRoot"], "stiff": 1.5}  # leaf root thickness; nominal J, stiff from structure.md section 9, soft T
EPOM, BUCKLE_E, MU = 2600.0, 1800.0, 0.2  # as structure.ts
DENS = {"PA12": 1.01, "PBT": 1.53, "POM": 1.41, "Al": 2.70, "Si": 1.12, "PETG": 1.27, "FR4": 1.85, "steel": 7.85, "brass": 8.5}
S3 = math.sqrt(3)


# ── leaf mechanics, the unit-load method of structure.ts ──────────────────────────────────────────────────────────────
def leaf(root):
    h, w, tip = ROOT - HOOKR, G["leafW"], G["leafTop"]
    t = lambda s: root + (tip - root) * s / LEAFL
    inertia = lambda s: w * t(s) ** 3 / 12

    def flex(load_at, read_at):
        m = min(load_at, read_at)
        s = (np.arange(4000) + 0.5) / 4000 * m
        return float(np.mean((load_at - s) * (read_at - s) / (EPOM * inertia(s))) * m)

    force = (G["protrude"] + 0.05) / flex(LEAFL, h)
    s = np.linspace(0, LEAFL, 400)
    a = math.radians(LEAD)
    snap = (G["protrude"] - G["clearCatch"]) / flex(h, h)
    axial = lambda ang: 2 * snap * (math.tan(ang) + MU) / (1 - MU * math.tan(ang))
    rs = np.linspace(CAPR, ROOT, 60)
    vs = np.array([force * flex(LEAFL, max(1e-6, ROOT - r)) for r in rs])
    return {
        "root": root, "squeezeN": force, "capTravel": force * flex(LEAFL, LEAFL),
        "strainPct": 100 * float(np.max(force * (LEAFL - s) * t(s) / 2 / (EPOM * inertia(s)))),
        "bucklingN": math.pi ** 2 * BUCKLE_E * inertia(h / 2) / (4 * h * h),
        "insertN": axial(a) + 12.2, "insertDrawn51degN": axial(math.radians(51.3)) + 12.2,
        "travel": lambda r: float(np.interp(r, rs, vs)) if r < ROOT else 0.0, "t": lambda r: t(min(LEAFL, max(0, ROOT - r))),
    }


# ── sockets: matched to structure.ts, z up, then placed with the mean outward direction pointing down ─────────────────
def sockets():
    W = load("checks", "weight", "weight.json")["repacked"]["layout"]["sockets"]
    M = load("layout34", "np_socket_map_layout34.draft.json")["sockets"]
    flip = lambda v: np.array([v[0], v[1], -v[2]], float)
    out = []
    for i in IDS:
        m = next(s for s in M if s["id"] == i)
        p = np.array([m["xMm"], m["yMm"], m["zMm"]])
        w = min(W, key=lambda s: np.linalg.norm(np.array(s["p"]) - p))
        assert np.linalg.norm(np.array(w["p"]) - p) < 0.02, "socket files disagree"
        n, e = flip(w["n"]), flip(w["e"])
        n /= np.linalg.norm(n)
        e -= n * e.dot(n)
        e /= np.linalg.norm(e)
        b, a = np.cross(n, e), math.radians(60 * SJ["catchFlatOfSocket"][i - 1])
        out.append({"id": i, "p": flip(w["p"]), "n": n, "x": e * math.cos(a) + b * math.sin(a)})
    up = -sum(s["n"] for s in out)
    up /= np.linalg.norm(up)
    ex = out[0]["p"] - out[1]["p"]
    ex -= up * ex.dot(up)
    ex /= np.linalg.norm(ex)
    R, o = np.array([ex, np.cross(up, ex), up]), sum(s["p"] for s in out) / 3
    for s in out:
        s["P"], s["N"], s["X"] = R @ (s["p"] - o), R @ s["n"], R @ s["x"]
        s["Y"] = np.cross(s["N"], s["X"])
    return out


SOCK = sockets()


def loc(s, shift=0.0):
    """Tile frame to test-piece frame; shift moves the tile outward along its own axis."""
    q = s["P"] + s["N"] * shift
    return cq.Plane(origin=tuple(q), xDir=tuple(s["X"]), normal=tuple(s["N"])).location


def pt(s, x, y, r):
    return s["P"] + s["X"] * x + s["Y"] * y + s["N"] * r


# ── small helpers; every solid is built in the tile frame unless named otherwise ──────────────────────────────────────
def hexa(af, r0, r1):
    R = af / S3
    p = [(R * math.cos(math.radians(30 + 60 * k)), R * math.sin(math.radians(30 + 60 * k))) for k in range(6)]
    return cq.Workplane("XY", origin=(0, 0, r0)).polyline(p).close().extrude(r1 - r0)


def box(x0, x1, y0, y1, r0, r1):
    return cq.Workplane("XY").box(x1 - x0, y1 - y0, r1 - r0, centered=False).translate((x0, y0, r0))


def cyl(d, r0, r1, x=0.0, y=0.0):
    return cq.Workplane("XY", origin=(x, y, r0)).circle(d / 2).extrude(r1 - r0)


def cone(d0, d1, r0, r1, x, y):
    return cq.Workplane("XY", origin=(x, y, r0)).circle(d0 / 2).workplane(offset=r1 - r0).circle(d1 / 2).loft()


def prof(points, half):
    """Profile in (x, r), extruded over y = -half to +half."""
    return cq.Workplane("XZ", origin=(0, half, 0)).polyline(points).close().extrude(2 * half)


def both(w):
    return w.union(w.rotate((0, 0, 0), (0, 0, 1), 180))


CONTACTS = [(x, y) for x, n in ((9.96, 7), (12.5, 7), (15.04, 6)) for y in [(i - (n - 1) / 2) * 2.54 for i in range(n)]]  # J: 7 + 7 + 6, offset 12.5
SEAT = [CONTACTS[14], CONTACTS[19]]  # T: the two ends of the row of six; no document says which two
BOARD_SCREWS = [(12.5, 11.8), (12.5, -11.8), (-10.2, 10.2), (-10.2, -10.2)]  # T
LEAF_SCREWS = [(17.6, 3.6), (17.6, -3.6)]  # T
CSLOT = (8.2, 17.4, 9.4)  # T: x0, x1, half length of the floor opening over the contacts


# ── tile parts ────────────────────────────────────────────────────────────────────────────────────────────────────────
def leaf_part(root, squeezed=False):
    """One leaf cut from 12 mm acetal plate, foot included. The foot is T: structure.md does not draw how a leaf is held."""
    m = leaf(root)
    v = m["travel"] if squeezed else (lambda r: 0.0)
    hook_top = HOOKR + 1.1 + (HOOK_OUT - LEAF_OUT) / math.tan(math.radians(LEAD))
    rr = [ROOT, 10, 8, hook_top]
    pts = [(LEAF_OUT - v(r), r) for r in rr] + [(HOOK_OUT - v(HOOKR + 1.1), HOOKR + 1.1), (HOOK_OUT - v(HOOKR), HOOKR), (LEAF_OUT - v(HOOKR), HOOKR)]
    pts += [(LEAF_OUT - v(r), r) for r in (2, 0.05)] + [(20 - v(0), 0), (20 - v(-0.45), -0.45), (19.85 - v(-0.6), -0.6), (18.15 - v(-0.6), -0.6), (18 - v(-0.45), -0.45), (18 - v(-0.1), -0.1)]
    pts += [(LEAF_OUT - m["t"](r) - v(r), r) for r in (-0.1, 0.5, 1, 2, 3.5, 5, 7, 9, 10.5)] + [(LEAF_OUT - root, ROOT)]
    pts += [(16.4, ROOT), (16.4, 13.65), (19.5, 13.65), (19.5, 11.9), (LEAF_OUT, 11.9)]
    w = prof(pts, G["leafW"] / 2)
    for x, y in LEAF_SCREWS:
        w = w.cut(cyl(1.3, 11.7, 13.7, x, y))
    return w


def body(blank=False):
    """Tile body: 0.8 walls, 1.0 back, slotted at the leaves, two ribs at each. The blank uses 0.7 walls and an 0.8 face."""
    wall = 0.7 if blank else G["tileWall"]
    b = hexa(40, BZ, BACK).cut(hexa(40 - 2 * wall, 1.7, BACK - 1))
    if blank:
        b = b.cut(hexa(37.4, BZ, 0)).cut(hexa(40 - 2 * wall, 0.8, BACK)).union(hexa(40, 11.0, BACK).cut(hexa(36.4, 11.0, BACK)))
    else:
        b = b.cut(hexa(37.4, BZ, 0.9)).cut(hexa(35.8, 0.9, 1.7)).union(hexa(40, 11.0, BACK - 0.9).cut(hexa(36.4, 11.0, BACK - 0.9)))
    b = b.cut(both(box(17.5 if not blank else 17.9, 21, -6.5, 6.5, BZ - 1, ROOT)))  # room for the leaf
    if blank:
        side = prof([(16.95, 0), (17.65, 0), (18.3, 8.6), (18.3, ROOT), (17.6, ROOT), (17.6, 8.6), (16.95, 0.8)], 7.3)
        b = b.cut(both(box(16.95, 21, -6.5, 6.5, 0, ROOT)))
    else:
        side = prof([(17.15, 2.4), (17.95, 2.4), (18.3, 8.6), (18.3, ROOT), (17.5, ROOT), (17.5, 8.6)], 7.3)
    cheek = box(17.45, 19.5, 6.5, 7.3, 0.9 if not blank else 0, ROOT)
    cheek = cheek.union(cheek.mirror("XZ"))
    block = box(15.2, 19.9, -7.3, 7.3, ROOT, BACK if blank else BACK - 0.9)
    b = b.union(both(side.union(cheek).union(block)).intersect(hexa(40, BZ, BACK)))
    if not blank:
        ribs = box(8.4, 15.5, 3.6, 4.4, BACK - 3.5, BACK - 0.9)
        b = b.union(both(ribs.union(ribs.mirror("XZ"))))
        tray = box(-7.8, 7.8, 9.0, 16.8, 9.75, BACK - 0.9).cut(box(-7, 7, 9.8, 16, 9, BACK - 1))
        b = b.union(both(tray)).cut(cyl(16, 0, 20))  # ballast trays; hole for the cap
        b = b.cut(box(7.0, 16.9, -9.1, 9.1, BACK - 0.1, BACK + 1))  # seat for the target sheet
        for x, y in SEAT:
            b = b.cut(cyl(2.6, BACK - 0.16, BACK + 1, x, y))
    else:
        pil = box(13.4, 14.2, -5, 5, 0.7, BACK - 2)
        for x, y in SEAT:  # only the two seat contacts touch a blank
            pil = pil.union(box(x - 1.7, x + 2.6, y - 1.7, y + 1.7, 0.7, BACK - 0.16).cut(box(x - 0.9, x + 0.9, y - 0.9, y + 0.9, 0, BACK - 1.0)))
        b = b.union(pil)
        for x, y in SEAT:
            b = b.cut(cyl(3.0, BACK - 0.16, 16, x, y))
    b = b.cut(both(box(16.35, 21, -6.05, 6.05, ROOT - 0.01, 13.7)))  # pocket for the leaf's foot
    b = b.cut(hexa(41, 11.79, 13.9).cut(hexa(39, 11.79, 13.9)))  # groove for the lip's root, 1.0 high, and room below it for the folded lip
    for x, y in LEAF_SCREWS:
        b = b.cut(both(cyl(1.7, 12, 15, x, y).union(cone(1.7, 3.1, BACK - 0.85, BACK - 0.15, x, y)).union(cyl(3.1, BACK - 0.15, 15, x, y))))
    return b


def window(heater=False):
    """Stand-in for the 0.5 window and 0.4 light board. The heater form leaves the light board's 0.4 open as the heater pocket."""
    w = hexa(37, 0, 0.9).cut(both(box(SOURCES, 20, -6.7, 6.7, -1, 2)))
    w = w.cut(both(box(17.6, 20, -6.7, 6.7, -1, G["tileWindow"])))  # the window's own edge must stand back here, see test-piece.md
    if heater:
        w = w.cut(hexa(33.6, 0.5, 2)).cut(box(-2.5, 2.5, 15, 19, 0.5, 2))
    return w


def plate():
    """Aluminium, 33 across flats, 1.3 at the post thinning to 0.4 at the edge, on the light board at r = 0.9."""
    a = 0.9
    R = 2 * PLATE / S3 + 0.01
    body_ = cq.Workplane("XZ").polyline([(0, a), (R, a), (R, a + G["plateRim"]), (6.5, a + G["plateHub"]), (0, a + G["plateHub"])]).close().revolve(360, (0, 0, 0), (0, 1, 0))
    p = body_.intersect(hexa(2 * PLATE, 0, 5))
    for ang, d in ((30, 17.0), (0, 14.5), (90, 9.5)):  # thermocouple holes: corner, mid flat, beside the post
        p = p.cut(cyl(0.8, 0, 5, d * math.cos(math.radians(ang)), d * math.sin(math.radians(ang))))
    return p


POST_IN, POST_END = 0.9 + G["plateHub"], L3AT - 1.5 - 1.4  # 2.2 and 18.6


def post():
    d = SJ["post"]["chosen"]["d"]
    p = cyl(d, POST_IN, POST_END)
    p = p.cut(cq.Workplane("XZ", origin=(0, 0, 4.0)).circle(0.5).extrude(7)).cut(cq.Workplane("XZ", origin=(0, 0, 13.0)).circle(0.5).extrude(7))  # thermocouples to the axis
    return p.cut(cq.Workplane("XZ", origin=(0, 10, 17.5)).circle(0.6).extrude(20))  # stop pin


def post_pin():
    return cq.Workplane("XZ", origin=(0, 7.4, 17.5)).circle(0.6).extrude(14.8)


def cap():
    c = cyl(15, L3AT - 6.9, L3AT - 0.5).cut(cyl(13.2, 0, L3AT - 1.5))
    slot = box(-0.65, 0.65, -9, 9, 15.4 + 0.65, 19.5 - 0.65).union(cq.Workplane("XZ", origin=(0, 9, 16.05)).circle(0.65).extrude(18)).union(cq.Workplane("XZ", origin=(0, 9, 18.85)).circle(0.65).extrude(18))
    return c.cut(slot)


def pad():
    return cyl(15, L3AT - 0.5, L3AT)


def collar():
    return cyl(15, 10.8, 11.6).cut(cyl(13.1, 10, 12))


def spring():
    return cyl(14.8, 11.6, 14.6).cut(cyl(13.4, 11, 15))  # envelope only


def gasket(free=True):
    """Silicone ring with a lip 0.5 thick and 1.6 long that points to the head. Free reach 1.0; fitted, it is bent to the 20.3 wall."""
    base = hexa(39.98, 12.92, 13.88).cut(hexa(39.02, 12.9, 13.9))
    reach = 1.0 if free else 0.29
    run = math.sqrt(1.6 ** 2 - reach ** 2)
    u, w = reach / 1.6, run / 1.6  # lip direction, outward and toward the head
    x0, r0 = 20.0, 13.88
    pts = [(x0, r0), (x0 + reach, r0 - run), (x0 + reach - 0.5 * w, r0 - run - 0.5 * u), (x0 - 0.5 * w, r0 - 0.5 * u)]
    if not free:  # lies back into the relief below the groove
        pts = [(x0, 13.88), (20.29, 13.3), (20.29, 12.25), (19.79, 12.25), (19.79, 12.92), (19.6, 12.92)]
    segs = []
    for k in range(6):  # one mitred bar per side
        bar = prof([(x, r) for x, r in pts], 20).intersect(cq.Workplane("XY").polyline([(0, 0), (30, 30 / S3 + 1e-4), (30, -30 / S3 - 1e-4)]).close().extrude(30))
        segs.append(bar.rotate((0, 0, 0), (0, 0, 1), 60 * k))
    return union([base] + segs).clean()


def _hx(af):
    R = af / S3
    return [(R * math.cos(math.radians(30 + 60 * k)), R * math.sin(math.radians(30 + 60 * k))) for k in range(6)]


def targets():
    t = box(8.6, 16.8, -9.0, 9.0, BACK - 0.1, BACK + 0.19)
    for x, y in SEAT:
        t = t.cut(cyl(2.2, 0, 20, x, y))
    return t


def ballast():
    return both(box(-6.8, 6.8, 10.0, 15.8, 11.4, BACK - 1))


# ── socket side ───────────────────────────────────────────────────────────────────────────────────────────────────────
def board():
    b = box(-13, 18.8, -14.2, 14.2, FLOOR_OUT, FLOOR_OUT + G["board"]).edges("|Z").chamfer(3)
    b = b.cut(cyl(G["floorHole"], 0, 30))
    for x, y in CONTACTS:
        b = b.cut(cyl(1.78, 0, 30, x, y))
    for x, y in BOARD_SCREWS:
        b = b.cut(cyl(2.2, 0, 30, x, y))
    return b


def contact_set(tip=BACK + 0.19):
    """Twenty Mill-Max 0921-1 envelopes: collar and barrel, tail, and the plunger at its working height. The barrel's height is T."""
    s = []
    for x, y in CONTACTS:
        t = BACK - 0.11 if (x, y) in SEAT else tip
        s.append(cyl(1.98, FLOOR_OUT - 0.76, FLOOR_OUT, x, y).union(cyl(1.7, FLOOR_OUT, FLOOR_OUT + G["pinBelow"], x, y)).union(cyl(1.0, t, FLOOR_OUT, x, y)).val())
    return cq.Workplane(obj=cq.Compound.makeCompound(s))


def coupon():
    return cyl(34, L3AT, L3AT + G["L3"] + G["L2"] + G["L1"] + G["spread"])


def spool():
    a = L3AT + G["L3"] + G["L2"]
    return cyl(20, a, a + 0.5).union(cyl(9, a, a + 2.5)).union(cyl(20, a + 2.0, a + 2.5))


# ── tools for the force gauge ─────────────────────────────────────────────────────────────────────────────────────────
def pull_plate():
    """Goes in place of the window blank of one tile body, glued to the same ledge. M6 for the gauge's stud."""
    p = hexa(37, -3, 0.9).union(cyl(16, -11, -2)).cut(both(box(16.0, 20, -6.7, 6.7, -5, 2)))
    nut = cq.Workplane("XY", origin=(0, 0, -5.5)).polygon(6, 10.3 / math.cos(math.pi / 6)).extrude(7)
    return p.cut(cyl(6.4, -12, 2)).cut(nut)


def push_tool():
    """Bears only on the tile's border at r = -1, never on the window or the leaf caps. M6 for the gauge."""
    p = hexa(39.4, -5, BZ).cut(hexa(37.6, -3, 0)).cut(both(box(15.5, 21, -7.2, 7.2, -6, 0))).union(cyl(16, -14, -3))
    nut = cq.Workplane("XY", origin=(0, 0, -8.5)).polygon(6, 10.3 / math.cos(math.pi / 6)).extrude(7)
    return p.cut(cyl(6.4, -15, 0)).cut(nut)


def squeeze_blade():
    """1.0 mm blade that pushes one cap sideways from the gap between tiles. M6 on the gauge side."""
    b = box(20.05, 21.05, -5, 5, -8, 0.0).union(box(20.05, 28, -5, 5, -18, -8))
    return b.cut(cq.Workplane("YZ", origin=(20, 0, -13)).circle(2.5).extrude(10))


# ── frame segment and base, in the test-piece frame ───────────────────────────────────────────────────────────────────
def _hull(points, grow):
    from scipy.spatial import ConvexHull
    q = np.array(points)[:, :2]
    h = ConvexHull(q)
    w = cq.Workplane("XY").polyline([tuple(q[i]) for i in h.vertices]).close()
    return w.offset2D(grow, "arc")


def _corners(af, r):
    return [pt(s, af / S3 * math.cos(math.radians(30 + 60 * k)), af / S3 * math.sin(math.radians(30 + 60 * k)), r) for s in SOCK for k in range(6)]


PLAN = _corners(42, 1.3) + _corners(42, FLOOR_OUT)
ZF = -31.0  # T: underside of the frame's flange, top of the base


def _edge_points(r):
    return np.array([pt(s, x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a), r) for s in SOCK for a in np.radians(range(0, 360, 60)) for x in (20.65,) for y in (-11.5, -6, 0, 6, 11.5)])


def _terms(x, y):
    return np.array([np.ones_like(x), x, y, x * x, x * y, y * y]).T


_q = _edge_points(1.3)
SKIN = np.linalg.lstsq(_terms(_q[:, 0], _q[:, 1]), _q[:, 2], rcond=None)[0]
SKIN_MISS = float(np.abs(_terms(_q[:, 0], _q[:, 1]) @ SKIN - _q[:, 2]).max())


def skin_solid(z0, z1):
    """Slab between the skin's head-side surface moved by z0 and by z1, over the whole plan."""
    n = np.linspace(-66, 66, 23)
    face = cq.Face.makeSplineApprox([[cq.Vector(x, y, float((_terms(np.array([np.clip(x, -56, 56)]), np.array([np.clip(y, -56, 56)])) @ SKIN)[0]) + z0) for y in n] for x in n], tol=1e-3)
    return cq.Workplane(obj=cq.Solid.extrudeLinear(face, cq.Vector(0, 0, z1 - z0)))


def place(w, s, shift=0.0):
    return cq.Workplane(obj=w.val().moved(loc(s, shift)))


def union(a):
    out = a[0]
    for x in a[1:]:
        out = out.union(x)
    return out


SCREW_GROW = 7.0


def screw_points():
    w = _hull(PLAN, SCREW_GROW).wire()
    return [w.val().positionAt((i + 0.25) / 6) for i in range(6)]


def pocket_cuts(s):
    """Everything removed from the frame for one socket."""
    c = hexa(2 * (20 + G["clear"]), -14, FLOOR_IN).union(cyl(G["floorHole"], 10, 19)).union(box(CSLOT[0] - 2, CSLOT[1], -CSLOT[2], CSLOT[2], 14, 19))
    for q in (1, -1):
        c = c.union(box(-6.0, 7.6, min(q * 10.1, q * 16.6), max(q * 10.1, q * 16.6), 14, 19))
    c = c.union(box(-17.4, -9.6, -6.9, 6.9, 14, 19))
    for x, y in BOARD_SCREWS:
        c = c.union(cyl(2.2, 14, 19, x, y)).union(cone(4.2, 2.2, FLOOR_IN - 0.001, FLOOR_IN + 1.0, x, y))
    rec = prof([(20, HOOKR), (20.95, HOOKR), (20.95, 5.9), (20.3, 6.4), (20, 6.4)], 6.6)
    return place(c, s), place(both(rec), s)


def pocket_walls(s, start=-3):
    return place(hexa(42, start, FLOOR_OUT).union(both(prof([(20, 1.0), (21.7, 1.0), (21.7, 7), (21, 7.8), (20, 7.8)], 7.6))), s)


def frame_parts():
    walls = union([pocket_walls(s) for s in SOCK])
    prism = _hull(PLAN, 4).extrude(60).translate((0, 0, -50))
    inner = _hull(PLAN, 2).extrude(60).translate((0, 0, -50))
    skin = skin_solid(-1.32 * G["skin"], 0).intersect(prism)
    skirt = prism.cut(inner).cut(skin_solid(-0.3, 60)).cut(cq.Workplane("XY").box(300, 300, 100).translate((0, 0, ZF - 50)))
    flange = _hull(PLAN, 11).extrude(3.5).translate((0, 0, ZF)).cut(inner)
    ribs = []
    for i in range(3):
        for j in range(i + 1, 3):
            a, b = SOCK[i], SOCK[j]
            cs = sorted((np.linalg.norm(p - q), k, l) for k, p in enumerate(_corners(42, 8)[6 * i:6 * i + 6]) for l, q in enumerate(_corners(42, 8)[6 * j:6 * j + 6]))
            got = []
            for d, k, l in cs:
                if d < 26 and len(got) < 2 and not any(g[0] == k or g[1] == l for g in got):
                    got.append((k, l))
            for k, l in got:
                p, q = _corners(41.4, 8)[6 * i + k], _corners(41.4, 8)[6 * j + l]
                n = a["N"] + b["N"]
                n /= np.linalg.norm(n)
                u = q - p
                u -= n * u.dot(n)
                L = float(np.linalg.norm(u))
                mid = (p + q) / 2
                if L < 5.5:  # corners this close leave voids too small to print round a rib: a solid plug instead
                    d = 9.0 if np.linalg.norm(mid[:2]) < 8 else L + 2.6
                    ribs.append(cq.Workplane("XY", origin=(mid[0], mid[1], -16)).circle(d / 2).extrude(33))
                    continue
                pl = cq.Plane(origin=tuple((p + q) / 2), xDir=tuple(u / L), normal=tuple(n))
                ribs.append(cq.Workplane(pl).box(L + 1.2, G["rib"], G["ribDepth"]))
    # Between close pockets the walls leave a slit too narrow to print or to clean. It is filled, down to where it is about 1.6 wide.
    def web(i, j, depth):
        both_ = place(hexa(46, 0, 12), SOCK[i]).intersect(place(hexa(46, 0, 12), SOCK[j]))
        return both_.intersect(place(hexa(60, 0, depth), SOCK[i])).intersect(place(hexa(60, 0, depth), SOCK[j]))

    fill = [web(0, 1, 3.6), web(0, 2, 7.0)]
    core = union([walls] + ribs + fill)
    return core, skin, skirt, flange


def frame():
    core, skin, skirt, flange = frame_parts()
    f = core.union(skin).union(skirt).union(flange).cut(skin_solid(0, 60))
    cuts = [pocket_cuts(s) for s in SOCK]
    for a, b in cuts:
        f = f.cut(a)
    ledge = both(prof([(LEDGE, 1.3), (21.7, 1.3), (21.7, HOOKR), (LEDGE, HOOKR)], 6.6))
    f = union([f] + [place(ledge, s) for s in SOCK])
    for a, b in cuts:
        f = f.cut(b)
    for p in screw_points():
        f = f.cut(cq.Workplane("XY", origin=(p.x, p.y, ZF - 1)).circle(1.7).extrude(10))
    return f


def base():
    rear = L3AT + G["L3"] + G["L2"] + G["L1"] + G["spread"]  # 25.0
    low = min(pt(s, 21 * math.cos(t), 21 * math.sin(t), rear)[2] for s in SOCK for t in np.linspace(0, 6.3, 40))
    zb = round(min(low - 5, ZF - 18), 1)  # tall enough for wire openings
    b = _hull(PLAN, 11).extrude(4).translate((0, 0, zb))
    wall = _hull(PLAN, 11).extrude(ZF - zb).cut(_hull(PLAN, 8).extrude(200)).translate((0, 0, zb))
    boss = union([cq.Workplane("XY", origin=(p.x, p.y, zb)).circle(4.0).extrude(ZF - zb) for p in screw_points()])
    b = b.union(wall).union(boss.intersect(_hull(PLAN, 11).extrude(200).translate((0, 0, zb))))
    slab = _hull(PLAN, 11).extrude(ZF - zb).translate((0, 0, zb))
    b = b.union(union([place(cyl(41, rear - 2.4, 60), s) for s in SOCK]).intersect(slab.union(_hull(PLAN, 1.2).extrude(ZF - zb + 25).translate((0, 0, zb)))))  # the seats rise into the frame
    for s in SOCK:
        b = b.cut(place(cyl(34.5, 5, rear).union(cyl(26, 20, 70)).union(box(-3, 3, 0, 24, rear - 2.6, rear)), s))
    for p in screw_points():
        b = b.cut(cq.Workplane("XY", origin=(p.x, p.y, ZF - 7)).circle(2.0).extrude(8))
    for k in range(3):  # openings for wires
        a = 2 * math.pi * k / 3 + 0.55
        w = cq.Workplane("XY").box(60, 24, ZF - zb - 9).translate((60, 0, (ZF + zb) / 2 + 0.5)).rotate((0, 0, 0), (0, 0, 1), math.degrees(a))
        w = w.cut(_hull(PLAN, 7.9).extrude(200).translate((0, 0, -100)))
        keep = union([cq.Workplane("XY", origin=(p.x, p.y, zb)).circle(3.9).extrude(ZF - zb) for p in screw_points()])
        b = b.cut(w.cut(keep))
    return b, zb
