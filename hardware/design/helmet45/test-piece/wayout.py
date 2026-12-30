"""How a module leaves its pocket past seated neighbours, straight and leant. A second writing, apart from ../structure: outlines as points, no solids."""
import math

import numpy as np

import geometry as g

RAD = math.pi / 180


def outline(half, cut, rnd, step):
    """Points along the outline, corners rounded as in geometry.keyed()."""
    v, P = [np.array(c, float) for c in g.corners(half, cut)], []
    for i, p in enumerate(v):
        if i < 2:
            P.append(p)
            continue
        c, a = p * (1 - rnd * 2 / g.S3 / np.linalg.norm(p)), math.atan2(p[1], p[0])
        P += [c + rnd * np.array([math.cos(a + t), math.sin(a + t)]) for t in np.linspace(-30, 30, 7) * RAD]
    P = np.array(P)
    Q = np.roll(P, -1, 0)
    return P, np.concatenate([p + (q - p) * np.linspace(0, 1, max(2, int(np.linalg.norm(q - p) / step)), endpoint=False)[:, None] for p, q in zip(P, Q)])


POLY, DOTS = outline(g.HALF, g.KEY, g.ROUND, 0.4)
_E = np.roll(POLY, -1, 0) - POLY
_L = np.linalg.norm(_E, axis=1)


def outside(q):
    """Distance of points (…, 2) from the module's outline, negative inside."""
    w = q[..., None, :] - POLY
    t = np.clip((w * _E).sum(-1) / _L ** 2, 0, 1)
    d = np.linalg.norm(w - t[..., None] * _E, axis=-1).min(-1)
    c = w[..., 0] * _E[:, 1] - w[..., 1] * _E[:, 0]
    return np.where((c * np.sign(np.sum(POLY[:, 0] * np.roll(POLY[:, 1], -1) - np.roll(POLY[:, 0], -1) * POLY[:, 1])) <= 1e-12).all(-1), -d, d)


def socket(layout, i):
    s = next(q for q in layout["sockets"] if q["id"] == i)
    n, k = g.UN(np.array(s["normal"], float)), np.array(s["cutCorner"], float)
    k = g.UN(k - n * k.dot(n))
    return np.array(s["centre"], float), np.array([np.cross(k, n), k, n])


def seen_from(layout, i, j, step=0.25):
    """The top 5 mm of module j in the frame of module i, as points, and j's own frame there."""
    (p, A), (q, B) = socket(layout, i), socket(layout, j)
    T, o = B @ A.T, A @ (q - p)  # rows of T: j's axes in i's frame
    r = np.arange(g.FACE, 4, step)
    pts = np.concatenate([np.c_[DOTS, np.full(len(DOTS), x)] for x in r])
    return pts @ T + o, T, o


def straight(layout, i, j):
    """Least room when i is drawn straight out along its own middle line."""
    pts, _, _ = seen_from(layout, i, j, 0.5)
    pts = pts[pts[:, 2] < g.BACK]
    return float(outside(pts[:, :2]).min())


WALLS = [(np.array([math.cos(a * RAD), math.sin(a * RAD)]), g.PHALF) for a in range(0, 360, 60)] + [(np.array([0.0, 1.0]), g.PKEY)]


def lean_matrix(f, deg):
    """Turn that takes the head side (minus r) toward the direction f."""
    ax, c, s = np.array([-math.sin(f), math.cos(f), 0.0]), math.cos(deg * RAD), math.sin(-deg * RAD)
    X = np.array([[0, -ax[2], ax[1]], [ax[2], 0, -ax[0]], [-ax[1], ax[0], 0]])
    R = np.eye(3) + s * X + (1 - c) * X @ X
    assert (R @ np.array([0, 0, -1.0]))[:2] @ np.array([math.cos(f), math.sin(f)]) >= 0
    return R


BODY = np.concatenate([np.c_[DOTS, np.full(len(DOTS), r)] for r in np.arange(g.FACE, g.BACK + 0.01, 0.25)]) - [0, 0, g.BACK]
GRID = np.array([(a, b) for a in np.arange(-1.6, 1.61, 0.1) for b in np.arange(-1.6, 1.61, 0.1)])


def places(R, d):
    """Sideways places that the pocket and its ledges leave to a module leant by R and drawn out by d."""
    w = BODY @ R.T + [0, 0, g.BACK - d]
    inn = w[(w[:, 2] >= g.MOUTH) & (w[:, 2] <= g.FIN + 0.2)]
    ok = np.ones(len(GRID), bool)
    for n, b in WALLS:
        ok &= GRID @ n <= b - (inn[:, :2] @ n).max() + 1e-6
    on = w[(np.abs(w[:, 1]) > 3.3) & (np.abs(w[:, 1]) < 7) & (w[:, 2] > 1.9) & (w[:, 2] < g.HOOKR)]
    if len(on):
        ok &= (GRID[:, 0] <= g.LEDGE - on[:, 0].max() + 1e-6) & (-GRID[:, 0] <= g.LEDGE + on[:, 0].min() + 1e-6)
    return GRID[ok]


def cap_room(deg):
    """Least room between the cap's rim and its hole in the floor and board (0.8 thick, D) while a module leant by deg is drawn out."""
    least, top = 9.0, g.I["heatPost"]["capTopAtR"]
    for f in np.arange(0, 360, 30) * RAD:
        R = lean_matrix(f, deg)
        for d in range(3, 7):
            for r in (top - 1, top):
                if g.FIN <= r - d <= g.FOUT + 0.8:
                    u = places(R, d)
                    if len(u):
                        least = min(least, (g.HOLE - g.CAP) / 2 - np.linalg.norm(u + (R @ np.array([0, 0, r - g.BACK]))[:2], axis=1).max())
    return round(float(least), 2)


def leant(layout, i, j, deg, turn=0.0):
    """i leant toward j by deg, at each depth of withdrawal: the most and least room it can have, over all places its pocket and ledges still allow. None where that lean does not fit the pocket."""
    pts, T, o = seen_from(layout, i, j)
    f = math.atan2(o[1], o[0]) + turn * RAD
    R = lean_matrix(f, deg)
    out = {}
    for d in range(0, 14):
        free = places(R, d)
        if not len(free):
            out[d] = None
            continue
        rooms = []
        for u in free:
            q = (pts - [u[0], u[1], g.BACK - d]) @ R  # j's points in the moving module
            q = q[(q[:, 2] < 0) & (q[:, 2] > g.FACE - g.BACK)]
            q = q[np.abs(outside_fast(q[:, :2])) < 4]
            a = outside(q[:, :2]).min() if len(q) else 9.0
            m = (BODY[:len(DOTS) * 20] @ R.T + [u[0], u[1], g.BACK - d] - o) @ T.T  # and the moving module's in j
            m = m[(m[:, 2] > g.FACE) & (m[:, 2] < 8)]
            m = m[np.abs(outside_fast(m[:, :2])) < 4]
            b = outside(m[:, :2]).min() if len(m) else 9.0
            rooms.append(min(a, b))
        out[d] = (max(rooms), min(rooms))
    return out


def outside_fast(q):
    a = np.arange(0, 360, 60) * RAD
    return np.maximum((q @ np.array([np.cos(a), np.sin(a)])).max(1) - g.HALF, q[:, 1] - g.KEY) if len(q) else np.zeros(0)


def lean_table(layout, ids, degs=(1, 2, 3)):
    out = {}
    for i in ids:
        for j in ids:
            if i == j:
                continue
            row = {"straight": round(straight(layout, i, j), 2)}
            for deg in degs if row["straight"] < 1.2 else ():  # a wider pair cannot meet
                all_ = {}
                for turn in (-30, 0, 30):
                    for d, v in leant(layout, i, j, deg, turn).items():
                        if v:
                            a = all_.get(d)
                            all_[d] = (min(v[0], a[0]), min(v[1], a[1])) if a else v
                row[f"{deg} deg"] = {"possibleAfterMm": min(all_), "roomIfHeldAway": round(float(min(v[0] for v in all_.values())), 2), "roomIfItSagsAgainstThePocket": round(float(min(v[1] for v in all_.values())), 2)}
            out[f"{i} out past {j}"] = row
    return out
