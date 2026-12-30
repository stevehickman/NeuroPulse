"""Writes the files of the 45 mm test piece: STEP, STL, drawing, pictures and results.json.

  python make.py             run every check, then write everything
  python make.py --draw      drawing and pictures only, from the stored results.json
checks.py --check tests the written files.
"""
import json
import math
import os
import re
import sys

sys.dont_write_bytecode = True
import cadquery as cq
import numpy as np

import checks as c
import finger as fc
import geometry as g
import views

HERE, I = g.HERE, g.I
COL = {"frame": "#d9cfae", "module-body": "#b7cce0", "module-face": "#e3ecf4", "leaves": "#c8483e", "post": "#a9adb5", "stop pins": "#333333", "cap": "#8f99b0", "soft pad": "#e59a6c", "pad plate": "#cda544", "seat disc": "#8a5a2b", "contact-carrier": "#7fbf97", "contacts": "#d6a63a", "landing-bridge": "#8b8b90", "blank": "#c4dacb", "witness-block": "#d98fb0", "tool": "#2f6fb3"}
rgb = lambda h: tuple(int(h[i:i + 2], 16) / 255 for i in (1, 3, 5))
HOLD = "Nothing here is printed or ordered before the principal releases purchases."


def write_stl(path, t):
    n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
    n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-12
    a = np.zeros(len(t), np.dtype([("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")]))
    a["n"], a["v"] = n, t
    with open(path, "wb") as f:
        f.write(b"45 mm test piece, mm".ljust(80, b" ") + np.uint32(len(t)).tobytes() + a.tobytes())


def write_step(path, shape):
    cq.exporters.export(cq.Workplane(obj=shape), path, opt={"write_pcurves": False})
    s = re.sub(r"'\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d'", "'2026-12-30T00:00:00'", open(path).read(), count=1)
    open(path, "w").write(s)


# ── drawing, straight from the solids ────────────────────────────────────────────────────────────────────────────────
def cut_loops(shape, plane):
    """Closed outlines of the solid in a plane: ("y", value) gives (x, r); ("r", value) gives (x, y)."""
    ax, v = plane
    f = shape.intersect(cq.Face.makePlane(300, 300, (0, v, 0) if ax == "y" else (0, 0, v), (0, 1, 0) if ax == "y" else (0, 0, 1)))
    out = []
    for face in f.Faces():
        loops = []
        for w in [face.outerWire()] + face.innerWires():
            pts = []
            for e in w.Edges() if len(w.Edges()) < 2 else cq.Wire.assembleEdges(w.Edges()).Edges():
                q = [e.positionAt(t).toTuple() for t in np.linspace(0, 1, 2 if e.geomType() == "LINE" else 25)]
                pts.append([(a[0], a[2] if ax == "y" else a[1]) for a in q])
            chain = pts.pop(0)
            while pts:
                j = min(range(len(pts)), key=lambda i: min(math.dist(chain[-1], pts[i][0]), math.dist(chain[-1], pts[i][-1])))
                q = pts.pop(j)
                chain += q[1:] if math.dist(chain[-1], q[0]) <= math.dist(chain[-1], q[-1]) else q[::-1][1:]
            loops.append(chain)
        out.append(loops)
    return out


class Sheet:
    def __init__(s, w, h):
        s.w, s.h, s.s = w, h, []

    def text(s, x, y, v, a=""):
        s.s.append(f'<text x="{x:.1f}" y="{y:.1f}" {a}>{v}</text>')

    def line(s, p, a='stroke="#444" stroke-width="0.8"'):
        s.s.append('<path d="M' + " L".join(f"{x:.1f} {y:.1f}" for x, y in p) + f'" fill="none" {a}/>')

    def solid(s, m, shape, fill, plane=("y", 0.0)):
        for loops in cut_loops(shape, plane):
            d = " ".join("M" + " L".join("%.1f %.1f" % m(*q) for q in w) + " Z" for w in loops)
            s.s.append(f'<path d="{d}" fill="{fill}" fill-rule="evenodd" stroke="#333" stroke-width="0.6"/>')

    def dim(s, a, b, off, v, side=1):
        """Dimension from a to b in page units, moved sideways by off."""
        ux, uy = b[0] - a[0], b[1] - a[1]
        L = math.hypot(ux, uy)
        nx, ny = -uy / L * off, ux / L * off
        A, B = (a[0] + nx, a[1] + ny), (b[0] + nx, b[1] + ny)
        k = 'stroke="#1a4f9c" stroke-width="0.8"'
        for p, q in ((a, A), (b, B)):
            s.line([p, q], k + ' stroke-dasharray="2 2"')
        s.line([A, B], k + ' marker-start="url(#a)" marker-end="url(#a)"')
        mx, my, vert = (A[0] + B[0]) / 2, (A[1] + B[1]) / 2, abs(uy) > abs(ux)
        s.text(mx + (7 * side if vert else 0), my + (4 if vert else (-5 if side > 0 else 15)), v, f'fill="#1a4f9c" text-anchor="{("start" if side > 0 else "end") if vert else "middle"}"')

    def note(s, p, q, v, end=False):
        s.line([p, q])
        s.s.append(f'<circle cx="{p[0]:.1f}" cy="{p[1]:.1f}" r="2" fill="#222"/>')
        s.text(q[0] + (-4 if end else 4), q[1] + 4, v, 'text-anchor="end"' if end else "")

    def out(s, title, sub):
        mk = '<defs><marker id="a" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 1 L8 4 L0 7 Z" fill="#1a4f9c"/></marker></defs>'
        head = f'<text x="24" y="34" font-size="20" font-weight="bold">{title}</text><text x="24" y="56">{sub}</text><rect x="24" y="68" width="{s.w - 48}" height="28" fill="#fbe3e0" stroke="#a5281b"/><text x="36" y="87" fill="#8c1d12" font-weight="bold">{HOLD}</text>'
        return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {s.w} {s.h}" font-family="Helvetica, Arial, sans-serif" font-size="14" fill="#222"><rect width="{s.w}" height="{s.h}" fill="#fff"/>{mk}{head}\n' + "\n".join(s.s) + "\n</svg>\n"


def drawing(P, mod, fix, R):
    B = 'font-weight="bold" font-size="15"'
    S, K = Sheet(1460, 1990), g.K
    s = g.SOCK[1]
    local = P["frame"].intersect(g.place(g.keyed(28, -8, 25), s).val()).moved(g.loc(s).inverse)
    k = 14.0
    m = lambda x, r: (640 + x * k, 560 - r * k)
    S.text(24, 124, "A. Section through the middle of both slots, socket 25, dummy latched, contacts on the right. The head is below.", B)
    S.solid(m, local, COL["frame"])
    for n, v in {**fix, **mod}.items():
        S.solid(m, v, COL[n])
    S.dim(m(-22.5, -1), m(22.5, -1), 40, "45.0 module across flats", -1)
    S.dim(m(-9, 21.5), m(9, 21.5), -58, "18.0 cap")
    S.dim(m(27, -1), m(27, g.BACK), 130, "15.75", 1)
    S.dim(m(27, g.FIN), m(27, g.FOUT), 130, "1.5 floor", 1)
    S.dim(m(27, g.FOUT), m(27, g.SHELL), 130, "5.15 to the shell", 1)
    for p, q, v, e in [((-20, 9), (250, 440), "Module wall and space for dirt", True), ((-12, 0.7), (250, 590), "Face plate, 1.5", True), ((-15, 8), (250, 470), "Room for ballast", True), ((-2, 13), (250, 380), "Bore for a 6 mm spring", True), ((-8.6, 20.5), (250, 250), "Cap", True), ((-5, 23.5), (250, 220), "Landing bridge, stands for the shell", True), ((-20.1, 13.9), (250, 350), "Leaf screw, M1.6", True)]:
        S.note(m(*p), q, v, e)

    # B, C: one catch, large
    opened = g.leaf_part("leaf-acetal", True).val()
    leaf = g.leaf_part("leaf-acetal").val()
    kk = 26.0
    for i, (title, y, lf, tool) in enumerate((("B. Beside the slot: the hook on its ledge", 5.0, leaf, False), ("C. In the slot, tool in: catch open", 0.0, opened, True), ("D. Beside the slot, tool in: hook clear", 5.0, opened, True))):
        q = lambda x, r, i=i: (70 + 470 * i + (x - 17.5) * kk + 60, 1090 - r * kk)
        S.text(24 + 470 * i, 650, title, B)
        clip = g.box(17.5, 26, -9, 9, -4.5, 16.4).val()
        S.solid(q, local.intersect(clip), COL["frame"], ("y", y))
        S.solid(q, P["module-body"].intersect(clip), COL["module-body"], ("y", y))
        S.solid(q, lf.intersect(clip), COL["leaves"], ("y", y))
        if tool and y == 0:
            S.solid(q, g.blade(g.PHALF).val().intersect(clip), COL["tool"], ("y", y))
        if i == 0:
            S.note(q(23.0, 5.7), (q(24.6, 0)[0], q(0, 4.4)[1]), "Hook: 0.65 out, holds on 0.50")
            S.note(q(23.9, 6.2), (q(24.6, 0)[0], q(0, 6.6)[1]), "Wall here 0.85")
            S.note(q(23.15, 10.5), (q(24.6, 0)[0], q(0, 10.5)[1]), "Wall here 0.70")
            S.note(q(22.72, 3.2), (q(24.6, 0)[0], q(0, 2.6)[1]), "Ledge")
        elif i == 1:
            S.note(q(22.5, -3.3), (q(24.6, 0)[0], q(0, -3.3)[1]), "Blade, 0.65 thick")
            S.note(q(20.5, -1.7), (q(24.6, 0)[0], q(0, -1.9)[1]), "Step on the border")
            S.note(q(22.3, 5.7), (q(24.6, 0)[0], q(0, 5.2)[1]), "Tip 0.92 pushes the ridge")
            S.note(q(21.78, 6.36), (q(24.6, 0)[0], q(0, 7.2)[1]), "Nib 0.15 grips behind it")
            S.note(q(20.75, 9.0), (q(24.6, 0)[0], q(0, 9.4)[1]), "Free: at least 0.5")
        else:
            S.note(q(22.3, 5.55), (q(24.6, 0)[0], q(0, 5.0)[1]), "Front edge clears by 0.45")
            S.note(q(22.33, 5.98), (q(24.6, 0)[0], q(0, 7.4)[1]), "Back edge clears by 0.32")

    # E: tool
    S.text(24, 1235, "E. The tool", B)
    q = lambda x, r: (190 + x * 5, 1420 + r * 5)
    S.solid(q, P["tool-handle"], "#dfe3e8", ("y", 3.5))
    for sh in (P["tool-blade"], P["tool-blade"].rotate(cq.Vector(0, 0, 0), cq.Vector(0, 0, 1), 180)):
        S.solid(q, sh, COL["tool"], ("y", 1.4))
    S.dim(q(-22.75, 10.7), q(22.75, 10.7), 20, "45.5 over both blades", -1)
    S.dim(q(-22.8, -28), q(-22.8, -9), 14, "19", -1)
    q = lambda x, r: (420 + (x - 20) * 26, 1480 + r * 10 * 1.0)
    big = lambda x, r: (430 + (x - 20) * 30, 1390 + (r - 0) * 30 * 0.45)
    t = lambda x, r: (440 + (x - 19) * 17, 1330 + (r + 4) * 17)
    S.solid(t, P["tool-blade"].intersect(g.box(15, 25, -3, 3, -4, 11).val()), COL["tool"], ("y", 1.4))
    S.note(t(22.4, 0.5), (t(24, 0)[0], t(0, 0.5)[1]), "Shank 0.65")
    S.note(t(22.4, 5.6), (t(24, 0)[0], t(0, 5.4)[1]), f"Tip 0.92, from 5.0 to {K['fullTo']} deep")
    S.note(t(21.72, 6.36), (t(24, 0)[0], t(0, 6.9)[1]), "Nib 0.15 high, 3 wide")
    S.note(t(22.6, 9.8), (t(24, 0)[0], t(0, 9.8)[1]), f"Slope {K['rampDeg']}°, end 0.31 at {K['bladeEnd']}")
    S.note(t(21, -1.6), (t(24, 0)[0], t(0, -1.6)[1]), "Step, 1.2 high")
    for i, v in enumerate(["Best: 2 blades cut by wire from 316 plate, 5.0 mm thick.", "The whole profile is one cut; the plate's thickness is the blade's width.", "Then file the nib from 5 to 3 wide and take off the sharp edges.", "By hand: 0.65 strip, thin shims soldered on the tip, then filed to the slope.", "First trial: printed in one piece, tough resin.", "Backup: a 0.9 mm hex key, one side at a time.", "Check each blade with a magnet."]):
        S.text(790, 1300 + 22 * i, v)

    # F: plan
    S.text(24, 1600, "F. From the head side: sockets 27, 25 and 30 at their real places and angles", B)
    n = lambda p: (270 + p[0] * 3.1, 1790 - p[1] * 3.1)
    for t in g.SOCK:
        q = [n(g.pt(t, x, y, 0)) for x, y in g.corners(g.PHALF, g.PKEY)]
        S.s.append('<path d="M' + " L".join("%.1f %.1f" % p for p in q) + ' Z" fill="#f4efe0" stroke="#999"/>')
        q = [n(g.pt(t, x, y, -1)) for x, y in g.corners(g.HALF, g.KEY)]
        S.line(q + q[:1], 'stroke="#333" stroke-width="1.3"')
        S.line(q[:2], 'stroke="#1a4f9c" stroke-width="5"')
        for a in (1, -1):
            S.line([n(g.pt(t, a * 22.1, y, -1)) for y in (-3, 3)], 'stroke="#c8483e" stroke-width="5"')
        for x, y in g.PINS:
            p = n(g.pt(t, x, y, 14))
            S.s.append(f'<circle cx="{p[0]:.1f}" cy="{p[1]:.1f}" r="2" fill="{"#1a4f9c" if (x, y) == g.SEAT else "#c9971c"}"/>')
        p = n(g.pt(t, 0, 0, 0))
        S.text(p[0], p[1] + 6, str(t["id"]), 'text-anchor="middle" font-size="18" font-weight="bold"')
    N, U = R["neighbours"], R["tool"]
    rows = [f"{q.replace('-', ' and ')}: axes {v['angleDeg']:.0f}° apart, gap between modules {v['moduleToModule']}" for q, v in N["pairs"].items()]
    near = {str(t["id"]): min(v for a, v in U["bladeToNeighbourMm"].items() if a.startswith(str(t["id"]))) for t in g.SOCK}
    rows += ["Blade to the nearest neighbour: " + ", ".join(f"{v} at {a}" for a, v in near.items()), "Red: slots. Blue bar: cut corner. Gold: contacts. Blue dot: seat contact", "", f"Contacts travel 0.81 as drawn; shims set it from 1.31 to 0.31. Limits 0.30 and 1.27.", f"Full dummy: {R['mass']['withoutBallastG']} g before ballast; add {R['mass']['ballastG']} g to reach {R['mass']['targetG']} g.", f"To let go: {R['forcesN']['byFriction']['leaf-acetal']['0.2']['letGo']:.0f} N on the tool. To press home: 17 N, 25 at worst. Calculated; friction 0.2 is a guess."]
    for i, v in enumerate(rows):
        S.text(560, 1640 + 23 * i, v)
    S.text(24, 1970, "Sizes in mm. Forces and gaps are calculated.")
    open(os.path.join(HERE, "test-piece45-drawing.svg"), "w").write(S.out("Test piece for the 45 mm module with the tool catch", "Drawn from the solids, interface.json version " + I["version"].split(",")[0] + " and layout45.json. Nothing has been built or measured."))


def pictures(P, mod, fix):
    T = {n: c.mesh(v, 0.06, 0.35) for n, v in {**mod, **fix, "frame": P["frame"], "blank": P["blank"], "handle": P["tool-handle"], "tool": g.both(g.blade()).val(), "finger-frame": P["finger-frame"], "finger-body": P["finger-body"], "finger-face": P["finger-face"], "finger leaves": g.both(fc.leaf_part()).val(), "witness-block": P["witness-block"], "carrier-shim": P["carrier-shim"]}.items()}
    COL.update({"handle": "#5f7fa8", "finger-frame": "#d9cfae", "finger-body": "#b7cce0", "finger-face": "#e3ecf4", "finger leaves": "#e08a3c", "carrier-shim": "#efe6b8"})
    A = lambda s: np.array([s["X"], s["Y"], s["N"]])
    at = lambda n, i, d=0.0: (T[n] @ A(g.SOCK[i]) + g.SOCK[i]["P"] + g.SOCK[i]["N"] * d, rgb(COL[n]))
    where = lambda i, x, y, r, d=0.0: g.pt(g.SOCK[i], x, y, r + d)
    light = ("module-body", "module-face", "leaves")
    fr = [(T["frame"], rgb(COL["frame"]))]
    # picture 1: the frame filled, the tool about to go in at 25, the finger piece beside it
    flip = np.diag([1.0, -1.0, -1.0])  # head side up
    side = np.array([128.0, -8.0, -6.0])
    fing = [(T[n] @ flip + side, rgb(COL[n])) for n in ("finger-frame", "finger-body", "finger-face", "finger leaves")]
    tool = [at("handle", 1, -16), at("tool", 1, -16)]
    full = [at(n, 1) for n in mod] + [at(n, 1) for n in fix] + [at("blank", 0), at("leaves", 0)] + [at(n, 2) for n in light]
    F = lambda x, y, r: np.array([x, -y, -r]) + side
    eye = (0.15, -1.0, 1.15)
    nb = fc.NEAR[20]
    views.picture(fr + full + tool + fing, eye, size=(1700, 1000), zoom=0.74, shift=(0, 30), labels=[
        (where(1, 0, 3, -27, -16), (700, 90), "U tool, about to go into both slots"), (where(1, 22.6, 0, 5, -16), (330, 940), "Steel blade"), (where(1, 22, -3, 0), (560, 940), "Slot, one at each end"),
        (where(0, 0, 10, 0), (330, 130), "Blank, socket 27"), (where(2, 6, 0, 0), (960, 200), "Light dummy, socket 30"), (where(1, 2, -5, 0), (800, 860), "Full dummy, socket 25"),
        (F(-21.4, 0, -1), (1150, 940), "Cap for the fingernail"), (F(0, 0, 0), (1330, 330), "Finger catch, to compare"), (F(*(nb["P"] - nb["N"])), (1130, 250), "Fixed neighbour, 1.4 mm away")]).save(os.path.join(HERE, "views", "assembled.png"), optimize=True)
    # picture 2: exploded, one socket, along the module's axis; the head side is to the left
    M = lambda n, d, off=(0, 0): (T[n] + np.array([off[0], off[1], d]), rgb(COL[n]))
    wall = c.mesh(P["frame"].intersect(g.place(g.keyed(g.PHALF + 1.62, 0, 17), g.SOCK[0]).val()).moved(g.loc(g.SOCK[0]).inverse), 0.06, 0.35)
    lf = T["leaves"]
    right = lf[..., 0].mean(1) > 0
    parts = [M("handle", -74), M("tool", -56), M("module-face", -34), M("module-body", 0), (lf[right] + np.array([14, 0, 0]), rgb(COL["leaves"])), (lf[~right] - np.array([14, 0, 0]), rgb(COL["leaves"])), M("post", 14), M("cap", 26), M("pad plate", 18), (wall + np.array([0, 0, 66]), rgb(COL["frame"])), M("carrier-shim", 91), M("contact-carrier", 97), M("contacts", 105), M("landing-bridge", 113)]
    # stand it upright with the head side at the top
    up = np.array([[1, 0, 0], [0, -1, 0], [0, 0, -1.0]])
    pic = [(t @ up.T, col) for t, col in parts]
    L = lambda x, y, r: up @ np.array([x, y, r])
    views.picture(pic, (0.62, -1.0, 0.42), size=(1500, 1800), zoom=0.93, labels=[
        (L(0, 8, -92), (1010, 90), "Handle, printed"), (L(22.4, 0, -54), (1050, 290), "Two blades, 316 steel"), (L(8, 12, -34), (1050, 440), "Face plate, with a ring for the post"),
        (L(22.3, 0, -0.5), (1050, 560), "Slot for the blade"), (L(-10, 20, 8), (400, 560), "Module body"), (L(37, 0, 8), (1090, 700), "Leaf, held by 2 screws"), (L(-36.5, 0, 9), (330, 800), "Leaf"),
        (L(-5, 3, 26), (400, 920), "Heat post"), (L(-7, 5, 47), (400, 990), "Sliding cap"), (L(17, 5, 33), (1050, 880), "Contact pads"), (L(24, 0, 74), (1050, 1120), "Pocket: ledges, thin wall"), (L(16, 14, 107.5), (1050, 1370), "Shims, 0 to 10"),
        (L(18, 14, 114.5), (1050, 1440), "Contact carrier"), (L(15, 12, 122), (1050, 1510), "20 spring contacts"), (L(-6, 8, 135), (400, 1640), "Landing bridge, stands for the shell")]).save(os.path.join(HERE, "views", "exploded.png"), optimize=True)


def main():
    if "--draw" in sys.argv:
        P = {n: p[3]().val() for n, p in c.PARTS.items()}
        R = json.load(open(os.path.join(HERE, "results.json")))
        mod, fix = c.assembly(P)
    else:
        R, fail, P, M, mod, fix, _ = c.run()
        if fail:
            sys.exit("not written:\n" + "\n".join(fail))
        for d in ("step", "stl", "views"):
            os.makedirs(os.path.join(HERE, d), exist_ok=True)
            for f in os.listdir(os.path.join(HERE, d)):  # nothing of an older version stays
                os.remove(os.path.join(HERE, d, f))
        for n, p in c.PARTS.items():
            write_step(os.path.join(HERE, "step", n + ".step"), P[n])
            if p[5]:
                write_stl(os.path.join(HERE, "stl", n + ".stl"), M[n])
        json.dump(R, open(os.path.join(HERE, "results.json"), "w"), indent=1, ensure_ascii=False)
        open(os.path.join(HERE, "results.json"), "a").write("\n")
    drawing(P, mod, fix, R)
    pictures(P, mod, fix)


if __name__ == "__main__":
    main()
