"""Checks of the test piece: overlap volumes, distances, thinnest walls and gaps, closed meshes, mass."""
import math

import cadquery as cq
import numpy as np
from numba import njit

import geometry as g


def mesh(shape, tol=0.05, ang=0.3):
    v, t = shape.tessellate(tol, ang)
    p = np.array([q.toTuple() for q in v])
    return p[np.array(t, int)] if len(t) else np.zeros((0, 3, 3))


def overlap(a, b):
    """Shared volume of two solids, 0 when their boxes are apart."""
    A, B = a.BoundingBox(), b.BoundingBox()
    if A.xmin > B.xmax or B.xmin > A.xmax or A.ymin > B.ymax or B.ymin > A.ymax or A.zmin > B.zmax or B.zmin > A.zmax:
        return 0.0
    try:
        return float(abs(a.intersect(b).Volume()))
    except Exception:
        return float("nan")


def closed(t):
    """Edges not shared by exactly two triangles, and the enclosed volume."""
    k = np.round(t.reshape(-1, 3), 4)
    _, idx = np.unique(k, axis=0, return_inverse=True)
    f = idx.reshape(-1, 3)
    f = f[(f[:, 0] != f[:, 1]) & (f[:, 1] != f[:, 2]) & (f[:, 0] != f[:, 2])]
    e = np.sort(np.concatenate([f[:, [0, 1]], f[:, [1, 2]], f[:, [2, 0]]]), axis=1)
    _, n = np.unique(e, axis=0, return_counts=True)
    return int((n % 2 != 0).sum()), float(np.einsum("ij,ij->i", t[:, 0], np.cross(t[:, 1], t[:, 2])).sum() / 6)


@njit(cache=False)
def _cast(O, D, T, N):
    out, face = np.full(len(O), 1e9), np.full(len(O), -1)
    for i in range(len(O)):
        o, d = O[i], D[i]
        for j in range(len(T)):
            e = N[j, 0] * d[0] + N[j, 1] * d[1] + N[j, 2] * d[2]
            if e > -0.94:  # only a face that looks back at the start, within 20 degrees
                continue
            w = N[j, 0] * (T[j, 0, 0] - o[0]) + N[j, 1] * (T[j, 0, 1] - o[1]) + N[j, 2] * (T[j, 0, 2] - o[2])
            s = w / e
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
                out[i], face[i] = s, j
    return out, face


def thinnest(t, n=3000, seed=1):
    """Least and 0.5th-percentile wall and gap, sampled: a ray through the material, and one through the air, to a face that looks back."""
    N = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
    A = np.linalg.norm(N, axis=1)
    t, N, A = t[A > 1e-9], N[A > 1e-9], A[A > 1e-9]
    N /= A[:, None]
    rng = np.random.default_rng(seed)
    i = rng.choice(len(t), n, p=A / A.sum())
    u, v = rng.random(n), rng.random(n)
    u, v = np.where(u + v > 1, 1 - u, u), np.where(u + v > 1, 1 - v, v)
    p = t[i, 0] + u[:, None] * (t[i, 1] - t[i, 0]) + v[:, None] * (t[i, 2] - t[i, 0])
    out = []
    for d in (-1, 1):
        # wall: leave through the back of the face hit; gap: meet the front of the face hit
        h, _ = _cast(p, d * N[i], t, N * (1 if d == 1 else -1)) if d == 1 else _cast(p, -N[i], t[:, ::-1], -N)
        k = np.argmin(h)
        out.append((float(h[k]), float(np.quantile(h, 0.005)), [round(float(x), 1) for x in p[k]]))
    return out


def warm():
    """Compile the ray test before the jobs split, so that each job does not compile it again."""
    t = np.array([[[0.0, 0, 0], [1, 0, 0], [0, 1, 0]]])
    _cast(np.zeros((1, 3)), np.array([[0.0, 0, 1]]), t, np.array([[0.0, 0, 1]]))


def dist(a, b):
    return float(a.distance(b))
