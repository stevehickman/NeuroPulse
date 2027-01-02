"""Shaded pictures without a graphics card: an orthographic z-buffer over triangles, with outlines where depth or slope jumps."""
import numpy as np
from numba import njit
from PIL import Image, ImageDraw, ImageFont


@njit(cache=False)
def _raster(P, C, N, W, H, img, dep, nor):
    for i in range(P.shape[0]):
        a, b, c = P[i, 0], P[i, 1], P[i, 2]
        d = (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
        if abs(d) < 1e-9:
            continue
        x0, x1 = max(0, int(min(a[0], b[0], c[0]))), min(W - 1, int(max(a[0], b[0], c[0])) + 1)
        y0, y1 = max(0, int(min(a[1], b[1], c[1]))), min(H - 1, int(max(a[1], b[1], c[1])) + 1)
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                u = ((x - a[0]) * (c[1] - a[1]) - (y - a[1]) * (c[0] - a[0])) / d
                v = ((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0])) / d
                if u < -1e-6 or v < -1e-6 or u + v > 1 + 1e-6:
                    continue
                z = a[2] + u * (b[2] - a[2]) + v * (c[2] - a[2])
                if z > dep[y, x]:
                    dep[y, x] = z
                    img[y, x] = C[i]
                    nor[y, x] = N[i]


def picture(meshes, eye, up=(0, 0, 1), size=(900, 700), zoom=0.94, labels=(), shift=(0, 0)):
    """meshes: list of (triangles n x 3 x 3, colour). labels: (point in space, (x, y) of the text in the picture, text); text left of the middle ends at x."""
    ss = 2
    W, H = size[0] * ss, size[1] * ss
    f = np.array(eye, float)
    f /= np.linalg.norm(f)
    r = np.cross(up, f)
    r /= np.linalg.norm(r)
    M = np.array([r, np.cross(f, r), f])
    T, C = [], []
    for t, c in meshes:
        if len(t):
            T.append(t)
            C.append(np.tile(np.array(c, float), (len(t), 1)))
    T, C = np.concatenate(T) @ M.T, np.concatenate(C)
    lo, hi = T.reshape(-1, 3).min(0), T.reshape(-1, 3).max(0)
    s = zoom * min(W / (hi[0] - lo[0]), H / (hi[1] - lo[1]))
    P = T.copy()
    P[..., 0] = (T[..., 0] - (lo[0] + hi[0]) / 2) * s + W / 2 + shift[0] * ss
    P[..., 1] = H / 2 - (T[..., 1] - (lo[1] + hi[1]) / 2) * s + shift[1] * ss
    n = np.cross(T[:, 1] - T[:, 0], T[:, 2] - T[:, 0])
    n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-12
    n[n[:, 2] < 0] *= -1
    L1, L2 = np.array([-0.45, 0.6, 0.66]), np.array([0.7, 0.1, 0.5])
    sh = 0.35 + 0.55 * np.clip(n @ L1, 0, 1) + 0.2 * np.clip(n @ L2, 0, 1)
    img, dep, nor = np.ones((H, W, 3)), np.full((H, W), -1e9), np.zeros((H, W, 3))
    _raster(P, C * sh[:, None], n, W, H, img, dep, nor)
    e = np.zeros((H, W), bool)
    for ax in (0, 1):
        a = np.abs(np.diff(dep, axis=ax)) > 0.8
        b = (np.sum(np.take(nor, range(1, nor.shape[ax]), ax) * np.take(nor, range(0, nor.shape[ax] - 1), ax), -1) < 0.8) & (np.take(dep, range(1, dep.shape[ax]), ax) > -1e8)
        k = a | b
        if ax == 0:
            e[1:] |= k
        else:
            e[:, 1:] |= k
    img[e] *= 0.35
    im = Image.fromarray((np.clip(img, 0, 1) * 255).astype(np.uint8))
    im = im.resize(size, Image.LANCZOS)
    d, font = ImageDraw.Draw(im), ImageFont.load_default(21)
    for p, (x, y), text in labels:
        q = M @ np.array(p, float)
        a = ((q[0] - (lo[0] + hi[0]) / 2) * s / ss + size[0] / 2 + shift[0], size[1] / 2 - (q[1] - (lo[1] + hi[1]) / 2) * s / ss + shift[1])
        left = x < a[0]
        d.line([a, (x, y)], fill=(40, 40, 40), width=2)
        d.ellipse([a[0] - 4, a[1] - 4, a[0] + 4, a[1] + 4], fill=(20, 20, 20))
        w = d.textlength(text, font=font)
        d.text((x - w - 7 if left else x + 7, y - 13), text, fill="black", font=font)
    return im


def sheet(panels, path, cols=2, title=""):
    w, h = panels[0][1].size
    rows = (len(panels) + cols - 1) // cols
    out = Image.new("RGB", (w * cols, 44 + rows * (h + 30)), "white")
    d = ImageDraw.Draw(out)
    f, g = ImageFont.load_default(22), ImageFont.load_default(17)
    d.text((16, 10), title, fill="black", font=f)
    for i, (cap, im) in enumerate(panels):
        x, y = (i % cols) * w, 44 + (i // cols) * (h + 30)
        out.paste(im, (x, y + 28))
        d.text((x + 16, y + 4), cap, fill="black", font=g)
    out.quantize(256, method=Image.Quantize.FASTOCTREE, dither=Image.Dither.NONE).save(path, optimize=True)
