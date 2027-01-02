"""Printable CAD of the three-socket test piece (structure.md section 9): sockets 9, 12 and 19, and two more frames for the fit test alone.

  python test_piece.py            write STEP, STL, drawing, views and results.json
  python test_piece.py --check    write nothing; rebuild, run every check, read the files back; exit 1 if anything fails
The checks run as independent jobs in at most three processes. Needs CadQuery 2.8 and numba. Python is allowed for CAD in hardware/design/ only.
"""
import json
import math
import multiprocessing
import os
import sys
import time

import cadquery as cq
import numpy as np

sys.dont_write_bytecode = True
import checks as c
import geometry as g

HERE = g.HERE
CHECK = "--check" in sys.argv
T0 = time.time()
say = lambda *a: print(f"[{time.time() - T0:5.1f} s]", *a, flush=True)
FAIL, RES = [], {"_generator": "hardware/design/cad/test-piece/test_piece.py", "_status": "Calculated from the solids. Nothing has been printed or measured."}


def need(ok, text):
    if not ok:
        FAIL.append(text)
        say("FAIL", text)


# ── parts: name, maker, material, process, how many, least wall, least gap, solid ─────────────────────────────────────
P = {}


def part(name, material, process, count, make, wall=None, gap=None, stl=True, step=True):
    P[name] = {"material": material, "process": process, "count": count, "make": make, "wall": wall, "gap": gap, "stl": stl, "step": step}


SLS = "SLS PA12"
FRAMES = {"frame-segment": "flat", "fit-frame-typical": "typical", "fit-frame-tight": "tight"}


def place_frame(where):
    """The frame of one place; the module goes back to the full test piece afterwards."""
    g.use(where)
    f = g.frame()
    g.use("flat")
    return f


def make(n):
    return n, P[n]["make"]().val()


part("frame-segment", "PA12", SLS, 1, lambda: g.frame(), 0.7, 0.5)
part("fit-frame-typical", "PA12", SLS, 1, lambda: place_frame("typical"), 0.7, 0.5)
part("fit-frame-tight", "PA12", SLS, 1, lambda: place_frame("tight"), 0.7, 0.5)
part("base", "PA12", SLS, 1, lambda: g.base()[0], 0.7, 0.5)
part("tile-body", "PA12", SLS, 4, lambda: g.body(), 0.7, 0.5)
part("blank-cover", "PA12", SLS, 1, lambda: g.body(True), 0.7, 0.5)
part("leaf-soft", "POM", "CNC from 12 mm plate", 6, lambda: g.leaf_part(1.0), 0.5)
part("leaf-nominal", "POM", "CNC from 12 mm plate", 10, lambda: g.leaf_part(1.2), 0.5)
part("leaf-stiff", "POM", "CNC from 12 mm plate", 6, lambda: g.leaf_part(1.5), 0.5)
part("window-blank", "PETG", "CNC from 4 mm sheet", 3, lambda: g.window(), 0.5)
part("light-board", "Al", "Aluminium sheet, 0.4, cut to outline; stands for the aluminium-core board", 3, lambda: g.light_board(), 0.4)
part("contact-spacer", "FR4", "Bare board, 1.0, drilled 2.1", 3, lambda: g.spacer(), 0.4)
part("tile-plate", "Al", "CNC 6082 aluminium", 3, lambda: g.plate(), 0.4, stl=False)
part("post", "Al", "Turned 6082 aluminium", 3, lambda: g.post(), 0.4, stl=False)
part("post-cap", "Al", "Turned 6082 aluminium", 3, lambda: g.cap(), 0.8, stl=False)
part("spring-collar", "Al", "Turned 6082 aluminium", 3, lambda: g.collar(), 0.8, stl=False)
part("heat-insert", "Al", "Turned 6082 aluminium", 3, lambda: g.spool(), 0.5, stl=False)
part("target-sheet", "FR4", "Bare board, 0.35 with copper", 3, lambda: g.targets(), 0.35, stl=False)
part("contact-board", "FR4", "Bare board, 0.8", 3, lambda: g.board(), 0.7)
part("landing-disc", "PA12", SLS, 3, lambda: g.coupon(), 0.7)
part("seat-shim", "Cu", "Punched copper, 0.20 with its glue; 0.15 and 0.25 as spares", 3, lambda: g.seat_shim(), stl=False)
part("test-strip", "PA12", SLS, 3, lambda: g.test_strip(), 0.7)
part("lip-mould-lower", "Resin", "Printed, smooth resin", 1, lambda: g.lip_mould()[0])
part("lip-mould-upper", "Resin", "Printed, smooth resin", 1, lambda: g.lip_mould()[1])
part("lip-gasket", "Si", "Cast silicone, 40 Shore A", 5, lambda: g.gasket(), 0.4)
part("pull-plate", "PA12", SLS, 1, lambda: g.pull_plate(), 0.7)
part("push-tool", "PA12", SLS, 1, lambda: g.push_tool(), 0.7)
part("squeeze-blade", "steel", "CNC steel", 1, lambda: g.squeeze_blade(), 0.9)

# ── solids shared by the jobs ─────────────────────────────────────────────────────────────────────────────────────────
TOL = 0.05  # mm3; anything more is counted as a clash
S = g.SOCK
turn = lambda w: w.rotate((0, 0, 0), (0, 0, 1), 180)
sol = lambda n: P[n]["solid"]
pair = lambda root, sq=False: cq.Workplane(obj=cq.Compound.makeCompound([g.leaf_part(root, sq).val(), turn(g.leaf_part(root, sq)).val()])).val()
put = lambda s, i, d=0.0: s.moved(g.loc(S[i], d))


def build():
    """Every solid, once, in the main process. The workers get them through receive()."""
    global V, LEAVES, FIT, tile, fixed, names, every, F, B, FL, BL
    with multiprocessing.get_context("spawn").Pool(min(4, os.cpu_count() or 1)) as pool:  # the frames take longest, so they are built side by side
        frames = pool.map_async(make, list(FRAMES), chunksize=1)
        for n, p in P.items():
            if n not in FRAMES:
                p["solid"] = p["make"]().val()
        for n, v in frames.get():
            P[n]["solid"] = v
    V = {k: {n: x for n, x in g.leaf(t).items() if not callable(x)} for k, t in g.VARIANTS.items()}
    LEAVES = {k: {"rest": pair(t), "squeezed": pair(t, True)} for k, t in g.VARIANTS.items()}
    FIT = g.gasket(False).val()
    tile = {"tile-body": sol("tile-body"), "window-blank": sol("window-blank"), "leds": g.leds().val(), "light-board": sol("light-board"), "tile-plate": sol("tile-plate"), "post": sol("post"), "post-cap": sol("post-cap"), "pad": g.pad().val(), "stop-pin": g.post_pin().val(), "spring-collar": sol("spring-collar"), "cap-spring": g.spring().val(), "target-sheet": sol("target-sheet"), "seat-shim": sol("seat-shim"), "ballast": g.ballast().val(), "leaves": LEAVES["nominal"]["rest"], "lip": FIT}
    fixed = {"contact-board": sol("contact-board"), "contact-spacer": sol("contact-spacer"), "contacts": g.contact_set().val(), "landing-disc": sol("landing-disc")}
    names = list(tile) + list(fixed)
    every = {**tile, **fixed}
    F, B = sol("frame-segment"), sol("base")
    FL = [F.intersect(g.place(g.hexa(50, -6, 30), s).val()) for s in S]  # the frame near each socket, for speed
    BL = [B.intersect(g.place(g.hexa(50, 12, 32), s).val()) for s in S]


SHARED = ("V", "LEAVES", "FIT", "tile", "fixed", "names", "every", "F", "B", "FL", "BL")


def receive(solids, shared):
    """Start of a worker process. It is a new process, because the CAD kernel's own threads do not survive a copied one."""
    for n, v in solids.items():
        P[n]["solid"] = v
    globals().update(shared)
    c.warm()


def clash(label, a, b):
    v = c.overlap(a, b)
    if not v <= TOL:
        RES["clashMm3"][label] = round(v, 2)
        need(False, f"overlap {label}: {v:.2f} mm3")


# ── jobs. Each runs in its own process, gets the same solids and sends back its failures and results. No check is shared or left out ──
def job_part(n):
    """One part: valid, closed, wall and gap."""
    p = P[n]
    RES["parts"] = {}
    s = p["solid"]
    k = cq.Workplane(obj=s).solids().size()
    m = p["mesh"] = c.mesh(s)
    opened, mv = c.closed(m)
    vol, bb = s.Volume(), s.BoundingBox()
    r = {"count": p["count"], "material": p["material"], "process": p["process"], "volumeMm3": round(vol, 1), "gramsEach": round(vol * g.DENS[p["material"]] / 1000, 2), "boxMm": [round(x, 1) for x in (bb.xlen, bb.ylen, bb.zlen)], "valid": s.isValid(), "solids": k, "openEdges": opened, "meshVolumeErrorPct": round(100 * abs(mv / vol - 1), 2)}
    w, a = c.thinnest(m, 12000 if n in FRAMES else 4000)
    r["leastWallMm"], r["leastGapMm"] = round(w[0], 2), (round(a[0], 2) if a[0] < 50 else None)
    r["leastWallAt"], r["leastGapAt"] = w[2], a[2] if a[0] < 50 else None
    RES["parts"][n] = r
    need(r["valid"] and k == 1, f"{n}: not one valid solid")
    need(opened == 0, f"{n}: mesh has {opened} open edges")
    need(r["meshVolumeErrorPct"] < 1.5, f"{n}: mesh volume is off by {r['meshVolumeErrorPct']} %")
    need(p["wall"] is None or w[0] >= p["wall"] - 0.03, f"{n}: wall {w[0]:.2f} at {w[2]}, least allowed {p['wall']}")
    need(p["gap"] is None or a[0] >= p["gap"] - 0.03, f"{n}: gap {a[0]:.2f} at {a[2]}, least allowed {p['gap']}")
    return m


def job_one_tile(turn_, of):
    """Overlaps in the tile's own frame; every of-th pair, from the turn_-th."""
    pairs = []
    add = lambda label, a, b: pairs.append((label, a, b))

    for i, a in enumerate(names):
        for b in names[i + 1:]:
            add(f"{a} / {b}", every[a], every[b])
    for b in ("contact-board", "contact-spacer", "contacts", "landing-disc", "leaves", "lip"):
        add(f"blank-cover / {b}", sol("blank-cover"), every[b])
    for k in V:
        for q in ("rest", "squeezed"):
            for b in ("tile-body", "window-blank", "light-board", "leds", "blank-cover", "pull-plate", "push-tool", "tile-plate", "contacts"):
                add(f"leaf {k} {q} / {b}", LEAVES[k][q], sol(b) if b in P else every[b])
    for label, a, b in pairs[turn_::of]:
        clash(label, a, b)
    return len(pairs)


def job_clearances():
    C = RES["clearancesMm"] = {}
    J, leds = g.SJ["catch"]["squeezedLeafLeaves"], every["leds"]
    wallOf = sol("tile-body").intersect(g.box(-19, 19, -5.9, 5.9, 2, 11.0).val())
    for k, m in V.items():
        # The finger lip passes in front of the window, so sideways gaps are measured outward of the light face.
        q, j = LEAVES[k]["squeezed"].intersect(g.box(-30, 30, -8, 8, 0.4, 20).val()), J.get({"nominal": "nominal", "stiff": "stiffRoot1p5"}.get(k), {})
        for what, solid, key in (("outer LEDs", leds, "lightSources"), ("window skirt", sol("window-blank"), "windowSkirt"), ("tile wall", wallOf, "wallFoot"), ("light board edge", sol("light-board"), None)):
            C[f"leaf {k}, squeezed, to the {what}"] = {"cad": round(c.dist(q, solid), 2), "structure": j.get(key)}
        need(C[f"leaf {k}, squeezed, to the window skirt"]["cad"] >= 0.08, f"{k} leaf passes the window skirt by under 0.08")
        need(C[f"leaf {k}, squeezed, to the tile wall"]["cad"] >= 0.1, f"{k} leaf passes the tile wall by under 0.10")
    C["finger lip, squeezed, to the front of the window"] = {"cad": round(c.dist(LEAVES["nominal"]["squeezed"].intersect(g.box(-17.6, 17.6, -8, 8, -2, -0.05).val()), sol("window-blank")), 2), "structure": g.G["lipGap"]}
    need(C["finger lip, squeezed, to the front of the window"]["cad"] >= g.G["lipGap"] - 0.01, "the finger lip passes the window's front too closely")
    C["finger lip behind the tile's border"] = {"cad": round(LEAVES["nominal"]["rest"].BoundingBox().zmin - sol("tile-body").BoundingBox().zmin, 2), "structure": round(1 - g.G["lipTop"], 2)}
    C["seat pad behind the other pads"] = {"cad": round(sol("target-sheet").BoundingBox().zmax - sol("seat-shim").BoundingBox().zmax, 2), "structure": g.G["seatStep"]}
    for half in ("lower", "upper"):
        clash(f"lip mould {half} / seal lip", sol(f"lip-mould-{half}"), g.gasket(True).val())
    clash("lip mould lower / upper", sol("lip-mould-lower"), sol("lip-mould-upper"))
    C["dome tops to the window"] = {"cad": round(c.dist(leds, sol("window-blank").intersect(g.hexa(33, 0, 0.6).val())), 2), "structure": g.G["ledGap"]}
    C["outer LEDs to the window skirt"] = {"cad": round(c.dist(leds, sol("window-blank").intersect(g.box(-20, 20, -8, 8, 0.6, 4).val())), 2), "structure": round(g.G["skirtIn"] - g.G["ledReach"], 2)}
    C["plate hub to the driver board's space"] = {"cad": round(g.G["driverAt"] - g.POST_IN, 2), "structure": g.SJ["tileBody"]["depths"]["leftForDriverPartsAtHub"]}
    C["pads of a fully pressed tile to the spacer"] = {"cad": round(c.dist(sol("target-sheet"), sol("contact-spacer")) - g.PLAY, 2), "structure": None}
    need(C["pads of a fully pressed tile to the spacer"]["cad"] >= 0.2, "a pressed tile's pads come within 0.2 of the spacer")
    collars = cq.Compound.makeCompound([g.cyl(1.98, g.FLOOR_OUT - 0.76, g.FLOOR_OUT, x, y).val() for x, y in g.CONTACTS])
    C["cap edge to nearest contact collar"] = {"cad": round(min(math.hypot(x, y) for x, y in g.CONTACTS) - 0.99 - 7.5, 2), "structure": 1.47}
    C["cap side to board hole"] = {"cad": round((g.G["floorHole"] - 15) / 2, 2), "structure": 0.7}
    C["pin tails to the shell"] = {"cad": round(c.dist(fixed["contacts"], fixed["landing-disc"]), 2), "structure": g.SJ["stacks"]["pinsToShell"]["nominal"]}
    C["cap plate over pin tails, along the tile axis"] = {"cad": round(g.L3AT - 1.5 - (g.FLOOR_OUT + g.G["pinBelow"]), 2), "structure": 0.6}
    C["cap travel inward before the post stops it"] = {"cad": round(g.L3AT - 1.5 - g.POST_END, 2), "structure": g.SJ["stacks"]["heat"]["capInward"]}
    C["wall inside face to driver board"] = {"cad": round(17.5 - g.DRIVER, 2), "structure": 0.2}
    RES["leaves"] = {k: {"rootMm": m["root"], **{q: round(m[q], 2) for q in ("squeezeN", "capTravel", "strainPct", "bucklingN", "insertN")}, "marginHair26N": round(m["bucklingN"] / 26, 1), "marginDrop": round(m["bucklingN"] / g.SJ["catch"]["loads"]["withDrop200g"], 1)} for k, m in V.items()}


def job_socket(i):
    """One socket of the whole piece."""
    s = S[i]
    for n, v in {**tile, **fixed}.items():
        if n == "leds":  # slow, and inside the outline that job_path sweeps clear of the frame; job_path checks that they are
            continue
        clash(f"socket {s['id']} {n} / frame", put(v, i), FL[i])
        clash(f"socket {s['id']} {n} / base", put(v, i), BL[i])
    clash(f"socket {s['id']} blank / frame", put(sol("blank-cover"), i), FL[i])
    for k in ("soft", "stiff"):
        clash(f"socket {s['id']} leaf {k} / frame", put(LEAVES[k]["rest"], i), FL[i])
    for j in range(3):
        if j != i:
            for n in ("contact-board", "contact-spacer", "contacts", "landing-disc"):
                clash(f"socket {s['id']} {n} / frame parts of {S[j]['id']}", put(fixed[n], i), put(fixed[n], j))


def job_whole():
    clash("frame / base", F, B)
    C = RES["clearancesMm"] = {}
    RES["pocketWallToPocketWallMm"] = {f"{S[i]['id']}-{S[j]['id']}": round(c.dist(g.pocket_walls(S[i], g.G["wallTop"]).val(), g.pocket_walls(S[j], g.G["wallTop"]).val()), 2) for i in range(3) for j in range(i + 1, 3)}
    RES["touchMm"] = {}
    for i, s in enumerate(S):  # parts that must bear on each other
        for n, a, b in (("landing disc on base", put(fixed["landing-disc"], i), B), ("contact board on frame floor", put(fixed["contact-board"], i), FL[i]), ("leaves on frame ledges", put(tile["leaves"], i), FL[i]), ("pad on landing disc", put(tile["pad"], i), put(fixed["landing-disc"], i))):
            d = RES["touchMm"][f"{s['id']}: {n}"] = round(c.dist(a, b), 3)
            need(d < 0.01, f"{s['id']}: {n} stands off by {d}")
        v = c.overlap(put(fixed["landing-disc"], i, 0.5), B)
        need(v > 0.8 * 0.5 * math.pi / 4 * (34 ** 2 - 26 ** 2), f"{s['id']}: landing disc has too little seat ({v:.0f} mm3)")
    C["tile to pocket wall, sides"] = {"cad": round(c.dist(put(sol("tile-body").intersect(g.box(-30, 30, 9, 30, 2, 11).val()), 0), F), 2), "structure": g.G["clear"]}
    near = [c.dist(put(sol("tile-body"), i), put(sol("tile-body"), j)) for i in range(3) for j in range(i + 1, 3)]
    C["tile to tile, least"] = {"cad": round(min(near), 2), "structure": 1.8}
    overlapHook = [round(g.HOOK_OUT - g.LEDGE, 2), round(g.HOOK_OUT - g.LEAF_OUT, 2)]
    RES["hookOnLedgeMm"] = overlapHook[0]
    RES["squeezeBladeClash"] = {}
    for i in range(3):
        for q in (0, 180):
            bl = sol("squeeze-blade").rotate(cq.Vector(0, 0, 0), cq.Vector(0, 0, 1), q)
            v = sum(c.overlap(put(bl, i), put(tile[n], j)) for j in range(3) if j != i for n in ("tile-body", "leaves")) + c.overlap(put(bl, i), F)
            RES["squeezeBladeClash"][f"{S[i]['id']} side {'+x' if q == 0 else '-x'}"] = round(v, 2)


def job_path():
    # Every part of the moving tile lies inside a 40.26 hexagon with its key corner cut once its leaves are squeezed (the ledges stand 40.3 apart), so the space it sweeps is a prism: one exact test,
    # not a list of steps. The cap runs deeper than the tile's back and has its own cylinder, stretched by its 1.5 of outward travel.
    sq = LEAVES["nominal"]["squeezed"]
    out = sq.cut(g.keyed(40.26, -5, 20).val()).Volume() + sol("tile-body").cut(g.keyed(40.26, -5, 20).val()).Volume()
    need(max(math.hypot(x, y) for v in every["leds"].Vertices() for x, y, _ in [v.toTuple()]) < 20.13, "an LED stands outside the module")
    blankOut = sol("blank-cover").cut(g.keyed(40.26, -5, 20).val()).Volume()
    need(blankOut < TOL, f"blank stands outside its outline by {blankOut:.2f} mm3")
    need(out < TOL, f"squeezed tile stands outside its hexagon by {out:.2f} mm3")
    sweep, capSweep = g.keyed(40.26, -19, g.FLOOR_IN - 0.001).val(), g.cyl(15, -5, g.L3AT + 1.5).val()
    sheetSweep, freeC = g.box(8.6, 16.8, -9, 9, -4, g.PADS + g.PLAY).val(), g.contact_set(g.FLOOR_OUT - g.G["pinAbove"]).val()
    RES["path"] = {"sweptMm": 18, "clashMm3": {}}

    def path(label, a, b):
        v = c.overlap(a, b)
        RES["path"]["clashMm3"][label] = round(v, 3)
        need(v <= TOL, f"path {label}: {v:.2f} mm3")

    path("cap / contacts at free height", capSweep, freeC)
    path("cap / contact board", capSweep, fixed["contact-board"])
    path("cap / contact spacer", capSweep, fixed["contact-spacer"])
    for i, s in enumerate(S):
        path(f"{s['id']}: tile / frame", put(sweep, i), FL[i])
        path(f"{s['id']}: cap / frame", put(capSweep, i), FL[i])
        path(f"{s['id']}: target sheet / frame", put(sheetSweep, i), FL[i])
        for j in range(3):
            if j != i:
                for n in ("tile-body", "leaves"):
                    path(f"{s['id']}: tile / {n} of {S[j]['id']}", put(sweep, i), put(tile[n], j))


def job_place(where):
    """One place of the fit test: the same module and blank seat in all three sockets, go in and out, and stop at every wrong turn."""
    g.use(where)
    K = RES["fit"] = {}
    f, name = P[next(n for n, w in FRAMES.items() if w == where)]["solid"], where
    # The module and the blank lie inside a 40.26 outline (job_path proves it), so the space that outline sweeps stands for both, latched and on the way in.
    leaves = LEAVES["nominal"]["rest"]
    sweep, block, at = g.keyed(40.26, -19, g.FLOOR_IN - 0.001).val(), g.keyed(40, -1, g.BACK).val(), lambda v, s, d=0.0: v.moved(g.loc(s, d))
    mouth = [f.intersect(at(g.hexa(50, -2, 6).val(), s)) for s in g.SOCK]
    wrong = []
    for i, s in enumerate(g.SOCK):
        for n, v, b in (("leaves", leaves, mouth[i]), ("way in", sweep, f)):
            clash(f"{name} {s['id']} {n} / frame", at(v, s), b)
        for k in range(5):  # pressed square, with the back 3 below the seated face line: that is 1.7 into the pocket
            v = c.overlap(at(block.rotate(cq.Vector(0, 0, 0), cq.Vector(0, 0, 1), 60 * (k + 1)), s, 3 - g.BACK), mouth[i])
            wrong.append(v)
            need(v > 2, f"{name} {s['id']}: a module turned {60 * (k + 1)} degrees is not stopped at the mouth ({v:.2f} mm3)")
    gaps = [c.dist(at(block, g.SOCK[i]), at(block, g.SOCK[j])) for i in range(3) for j in range(i + 1, 3)]
    for i in range(3):
        for j in range(3):
            if i != j:
                clash(f"{name} way in {g.SOCK[i]['id']} / module {g.SOCK[j]['id']}", at(sweep, g.SOCK[i]), at(block, g.SOCK[j]))
    angles = [round(math.degrees(math.acos(g.SOCK[i]["N"] @ g.SOCK[j]["N"])), 1) for i in range(3) for j in range(i + 1, 3)]
    need(sorted(round(x) for x in angles) == sorted(g.PLACES[where]["anglesDeg"]), f"{name}: angles differ from structure.json")
    need(min(gaps) >= 0.5, f"{name}: modules come within 0.5")
    K[name] = {"sockets": [s["id"] for s in g.SOCK], "anglesDeg": angles, "moduleToModuleMm": [round(x, 2) for x in gaps], "wrongTurnsStoppedAtTheMouth": len(wrong), "leastOverlapMm3": round(min(wrong), 1), "skinMissesPocketEdgeByUpToMm": round(g.SKIN_MISS, 2)}
    g.use("flat")


def job_mass():
    grams = lambda n: P[n]["solid"].Volume() * g.DENS[P[n]["material"]] / 1000
    padG, pinG, sprG = g.pad().val().Volume() * 2.8 / 1000, g.post_pin().val().Volume() * 7.85 / 1000, 0.3
    bare = sum(grams(n) for n in ("tile-body", "window-blank", "light-board", "tile-plate", "post", "post-cap", "spring-collar", "target-sheet", "lip-gasket")) + 2 * grams("leaf-nominal") + padG + pinG + sprG
    target = round(g.SJ["mass"]["per"]["tileInUse"], 1)
    room = g.ballast().val().Volume() / 1000
    core, skinAll = g.frame_parts()[:2]
    core = g.union(core)
    cut = core.cut(g.skin_solid(0, 60))
    for s in S:
        for x in g.pocket_cuts(s):
            cut = cut.cut(x)
    skinIn = skinAll.intersect(g._hull(g.PLAN, 0.5).extrude(80).translate((0, 0, -50)))
    for s in S:
        skinIn = skinIn.cut(g.place(g.hexa(42, -14, g.FLOOR_OUT + 0.65), s))
    RES["mass"] = {"tileWithoutBallastG": round(bare, 1), "tileTargetG": target, "ballastNeededG": round(target - bare, 1), "ballastRoomCm3": round(room, 2), "ballastDensityNeeded": round((target - bare) / room, 1), "blankWithLeavesAndLipG": round(grams("blank-cover") + 2 * grams("leaf-nominal") + grams("lip-gasket"), 1), "blankInStructure": g.SJ["mass"]["per"]["blank"], "postAndCapG": round(grams("post") + grams("post-cap"), 2), "postAndCapStructure": g.SJ["post"]["chosen"]["gramsRodAndCap"], "threeSocketsAsPBT": round((cut.val().Volume() + skinIn.val().Volume()) * g.DENS["PBT"] / 1000, 1), "threeSocketsLimitG": 20, "framePrintedPA12G": round(grams("frame-segment"), 1)}
    fl = g.keyed(40.6, 0, 1).val().Volume()
    opened = g.keyed(40.6, g.FLOOR_IN + 0.65, g.FLOOR_IN + 1.15).cut(cq.Workplane(obj=g.pocket_cuts(S[0])[0].val().moved(g.loc(S[0]).inverse))).val().Volume() * 2
    RES["floorOpenPct"] = round(100 * (1 - opened / fl), 0)
    RES["skinMissesPocketEdgeByUpToMm"] = round(g.SKIN_MISS, 2)
    RES["socketAnglesDeg"] = {f"{S[i]['id']}-{S[j]['id']}": round(math.degrees(math.acos(S[i]["N"] @ S[j]["N"])), 1) for i in range(3) for j in range(i + 1, 3)}
    RES["socketCentresMm"] = {f"{S[i]['id']}-{S[j]['id']}": round(float(np.linalg.norm(S[i]["P"] - S[j]["P"])), 1) for i in range(3) for j in range(i + 1, 3)}
    need(sorted(round(x) for x in RES["socketAnglesDeg"].values()) == sorted(g.SJ["testPiece"]["anglesDeg"]), "socket angles differ from structure.json")
    need(RES["mass"]["ballastNeededG"] >= 0 and RES["mass"]["ballastDensityNeeded"] < 11, "the tile's target mass cannot be reached with ballast")


def job_files(n):
    """Read one part's files back."""
    from output import read_stl

    p = P[n]
    if p["stl"]:
        o, v = c.closed(read_stl(os.path.join(HERE, "stl", n + ".stl")))
        need(o == 0 and abs(v / p["solid"].Volume() - 1) < 0.015, f"stl/{n}.stl: {o} open edges or wrong volume")
    s = cq.importers.importStep(os.path.join(HERE, "step", n + ".step")).val()
    need(abs(s.Volume() / p["solid"].Volume() - 1) < 1e-4, f"step/{n}.step: wrong volume")


def run(job):
    RES.clear()
    FAIL.clear()
    RES["clashMm3"] = {}
    t = time.time()
    kept = globals()["job_" + job[0]](*job[1:])
    return job, dict(RES), list(FAIL), kept, time.time() - t


JOBS = [("path",), ("whole",)] + [("part", n) for n in FRAMES] + [("place", w) for w in FRAMES.values()] + [("clearances",), ("mass",)] + [("socket", i) for i in range(3)] + [("one_tile", k, 3) for k in range(3)] + [("part", n) for n in P if n not in FRAMES]
if CHECK:
    JOBS += [("files", n) for n in P]


def main():
    ORDER = ["parts", "clashMm3", "clearancesMm", "leaves", "pocketWallToPocketWallMm", "touchMm", "hookOnLedgeMm", "squeezeBladeClash", "path", "fit", "mass"]
    say(f"{len(JOBS)} jobs in at most 4 processes")
    build()
    say("solids built")
    HEAD, GOT, DONE = dict(RES), {}, []
    with multiprocessing.get_context("spawn").Pool(min(4, os.cpu_count() or 1), initializer=receive, initargs=({n: p["solid"] for n, p in P.items()}, {n: globals()[n] for n in SHARED})) as pool:
        for job, res, fail, kept, took in pool.imap_unordered(run, JOBS, chunksize=1):
            DONE.append(job)
            FAIL.extend(fail)
            if job[0] == "part":
                P[job[1]]["mesh"] = kept
            for k, v in res.items():
                if isinstance(v, dict):
                    GOT.setdefault(k, {}).update(v)
                else:
                    GOT[k] = v
            if took > 8:
                say(f"{' '.join(map(str, job))}: {took:.0f} s")
    need(sorted(map(str, DONE)) == sorted(map(str, JOBS)), "a job did not finish")
    sort = lambda k, v: dict(sorted(v.items(), key=lambda x: list(P).index(x[0]) if k == "parts" else 0)) if k == "parts" else dict(sorted(v.items())) if k in ("clashMm3", "touchMm", "clearancesMm") else v
    out = {**HEAD, **{k: sort(k, GOT[k]) for k in sorted(GOT, key=lambda k: (ORDER.index(k) if k in ORDER else 99, k))}}

    if not CHECK:
        import output

        output.write(P, tile, fixed, LEAVES, out, say)
        with open(os.path.join(HERE, "results.json"), "w") as f:
            json.dump(out, f, indent=1)
            f.write("\n")
    else:
        old = json.load(open(os.path.join(HERE, "results.json")))
        for k in {**out, **old}:
            need(json.loads(json.dumps(out.get(k))) == old.get(k), f"results.json differs in {k}")
    say("done:", "all checks pass" if not FAIL else f"{len(FAIL)} failures")
    for x in FAIL:
        print("  ", x)
    return 1 if FAIL else 0


if __name__ == "__main__":
    sys.exit(main())
