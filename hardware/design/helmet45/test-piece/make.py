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
import geometry as g
import views

HERE, I = g.HERE, g.I
COL = {"frame": "#d9cfae", "module-body": "#b7cce0", "module-face": "#e3ecf4", "leaves": "#c8483e", "post": "#a9adb5", "stop pins": "#333333", "cap": "#8f99b0", "soft pad": "#e59a6c", "pad plate": "#cda544", "seat disc": "#8a5a2b", "contact-carrier": "#7fbf97", "contacts": "#d6a63a", "landing-bridge": "#8b8b90", "blank": "#c4dacb", "witness-block": "#d98fb0", "tool": "#c3c3cc"}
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
    S = Sheet(1460, 1760)
    k, s = 15.0, g.SOCK[1]
    m = lambda x, r: (700 + x * k, 562 - r * k)
    local = P["frame"].intersect(g.place(g.keyed(28, -8, 25), s).val()).moved(g.loc(s).inverse)
    S.text(24, 124, "A. Section through socket 24 and both catches, module latched, contacts on the right. The head is below.", B)
    S.solid(m, local, COL["frame"])
    for n, v in {**fix, **mod}.items():
        S.solid(m, v, COL[n])
    S.dim(m(-22.5, -1), m(22.5, -1), 40, "45.0 module across flats", -1)
    S.dim(m(-6, 7), m(6, 7), 0.01, "12.0 post")
    S.dim(m(-9, 21.5), m(9, 21.5), -60, "18.0 cap")
    S.dim(m(-9.7, g.FOUT), m(9.7, g.FOUT), -166, "19.4 hole")
    S.dim(m(27, -1), m(27, g.BACK), 230, "15.75", 1)
    S.dim(m(27, g.FIN), m(27, g.FOUT), 230, "1.5 floor", 1)
    S.dim(m(27, g.FOUT), m(27, g.SHELL), 230, "5.15 to the shell", 1)
    S.dim(m(-26, -1), m(-26, 0), -40, "1.0 border", -1)
    S.dim(m(-26, 0), m(-26, 3.5), -40, "3.5 to the ledge", -1)
    for p, q, v, e in [((22.9, 4.0), (1125, 530), "Hook 0.65 out, holds on 0.50", False), ((23.5, 8), (1125, 462), "Pocket, 45.6 across; wall 1.6", False), ((21.6, 9), (1125, 434), "Catch leaf, 12 wide", False), ((20.3, 12.8), (1125, 378), "Screw M1.6", False), ((17.6, 14.95), (1125, 350), "Pad plate, 0.25 proud", False), ((17.54, 18.6), (1125, 215), "20 contacts, 2.54 apart", False), ((20.2, 17), (1125, 266), "Contact carrier on 0.1 shims", False),
                       ((-20, 6), (265, 462), "Module wall", True), ((-12, 0.7), (265, 612), "Face plate, 1.5", True), ((-15, 8), (265, 432), "Room for ballast", True), ((-2, 13), (265, 362), "6.6 bore for a 6 mm spring", True), ((-6.6, 17.4), (265, 284), "Stop pin in a slot, 2 of them", True), ((-8.6, 20.5), (265, 236), "Cap, slides 1.4 in and 1.5 out", True), ((-5, 23.5), (265, 202), "Landing bridge, stands for the shell", True), ((-17, 14), (265, 334), "Module back, 2.0", True)]:
        S.note(m(*p), q, v, e)

    # B: plan
    S.text(24, 650, "B. The frame from the head side: sockets 23, 24 and 29 at their real places and angles", B)
    n = lambda p: (360 + p[0] * 4.2, 900 - p[1] * 4.2)
    foot, z = g.foot_points()
    S.s.append('<path d="M' + " L".join("%.1f %.1f" % n(p) for p in foot) + ' Z" fill="none" stroke="#d3cba9" stroke-width="37" stroke-linejoin="round"/>')
    for t in g.SOCK:
        q = [n(g.pt(t, x, y, 0)) for x, y in g.corners(g.PHALF, g.PKEY)]
        S.s.append('<path d="M' + " L".join("%.1f %.1f" % p for p in q) + ' Z" fill="#f4efe0" stroke="#999"/>')
        q = [n(g.pt(t, x, y, -1)) for x, y in g.corners(g.HALF, g.KEY)]
        S.line(q + q[:1], 'stroke="#333" stroke-width="1.3"')
        S.line(q[:2], 'stroke="#1a4f9c" stroke-width="5"')
        for a in (1, -1):
            S.line([n(g.pt(t, a * 21.6, y, -0.6)) for y in (-6, 6)], 'stroke="#c8483e" stroke-width="7"')
        for x, y in g.PINS:
            p = n(g.pt(t, x, y, 14))
            S.s.append(f'<circle cx="{p[0]:.1f}" cy="{p[1]:.1f}" r="2.5" fill="{"#1a4f9c" if (x, y) == g.SEAT else "#c9971c"}"/>')
        p = n(g.pt(t, 0, 0, 0))
        S.text(p[0], p[1] + 6, str(t["id"]), 'text-anchor="middle" font-size="19" font-weight="bold"')
        p = n(g.pt(t, 0, I["key"]["dotForTheFinger"]["onFrameSkinAtX"] + 0.4, 1))
        S.s.append(f'<circle cx="{p[0]:.1f}" cy="{p[1]:.1f}" r="4" fill="#1a4f9c"/>')
    bx = P["frame"].BoundingBox()
    S.dim(n((bx.xmin, bx.ymin)), n((bx.xmax, bx.ymin)), 22, f"{bx.xlen:.0f}; the frame is {bx.zlen:.0f} high", -1)
    S.dim(n((bx.xmin, bx.ymin)), n((bx.xmin, bx.ymax)), -14, f"{bx.ylen:.0f}", -1)
    N, x0 = R["neighbours"], 740
    a, b = N["fingerRoom"]["catch of 24 toward 23"], N["fingerRoom"]["catch of 24 toward 29"]
    rows = [f"{q.replace('-', ' and ')}: axes {v['angleDeg']:.0f}° apart, middles {v['centres']} mm, gap between modules {v['moduleToModule']} mm" for q, v in N["pairs"].items()]
    rows += ["", "Room beside the catches of 24, over 14 mm of the flat:", f"at the face {a['atTheFace']} and {b['atTheFace']}; 3.5 mm deep {a['at3p5Deep']} and {b['at3p5Deep']}; at the hook {a['atHookFace']} and {b['atHookFace']}", "", "Blue bar and dot: cut corner, 23.5 from the middle; pocket 23.8", "Red: catch leaves. Gold: contacts. Blue dot among them: seat contact", "Rule: with the cut corner to the right, the contacts are at the top"]
    for i, v in enumerate(rows):
        S.text(x0, 700 + 21 * i, v)

    # C: small parts
    S.text(24, 1130, "C. Small parts", B)
    for i, name in enumerate(g.LEAVES):
        q = lambda x, r, i=i: (60 + 190 * i + (x - 18) * 17, 1395 - r * 17)
        S.solid(q, P[name], COL["leaves"])
        lf = R["leaves"][name]
        S.text(60 + 190 * i, 1432, {"leaf-printed": "Printed leaf", "leaf-acetal": "Acetal leaf"}[name] + ", 12.0 wide", 'font-weight="bold"')
        S.text(60 + 190 * i, 1450, f"root {g.LEAVES[name][0]}, tip {g.LEAVES[name][1]}")
        S.text(60 + 190 * i, 1468, f"squeeze {lf['squeezeN']:.1f} N a side")
        S.dim(q(24, 11.8), q(24, -g.LEAVES[name][2]), -8, f"{11.8 + g.LEAVES[name][2]:.1f}", 1)
    q = lambda x, y: (640 + y * 6, 1290 - (x - 15) * 6)
    for nm, col, r, dy in (("contact-carrier", COL["contact-carrier"], g.FOUT + 1, 0), ("carrier-shim", "#efe6b8", g.FOUT + 0.05, 120)):
        S.solid(lambda x, y, dy=dy: (q(x, y)[0], q(x, y)[1] + dy), P[nm], col, ("r", r))
    S.dim(q(20.6, -16.5), q(20.6, 16.5), -14, "33.0", 1)
    S.dim(q(15, -13.5), q(15, 13.5), 48, "27.0 between screws M2", -1)
    S.text(540, 1212, "Contact carrier, holes 1.8 at 2.54", 'font-weight="bold"')
    S.text(540, 1468, "Shim, 0.1 film, 10 pieces; 5 is the drawn place", 'font-weight="bold"')
    q = lambda x, y: (985 + y * 4.2, 1300 - x * 4.2)
    S.solid(q, P["pocket-gauge"], COL["tool"], ("r", 5))
    S.dim(q(-22.6, 27), q(22.6, 27), 10, "45.2", 1)
    S.dim(q(0, 0), q(0, 23.6), 0.01, "23.6")
    S.text(985, 1190, "Pocket gauge", 'font-weight="bold" text-anchor="middle"')
    S.text(870, 1418, "drops to the floor of every pocket")
    q = lambda x, y: (1220 + y * 5, 1420 - x * 4.4)
    S.solid(q, P["room-gauge"], COL["tool"], ("r", 0.4))
    S.dim(q(0, 0), q(0, 14), 14, "14.0", -1)
    S.text(1205, 1190, "Room gauge", 'font-weight="bold"')
    S.note(q(40, 8), (1310, 1255), "0.9 thick")
    S.note(q(15, 8), (1310, 1350), "2.5 thick")

    # D: list
    S.text(24, 1510, "D. How many of each, and the least wall found", B)
    items = list(R["parts"].items())
    for i, (nm, p) in enumerate(items):
        x, y = 40 + (i // 6) * 420, 1536 + (i % 6) * 21
        S.text(x, y, f"{p['number']} × {nm}: {p['process'].split(',')[0]}, {p['volumeCm3']} cm³" + (f", wall {p['leastWallMm']}" if p["leastWallMm"] else ""))
    y = 1690
    S.text(24, y, f"Contacts travel 0.81 as drawn. Shims take the carrier from 1.31 down to 0.31; the limits are 0.30 and 1.27. The seat pad lies 0.15 behind the other pads.")
    S.text(24, y + 21, f"Module with post: {R['mass']['withoutBallastG']} g before ballast. Add {R['mass']['ballastG']} g to reach 22 g, its middle {R['mass']['ballastMiddleAtDepthMm']} mm behind the face.")
    S.text(24, y + 42, "All sizes in mm. Forces and gaps are calculated.")
    open(os.path.join(HERE, "test-piece45-drawing.svg"), "w").write(S.out("Test piece for the 45 mm module: three sockets, two dummies, one blank", "Drawn from the solids, interface.json version 2 and layout45.json. Nothing has been built or measured."))


def pictures(P, mod, fix):
    T = {n: c.mesh(v, 0.08, 0.4) for n, v in {**mod, **fix, "frame": P["frame"], "blank": P["blank"], "witness-block": P["witness-block"]}.items()}
    A = lambda s: np.array([s["X"], s["Y"], s["N"]])
    at = lambda n, i, d=0.0, turn=0.0: ((T[n] @ np.array([[math.cos(turn), math.sin(turn), 0], [-math.sin(turn), math.cos(turn), 0], [0, 0, 1]])) @ A(g.SOCK[i]) + g.SOCK[i]["P"] + g.SOCK[i]["N"] * d, rgb(COL[n]))
    fr = [(T["frame"], rgb(COL["frame"]))]
    light = ("module-body", "module-face", "leaves")
    full = lambda i, d=0.0: [at(n, i, d) for n in mod]
    rest = [at(n, 1) for n in fix]
    up, low = (0.5, -1.2, 1.3), (0.5, -1.2, -0.9)
    views.sheet([
        ("Blank in 23, full dummy in 24, plain dummy in 29", views.picture(fr + full(1) + rest + [at("blank", 0), at("leaves", 0)] + [at(n, 2) for n in light], up)),
        ("Dummy lifted 24 mm out of socket 24", views.picture(fr + full(1, -24) + rest, up)),
        ("From below: contact carrier and landing bridge at 24", views.picture(fr + full(1) + rest, low)),
        ("Turned one sixth: it stops at the mouth", views.picture(fr + [at(n, 1, g.MOUTH - g.BACK, math.radians(-60)) for n in mod], up)),
    ], os.path.join(HERE, "views", "assembly.png"), title="45 mm test piece")
    M = {n: c.mesh(P[n], 0.08, 0.4) for n in P}
    mv = lambda n, x, col, y=0: (M[n] + np.array([x, y, 0]), rgb(col))
    e1, e2 = (0.6, -0.9, 1.1), (0.6, -0.9, -1.1)
    views.sheet([
        ("Module body from its back, with leaves", views.picture([(T["module-body"], rgb(COL["module-body"])), (T["leaves"], rgb(COL["leaves"]))], e1)),
        ("Module body from its open face", views.picture([(T["module-body"], rgb(COL["module-body"])), (T["leaves"], rgb(COL["leaves"]))], e2)),
        ("Face plate, post, cap", views.picture([mv("module-face", 0, COL["module-face"]), mv("post", 34, COL["post"]), mv("cap-printed", 56, COL["cap"])], e1)),
        ("Blank from behind, old 40 mm outline", views.picture([mv("blank", 0, COL["blank"]), mv("old-40-outline", 55, COL["tool"])], e1)),
        ("Contact carrier, witness block, landing bridge", views.picture([mv("contact-carrier", 0, COL["contact-carrier"]), mv("witness-block", 28, COL["witness-block"]), mv("landing-bridge", 76, COL["landing-bridge"])], e2)),
        ("Pocket gauge and room gauge", views.picture([mv("pocket-gauge", 0, COL["tool"]), mv("room-gauge", 34, COL["tool"], -7)], e2)),
    ], os.path.join(HERE, "views", "parts.png"), title="Parts")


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
