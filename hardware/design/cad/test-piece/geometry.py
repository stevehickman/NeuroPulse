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
IDS = SJ["testPiece"]["sockets"]  # J: 9, 12, 19, the flat place and the full test piece
PLACES = {k: SJ["testPiece"]["places"][k] for k in ("flat", "typical", "tight")}  # J: three places for the fit test
assert PLACES["flat"]["sockets"] == IDS
KEY = G["keyCut"]  # 20.6, J: the key corner, at +y, a quarter turn from the contacts
BACK = G["window"] + G["body"]  # 16.75, J
PLAY = 0.1  # D: tile rests on its hooks 0.1 short of the floor
FLOOR_IN = BACK + PLAY  # 16.85
FLOOR_OUT = FLOOR_IN + G["floor"]  # 18.35
L3AT = BACK + G["floor"] + G["gap"]  # 23.5, inside of the shell
ROOT, CAPR, HOOKR = G["root"], G["cap"], G["hookR"]
LEAFL = ROOT - CAPR  # 12.3
DRIVER = SJ["tileBody"]["mustStayOutside"]["driverBoard"]  # 17.3, J
BOARD_AT = SJ["tileBody"]["depths"]["lightBoardFace"]  # 3.23, J: set by the tallest LED
PLATE_AT = BOARD_AT + G["lightBoard"]  # 3.63, J
PADS = BACK + G["padsProud"]  # 17.0, J
SEAT_PAD = PADS - SJ["contacts"]["seatPad"]["recess"]  # 16.85, J: contact 19's pad is set back 0.15
PLATE = SJ["tileBody"]["mustStayOutside"]["plate"]  # 16.5, J
HOOK_OUT = 20 + G["protrude"]  # 20.65
LEDGE = 20 + G["clearCatch"]  # 20.15
LEAF_OUT = 19.9  # D
LEAD = G["leadDeg"]  # 35 degrees from the tile axis, J
HOOK_TIP = G["hookTip"]  # 1.1, J
LG, LT = G["lipGap"], G["lipTop"]  # 0.3 and 0.8, J: finger lip, from the window's front to its underside and its front face
BZ = -1.0  # D: border stands 1.0 proud of the window
VARIANTS = {"soft": 1.0, "nominal": G["leafRoot"], "stiff": 1.5}  # leaf root thickness; nominal J, stiff from structure.md section 9, soft T
EPOM, BUCKLE_E, MU = 2600.0, 1800.0, 0.2  # as structure.ts
DENS = {"PA12": 1.01, "PBT": 1.53, "POM": 1.41, "Al": 2.70, "Si": 1.12, "PETG": 1.27, "FR4": 1.85, "Resin": 1.18, "steel": 7.85, "brass": 8.5, "Cu": 8.96}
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
        "insertN": axial(a) + SJ["catch"]["pressThatUnloadsHooksN"],
        "travel": lambda r: float(np.interp(r, rs, vs)) if r < ROOT else 0.0, "t": lambda r: t(min(LEAFL, max(0, ROOT - r))),
    }


# ── sockets: matched to structure.ts, z up, then placed with the mean outward direction pointing down ─────────────────
def sockets(ids):
    W = load("checks", "weight", "weight.json")["repacked"]["layout"]["sockets"]
    M = load("layout34", "np_socket_map_layout34.draft.json")["sockets"]
    flip = lambda v: np.array([v[0], v[1], -v[2]], float)
    B = {c["socket"]: c["onCatchFlat"] for b in load("interfaces", "board-envelopes.json")["controllers"] for c in b["contacts"]}  # which of the two catch flats the contacts are nearest
    out = []
    for i in ids:
        m = next(s for s in M if s["id"] == i)
        p = np.array([m["xMm"], m["yMm"], m["zMm"]])
        w = min(W, key=lambda s: np.linalg.norm(np.array(s["p"]) - p))
        assert np.linalg.norm(np.array(w["p"]) - p) < 0.02, "socket files disagree"
        n, e = flip(w["n"]), flip(w["e"])
        n /= np.linalg.norm(n)
        e -= n * e.dot(n)
        e /= np.linalg.norm(e)
        b, a = np.cross(n, e), math.radians(60 * B[i])
        assert B[i] % 3 == SJ["catchFlatOfSocket"][i - 1], "contacts must face a catch flat"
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


SOCK = sockets(IDS)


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


def keyed(af, r0, r1, at=None):
    """The module's seven-sided outline: a hexagon with the corner at +y cut flat. Same offset from the edge all round, unless `at` says where the cut is."""
    at = KEY + (af - 40) / 2 if at is None else at
    return hexa(af, r0, r1).intersect(cq.Workplane("XY").box(100, 100, r1 - r0 + 2, centered=(True, True, False)).translate((0, at - 50, r0 - 1)))


def outline(af=40):
    """Edges of the same outline: normal direction in degrees, distance from the middle, and the two corners."""
    e = [(0, af / 2), (60, af / 2), (90, KEY + (af - 40) / 2), (120, af / 2), (180, af / 2), (240, af / 2), (300, af / 2)]
    cross = lambda p, q: np.linalg.solve([[math.cos(math.radians(a)), math.sin(math.radians(a))] for a, _ in (p, q)], [p[1], q[1]])
    v = [cross(e[k - 1], e[k]) for k in range(7)]
    return [(a, d, v[k], v[(k + 1) % 7]) for k, (a, d) in enumerate(e)]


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
RETURN, SEAT = CONTACTS[14], CONTACTS[19]  # J: contact 6 (PGND) and contact 19 (SEAT#), the two ends of the row of six
BOARD_SCREWS = [(12.5, 11.8), (12.5, -11.8), (-10.2, 10.2), (-10.2, -10.2)]  # T
LEAF_SCREWS = [(17.6, 3.6), (17.6, -3.6)]  # T
CSLOT = G["contactOpen"]  # J: x0, x1, half length of the floor opening over the contacts
NOTCH, SKIRT = G["notchHalf"], (G["skirtIn"], G["skirtOut"], G["skirtHalf"])  # J: board cut back beside the leaf; the window's skirt


# ── tile parts ────────────────────────────────────────────────────────────────────────────────────────────────────────
def leaf_part(root, squeezed=False):
    """One leaf cut from 12 mm acetal plate, foot included. The foot is T: structure.md does not draw how a leaf is held."""
    m = leaf(root)
    v = m["travel"] if squeezed else (lambda r: 0.0)
    hook_top = HOOKR + HOOK_TIP + (HOOK_OUT - LEAF_OUT) / math.tan(math.radians(LEAD))
    rr = [ROOT, 10, 8, hook_top]
    pts = [(LEAF_OUT - v(r), r) for r in rr] + [(HOOK_OUT - v(HOOKR + HOOK_TIP), HOOKR + HOOK_TIP), (HOOK_OUT - v(HOOKR), HOOKR), (LEAF_OUT - v(HOOKR), HOOKR)]
    pts += [(LEAF_OUT - v(r), r) for r in (2, 0.05)] + [(20 - v(0), 0), (20 - v(-LT + 0.15), -LT + 0.15), (19.85 - v(-LT), -LT), (18.15 - v(-LT), -LT), (18 - v(-LT + 0.15), -LT + 0.15), (18 - v(-LG), -LG)]
    pts += [(LEAF_OUT - m["t"](r) - v(r), r) for r in (-LG, 0.5, 1, 2, 3.5, 5, 7, 9, 10.5)] + [(LEAF_OUT - root, ROOT)]
    pts += [(16.4, ROOT), (16.4, 13.65), (19.5, 13.65), (19.5, 11.9), (LEAF_OUT, 11.9)]
    w = prof(pts, G["leafW"] / 2)
    for x, y in LEAF_SCREWS:
        w = w.cut(cyl(1.3, 11.7, 13.7, x, y))
    return w


def body(blank=False):
    """Tile body: 0.8 walls, 1.0 back, slotted at the leaves, two ribs at each. The blank uses 0.7 walls and an 0.8 face."""
    wall = 0.7 if blank else G["tileWall"]
    b = keyed(40, BZ, BACK).cut(keyed(40 - 2 * wall, 1.7 if blank else PLATE_AT + 0.8, BACK - 1))
    if blank:
        b = b.cut(keyed(37.4, BZ, 0, 19.9)).cut(keyed(40 - 2 * wall, 0.8, BACK)).union(keyed(40, 11.0, 14.75).cut(keyed(36.4, 11.0, 14.75)))
    else:
        b = b.cut(keyed(37.4, BZ, PLATE_AT, 19.9)).cut(keyed(35.8, PLATE_AT, PLATE_AT + 0.8, 19.25)).union(keyed(40, 11.0, 14.75).cut(keyed(36.4, 11.0, 14.75)))  # thick only round the lip and the leaves' feet
    b = b.cut(both(box(17.5 if not blank else 17.9, 21, -6.5, 6.5, BZ - 1, ROOT)))  # room for the leaf
    if blank:
        side = prof([(16.95, 0), (17.65, 0), (18.3, 8.6), (18.3, ROOT), (17.6, ROOT), (17.6, 8.6), (16.95, 0.8)], 7.3)
        b = b.cut(both(box(16.95, 21, -6.5, 6.5, 0, ROOT)))
    else:
        side = prof([(G["wallIn"], 3.2), (G["wallOutFoot"], 3.2), (G["wallOutTop"], 8.6), (G["wallOutTop"], ROOT), (17.5, ROOT), (17.5, 8.6)], 7.3)
    cheek = box(17.45, 19.5, 6.5, 7.3, 0 if blank else 3.2, ROOT).union(box(17.75, 19.5, 6.5, 7.3, 0, 3.3))
    cheek = cheek.union(cheek.mirror("XZ"))
    block = box(15.2, 19.9, -7.3, 7.3, ROOT, BACK if blank else BACK - 0.9)
    b = b.union(both(side.union(cheek).union(block)).intersect(keyed(40, BZ, BACK)))
    if not blank:
        ribs = box(8.4, 15.5, 3.6, 4.4, BACK - 3.5, BACK - 0.9)
        b = b.union(both(ribs.union(ribs.mirror("XZ"))))
        tray = box(-7.8, 7.8, 9.0, 16.8, 9.75, BACK - 0.9).cut(box(-7, 7, 9.8, 16, 9, BACK - 1))
        b = b.union(both(tray)).cut(cyl(16, 0, BACK + 5))  # ballast trays; hole for the cap
        b = b.cut(box(7.0, 16.9, -9.1, 9.1, BACK - 0.1, BACK + 1))  # seat for the target sheet
        b = b.cut(cyl(2.6, SEAT_PAD - 0.05, BACK + 1, *SEAT))  # contact 19 only; 0.05 is the foil
    else:
        pil = box(13.4, 14.2, -5, 5, 0.7, BACK - 2)
        for (x, y), top in ((SEAT, SEAT_PAD - 0.05), (RETURN, BACK)):  # only contacts 6 and 19 touch a blank
            pil = pil.union(box(x - 1.7, x + 2.6, y - 1.7, y + 1.7, 0.7, top).cut(box(x - 0.9, x + 0.9, y - 0.9, y + 0.9, 0, top - 0.9)))
        b = b.union(pil).cut(cyl(3.0, SEAT_PAD - 0.05, BACK + 1.25, *SEAT)).union(cyl(2.4, BACK - 0.5, PADS - 0.05, *RETURN))
    b = b.cut(both(box(16.35, 21, -6.05, 6.05, ROOT - 0.01, 13.7)))  # pocket for the leaf's foot
    b = b.cut(keyed(41, 13.9 - 1.0 - G["lipReliefHigh"] - 0.01, 13.9).cut(keyed(39, 11.79, 13.9)))  # groove for the lip's root, 1.0 high, and room below it for the folded lip
    for x, y in LEAF_SCREWS:
        b = b.cut(both(cyl(1.7, 12, 15, x, y).union(cone(1.7, 3.1, 13.9, 14.6, x, y)).union(cyl(3.1, 14.6, BACK + 1, x, y))))  # the head sits deep, so the same short screw serves
    return b


def window():
    """The 0.5 window with a skirt at each leaf that reaches back to the light board."""
    w = keyed(37, 0, G["tileWindow"], G["keyBoard"]).cut(both(box(SKIRT[1], 20, -7.4, 7.4, -1, 2)))
    return w.union(both(box(SKIRT[0], SKIRT[1], -SKIRT[2], SKIRT[2], 0, BOARD_AT - 0.13)))


def light_board():
    return keyed(37, BOARD_AT, PLATE_AT, G["keyBoard"]).cut(both(box(G["boardEdge"], 20, -NOTCH, NOTCH, 0, 5)))


def leds():
    """Envelopes of the 52 LEDs at the sites of tile/tile.json, on the board's head side. There the catch flats are top and bottom; here they lie along x."""
    out = []
    for s in load("tile", "tile.json")["chosenSites"]:
        if s["use"][0] in "nr" and s["use"] != "PD":
            h = G["ledHigh"] if s["use"][0] == "r" else 1.98
            x, y = s["y"], -s["x"]
            out.append(box(x - 1.725, x + 1.725, y - 1.725, y + 1.725, BOARD_AT - G["ledBase"], BOARD_AT).union(cone(1.6, 3.4, BOARD_AT - h, BOARD_AT - G["ledBase"], x, y)).val())
    return cq.Workplane(obj=cq.Compound.makeCompound(out))


def spacer():
    """1.0 board bonded to the contact board's head side, inside the floor opening. It keeps the board flat under 20 springs."""
    x0, x1, h = G["spacerBox"]
    b = box(x0, x1, -h, h, FLOOR_OUT - G["spacer"], FLOOR_OUT)
    for x, y in CONTACTS:
        b = b.cut(cyl(2.1, 0, 30, x, y))
    return b


def plate():
    """Aluminium, 33 across flats, 1.7 at the post thinning to 0.4 at the edge, on the light board at r = 3.63."""
    a = PLATE_AT
    R = 2 * PLATE / S3 + 0.01
    body_ = cq.Workplane("XZ").polyline([(0, a), (R, a), (R, a + G["plateRim"]), (6.5, a + G["plateHub"]), (0, a + G["plateHub"])]).close().revolve(360, (0, 0, 0), (0, 1, 0))
    p = body_.intersect(hexa(2 * PLATE, 0, 8))
    for ang, d in ((30, 17.0), (0, 14.5), (90, 9.5)):  # thermocouple holes: corner, mid flat, beside the post
        p = p.cut(cyl(0.8, 0, 8, d * math.cos(math.radians(ang)), d * math.sin(math.radians(ang))))
    return p


POST_IN, POST_END = PLATE_AT + G["plateHub"], L3AT - 1.5 - G["capIn"]  # 5.33 and 20.6, J
PIN_R = BACK + 2.8  # 19.55, T
COLLAR = (G["collarR"], G["collarR"] + G["collarT"])  # 12.8 and 13.6, J


def post():
    d = SJ["post"]["chosen"]["d"]
    p = cyl(d, POST_IN, POST_END)
    p = p.cut(cq.Workplane("XZ", origin=(0, 0, 6.5)).circle(0.5).extrude(7)).cut(cq.Workplane("XZ", origin=(0, 0, COLLAR[1] + 1.4)).circle(0.5).extrude(7))  # thermocouples to the axis
    return p.cut(cq.Workplane("XZ", origin=(0, 10, PIN_R)).circle(G["pinDia"] / 2).extrude(20))  # stop pin


def post_pin():
    return cq.Workplane("XZ", origin=(0, 7.4, PIN_R)).circle(G["pinDia"] / 2).extrude(14.8)


def cap():
    c = cyl(15, L3AT - 6.9, L3AT - 0.5).cut(cyl(13.2, 0, L3AT - 1.5))
    lo, hi = PIN_R - G["capOut"], PIN_R + G["capIn"]  # middle of the pin at each end of the slot
    slot = box(-0.65, 0.65, -9, 9, lo, hi).union(cq.Workplane("XZ", origin=(0, 9, lo)).circle(0.65).extrude(18)).union(cq.Workplane("XZ", origin=(0, 9, hi)).circle(0.65).extrude(18))
    return c.cut(slot)


def pad():
    return cyl(15, L3AT - 0.5, L3AT)


def collar():
    return cyl(15, *COLLAR).cut(cyl(13.1, COLLAR[0] - 1, COLLAR[1] + 1))


def spring():
    return cyl(14.8, COLLAR[1], COLLAR[1] + G["springT"]).cut(cyl(13.4, COLLAR[1] - 1, COLLAR[1] + 4))  # envelope only


def gasket(free=True):
    """Silicone ring with a lip 0.5 thick and 1.6 long that points to the head. Free reach 1.0; fitted, it is bent to the 20.3 wall."""
    base = keyed(39.98, 12.92, 13.88).cut(keyed(39.02, 12.9, 13.9))
    reach = 1.0 if free else 0.29
    run = math.sqrt(1.6 ** 2 - reach ** 2)
    u, w = reach / 1.6, run / 1.6  # lip direction, outward and toward the head
    x0, r0 = 20.0, 13.88
    pts = [(x0, r0), (x0 + reach, r0 - run), (x0 + reach - 0.5 * w, r0 - run - 0.5 * u), (x0 - 0.5 * w, r0 - 0.5 * u)]
    if not free:  # lies back into the relief below the groove
        pts = [(x0, 13.88), (20.29, 13.3), (20.29, 12.25), (19.79, 12.25), (19.79, 12.92), (19.6, 12.92)]
    return union([base, _ring(pts)]).clean()


def targets():
    return box(8.6, 16.8, -9.0, 9.0, BACK - 0.1, PADS).cut(cyl(2.2, 0, 20, *SEAT))


def ballast():
    return both(box(-6.8, 6.8, 10.0, 15.8, 10.0, BACK - 1))


# ── socket side ───────────────────────────────────────────────────────────────────────────────────────────────────────
def board():
    b = box(-13, 18.8, -14.2, 14.2, FLOOR_OUT, FLOOR_OUT + G["board"]).edges("|Z").chamfer(3)
    b = b.cut(cyl(G["floorHole"], 0, 30))
    for x, y in CONTACTS:
        b = b.cut(cyl(1.78, 0, 30, x, y))
    for x, y in BOARD_SCREWS:
        b = b.cut(cyl(2.2, 0, 30, x, y))
    return b


def contact_set(tip=PADS):
    """Twenty Mill-Max 0921-1 envelopes: collar and barrel, tail, and the plunger at its working height. The barrel's height is T."""
    s = []
    for x, y in CONTACTS:
        t = SEAT_PAD if (x, y) == SEAT and tip == PADS else tip
        s.append(cyl(1.98, FLOOR_OUT - 0.76, FLOOR_OUT, x, y).union(cyl(1.7, FLOOR_OUT, FLOOR_OUT + G["pinBelow"], x, y)).union(cyl(1.0, t, FLOOR_OUT, x, y)).val())
    return cq.Workplane(obj=cq.Compound.makeCompound(s))


def coupon():
    return cyl(34, L3AT, L3AT + G["L3"] + G["L2"] + G["L1"] + G["spread"])


def spool():
    a = L3AT + G["L3"] + G["L2"]
    return cyl(20, a, a + 0.5).union(cyl(9, a, a + 2.5)).union(cyl(20, a + 2.0, a + 2.5))


def seat_shim():
    """Copper disc under contact 19 in the target sheet's hole: it sets the seat pad 0.15 behind the others, and is changed to change the step."""
    return cyl(2.0, BACK - 0.1, SEAT_PAD, *SEAT)


def test_strip():
    """Printed beside the frame, in the same direction, and bent to find the print's own stiffness."""
    return cq.Workplane("XY").box(60, 10, 0.7, centered=False)


MOULD_BOLTS = [(27 * math.cos(math.radians(a)), 27 * math.sin(math.radians(a))) for a in (0, 120, 240)]  # T


def _ring(points):
    """A profile in (x, r), drawn for a flat 20 from the middle, carried round the seven sides and mitred at each corner."""
    e, out = outline(), []
    for k, (a, d, v0, v1) in enumerate(e):
        t = [math.radians(((e[k + i][0] if k + i < 7 else 360) + a) / 2) if i else math.radians(((e[k - 1][0] - (360 if k == 0 else 0)) + a) / 2) for i in (0, 1)]
        u0, u1 = (np.array([math.cos(x), math.sin(x)]) for x in t)
        clip = cq.Workplane("XY").polyline([tuple(v0 - 6 * u0), tuple(v1 - 6 * u1), tuple(v1 + 6 * u1), tuple(v0 + 6 * u0)]).close().extrude(40)
        out.append(prof([(x + d - 20, r) for x, r in points], 26).rotate((0, 0, 0), (0, 0, 1), a).intersect(clip))
    return union(out).clean()


def lip_mould():
    """Two halves for one seal lip, parted at its flat back (r = 13.88). The lower half holds the ring and the inside of the lip, the upper one presses on the lip's outer face."""
    run = math.sqrt(1.6 ** 2 - 1.0)
    u, w = 1.0 / 1.6, run / 1.6
    tip, inner = (21.0, 13.88 - run), (21.0 - 0.5 * w, 13.88 - run - 0.5 * u)
    root = (20 - 0.5 * w, 13.88 - 0.5 * u)
    k = (inner[1] - root[1]) / (inner[0] - root[0])  # the lip's inner face, where it leaves the ring's side at 19.99
    trough = _ring([(19.51, 13.90), (19.51, 12.92), (19.99, 12.92), (19.99, root[1] + k * (19.99 - root[0])), inner, tip, (21.0, 13.90)])
    lower, upper = cyl(64, 9.0, 13.88).cut(trough), cyl(64, 13.88, 17.0).union(_ring([(20.0, 13.88), tip, (21.0, 13.90), (20.0, 13.90)]))
    for x, y in MOULD_BOLTS:
        lower, upper = lower.cut(cyl(3.3, 0, 30, x, y)), upper.cut(cyl(3.3, 0, 30, x, y))
    for a in range(30, 390, 60):  # air holes over the ring, one at each corner
        far = KEY - 0.25 if a == 90 else 19.75 / math.cos(math.pi / 6)
        upper = upper.cut(cyl(0.8, 13.0, 18, far * math.cos(math.radians(a)), far * math.sin(math.radians(a))))
    return lower, upper


# ── tools for the force gauge ─────────────────────────────────────────────────────────────────────────────────────────
def pull_plate():
    """Goes in place of the window and light board of one tile body, glued to the same ledge. M6 for the gauge's stud."""
    p = keyed(37, -3, PLATE_AT, G["keyBoard"]).union(cyl(16, -11, -2)).cut(both(box(16.0, 20, -7.5, 7.5, -5, 5)))
    nut = cq.Workplane("XY", origin=(0, 0, -5.5)).polygon(6, 10.3 / math.cos(math.pi / 6)).extrude(7)
    return p.cut(cyl(6.4, -12, 2)).cut(nut)


def push_tool():
    """Bears only on the tile's border at r = -1, never on the window or the leaf caps. M6 for the gauge."""
    p = keyed(39.4, -5, BZ).cut(keyed(37.6, -3, 0, 19.5)).cut(both(box(15.5, 21, -7.2, 7.2, -6, 0))).union(cyl(16, -14, -3))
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




def _edge_points(r):
    return np.array([pt(s, x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a), r) for s in SOCK for a in np.radians(range(0, 360, 60)) for x in (20.65,) for y in (-11.5, -6, 0, 6, 11.5)])


def _terms(x, y):
    return np.array([np.ones_like(x), x, y, x * x, x * y, y * y]).T


def use(place):
    """Work on one of the three places from here on. Only the frame, the base and what is placed in them depend on it."""
    global SOCK, PLAN, ZF, SKIN, SKIN_MISS, PLACE
    PLACE, SOCK = place, sockets(PLACES[place]["sockets"])
    PLAN = _corners(42, 1.3) + _corners(42, FLOOR_OUT)
    # T: underside of the frame's flange, top of the base. The two fit frames stand on it by themselves, so there it is below the deepest floor.
    ZF = -33.0 if place == "flat" else math.floor(min(p[2] for p in _corners(42, FLOOR_OUT)) - 2)
    q = _edge_points(1.3)
    SKIN = np.linalg.lstsq(_terms(q[:, 0], q[:, 1]), q[:, 2], rcond=None)[0]
    SKIN_MISS = float(np.abs(_terms(q[:, 0], q[:, 1]) @ SKIN - q[:, 2]).max())


use("flat")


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
    lo, hi = FLOOR_IN - 0.85, FLOOR_OUT + 2.65
    c = keyed(2 * (20 + G["clear"]), -14, FLOOR_IN).union(cyl(G["floorHole"], 10, hi)).union(box(CSLOT[0] - 2, CSLOT[1], -CSLOT[2], CSLOT[2], lo, hi))
    for q in (1, -1):
        c = c.union(box(-6.0, 7.6, min(q * 10.1, q * 16.6), max(q * 10.1, q * 16.6), lo, hi))
    c = c.union(box(-17.4, -9.6, -6.9, 6.9, lo, hi))
    for x, y in BOARD_SCREWS:
        c = c.union(cyl(2.2, lo, hi, x, y)).union(cone(4.2, 2.2, FLOOR_IN - 0.001, FLOOR_IN + 1.0, x, y))
    rec = prof([(20, HOOKR), (20.95, HOOKR), (20.95, 5.9), (20.3, 6.4), (20, 6.4)], 6.6)
    return place(c, s), place(both(rec), s)


def extra():
    """The two frames made only for the fit test have walls 0.7 thicker outward and no ribs. Inside, every pocket is the same."""
    return 0.0 if PLACE == "flat" else 0.7


def pocket_walls(s, start=-3):
    return place(keyed(42 + 2 * extra(), start, FLOOR_OUT).union(both(prof([(20, 1.0), (21.7, 1.0), (21.7, 7), (21, 7.8), (20, 7.8)], 7.6))), s)


def narrow():
    """Pairs of pocket walls that start under 1.0 apart, and the depth at which they are 1.6 apart."""
    out = []
    for i in range(3):
        for j in range(i + 1, 3):
            slab = lambda s, r: pocket_walls(s, r).intersect(place(hexa(60, r, r + 0.05), s)).val()
            at = lambda r: slab(SOCK[i], r).distance(slab(SOCK[j], r))
            if at(G["wallTop"]) < 1.0:
                a, b = G["wallTop"], 14.0
                while b - a > 0.02:
                    a, b = ((a + b) / 2, b) if at((a + b) / 2) < 1.6 else (a, (a + b) / 2)
                out.append((i, j, round(b, 1)))
    return out


def frame_parts():
    walls = union([pocket_walls(s) for s in SOCK])
    prism = _hull(PLAN, 4).extrude(60).translate((0, 0, -50))
    inner = _hull(PLAN, 2).extrude(60).translate((0, 0, -50))
    skin = skin_solid(-1.32 * G["skin"] - 2 * extra(), 0).intersect(prism)
    skirt = prism.cut(inner).cut(skin_solid(-0.3, 60)).cut(cq.Workplane("XY").box(300, 300, 100).translate((0, 0, ZF - 50)))
    flange = _hull(PLAN, 11).extrude(3.5).translate((0, 0, ZF)).cut(inner)
    ribs = []
    for i in range(3 if PLACE == "flat" else 0):
        for j in range(i + 1, 3):
            a, b = SOCK[i], SOCK[j]
            cs = sorted((np.linalg.norm(p - q), k, l) for k, p in enumerate(_corners(42, 8)[6 * i:6 * i + 6]) for l, q in enumerate(_corners(42, 8)[6 * j:6 * j + 6]))
            got = []
            for d, k, l in cs:
                if d < 26 and len(got) < 2 and not any(g[0] == k or g[1] == l for g in got):
                    got.append((k, l))
            for k, l in got:
                p, q = _corners(41.4, 8)[6 * i + k], _corners(41.4, 8)[6 * j + l]
                for t, c in ((i, k), (j, l)):
                    if c == 1:  # a rib that ends at a key corner needs that corner solid outside the pocket, or it hangs free
                        ribs.append(place(hexa(42, -3, FLOOR_OUT).intersect(box(-15, 15, KEY + G["clear"], 30, -4, 30)), SOCK[t]))
                n = a["N"] + b["N"]
                n /= np.linalg.norm(n)
                u = q - p
                u -= n * u.dot(n)
                L = float(np.linalg.norm(u))
                mid = (p + q) / 2
                if L < 5.5:  # corners this close leave voids too small to print round a rib: a solid plug instead
                    d = 9.0 if np.linalg.norm(mid[:2]) < 8 else L + 2.6
                    ribs.append(cq.Workplane("XY", origin=(mid[0], mid[1], -18)).circle(d / 2).extrude(35))
                    continue
                pl = cq.Plane(origin=tuple((p + q) / 2), xDir=tuple(u / L), normal=tuple(n))
                ribs.append(cq.Workplane(pl).box(L + 1.2, G["rib"], G["ribDepth"]))
    # Between close pockets the walls leave a slit too narrow to print or to clean. It is filled, down to where it is about 1.6 wide.
    def web(i, j, depth):
        both_ = place(hexa(46, 0, 12), SOCK[i]).intersect(place(hexa(46, 0, 12), SOCK[j]))
        return both_.intersect(place(hexa(60, 0, depth), SOCK[i])).intersect(place(hexa(60, 0, depth), SOCK[j]))

    fill = [web(i, j, d) for i, j, d in narrow()]
    return [walls] + ribs + fill, skin, skirt, flange


def frame():
    core, skin, skirt, flange = frame_parts()
    f = union([core[0], skin] + core[1:])  # the skin first: joined after the ribs, the kernel once left the two apart
    assert f.val().Volume() < sum(x.val().Volume() for x in core + [skin]) - 3000, "skin and pockets were not joined"
    f = f.union(skirt).union(flange).cut(skin_solid(0, 60))
    cuts = [pocket_cuts(s) for s in SOCK]
    for a, b in cuts:
        f = f.cut(a)
    ledge = both(prof([(LEDGE, 1.3), (21.7, 1.3), (21.7, HOOKR), (LEDGE, HOOKR)], 6.6))
    dot = G["keyPip"]
    dots = [place(cyl(dot["d"], -6, 9, 0, dot["at"]), s).intersect(skin_solid(-0.5, dot["top"])) for s in SOCK]
    f = union([f] + [place(ledge, s) for s in SOCK] + dots)
    for a, b in cuts:
        f = f.cut(b)
    for p in screw_points():
        f = f.cut(cq.Workplane("XY", origin=(p.x, p.y, ZF - 1)).circle(1.7).extrude(10))
    return f


def base():
    rear = L3AT + G["L3"] + G["L2"] + G["L1"] + G["spread"]  # 27.0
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
