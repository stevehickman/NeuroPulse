"""Checks of the 45 mm test piece with the tool catch, all on the solids or on interface.json.

  python checks.py --check     rebuild, run every check, read the STEP and STL files back, compare with results.json; exit 1 if anything fails
make.py calls run() and writes the files. Needs CadQuery 2.8, numpy, scipy, numba.
"""
import json
import math
import os
import sys
import time

sys.dont_write_bytecode = True
import cadquery as cq
import numpy as np
from numba import njit

import finger as fc
import geometry as g
import wayout

I, HERE, RAD = g.I, g.HERE, math.pi / 180
TOL = 0.05  # mm3 counted as a clash
PRINT = {"SLS nylon": 0.2, "Smooth resin": 0.1}  # J: usual spread of a size on parts this large, plus or minus. A maker's own figure replaces it
SLS, RES_, CNC, TURN, WIRE = "SLS nylon", "Smooth resin", "Milled acetal", "Turned aluminium", "Wire-cut 316 steel, 5 thick"

# name: material, process, number to make, solid, least wall for the process, STL wanted
PARTS = {
    "frame": ("PA12", SLS, 1, g.frame, 0.7, True),
    "module-body": ("PA12", SLS, 2, g.body, 0.7, True),
    "module-face": ("PA12", SLS, 2, g.face_plate, 0.7, True),
    "blank": ("PA12", SLS, 1, g.blank, 0.7, True),
    "leaf-printed": ("PA12", SLS, 8, lambda: g.leaf_part("leaf-printed"), 0.7, True),
    "leaf-acetal": ("POM", CNC, 12, lambda: g.leaf_part("leaf-acetal"), 0.2, False),
    "post": ("PA12", SLS, 1, g.post, 0.7, True),
    "cap-printed": ("PA12", SLS, 1, lambda: g.cap(12.4), 0.7, True),
    "cap-aluminium": ("Al", TURN, 1, lambda: g.cap(12.2), 0.5, False),
    "landing-bridge": ("PA12", SLS, 1, g.bridge, 0.7, True),
    "witness-block": ("PA12", SLS, 1, g.witness, 0.7, True),
    "contact-carrier": ("Resin", RES_, 1, g.carrier, 0.5, True),
    "pocket-gauge": ("Resin", RES_, 1, g.plug, 0.5, True),
    "old-40-outline": ("PA12", SLS, 1, g.old40, 0.7, True),
    "tool-trial": ("Resin", RES_, 2, g.tool_trial, 0.5, True),
    "tool-handle": ("PA12", SLS, 1, g.tool_handle, 0.7, True),
    "tool-blade": ("316", WIRE, 2, g.blade, 0.25, False),
    "pull-plate": ("PA12", SLS, 2, g.pull_plate, 0.7, True),
    "leaf-block": ("PA12", SLS, 4, g.leaf_block, 0.7, True),
    "finger-frame": ("PA12", SLS, 1, fc.frame, 0.7, True),
    "finger-body": ("PA12", SLS, 1, fc.body, 0.7, True),
    "finger-face": ("PA12", SLS, 1, fc.face_plate, 0.7, True),
    "finger-leaf": ("Resin", RES_, 4, fc.leaf_part, 0.5, True),
    "pad-plate": ("FR4", "Copper-clad sheet, 0.4 in all, cut to outline", 1, g.pad_plate, None, False),
    "carrier-shim": ("Film", "Plastic film, 0.10, cut to outline", 10, g.shim, None, False),
}


# ── tools ────────────────────────────────────────────────────────────────────────────────────────────────────────────
def mesh(shape, tol=0.04, ang=0.35):
    v, t = shape.tessellate(tol, ang)
    p = np.array([q.toTuple() for q in v])
    return p[np.array(t, int)]


def overlap(a, b):
    A, B = a.BoundingBox(), b.BoundingBox()
    if A.xmin > B.xmax or B.xmin > A.xmax or A.ymin > B.ymax or B.ymin > A.ymax or A.zmin > B.zmax or B.zmin > A.zmax:
        return 0.0
    return float(abs(a.intersect(b).Volume()))


def closed(t):
    """Edges not shared by an even number of triangles, and the enclosed volume."""
    _, idx = np.unique(np.round(t.reshape(-1, 3), 4), axis=0, return_inverse=True)
    f = idx.reshape(-1, 3)
    f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    e = np.sort(np.concatenate([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]]), axis=1)
    _, n = np.unique(e, axis=0, return_counts=True)
    return int((n % 2 != 0).sum()), float(np.einsum("ij,ij->i", t[:, 0], np.cross(t[:, 1], t[:, 2])).sum() / 6)


@njit(cache=False)
def _cast(O, D, T, N):
    out = np.full(len(O), 1e9)
    for i in range(len(O)):
        o, d = O[i], D[i]
        for j in range(len(T)):
            e = N[j, 0] * d[0] + N[j, 1] * d[1] + N[j, 2] * d[2]
            if e < 0.94:  # only a face whose back looks at the start, within 20 degrees
                continue
            s = (N[j, 0] * (T[j, 0, 0] - o[0]) + N[j, 1] * (T[j, 0, 1] - o[1]) + N[j, 2] * (T[j, 0, 2] - o[2])) / e
            if s < 0.02 or s > out[i]:
                continue
            q = o + d * s
            ok = True
            for k in range(3):
                a, b = T[j, k], T[j, (k + 1) % 3]
                c0, c1, c2 = b - a, q - a, N[j]
                if (c0[1] * c1[2] - c0[2] * c1[1]) * c2[0] + (c0[2] * c1[0] - c0[0] * c1[2]) * c2[1] + (c0[0] * c1[1] - c0[1] * c1[0]) * c2[2] < -1e-7:
                    ok = False
                    break
            if ok:
                out[i] = s
    return out


def thinnest(t, n):
    """Least wall met by n rays through the material, and where. A sample, not a proof."""
    N = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
    A = np.linalg.norm(N, axis=1)
    t, N, A = t[A > 1e-9], N[A > 1e-9], A[A > 1e-9]
    N = N / A[:, None]
    rng = np.random.default_rng(1)
    i = rng.choice(len(t), n, p=A / A.sum())
    u, v = rng.random(n), rng.random(n)
    u, v = np.where(u + v > 1, 1 - u, u), np.where(u + v > 1, 1 - v, v)
    p = t[i, 0] + u[:, None] * (t[i, 1] - t[i, 0]) + v[:, None] * (t[i, 2] - t[i, 0])
    h = _cast(p, -N[i], t, N)
    k = int(np.argmin(h))
    return float(h[k]), [round(float(x), 1) for x in p[k]]


# ── a wrongly turned module, leant and twisted: a second writing of wrongTurn() in module/geometry.ts ─────────────────
PAD = 2.0  # J: contact pads as discs, for the distance of the gold alone
LEAN = 20 * RAD  # as module.ts
CLEAR, KTOL = g.PHALF - g.HALF, I["key"]["toleranceEach"]
SIDE, KEYLOOSE = g.HALF + CLEAR + 0.075, g.KEY + CLEAR + 2 * KTOL  # every play in the wrong turn's favour


@njit(cache=False)
def _inside(x, y, side, key):
    for a in range(0, 360, 60):
        if x * math.cos(a * math.pi / 180) + y * math.sin(a * math.pi / 180) > side + 1e-9:
            return False
    return y <= key + 1e-9


@njit(cache=False)
def _rot(v):
    """Leaning by the vector (v0, v1), after a twist v2."""
    th = math.hypot(v[0], v[1])
    kx, ky = (v[0] / th, v[1] / th) if th > 0 else (1.0, 0.0)
    c, s, d = math.cos(th), math.sin(th), 1 - math.cos(th)
    L = np.array([[c + kx * kx * d, kx * ky * d, ky * s], [kx * ky * d, c + ky * ky * d, -kx * s], [-ky * s, kx * s, c]])
    cw, sw = math.cos(v[2]), math.sin(v[2])
    return L @ np.array([[cw, -sw, 0.0], [sw, cw, 0.0], [0.0, 0.0, 1.0]])


@njit(cache=False)
def _deep(v, B, pads, proud, mouth, back, side, key, most=LEAN):
    """How far in the back's middle can go in this pose, and what the pads and the plastic back then reach over the pins."""
    if math.hypot(v[0], v[1]) > most:
        return None
    R = _rot(v)
    P = np.empty((len(B), 3))
    for i in range(len(B)):
        P[i] = R @ np.array([B[i, 0], B[i, 1], 0.0])
        P[i, 0] += v[3]
        P[i, 1] += v[4]
    up = -R[:, 2]

    def fits(D):
        for i in range(len(P)):
            p, q = P[i], P[(i + 1) % len(P)]
            rp, rq = p[2] + D, q[2] + D
            if rp >= mouth:
                t = (rp - mouth) / -up[2]
                if not _inside(p[0], p[1], side, key) or not _inside(p[0] + up[0] * t, p[1] + up[1] * t, side, key):
                    return False
            if (rp >= mouth) != (rq >= mouth):
                t = (mouth - rp) / (rq - rp)
                if not _inside(p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t, side, key):
                    return False
        return True

    lo, hi = mouth - 12.0, back
    if not fits(lo):
        return None
    for _ in range(24):
        m = (lo + hi) / 2
        if fits(m):
            lo = m
        else:
            hi = m
    a = b = -99.0
    for i in range(len(pads)):
        a = max(a, (R @ np.array([pads[i, 0], pads[i, 1], proud]))[2] + lo)
        x, y = PINXY[i, 0] - v[3], PINXY[i, 1] - v[4]
        b = max(b, lo + (R[0, 2] * x + R[1, 2] * y) / -R[2, 2])
    return a, b, lo


PINXY = np.array(g.PINS, float)


@njit(cache=False)
def _search(B, pads, proud, mouth, back, side, key, aim, seed, most=LEAN):
    np.random.seed(seed)
    scale = np.array([0.25, 0.25, 0.06, 1.5, 1.5])
    best, bv = -99.0, np.zeros(5)
    for _ in range(30):
        v = scale * (np.random.random(5) * 2 - 1)
        h = _deep(v, B, pads, proud, mouth, back, side, key, most)
        step = 1.0
        for _ in range(900):
            u = v + scale * step * 0.5 * (np.random.random(5) * 2 - 1)
            e = _deep(u, B, pads, proud, mouth, back, side, key, most)
            if e is not None and (h is None or e[aim] > h[aim]):
                h, v = e, u
            else:
                step = max(0.002, step * 0.99)
        if h is not None and h[aim] > best:
            best, bv = h[aim], v.copy()
    return best, bv


def pose(v, D):
    """The same pose for a solid whose seated back is at r = BACK."""
    R = _rot(np.array(v))
    pl = cq.Plane(origin=(v[3], v[4], D), xDir=tuple(R[:, 0]), normal=tuple(R[:, 2]))
    return pl.location * cq.Location(cq.Vector(0, 0, -g.BACK))


def assembly(P):
    """One full dummy, latched, in its own frame, and what stands behind its socket."""
    leaves = g.both(g.leaf_part("leaf-acetal")).val()
    mod = {"module-body": P["module-body"], "module-face": P["module-face"], "leaves": leaves, "post": P["post"], "stop pins": g.stop_pins().val(), "cap": P["cap-printed"], "soft pad": g.soft_pad().val(), "pad plate": P["pad-plate"], "seat disc": g.seat_disc().val()}
    fix = {"contact-carrier": cq.Workplane(obj=P["contact-carrier"]).translate((0, 0, g.SHIMS)).val(), "contacts": g.contacts().val(), "landing-bridge": P["landing-bridge"]}
    return mod, fix


def run(say=print, files=False):
    t0, FAIL, OUT = time.time(), [], {"_generator": "hardware/design/helmet45/test-piece/make.py", "_status": "Calculated from the solids. Nothing has been printed or measured.", "interfaceVersion": I["version"]}

    def need(ok, text):
        if not ok:
            FAIL.append(text)
            say("FAIL " + text)

    tick = lambda s: say(f"[{time.time() - t0:5.1f} s] {s}")
    S = g.SOCK
    P = {n: p[3]().val() for n, p in PARTS.items()}
    M = {n: mesh(v) for n, v in P.items()}
    tick("solids built")

    # 1. every part: one closed solid, volume, mass, wall
    OUT["parts"] = {}
    for n, (mat, proc, count, _, least, stl) in PARTS.items():
        s, m = P[n], M[n]
        o, v = closed(m)
        b, vol = np.ptp(m.reshape(-1, 3), axis=0), s.Volume()
        wall, at = thinnest(m, 6000 if n.endswith("frame") else 2500) if least else (None, None)
        OUT["parts"][n] = {"number": count, "process": proc, "volumeCm3": round(vol / 1000, 2), "gramsEach": round(vol * g.DENS.get(mat, 1.38) / 1000, 2), "boxMm": [round(float(x), 1) for x in b], "leastWallMm": wall and round(wall, 2), "leastWallAt": at, "wallNeededMm": least}
        need(s.isValid() and len(s.Solids()) == 1, f"{n}: not one valid solid")
        need(o == 0, f"{n}: mesh has {o} open edges")
        need(abs(v / vol - 1) < 0.015, f"{n}: mesh volume is off by {100 * (v / vol - 1):.1f} %")
        need(not least or wall >= least - 0.03, f"{n}: wall {wall and round(wall, 2)} at {at}, {proc} needs {least}")
        if files:
            q = cq.importers.importStep(os.path.join(HERE, "step", n + ".step")).val()
            need(abs(q.Volume() / vol - 1) < 1e-4, f"step/{n}.step differs")
            if stl:
                o, v = closed(read_stl(os.path.join(HERE, "stl", n + ".stl")))
                need(o == 0 and abs(v / vol - 1) < 0.015, f"stl/{n}.stl is open or differs")
    tick("parts")

    # 2. the module seated the right way, in all three sockets
    pair = lambda n, sq=False, t=None: g.both(g.leaf_part(n, sq, t)).val()
    L = {n: {"rest": pair(n), "opened": pair(n, True)} for n in g.LEAVES}
    mod, fix = assembly(P)
    at = lambda v, i, d=0.0: v.moved(g.loc(S[i], d))
    F = P["frame"]
    near = [F.intersect(g.place(g.keyed(28, -8, 27), s).val()) for s in S]
    C = OUT["clashMm3"] = {}

    def clash(label, a, b):
        v = overlap(a, b)
        C[label] = round(v, 3)
        need(v <= TOL, f"overlap {label}: {v:.2f} mm3")

    allp = {**mod, **fix}
    names = list(allp)
    for i, a in enumerate(names):
        for b in names[i + 1:]:
            clash(f"{a} / {b}", allp[a], allp[b])
    for n in L:
        for q in ("rest", "opened"):
            for b in ("module-body", "module-face", "blank"):
                clash(f"{n} {q} / {b}", L[n][q], P[b])
    for i, s in enumerate(S):
        for n, v in {**allp, "blank": P["blank"], "witness-block": P["witness-block"], "printed leaves": L["leaf-printed"]["rest"], "pocket-gauge": P["pocket-gauge"]}.items():
            clash(f"{s['id']}: {n} / frame", at(v, i), near[i])
    for i, j in ((0, 1), (1, 2), (0, 2)):
        for n in fix:
            for m in fix:
                clash(f"{n} of {S[i]['id']} / {m} of {S[j]['id']}", at(fix[n], i), at(fix[m], j))
    # way in and out: with the catch open the module lies inside a prism, the cap in a cylinder; both are swept over 20 mm. Section 5 sweeps the tool
    sq = {n: L[n]["opened"].cut(g.keyed(g.HALF + 0.14, -5, 20, g.KEY + 0.14).val()).Volume() for n in L}
    need(max(sq.values()) < TOL and P["module-body"].cut(g.keyed(g.HALF + 0.01, -5, 20, g.KEY + 0.01).val()).Volume() < TOL, "the open module stands outside the space it sweeps")
    WAY = OUT["straightOutPastNeighbours"] = {}
    prism, capway = g.keyed(g.HALF + 0.14, -21, g.FIN - 0.001, g.KEY + 0.14).val(), g.cyl(g.CAP, -5, g.SHELL + 1.4).val()
    clash("way of the cap / carrier", capway, fix["contact-carrier"])
    clash("way of the cap / contacts", capway, g.contacts(g.TIP).val())
    for i, s in enumerate(S):
        clash(f"{s['id']}: way in / frame", at(prism, i), near[i])
        clash(f"{s['id']}: way of the cap / frame", at(capway, i), near[i])
        for j in range(3):
            if j != i:
                out_, other = g.keyed(g.HALF, -21, g.BACK, rnd=g.ROUND).val(), at(P["module-body"], j)
                v, least = overlap(at(out_, i), other), 0.0
                if v > TOL:  # it meets the neighbour on its way straight out: does it pass when it uses its play?
                    move = {d / 20: min(overlap(at(out_.moved(cq.Location(cq.Vector(d / 20 * math.cos(a), d / 20 * math.sin(a), 0))), i), other) for a in np.linspace(0, 2 * math.pi, 25)) for d in range(1, 9)}
                    least = min((d for d, w in move.items() if w <= 0.002), default=9)
                WAY[f"{s['id']} out past {S[j]['id']}"] = {"overlapMm3": round(v, 2), "sidewaysNeeded": least}
                need(least <= CLEAR + 1e-9, f"{s['id']} cannot leave past {S[j]['id']} within its play")
    tick("right turn: seated, open, way in and out")

    # 3. the five wrong turns: pressed square on the solids, then leant and twisted
    K = OUT["wrongTurns"] = {"pressedSquare": {}, "leantAndTwisted": {}}
    solid = P["module-body"].fuse(P["module-face"])
    spin = lambda v, t: v.rotate(cq.Vector(0, 0, 0), cq.Vector(0, 0, 1), t)
    for t in range(60, 360, 60):
        v = [overlap(at(spin(solid, -t), i, 1.5 + g.MOUTH - g.BACK), near[i]) for i in range(3)]
        K["pressedSquare"][str(t)] = {"overlapMm3Pressed1p5IntoTheMouth": [round(x, 1) for x in v]}
        need(min(v) > 1, f"a module turned {t} degrees is not stopped at the mouth")
    tip = g.HALF * 2 / g.S3 - g.ROUND * (2 / g.S3 - 1)
    ring = g.keyed(30, g.MOUTH, 20).cut(g.keyed(SIDE, 0, 21, KEYLOOSE)).val()
    pins, away = g.contacts(g.TIP).val(), P["pad-plate"].fuse(mod["seat disc"])
    gold = g.bundle([g.cyl(PAD, g.PADS - 0.05, g.PADS, *p) for p in g.PINS]).val()
    base = []
    for a in range(0, 360, 60):  # outline of the back with rounded corners, taken as short flats like module.ts
        b = (a + 90) * RAD
        if a == 0:
            base += [(c[0], c[1]) for c in g.corners(g.HALF, g.KEY)[:2]]
        else:
            w = (g.HALF * 2 / g.S3 - tip) * g.S3
            base += [(tip * math.cos(b) + w * math.sin(b), tip * math.sin(b) - w * math.cos(b)), (tip * math.cos(b) - w * math.sin(b), tip * math.sin(b) + w * math.cos(b))]
    byLean = []
    for t, there in zip(range(60, 360, 60), I["key"]["checks"]["wrongTurns"]):
        assert there["turnDeg"] == t
        c, s = math.cos(-t * RAD), math.sin(-t * RAD)  # seen from the head and anticlockwise, as interface.json counts; that is clockwise about r
        rt = lambda q: np.array([(x * c - y * s, x * s + y * c) for x, y in q])
        proud = g.PADS - g.BACK
        args = (rt(base), rt(g.PINS), proud, g.MOUTH, g.BACK, SIDE, KEYLOOSE)
        (a, va), (b, vb) = (max((_search(*args, aim, k) for k in (1, 2)), key=lambda z: z[0]) for aim in (0, 1))
        tipWorst = g.TIP - 0.1
        r = K["leantAndTwisted"][str(t)] = {"padsToPinTips": round(tipWorst - a, 1), "backToPinTips": round(tipWorst - b, 1), "interfaceSaysBack": there["plasticBackToPinTips"], "leanDeg": round(math.hypot(va[0], va[1]) / RAD, 1), "twistDeg": round(float(va[2]) / RAD, 1)}
        need(min(r["padsToPinTips"], r["backToPinTips"]) > 1.0, f"turned {t}: a wrong turn comes within 1.0 of a pin, so the witness block would be marked")
        # the worst poses again with the solids: do they fit the pocket at its loosest, and what is left to the pins and the witness block?
        def solids(v, most):
            D = _deep(v, *args, most * RAD)[2]
            q = lambda w: spin(w, -t).moved(pose(v, D))
            return q(solid), q(away), overlap(q(solid), ring), q(gold)

        bad, gaps = 0.0, {}
        for most in (20, 22, 24, 26):
            for v in (va, vb) if most == 20 else [_search(*args, aim, 1, most * RAD)[1] for aim in (0, 1)]:
                p, q, o, au = solids(v, most)
                bad = max(bad, o)
                gaps.setdefault(most, [99, 99, 99])
                gaps[most] = [min(gaps[most][0], q.distance(pins)), min(gaps[most][1], p.distance(pins)), min(gaps[most][2], au.distance(pins))]
                if most == 20:
                    clash(f"turned {t}, leant / witness block", p.fuse(q), P["witness-block"])
        r["solidsLeastGapToPins"], r["poseOverlapWithPocketMm3"] = [round(x, 1) for x in gaps[20][:2]], round(bad, 2)
        byLean.append(gaps)
        need(bad < 3, f"turned {t}: the pose found does not fit the pocket ({bad:.1f} mm3)")
        need(min(gaps[20]) > 1.0, f"turned {t}: the solids come within 1.0 of a pin")
    deg, says = K["leantAndTwisted"].values(), I["key"]["checks"]["wrongTurns"]
    K["leastGapOfSolidsByLeanDeg"] = {str(d): {"goldPadsAlone": round(min(x[d][2] for x in byLean), 1), "wholePadPlate": round(min(x[d][0] for x in byLean), 1), "plasticBack": round(min(x[d][1] for x in byLean), 1)} for d in byLean[0]}
    need(min(r["backToPinTips"] for r in deg) <= min(w["plasticBackToPinTips"] for w in says) + 0.2, "the least gap of the plastic back is larger than in interface.json, so this search is too weak")
    LE = I["key"]["checks"]["leant"]
    K["interfaceSaysLeastGold"] = {**{str(d): min(t[f"at{d}"]["gold"] for t in LE["turns"]) for d in (20, 22, 24)}, "anyLean": LE["leastGoldAtAnyLean"]}
    need(all(K["leastGapOfSolidsByLeanDeg"][str(d)]["goldPadsAlone"] >= LE["leastGoldAtAnyLean"] - 0.4 for d in (20, 22, 24, 26)), "gold comes nearer to a pin than interface.json says")
    K["note"] = "Leant by 20 degrees at most, as module.ts assumes; leastGapOfSolidsByLeanDeg goes past that. A search in a pocket with every play in the wrong turn's favour, then tested with the solids. A search is not a proof. padsToPinTips is the depth of the pad field as an endless plane; wholePadPlate is the plate as built, plastic and copper; padsToPinTips and backToPinTips measure depth only, to pins 0.1 longer than drawn, as in module.ts; the solids' gaps are true distances to the pins as drawn"
    tick("wrong turns")

    # 4. clearances: drawn, at the design's worst sizes, and with the print's spread
    sls, res = PRINT[SLS], PRINT[RES_]
    X = OUT["clearancesMm"] = {}
    cut = lambda v, *b: v.intersect(g.box(*b).val())
    drawn = {
        "module to pocket, each side": (at(cut(P["module-body"], -30, 30, 9, 21, 7, 14), 1).distance(F), CLEAR, 0.05 + 0.1, sls, "worst: 0.05 a side of the module, 0.1 of the pocket (J)"),
        "cut corner to pocket": (at(cut(P["module-body"], -3, 3, 21, 30, 7, 14), 1).distance(F), g.PKEY - g.KEY, 2 * KTOL, sls, "worst: 0.1 each, interface.json"),
        "catch flat to ledge": (g.LEDGE - g.HALF, I["pocket"]["clearAtHooks"], 0.05 + 0.1, sls, "worst: as the first row"),
        "hook holds on ledge": (g.HOOK_OUT - g.LEDGE, I["catches"]["holdsOn"]["nominal"], g.HOOK_OUT - g.LEDGE - I["catches"]["holdsOn"]["worst"], sls, "worst: interface.json"),
        "cap to hole in the floor": ((g.HOLE - g.CAP) / 2, (g.HOLE - g.CAP) / 2, CLEAR + 0.1, sls, "worst: module moved to one side"),
        "cap to contact collars": (min(math.hypot(*p) for p in g.PINS) - 0.99 - g.CAP / 2, 2.47, CLEAR + 0.1, sls, "worst: module moved to one side"),
        "printed cap on post, across": (0.4, None, 0, 0.15, "the aluminium cap has 0.2"),
        **{f"{n}: hook face clears its ledge with the U tool": (g.LEDGE - cut(L[n]["opened"], 15, 30, 3.2, 8, 5.4, 5.501).BoundingBox().xmax, I["catches"]["hookClearsWhenOpen"]["tool"] if n == "leaf-acetal" else None, g.K["worst"], sls, "worst: interface.json") for n in L},
        **{f"{n}: the same with the hex key": (g.LEDGE - cut(pair(n, True, g.K["keyAF"]), 15, 30, 3.2, 8, 5.4, 5.501).BoundingBox().xmax, I["catches"]["hookClearsWhenOpen"]["hexKey"] if n == "leaf-acetal" else None, g.K["worst"], sls, "worst: interface.json") for n in L},
        **{f"{n}: the whole hook clears the ledge, {w}": (g.LEDGE - cut(pair(n, True, t), 15, 30, 3.2, 8, 5.4, 7.6).BoundingBox().xmax, None, g.K["worst"], sls, "the hook leans when open; its tip slopes back for that") for n in L for w, t in (("U tool", g.K["blade"]), ("hex key", g.K["keyAF"]))},
        **{f"{n}, open, to the wall behind": (cut(L[n]["opened"], 15, 30, -7, 7, 4.9, 11).distance(cut(P["module-body"], 15, 20.4, -8, 8, 5.5, 12)), None, 0.05, sls, "worst: 0.05 (J)") for n in L},
        "tool tip in its slot": (g.PHALF - g.K["slotTo"] - g.K["blade"], g.MODULE["catches"]["slotSpareEach"], 0.05, sls, "worst: 0.05 (J)"),
        "nib over the groove's floor": (g.PHALF - g.K["blade"] - g.K["nib"] - g.K["slotTo"] + g.K["nibGroove"], None, 0.05, sls, "worst: 0.05 (J)"),
        "tails of the pins to the shell": (g.SHELL - g.FOUT - g.PIN_BELOW, None, 0.15, res, "J"),
    }
    for n, (cad, says, less, spread, note) in drawn.items():
        X[n] = {"drawn": round(cad, 2), "interface": says and round(says, 2), "designWorst": round(cad - less, 2), "asPrintedWorst": round(cad - spread, 2), "note": note}
        need(says is None or abs(cad - says) < 0.02, f"{n}: drawn {cad:.2f}, interface.json {says}")
        need(cad - less >= -0.005, f"{n}: no clearance at the design's worst sizes")
    nominal = I["contacts"]["pinHeightAboveBoard"] - I["backFloor"]["thick"] + I["contacts"]["padsProudOfBack"] - g.PLAY
    T = OUT["contactTravelMm"] = {"nominal": round(nominal, 2), "fromSolids": round(g.PADS - g.TIP, 2), "limits": [0.30, g.STROKE], "with0to10ShimsOf0p1": [round(nominal + g.SHIMS - 0.1 * k, 2) for k in range(11)], "seatPadClosesLaterBy": round(g.PADS - P["pad-plate"].BoundingBox().zmin - g.seat_disc().val().BoundingBox().zlen, 2)}
    need(abs(T["fromSolids"] - 0.81) < 0.005 and T["seatPadClosesLaterBy"] == 0.15, "contact travel differs from module.md")
    B = OUT["capAndPost"] = {"travelInUntilThePostStopsIt": round(I["heatPost"]["capTopAtR"] - 1 - g.POST1, 2), "travelOutUntilThePinsStopIt": 1.5, "springLengthDrawn": round(I["heatPost"]["capTopAtR"] - 1 - g.BORE_TO, 1), "springForceN": I["heatPost"]["springN"]}
    need(abs(B["travelInUntilThePostStopsIt"] - I["heatPost"]["capTravelIn"]) < 0.01, "cap travel inward differs from interface.json")
    need(at(mod["soft pad"], 1).distance(at(fix["landing-bridge"], 1)) < 0.001, "the cap's pad does not touch the landing bridge")
    need(all(at(L["leaf-acetal"]["rest"], i).distance(near[i]) < 0.001 for i in range(3)), "the hooks do not rest on the ledges")
    tick("clearances")

    # 5. neighbours, and the tool on its way in and out
    whole = cq.Compound.makeCompound([P["module-body"], P["module-face"]])
    N = OUT["neighbours"] = {"sockets": [s["id"] for s in S], "rightHanded": all(abs(g.handed(s) - 1) < 1e-3 for s in S), "pairs": {}}
    for i, j in ((0, 1), (1, 2), (0, 2)):
        gap = at(whole, i).distance(at(whole, j))
        N["pairs"][f"{S[i]['id']}-{S[j]['id']}"] = {"moduleToModule": round(gap, 2), "angleDeg": round(math.degrees(math.acos(S[i]["N"] @ S[j]["N"])), 1), "centres": round(float(np.linalg.norm(S[i]["P"] - S[j]["P"])), 2)}
        need(gap >= 0.85, f"modules {S[i]['id']} and {S[j]['id']} come within 0.85")
    U = OUT["tool"] = {"bladeToNeighbourMm": {}, "handleSeatedToNeighbourMm": {}, "handleSeatedToFrameMm": {}}
    way, keyway = g.tool_way().val(), g.both(g.key_blade(g.ROOT - 0.01)).val()
    blades, handle = g.both(g.blade()).val(), P["tool-handle"]
    trial = P["tool-trial"]
    for i, s in enumerate(S):
        rest = [at(whole, j) for j in range(3) if j != i]
        for q in (1, -1):
            v = at(way if q > 0 else way.rotate(cq.Vector(0, 0, 0), cq.Vector(0, 0, 1), 180), i)
            U["bladeToNeighbourMm"][f"{s['id']}, {'beside the contacts' if q > 0 else 'opposite'}"] = round(min(v.distance(r) for r in rest), 2)
        for n, v in (("way of the blades", g.both(g.tool_way()).val()), ("way of the hex key", keyway), ("blades, seated", blades), ("printed trial tool, seated", trial)):
            clash(f"{s['id']}: {n} / frame", at(v, i), near[i])
        U["handleSeatedToNeighbourMm"][str(s["id"])] = round(min(at(handle, i).distance(r) for r in rest), 1)
        U["handleSeatedToFrameMm"][str(s["id"])] = round(at(handle, i).distance(F), 1)
        said = next(q for q in g.LAYOUT["sockets"] if q["id"] == s["id"])["toolClearanceMm"]
        got = min(v for k, v in U["bladeToNeighbourMm"].items() if k.startswith(str(s["id"])))
        need(got >= said - 0.1, f"tool at {s['id']}: {got} to a neighbour, layout45.json says {said}")
    for n, v in (("way of the blades", g.both(g.tool_way()).val()), ("blades, seated", blades), ("printed trial tool", trial), ("way of the hex key", keyway)):
        for b in ("module-body", "module-face", "blank"):
            clash(f"{n} / {b}", v, P[b])
    clash("handle / blades", handle, blades)
    for n in L:  # the springs of the leaves hold each blade on the pocket wall, 0.05 out of its middle place
        v = overlap(g.both(g.blade(g.PHALF)).val(), L[n]["opened"]) / 2
        m = g.leaf(n)["travel"]
        deep = min(g.PHALF - g.blade_t(r / 100) - (g.K["leafOut"] - m(r / 100)) for r in range(660, 1070, 5))
        U.setdefault("seatedBladeSlopePressesTheLeafByMm", {})[n] = round(max(0.0, -deep), 3)
        need(v < 0.25 and -deep < 0.05, f"blade on the wall / {n} open: {v:.2f} mm3")
    U["bladeEndToPinTipsMm"] = round(g.TIP - blades.BoundingBox().zmax - 0.1, 1)
    need(abs(U["bladeEndToPinTipsMm"] - g.MODULE["catches"]["bladeEndToPinTips"]) < 0.06, "the blade's end stands elsewhere than module.json says")
    # the longer blade against seal lip, leaf foot and pins: straight, then with the module pressed home, moved and leant as far as its play lets it. Tool, lip and foot go with the module, the pins do not
    lip = g.both(g.prof([(22.4, 13.4), (22.4, 13.9), (22.8, 12.8), (22.8, 12.3)], 9)).val()  # D: drawn in module/drawings.ts
    foot = cut(L["leaf-acetal"]["opened"], 15, 30, -8, 8, g.ROOT, 14)
    pins20, most = g.contacts(g.TIP - 0.1).val(), 99.0
    lean = math.degrees(math.atan(2 * CLEAR / (g.BACK - g.MOUTH)))
    for a in range(0, 360, 45):
        q = blades.rotate(cq.Vector(0, 0, g.BACK), cq.Vector(math.cos(a * RAD), math.sin(a * RAD), g.BACK), lean)
        for b in range(0, 360, 45):
            most = min(most, q.moved(cq.Location(cq.Vector(CLEAR * math.cos(b * RAD), CLEAR * math.sin(b * RAD), g.PLAY))).distance(pins20))
    U["bladeStaysClearOfMm"] = {"sealLip": round(blades.distance(lip), 2), "leafFoot": round(blades.distance(foot), 2), "leafFootInDepth": round(g.ROOT - blades.BoundingBox().zmax, 2), "pins, straight": round(blades.distance(pins20), 1), "pins, module pressed home, moved 0.3 and leant": round(most, 1), "leanDeg": round(lean, 1)}
    need(min(v for k, v in U["bladeStaysClearOfMm"].items() if k != "leanDeg") >= 1.0, "the blade comes within 1.0 of lip, foot or pins")
    U["bladeStopOnBorder"] = round(-1 - max(blades.intersect(g.box(20, 21.5, -3, 3, -5, 5).val()).BoundingBox().zmax, -9), 3)
    need(abs(U["bladeStopOnBorder"]) < 1e-3, "the step does not stand on the border")
    clash("block / leaf at rest", P["leaf-block"], cut(L["leaf-acetal"]["rest"], 0, 30, -9, 9, 0, 11))
    clash("block / module-body", P["leaf-block"], P["module-body"])
    U["leafMovesWhenBlockedMm"] = round(cut(L["leaf-acetal"]["rest"], 15, 30, -7, 7, 5.2, 6.8).distance(P["leaf-block"]), 2)
    need(U["leafMovesWhenBlockedMm"] < 0.3, "the block does not stop the leaf")
    W = OUT["frameWallMm"] = {}
    for i, s in enumerate(S):  # through the frame outward at each hook: behind the ledge, behind the recess, behind the plain wall
        for q in (1, -1):
            for w in (5, -5):
                t = []
                for x0, r in ((g.PHALF + 0.31, 3.7), (I["pocket"]["hookRecess"]["atY"] + 0.001, 6.0), (g.PHALF + 0.001, 10.0)):
                    seg = at(cq.Edge.makeLine(cq.Vector(q * x0, q * w, r), cq.Vector(q * (x0 + 12), q * w, r)), i).intersect(F).Edges()
                    a0 = cq.Vector(*g.pt(s, q * x0, q * w, r))
                    first = [e for e in seg if min((e.startPoint() - a0).Length, (e.endPoint() - a0).Length) < 0.01]
                    t.append(round(sum(e.Length() for e in first), 2))
                W[f"{s['id']}, {'beside the contacts' if q > 0 else 'opposite'}, {'+' if w > 0 else '-'}"] = {"behindRecess": t[1], "behindPlainWallAt10": t[2], "true": t[1] < 0.9}
                need(t[1] >= 0.84, f"frame wall behind a hook recess of {s['id']}: {t[1]}")
    need(sum(v["true"] for v in W.values()) >= 4, "fewer than four recesses have the true 0.85 wall")
    H = OUT["wholeHookClearsMm"] = {}
    for w, t, c0 in (("U tool", g.K["blade"], g.MODULE["catches"]["tool"]), ("hex key", g.K["keyAF"], g.MODULE["catches"]["hexKey"])):
        v = cut(pair("leaf-acetal", True, t), 15, 30, 3.2, 8, 5.4, 7.6)
        p = mesh(v, 0.005).reshape(-1, 3)
        k = p[p[:, 0].argmax()]
        x = g.LEDGE - float(k[0])
        H[w] = {"drawn": round(x, 3), "atDepth": round(float(k[2]), 2), "worst": round(x - g.K["worst"], 2), "withAHair": round(x - g.K["hair"], 2), "withAHairWorst": round(x - g.K["worst"] - g.K["hair"], 2), "withALayerWorst": round(x - g.K["worst"] - g.K["layer"], 2), "moduleSaysWithAHairWorst": c0["withAHairWorst"]}
        need(abs(H[w]["withAHairWorst"] - c0["withAHairWorst"]) < 0.02, f"whole hook, {w}: {H[w]}")
    # blade against the leaf: all the way in, the ridge pushed by whatever part of the blade is beside it
    unit, room = (lambda r, b=g.leaf("leaf-acetal"): b["travel"](r) / b["travel"](g.K["ridgeR"])), {}
    thick = lambda r: g.blade_t(r) if r >= g.K["nibR"][0] else g.K["blade"] if r >= 5 else g.K["shank"]
    for up in np.arange(0, g.K["bladeEnd"] - g.K["ridgeR"], 0.02):  # up: how far the blade still has to go
        push = max(0.0, max(g.K["ridge"] - g.PHALF + thick(r + up) for r in (g.K["ridgeR"], g.K["ridgeR"] + 0.05, g.K["ridgeR"] + 0.1)))
        room[round(float(up), 2)] = min(g.PHALF - thick(r + up) - (g.K["leafOut"] - push * unit(r)) for r in np.arange(g.K["ridgeR"] + 0.21, g.K["bladeEnd"] - up, 0.02)) if g.K["bladeEnd"] - up > g.K["ridgeR"] + 0.22 else 9.0
    U["bladeToLeafBehindTheRidgeMm"] = {"seated": round(room[0.0], 3), "leastOnTheWayIn": round(min(room.values()), 3), "withThisFarToGo": min(room, key=room.get)}
    need(min(room.values()) >= 0.0, f"the blade touches the leaf behind the ridge: {U['bladeToLeafBehindTheRidgeMm']}")
    # way out past seated neighbours
    V = OUT["wayOut"] = wayout.lean_table(g.LAYOUT, g.IDS)
    V["capRimToItsHoleMm"] = {f"{d} deg": wayout.cap_room(d) for d in (0, 1, 2, 3)}
    every = sorted((round(wayout.straight(g.LAYOUT, s["id"], j), 2), s["id"], j) for s in g.LAYOUT["sockets"] for j in s["neighbours"])
    OUT["wayOutStraightWholeHelmet"] = [f"{i} past {j}: {v}" for v, i, j in every[:8]]
    need(every[0][0] >= 0.25, f"a module cannot come straight out: {every[0]}")
    # the seated tool on a leaning module: does it reach a neighbour?
    lo = 99.0
    for i in range(3):
        for a in range(0, 360, 60):
            q = P["tool-handle"].rotate(cq.Vector(0, 0, g.BACK), cq.Vector(math.cos(a * RAD), math.sin(a * RAD), g.BACK), 3)
            for d in (0, 6, 12):
                lo = min([lo] + [at(q, i, -d).distance(at(whole, j)) for j in range(3) if j != i])
    U["handleToNeighbourModuleLeant3degMm"] = round(lo, 1)
    tick("neighbours and tool")

    # 5b. the finger piece
    Z = OUT["fingerPiece"] = {}
    ff, body, face = P["finger-frame"], P["finger-body"], P["finger-face"]
    fl = {q: g.both(fc.leaf_part(q)).val() for q in (False, True)}
    beside = g.place(fc.stand_in(), fc.NEAR[fc.STAND_IN]).val()
    for q, v in fl.items():
        clash(f"finger leaf {'squeezed' if q else 'at rest'} / finger body and face", v, cq.Compound.makeCompound([body, face]))
    for n, v in (("body", body), ("face", face), ("leaves at rest", fl[False]), ("way in", prism)):
        clash(f"finger {n} / finger frame", v, ff)
    clash("finger body / finger face", body, face)
    clash("contact carrier / finger frame", fix["contact-carrier"], ff)
    need(fl[True].cut(g.keyed(g.HALF + 0.14, -5, 20, g.KEY + 0.14).val()).Volume() < TOL, "the squeezed finger leaf stands outside the way out")
    need(fl[False].distance(ff) < 0.001, "the finger hooks do not rest on their ledges")
    edge = lambda q: cq.Edge.makeLine(cq.Vector(q * g.HALF, -7, -0.9), cq.Vector(q * g.HALF, 7, -0.9)).distance(beside)
    Z.update({"copyOfSocket": fc.ID, "fixedNeighbour": fc.STAND_IN, "roomAtTheFaceMm": round(min(edge(1), edge(-1)), 2), "layoutSaid": fc.ROOM_SAID, **{k: round(v, 2) for k, v in fc.leaf().items() if not callable(v)}, "designSqueezeN": fc.I3["catches"]["squeezeEachSideN"]})
    need(abs(Z["roomAtTheFaceMm"] - fc.ROOM_SAID) <= 0.1, "the finger room differs from the frozen layout")
    tick("finger piece")

    # 6. mass
    G = lambda n: OUT["parts"][n]["gramsEach"]
    parts = [("module-body", 1), ("module-face", 1), ("leaf-acetal", 2), ("post", 1), ("cap-printed", 1), ("pad-plate", 1)]
    small = 0.3 + 1.0  # stop pins, spring, glue, soft pad (J)
    bare = sum(G(n) * k for n, k in parts) + small
    com = lambda v: v.Center().z
    mid = (sum(G(n) * k * com(P[n]) for n, k in parts) + small * 15) / bare
    want, real = I["massG"]["module"], 8.3  # real: J, from the weights in module.md section 9 and the depths of its section
    room = g.keyed(21, 4, g.BACK - 2).cut(g.cyl(16, 0, 20)).cut(g.box(17.7, 30, -8, 8, 0, 20)).cut(g.box(-30, -17.7, -8, 8, 0, 20)).val()
    lead = want - bare
    OUT["mass"] = {"withoutBallastG": round(bare, 1), "targetG": want, "ballastG": round(lead, 1), "ballastRoomCm3": round(room.Volume() / 1000, 1), "densityNeeded": round(lead / (room.Volume() / 1000), 1), "balanceDepthWantedMm": real, "ballastMiddleAtDepthMm": round((want * real - bare * mid) / lead, 1), "nylonG": round(sum(p["gramsEach"] * p["number"] for p in OUT["parts"].values() if p["process"] == SLS), 1)}
    need(lead > 0 and OUT["mass"]["densityNeeded"] < 7, "22 g cannot be reached with steel")
    need(4 < OUT["mass"]["ballastMiddleAtDepthMm"] < 12, "the ballast does not balance inside the body")

    # 7. leaves, and the pull that loads one hook as module.md does
    OUT["leaves"] = {n: {k: round(v, 2) for k, v in g.leaf(n).items() if not callable(v)} for n in g.LEAVES}
    a, C0 = OUT["leaves"]["leaf-acetal"], g.MODULE["catches"]
    for k, want_ in (("forceN", C0["tool"]["forceEachLeafN"]), ("strainPct", C0["tool"]["strainPct"]), ("hookMoves", C0["tool"]["hookMoves"]), ("foldsSlowlyAtN", C0["holdsUntilItFoldsN"]), ("foldsAtN", C0["lastResort"]["eachLeafFoldsAtN"])):
        need(abs(a[k] / want_ - 1) < 0.01, f"leaf: {k} is {a[k]}, module.json says {want_}")
    con, spring, arm = I["contacts"]["springForceAllN"], I["heatPost"]["springN"], (g.HALF + I["contacts"]["middleOfFieldAtY"]) / (2 * g.HALF)
    worstHook = I["contacts"]["springForceAllWorstN"] * arm + I["heatPost"]["springWorstN"] / 2 + 10
    OUT["forcesN"] = {"byFriction": {n: {str(mu): g.swap(n, mu) for mu in (0.1, 0.2, 0.3)} for n in g.LEAVES},
                      "moduleSays": {"letGo": C0["pushToolN"], "hexKeyEachSide": C0["pushKeyEachSideN"], "pastTheHooks": C0["insertAtTheHooksN"], "pressHome": C0["insertN"], "pressHomeWorst": C0["insertWorstN"]},
                      "pullThatFoldsBothLeavesOfADummyWithoutSprings": {n: round(2 * OUT["leaves"][n]["foldsAtN"], 0) for n in g.LEAVES}, "hookBesideContactsWorstWith10NHairPull": round(worstHook, 1), "middlePullThatGivesIt": round(2 * (worstHook - con * arm - spring / 2), 0)}
    f = OUT["forcesN"]["byFriction"]["leaf-acetal"]["0.2"]
    need(abs(f["letGo"] / C0["pushToolN"] - 1) < 0.02 and abs(f["pastTheHooks"] / C0["insertAtTheHooksN"] - 1) < 0.02, f"forces differ: {f}, module.json {C0['pushToolN']}")

    # 8. the old 40 mm outline
    old = P["old-40-outline"]
    drop = {str(t): round(max(overlap(at(spin(old, t), i, 0.0), near[i]) for i in range(3)), 2) for t in range(0, 360, 60)}
    OUT["old40mmOutline"] = {"overlapWhenFullyInMm3": drop, "sidePlayMm": round(g.PHALF - 20, 1), "catchHolds": bool(20 + 0.65 > g.LEDGE), "padRowsMissPinRowsBy": 2.5}
    # 9. sizes read against interface.json and layout45.json
    D = OUT["interfaceCheck"] = {}
    lo, hi = ({n: getattr(M[n].reshape(-1, 3), f)(axis=0) for n in M} for f in ("min", "max"))
    size = lambda n: hi[n] - lo[n]
    for n, cad, says in (("across flats", size("module-body")[0], I["outline"]["acrossFlats"]), ("cut corner from the middle", hi["module-body"][1], I["key"]["cutFromMiddle"]), ("depth, face of border to back", size("module-body")[2], g.BACK - g.FACE), ("pocket across flats", 2 * g.PHALF, I["pocket"]["insideAcrossFlats"]), ("pocket at the cut corner", g.PKEY, I["key"]["pocketFromMiddle"]), ("post length", size("post")[2], I["heatPost"]["postLength"]), ("cap across", size("cap-printed")[1], I["heatPost"]["cap"]), ("cap top at r", hi["cap-printed"][2], I["heatPost"]["capTopAtR"])):
        D[n] = [round(float(cad), 2), says]
        need(abs(cad - says) < 0.011, f"{n}: {cad:.2f}, interface.json {says}")
    D["pocket corners differ by at most"] = round(max(min(math.hypot(p[1] - c[0], p[0] - c[1]) for c in g.corners(g.PHALF, g.PKEY)) for p in I["pocket"]["points"]), 3)
    need(D["pocket corners differ by at most"] < 0.01, "pocket corners differ from interface.json")
    tick("done")
    OUT["result"] = "all checks pass" if not FAIL else FAIL
    return OUT, FAIL, P, M, mod, fix, L


def read_stl(path):
    b = open(path, "rb").read()
    n = int(np.frombuffer(b[80:84], "<u4")[0])
    return np.frombuffer(b[84:84 + 50 * n], np.dtype([("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")]))["v"].astype(float)


def differs(a, b, path=""):
    """Numbers may differ in the last digit from one machine to another."""
    if isinstance(a, dict) and isinstance(b, dict):
        return [x for k in {**a, **b} for x in differs(a.get(k), b.get(k), f"{path}/{k}")]
    if isinstance(a, list) and isinstance(b, list) and len(a) == len(b):
        return [x for i, (p, q) in enumerate(zip(a, b)) for x in differs(p, q, f"{path}/{i}")]
    if isinstance(a, (int, float)) and isinstance(b, (int, float)) and not isinstance(a, bool):
        return [] if abs(a - b) <= 0.02 + 0.002 * abs(b) or "leastWallAt" in path or "leanDeg" in path or "twistDeg" in path or ("leant" in path or "ByLean" in path) and abs(a - b) <= 0.3 else [f"{path}: {a} now, {b} in results.json"]
    return [] if a == b else [f"{path}: {a} now, {b} in results.json"]


if __name__ == "__main__":
    if "--check" not in sys.argv:
        sys.exit("use --check, or make.py to write the files")
    out, fail, *_ = run(files=True)
    old = json.load(open(os.path.join(HERE, "results.json")))
    fail += differs(json.loads(json.dumps(out)), old)
    print("all checks pass and results.json is reproduced" if not fail else "\n".join(["failed:"] + fail))
    sys.exit(1 if fail else 0)
