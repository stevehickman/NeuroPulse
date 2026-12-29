"""Files of the test piece: STEP, STL, the dimensioned drawing and the views."""
import math
import os

import cadquery as cq
import numpy as np

import geometry as g
import views

HERE = g.HERE
COL = {"seat-shim": (0.85, 0.50, 0.30), "frame-segment": (0.87, 0.82, 0.68), "base": (0.72, 0.74, 0.76), "tile-body": (0.70, 0.80, 0.90), "blank-cover": (0.78, 0.86, 0.80), "leaf-nominal": (0.78, 0.28, 0.24), "leaves": (0.78, 0.28, 0.24), "window-blank": (0.90, 0.94, 0.98), "leds": (0.95, 0.83, 0.36), "light-board": (0.38, 0.68, 0.50), "contact-spacer": (0.56, 0.78, 0.65), "tile-plate": (0.80, 0.81, 0.83), "post": (0.64, 0.67, 0.72), "post-cap": (0.55, 0.60, 0.70), "pad": (0.92, 0.60, 0.42), "contact-board": (0.38, 0.68, 0.50), "contacts": (0.85, 0.66, 0.20), "target-sheet": (0.80, 0.68, 0.30), "lip": (0.45, 0.32, 0.66), "lip-gasket": (0.45, 0.32, 0.66), "landing-disc": (0.45, 0.45, 0.48), "cap-spring": (0.6, 0.55, 0.3), "ballast": (0.35, 0.35, 0.35), "stop-pin": (0.3, 0.3, 0.3), "spring-collar": (0.6, 0.6, 0.6)}


def read_stl(path):
    b = open(path, "rb").read()
    n = int(np.frombuffer(b[80:84], "<u4")[0])
    return np.frombuffer(b[84:84 + 50 * n], np.dtype([("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")]))["v"].astype(float)


def write_stl(path, t):
    n = np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0])
    n /= np.linalg.norm(n, axis=1, keepdims=True) + 1e-12
    a = np.zeros(len(t), np.dtype([("n", "<f4", 3), ("v", "<f4", (3, 3)), ("a", "<u2")]))
    a["n"], a["v"] = n, t
    with open(path, "wb") as f:
        f.write(b"NeurOne test piece, mm".ljust(80, b" ") + np.uint32(len(t)).tobytes() + a.tobytes())


def step(path, export):
    """STEP headers carry the time of writing; a fixed one keeps repeat builds alike."""
    import re

    export()
    s = open(path).read()
    s = re.sub(r"'\d{4}-\d\d-\d\dT\d\d:\d\d:\d\d'", "'2026-12-29T00:00:00'", s, count=1)
    open(path, "w").write(s)


def write(P, tile, fixed, LEAVES, RES, say):
    for d in ("step", "stl", "views"):
        os.makedirs(os.path.join(HERE, d), exist_ok=True)
    say("STEP and STL")
    for n, p in P.items():
        f = os.path.join(HERE, "step", n + ".step")
        step(f, lambda: cq.exporters.export(cq.Workplane(obj=p["solid"]), f, opt={"write_pcurves": False}))
        if p["stl"]:
            write_stl(os.path.join(HERE, "stl", n + ".stl"), p["mesh"])
    A = cq.Assembly(name="three-socket-test-piece")
    A.add(P["frame-segment"]["solid"], name="frame-segment", color=cq.Color(*COL["frame-segment"]))
    A.add(P["base"]["solid"], name="base", color=cq.Color(*COL["base"]))
    for s in g.SOCK:
        for n, v in {**fixed, **{k: v for k, v in tile.items() if k != "leds"}}.items():  # the 156 LED envelopes would add 1.2 MB
            A.add(v, name=f"s{s['id']}-{n}", loc=g.loc(s), color=cq.Color(*COL[n]))
    f = os.path.join(HERE, "step", "assembly.step")
    step(f, lambda: A.export(f, write_pcurves=False))
    say("drawing")
    drawing(P, tile, fixed, RES)
    say("views")
    pictures(P, tile, fixed, LEAVES)


# ── sections straight from the solids ─────────────────────────────────────────────────────────────────────────────────
def cut_loops(shape, y=0.0):
    """Closed outlines (x, r) of the solid where the plane at this y cuts it."""
    f = shape.intersect(cq.Face.makePlane(200, 200, (0, y, 10), (0, 1, 0)))
    out = []
    for face in f.Faces():
        loops = []
        for w in [face.outerWire()] + face.innerWires():
            pts = []
            for e in w.Edges() if len(w.Edges()) < 2 else cq.Wire.assembleEdges(w.Edges()).Edges():
                k = 2 if e.geomType() == "LINE" else 16
                q = [e.positionAt(t).toTuple() for t in np.linspace(0, 1, k)]
                pts.append([(a[0], a[2]) for a in q])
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

    def solid(s, m, shape, colour, y=0.0):
        fill = "#%02x%02x%02x" % tuple(int(255 * c) for c in colour)
        for loops in cut_loops(shape, y):
            d = " ".join("M" + " L".join("%.1f %.1f" % m(x, r) for x, r in q) + " Z" for q in loops)
            s.s.append(f'<path d="{d}" fill="{fill}" fill-rule="evenodd" stroke="#333" stroke-width="0.6"/>')

    def dim(s, a, b, off, v, side=1):
        """Dimension from a to b in page units, moved sideways by off."""
        ux, uy = b[0] - a[0], b[1] - a[1]
        L = math.hypot(ux, uy)
        nx, ny = -uy / L * off, ux / L * off
        A, B = (a[0] + nx, a[1] + ny), (b[0] + nx, b[1] + ny)
        c = 'stroke="#1a4f9c" stroke-width="0.8"'
        s.line([a, (A[0] + nx * 4 / abs(off), A[1] + ny * 4 / abs(off))], c + ' stroke-dasharray="2 2"')
        s.line([b, (B[0] + nx * 4 / abs(off), B[1] + ny * 4 / abs(off))], c + ' stroke-dasharray="2 2"')
        s.line([A, B], c + ' marker-start="url(#a)" marker-end="url(#a)"')
        mx, my = (A[0] + B[0]) / 2, (A[1] + B[1]) / 2
        vert = abs(uy) > abs(ux)
        s.text(mx + (6 * side if vert else 0), my + (4 if vert else (-5 if side > 0 else 15)), v, f'fill="#1a4f9c" text-anchor="{("start" if side > 0 else "end") if vert else "middle"}"')

    def note(s, p, q, v, end=False):
        s.line([p, q])
        s.s.append(f'<circle cx="{p[0]:.1f}" cy="{p[1]:.1f}" r="2" fill="#222"/>')
        s.text(q[0] + (-4 if end else 4), q[1] + 4, v, 'text-anchor="end"' if end else "")

    def out(s, title, sub):
        mk = '<defs><marker id="a" viewBox="0 0 8 8" refX="7" refY="4" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 1 L8 4 L0 7 Z" fill="#1a4f9c"/></marker></defs>'
        head = f'<text x="24" y="34" font-size="19" font-weight="bold">{title}</text><text x="24" y="55">{sub}</text>'
        return f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {s.w} {s.h}" font-family="Helvetica, Arial, sans-serif" font-size="13" fill="#222"><rect width="{s.w}" height="{s.h}" fill="#fff"/>{mk}{head}\n' + "\n".join(s.s) + "\n</svg>\n"


def plan_outline(S, n):
    """Modules and sockets of the present place, the key corner drawn heavier."""
    for af, a in ((40, 'stroke="#333" stroke-width="1.2"'), (40.6, 'stroke="#999" stroke-width="0.6"')):
        for t in g.SOCK:
            v = [e[2] for e in g.outline(af)]
            S.line([n(g.pt(t, *q, 0)) for q in v + v[:1]], a)
            if af == 40:
                S.line([n(g.pt(t, *q, 0)) for q in v[2:4]], 'stroke="#1a4f9c" stroke-width="4.5"')


def drawing(P, tile, fixed, RES):
    S = Sheet(1300, 1640)
    k = 15.0
    m = lambda x, r: (650 + x * k, 550 - r * k)
    s = g.SOCK[1]
    local = P["frame-segment"]["solid"].intersect(g.place(g.hexa(47, -8, 30), s).val()).moved(g.loc(s).inverse)
    S.text(24, 92, "A. Section through socket 12 and both catches, tile latched. The head is below.", 'font-weight="bold"')
    S.solid(m, local, COL["frame-segment"])
    for n, v in {**fixed, **tile}.items():
        S.solid(m, v, COL[n])
    S.dim(m(-20, -1), m(20, -1), 34, "40.0 tile across flats", -1)
    S.dim(m(-6.5, 7), m(6.5, 7), 0.01, "13.0 post")
    S.dim(m(-7.5, g.L3AT), m(7.5, g.L3AT), -72, "15.0 cap")
    S.dim(m(-8.2, g.FLOOR_OUT), m(8.2, g.FLOOR_OUT), -168, "16.4 hole in floor and board")
    S.dim(m(34, 0), m(34, g.BACK), 76, f"{g.BACK:.2f}", 1)
    S.dim(m(34, g.FLOOR_IN), m(34, g.FLOOR_OUT), 76, "1.5 floor", 1)
    S.dim(m(34, g.FLOOR_OUT), m(34, g.L3AT), 76, "5.15", 1)
    S.dim(m(-22.6, -1), m(-22.6, 0), -30, "1.0 border", -1)
    S.dim(m(-22.6, 0), m(-22.6, 3.5), -30, "3.5 to ledge", -1)
    for p, q, v, e in [((20.4, 4.2), (1035, 520), "Hook 0.65 proud, holds on 0.50", False), ((17.45, 1.6), (1035, 595), "Window skirt, 17.2 to 17.7", False), ((17.2, 3.45), (1035, 555), "Light board edge, 17.35", False), ((21.3, 5.5), (1035, 490), "Pocket wall 0.7, thicker at the catch", False), ((20.1, 13.2), (1035, 345), "Silicone lip", False), ((18, 6), (1035, 460), "Tile wall 0.8", False), ((13.1, 20.6), (1035, 200), "20 contacts, 2.54 apart", False), ((18.2, 18.8), (1035, 232), "Contact board 0.8", False), ((16.8, 17.8), (1035, 270), "Spacer 1.0", False),
                       ((-19.4, 8), (255, 420), "Acetal leaf", True), ((-13, 4.0), (255, 460), "Tapered plate, 1.7 to 0.4", True), ((-14, 3.45), (255, 495), "Light board blank, 0.4", True), ((-11.4, 1.6), (255, 592), "LEDs, up to 2.48 high (envelopes)", True), ((-9.5, 0.25), (255, 612), "Window, 0.5", True), ((-6.8, 15), (255, 300), "Spring space, 3.0", True), ((-7.2, 19), (255, 262), "Cap, stop pin in a slot", True), ((-6, 23.2), (255, 215), "Pad 0.5", True), ((-12, 25), (255, 180), "Landing disc, stands in for the shell", True), ((-14, 16.2), (255, 330), "Ribs at the leaf root, 2.5 high", True)]:
        S.note(m(*p), q, v, e)
    # B: plan
    S.text(24, 640, "B. Socket plan, seen from the head side", 'font-weight="bold"')
    n = lambda p: (330 + p[0] * 4.0, 900 - p[1] * 4.0)
    plan_outline(S, n)
    for t in g.SOCK:
        for q in (1, -1):
            S.line([n(g.pt(t, q * 19, -6, 0)), n(g.pt(t, q * 19, 6, 0))], 'stroke="#b3473e" stroke-width="7"')
        for x, y in g.CONTACTS:
            c = n(g.pt(t, x, y, 14))
            S.s.append(f'<circle cx="{c[0]:.1f}" cy="{c[1]:.1f}" r="2.4" fill="#c9971c"/>')
        c = n(g.pt(t, 0, 0, 0))
        S.s.append(f'<circle cx="{c[0]:.1f}" cy="{c[1]:.1f}" r="26" fill="none" stroke="#888"/>')
        S.text(c[0], c[1] + 6, str(t["id"]), 'text-anchor="middle" font-size="17" font-weight="bold"')
    w = g._hull(g.PLAN, 11).wire().val()
    S.line([n((w.positionAt(i / 120).x, w.positionAt(i / 120).y)) for i in range(121)], 'stroke="#666" stroke-width="1"')
    for p in g.screw_points():
        c = n((p.x, p.y))
        S.s.append(f'<circle cx="{c[0]:.1f}" cy="{c[1]:.1f}" r="6.8" fill="none" stroke="#333"/>')
    bb = w.BoundingBox()
    S.dim(n((bb.xmin, bb.ymin)), n((bb.xmax, bb.ymin)), 14, f"{bb.xlen:.1f}", 1)
    S.dim(n((bb.xmin, bb.ymin)), n((bb.xmin, bb.ymax)), -26, f"{bb.ylen:.1f}", -1)
    y = 1208
    S.text(24, y, "Centres apart: " + ", ".join(f"{a} {v} mm" for a, v in RES["socketCentresMm"].items()) + ". Axes apart: " + ", ".join(f"{a} {v}°" for a, v in RES["socketAnglesDeg"].items()) + ". Red: leaves. Gold: contacts. Blue: key corner, cut 20.6 from the middle, socket 20.9.")
    # C: leaves
    S.text(690, 640, "C. The three leaves, each 12.0 wide, cut from 12 mm acetal plate", 'font-weight="bold"')
    for i, (name, root) in enumerate(g.VARIANTS.items()):
        x0 = 745 + i * 180
        q = lambda x, r, x0=x0: (x0 + (x - 16) * 22, 985 - r * 22)
        S.solid(q, P["leaf-" + name]["solid"], COL["leaves"], 0.0)
        S.dim(q(g.LEAF_OUT - root, 11.2), q(g.LEAF_OUT, 11.2), 0.01, "")
        S.text(q(20.2, 11)[0], q(20.2, 11)[1] + 4, f"{root:.1f}", 'fill="#1a4f9c"')
        S.text(q(20.2, 1.5)[0], q(20.2, 1.5)[1] + 4, "0.5", 'fill="#1a4f9c"')
        lf = RES["leaves"][name]
        S.text(x0 - 8, 1030, name.capitalize(), 'font-weight="bold"')
        for j, v in enumerate((f"squeeze {lf['squeezeN']:.1f} N a side", f"push in {lf['insertN']:.0f} N", f"buckles at {lf['bucklingN']:.0f} N")):
            S.text(x0 - 8, 1048 + 17 * j, v)
    S.dim((720, 985 - 11.8 * 22), (720, 985 - g.CAPR * 22), 14, f"{g.LEAFL:.1f}", 1)
    S.text(690, 1125, "The hook lead is 35° from the tile's axis. The two holes take M1.6 screws from the tile's back.")
    S.text(690, 1143, "Forces are calculated for the leaf alone, with friction 0.2.")
    # D: the three places of the fit test
    S.text(24, 1256, "D. The three places of the fit test, from the head side, 0.6 of the scale of B. One module must seat in all nine sockets, one way round only.", 'font-weight="bold"')
    for i, (w, title) in enumerate((("flat", "Flat: frame-segment"), ("typical", "Typical: fit-frame-typical"), ("tight", "Tight: fit-frame-tight"))):
        g.use(w)
        n = lambda p, i=i: (230 + 420 * i + p[0] * 2.4, 1440 - p[1] * 2.4)
        plan_outline(S, n)
        edge = g._hull(g.PLAN, 11).wire().val()
        S.line([n((edge.positionAt(k / 120).x, edge.positionAt(k / 120).y)) for k in range(121)], 'stroke="#666" stroke-width="1"')
        for t in g.SOCK:
            c = n(g.pt(t, 0, 0, 0))
            S.text(c[0], c[1] + 5, str(t["id"]), 'text-anchor="middle" font-size="15" font-weight="bold"')
            c = n(g.pt(t, 0, g.G["keyPip"]["at"], 0))
            S.s.append(f'<circle cx="{c[0]:.1f}" cy="{c[1]:.1f}" r="2.4" fill="#1a4f9c"/>')
        f = RES["fit"][w]
        S.text(230 + 420 * i, 1290, title, 'text-anchor="middle" font-weight="bold"')
        S.text(230 + 420 * i, 1620, "Axes " + ", ".join(f"{a:.0f}°" for a in f["anglesDeg"]) + f" apart. Least gap between modules {min(f['moduleToModuleMm']):.1f}", 'text-anchor="middle"')
    g.use("flat")
    with open(os.path.join(HERE, "test-piece-drawing.svg"), "w") as f:
        f.write(S.out("Three-socket test piece: sockets 9, 12 and 19, and two fit frames", "Sizes in mm, drawn from the solids. Nothing has been built."))


# ── views ─────────────────────────────────────────────────────────────────────────────────────────────────────────────
def pictures(P, tile, fixed, LEAVES):
    from checks import mesh

    M = {n: p["mesh"] for n, p in P.items()}
    T = {n: mesh(v, 0.08, 0.4) for n, v in {**tile, **fixed}.items()}
    sq = mesh(LEAVES["nominal"]["squeezed"], 0.08, 0.4)

    def at(t, s, d=0.0):
        A = np.array([s["X"], s["Y"], s["N"]])
        return t @ A + s["P"] + s["N"] * d

    whole = lambda shifts, sheet=True: [(M["frame-segment"], COL["frame-segment"]), (M["base"], COL["base"])] + [(at(T[n], s, d), COL[n]) for s, d in zip(g.SOCK, shifts) if d is not None for n in tile] + [(at(T[n], s), COL[n]) for s in g.SOCK for n in fixed]
    up, low = (0.9, -1.3, 1.25), (0.9, -1.3, -1.2)
    views.sheet([
        ("All three tiles latched, head side up", views.picture(whole((0, 0, 0)), up)),
        ("Socket 12 let go and lifted 22 mm; socket 19 empty", views.picture(whole((0, -22, None)), up)),
        ("From below: landing discs, open for a heat sink", views.picture(whole((0, 0, 0)), low)),
        ("Frame alone, from behind", views.picture([(M["frame-segment"], COL["frame-segment"])], low)),
    ], os.path.join(HERE, "views", "assembly.png"), title="Three-socket test piece")
    def frame_at(where, seen, turned=None):
        """One frame with a module in the first socket; `turned` offers it at a wrong turn, stopped at the mouth."""
        g.use(where)
        n = next(k for k in M if k == {"flat": "frame-segment"}.get(where, "fit-frame-" + where))
        a = math.radians(turned or 0)
        spin = np.array([[math.cos(a), math.sin(a), 0], [-math.sin(a), math.cos(a), 0], [0, 0, 1]])
        out = [(M[n], COL["frame-segment"])] + [(at(T[t] @ spin, g.SOCK[0], 0 if turned is None else 1.3 - g.BACK), COL[t]) for t in ("tile-body", "leaves", "window-blank", "lip")]
        g.use("flat")
        return views.picture(out, seen)

    views.sheet([
        ("Flat place, sockets 9, 12 and 19", frame_at("flat", up)),
        ("Typical place, sockets 15, 20 and 21", frame_at("typical", up)),
        ("Tight place, sockets 1, 4 and 6", frame_at("tight", up)),
        ("A module offered one sixth of a turn wrong stops at the mouth", frame_at("typical", up, 60)),
    ], os.path.join(HERE, "views", "places.png"), title="Three places for the fit test. The dot marks the key corner")
    blow = [("tile-body", 0), ("leaves", -14), ("lip", 9), ("window-blank", -26), ("leds", -21), ("light-board", -19), ("tile-plate", -14), ("ballast", -6), ("post", 4), ("spring-collar", 13), ("cap-spring", 17), ("post-cap", 26), ("pad", 33), ("target-sheet", 6), ("seat-shim", 6)]
    ax = lambda n: [(T[n] + np.array([0, 0, d]), COL[n]) for n, d in n]
    e1, e2 = (1.1, -1.4, 0.75), (1.1, -1.4, -0.8)
    views.sheet([
        ("Tile, taken apart (head side down)", views.picture(ax(blow), e1)),
        ("Tile body from its back", views.picture([(M["tile-body"], COL["tile-body"])], (0.6, -0.8, 1.2))),
        ("Tile body from its face, with the leaves", views.picture([(M["tile-body"], COL["tile-body"]), (T["leaves"], COL["leaves"])], (0.6, -0.9, -1.1))),
        ("Blank cover from behind", views.picture([(M["blank-cover"], COL["blank-cover"]), (T["leaves"], COL["leaves"])], (0.6, -0.8, 1.2))),
        ("Contact board with 20 contacts", views.picture([(T["contact-board"], COL["contact-board"]), (T["contacts"], COL["contacts"])], (0.7, -0.9, -0.9))),
        ("Gauge tools: pull plate, push tool, squeeze blade", views.picture([(M["pull-plate"] + np.array([-48, 0, 0]), (0.75, 0.75, 0.8)), (M["push-tool"], (0.75, 0.75, 0.8)), (M["squeeze-blade"] + np.array([18, 0, 0]), (0.6, 0.6, 0.6))], (0.4, -1.1, -0.9))),
    ], os.path.join(HERE, "views", "parts.png"), title="Parts of the test piece")
