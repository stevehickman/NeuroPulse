"""Printable CAD of the three-socket test piece (structure.md section 9): sockets 9, 12 and 19.

  python test_piece.py            write STEP, STL, drawing, views and results.json
  python test_piece.py --check    write nothing; rebuild, run every check, read the files back; exit 1 if anything fails
Needs CadQuery 2.8 and numba. Python is allowed for CAD in hardware/design/ only.
"""
import json
import math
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
say("building parts")
base, ZB = g.base()
P = {}


def part(name, material, process, count, solid, wall=None, gap=None, stl=True, step=True):
    P[name] = {"material": material, "process": process, "count": count, "solid": solid.val(), "wall": wall, "gap": gap, "stl": stl, "step": step}


SLS = "SLS PA12"
part("frame-segment", "PA12", SLS, 1, g.frame(), 0.7, 0.5)
part("base", "PA12", SLS, 1, base, 0.7, 0.5)
part("tile-body", "PA12", SLS, 4, g.body(), 0.7, 0.5)
part("blank-cover", "PA12", SLS, 1, g.body(True), 0.7, 0.5)
part("leaf-soft", "POM", "CNC from 12 mm plate", 6, g.leaf_part(1.0), 0.5)
part("leaf-nominal", "POM", "CNC from 12 mm plate", 10, g.leaf_part(1.2), 0.5)
part("leaf-stiff", "POM", "CNC from 12 mm plate", 6, g.leaf_part(1.5), 0.5)
part("window-blank", "PETG", "CNC from 1 mm sheet", 2, g.window(), 0.4)
part("window-heater", "PETG", "CNC from 1 mm sheet", 1, g.window(True), 0.4)
part("tile-plate", "Al", "CNC 6082 aluminium", 3, g.plate(), 0.4, stl=False)
part("post", "Al", "Turned 6082 aluminium", 3, g.post(), 0.4, stl=False)
part("post-cap", "Al", "Turned 6082 aluminium", 3, g.cap(), 0.8, stl=False)
part("spring-collar", "Al", "Turned 6082 aluminium", 3, g.collar(), 0.8, stl=False)
part("heat-insert", "Al", "Turned 6082 aluminium", 3, g.spool(), 0.5, stl=False)
part("target-sheet", "FR4", "Bare board, 0.29 with copper", 3, g.targets(), 0.29, stl=False)
part("contact-board", "FR4", "Bare board, 0.8", 3, g.board(), 0.7)
part("landing-disc", "PA12", SLS, 3, g.coupon(), 0.7)
part("lip-gasket", "Si", "Cast silicone, 40 Shore A", 5, g.gasket(), 0.4)
part("pull-plate", "PA12", SLS, 1, g.pull_plate(), 0.7)
part("push-tool", "PA12", SLS, 1, g.push_tool(), 0.7)
part("squeeze-blade", "steel", "CNC steel", 1, g.squeeze_blade(), 0.9)

say("checking solids and meshes")
RES["parts"] = {}
for n, p in P.items():
    s = p["solid"]
    k = cq.Workplane(obj=s).solids().size()
    m = p["mesh"] = c.mesh(s)
    opened, mv = c.closed(m)
    vol, bb = s.Volume(), s.BoundingBox()
    r = {"count": p["count"], "material": p["material"], "process": p["process"], "volumeMm3": round(vol, 1), "gramsEach": round(vol * g.DENS[p["material"]] / 1000, 2), "boxMm": [round(x, 1) for x in (bb.xlen, bb.ylen, bb.zlen)], "valid": s.isValid(), "solids": k, "openEdges": opened, "meshVolumeErrorPct": round(100 * abs(mv / vol - 1), 2)}
    w, a = c.thinnest(m, 12000 if n == "frame-segment" else 4000)
    r["leastWallMm"], r["leastGapMm"] = round(w[0], 2), (round(a[0], 2) if a[0] < 50 else None)
    r["leastWallAt"], r["leastGapAt"] = w[2], a[2] if a[0] < 50 else None
    RES["parts"][n] = r
    need(r["valid"] and k == 1, f"{n}: not one valid solid")
    need(opened == 0, f"{n}: mesh has {opened} open edges")
    need(r["meshVolumeErrorPct"] < 1.5, f"{n}: mesh volume is off by {r['meshVolumeErrorPct']} %")
    need(p["wall"] is None or w[0] >= p["wall"] - 0.03, f"{n}: wall {w[0]:.2f} at {w[2]}, least allowed {p['wall']}")
    need(p["gap"] is None or a[0] >= p["gap"] - 0.03, f"{n}: gap {a[0]:.2f} at {a[2]}, least allowed {p['gap']}")

# ── one socket, in the tile's own frame ───────────────────────────────────────────────────────────────────────────────
say("one tile in its own frame")
turn = lambda w: w.rotate((0, 0, 0), (0, 0, 1), 180)
V = {k: g.leaf(t) for k, t in g.VARIANTS.items()}
sol = lambda n: P[n]["solid"]
pair = lambda root, sq=False: cq.Workplane(obj=cq.Compound.makeCompound([g.leaf_part(root, sq).val(), turn(g.leaf_part(root, sq)).val()])).val()
LEAVES = {k: {"rest": pair(t), "squeezed": pair(t, True)} for k, t in g.VARIANTS.items()}
FIT = g.gasket(False).val()
tile = {"tile-body": sol("tile-body"), "window-blank": sol("window-blank"), "tile-plate": sol("tile-plate"), "post": sol("post"), "post-cap": sol("post-cap"), "pad": g.pad().val(), "stop-pin": g.post_pin().val(), "spring-collar": sol("spring-collar"), "cap-spring": g.spring().val(), "target-sheet": sol("target-sheet"), "ballast": g.ballast().val(), "leaves": LEAVES["nominal"]["rest"], "lip": FIT}
fixed = {"contact-board": sol("contact-board"), "contacts": g.contact_set().val(), "landing-disc": sol("landing-disc")}
TOL = 0.05  # mm3; anything more is counted as a clash
names = list(tile) + list(fixed)
every = {**tile, **fixed}
RES["clashMm3"] = {}


def clash(label, a, b):
    v = c.overlap(a, b)
    if not v <= TOL:
        RES["clashMm3"][label] = round(v, 2)
        need(False, f"overlap {label}: {v:.2f} mm3")


for i, a in enumerate(names):
    for b in names[i + 1:]:
        clash(f"{a} / {b}", every[a], every[b])
for a in ("window-heater",):
    for b in ("tile-body", "tile-plate", "leaves"):
        clash(f"{a} / {b}", sol(a), every[b])
for b in ("contact-board", "contacts", "landing-disc", "leaves", "lip"):
    clash(f"blank-cover / {b}", sol("blank-cover"), every[b])
for k in V:
    for q in ("rest", "squeezed"):
        for b in ("tile-body", "window-blank", "blank-cover", "pull-plate", "push-tool", "tile-plate", "contacts"):
            clash(f"leaf {k} {q} / {b}", LEAVES[k][q], sol(b) if b in P else every[b])

say("clearances")
lights = g.box(g.SOURCES - 2, g.SOURCES, -6, 6, 0.15, 0.85).union(g.box(-g.SOURCES, 2 - g.SOURCES, -6, 6, 0.15, 0.85)).val()  # as drawn: 0.7 thick, centred on the back of the window
C = RES["clearancesMm"] = {}
J = g.SJ["catch"]["leftToLightSources"]
for k, m in V.items():
    q = LEAVES[k]["squeezed"]
    C[f"leaf {k}, squeezed, to light sources as drawn"] = {"cad": round(c.dist(q, lights), 2), "structure": J if k == "nominal" else None}
    C[f"leaf {k}, squeezed, to the light board edge blank"] = {"cad": round(c.dist(q, sol("window-blank").intersect(g.box(-20, 20, -7, 7, 0.5, 1).val())), 2)}
    C[f"leaf {k}, squeezed, to the tile wall"] = {"cad": round(c.dist(q, sol("tile-body").intersect(g.box(-19, 19, -5.9, 5.9, 2, 11.0).val())), 2), "structure": None}
at04 = lambda m: round(g.LEAF_OUT - m["t"](0.4) - m["travel"](0.4) - g.SOURCES, 2)
RES["leafGapAtR0p4"] = {k: at04(m) for k, m in V.items()}
collars = cq.Compound.makeCompound([g.cyl(1.98, g.FLOOR_OUT - 0.76, g.FLOOR_OUT, x, y).val() for x, y in g.CONTACTS])
C["cap edge to nearest contact collar"] = {"cad": round(min(math.hypot(x, y) for x, y in g.CONTACTS) - 0.99 - 7.5, 2), "structure": 1.47}
C["cap side to board hole"] = {"cad": round((g.G["floorHole"] - 15) / 2, 2), "structure": 0.7}
C["pin tails to the shell"] = {"cad": round(c.dist(fixed["contacts"], fixed["landing-disc"]), 2), "structure": g.SJ["stacks"]["pinsToShell"]["nominal"]}
C["cap plate over pin tails, along the tile axis"] = {"cad": round(g.L3AT - 1.5 - (g.FLOOR_OUT + g.G["pinBelow"]), 2), "structure": 0.6}
C["cap travel inward before the post stops it"] = {"cad": round(g.L3AT - 1.5 - g.POST_END, 2), "structure": 1.5}
C["wall inside face to driver board"] = {"cad": 0.0, "structure": 0.49}
need(C["leaf nominal, squeezed, to the light board edge blank"]["cad"] >= 0.1, "nominal leaf passes the light board edge by under 0.1")
need(C["leaf nominal, squeezed, to the tile wall"]["cad"] >= 0.15, "nominal leaf passes the tile wall by under 0.15")
RES["leaves"] = {k: {"rootMm": m["root"], **{q: round(m[q], 2) for q in ("squeezeN", "capTravel", "strainPct", "bucklingN", "insertN", "insertDrawn51degN")}, "marginHair26N": round(m["bucklingN"] / 26, 1), "marginDrop35N": round(m["bucklingN"] / 34.6, 1)} for k, m in V.items()}

# ── the whole piece, in the test-piece frame ──────────────────────────────────────────────────────────────────────────
say("whole piece")
S = g.SOCK
put = lambda s, i, d=0.0: s.moved(g.loc(S[i], d))
F, B = sol("frame-segment"), sol("base")
FL = [F.intersect(g.place(g.hexa(50, -6, 30), s).val()) for s in S]  # the frame near each socket, for speed
BL = [B.intersect(g.place(g.hexa(50, 12, 32), s).val()) for s in S]
clash("frame / base", F, B)
RING = {k: cq.Workplane(obj=v).val() for k, v in tile.items()}
for i, s in enumerate(S):
    for n, v in {**tile, **fixed}.items():
        clash(f"socket {s['id']} {n} / frame", put(v, i), FL[i])
        clash(f"socket {s['id']} {n} / base", put(v, i), BL[i])
    clash(f"socket {s['id']} blank / frame", put(sol("blank-cover"), i), FL[i])
    for k in ("soft", "stiff"):
        clash(f"socket {s['id']} leaf {k} / frame", put(LEAVES[k]["rest"], i), FL[i])
    for j in range(3):
        if j != i:
            for n in ("contact-board", "contacts", "landing-disc"):
                clash(f"socket {s['id']} {n} / frame parts of {S[j]['id']}", put(fixed[n], i), put(fixed[n], j))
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
        v = sum(c.overlap(put(bl, i), put(RING[n], j)) for j in range(3) if j != i for n in ("tile-body", "leaves")) + c.overlap(put(bl, i), F)
        RES["squeezeBladeClash"][f"{S[i]['id']} side {'+x' if q == 0 else '-x'}"] = round(v, 2)

# ── press, let go and pull out: leaves squeezed, tile moved along its own axis ────────────────────────────────────────
# Every part of the moving tile lies inside a 40.26 hexagon once its leaves are squeezed (the ledges stand 40.3 apart), so the space it sweeps is a prism: one exact test,
# not a list of steps. The cap runs deeper than the tile's back and has its own cylinder, stretched by its 1.5 of outward travel.
say("path sweep")
sq = LEAVES["nominal"]["squeezed"]
out = sq.cut(g.hexa(40.26, -5, 20).val()).Volume() + sol("tile-body").cut(g.hexa(40.26, -5, 20).val()).Volume()
need(out < TOL, f"squeezed tile stands outside its hexagon by {out:.2f} mm3")
sweep, capSweep = g.hexa(40.26, -19, g.FLOOR_IN - 0.001).val(), g.cyl(15, -5, g.L3AT + 1.5).val()
sheetSweep, freeC = g.box(8.6, 16.8, -9, 9, -4, 15.04).val(), g.contact_set(g.FLOOR_OUT - g.G["pinAbove"]).val()
RES["path"] = {"sweptMm": 18, "clashMm3": {}}


def path(label, a, b):
    v = c.overlap(a, b)
    RES["path"]["clashMm3"][label] = round(v, 3)
    need(v <= TOL, f"path {label}: {v:.2f} mm3")


path("cap / contacts at free height", capSweep, freeC)
path("cap / contact board", capSweep, fixed["contact-board"])
for i, s in enumerate(S):
    path(f"{s['id']}: tile / frame", put(sweep, i), FL[i])
    path(f"{s['id']}: cap / frame", put(capSweep, i), FL[i])
    path(f"{s['id']}: target sheet / frame", put(sheetSweep, i), FL[i])
    for j in range(3):
        if j != i:
            for n in ("tile-body", "leaves"):
                path(f"{s['id']}: tile / {n} of {S[j]['id']}", put(sweep, i), put(tile[n], j))

# ── mass ──────────────────────────────────────────────────────────────────────────────────────────────────────────────
grams = lambda n: P[n]["solid"].Volume() * g.DENS[P[n]["material"]] / 1000
padG, pinG, sprG = g.pad().val().Volume() * 2.8 / 1000, g.post_pin().val().Volume() * 7.85 / 1000, 0.3
bare = sum(grams(n) for n in ("tile-body", "window-blank", "tile-plate", "post", "post-cap", "spring-collar", "target-sheet", "lip-gasket")) + 2 * grams("leaf-nominal") + padG + pinG + sprG
room = g.ballast().val().Volume() / 1000
core = g.frame_parts()[0]
cut = core.cut(g.skin_solid(0, 60))
for s in S:
    for x in g.pocket_cuts(s):
        cut = cut.cut(x)
skinIn = g.frame_parts()[1].intersect(g._hull(g.PLAN, 0.5).extrude(80).translate((0, 0, -50)))
for s in S:
    skinIn = skinIn.cut(g.place(g.hexa(42, -14, 17), s))
RES["mass"] = {"tileWithoutBallastG": round(bare, 1), "tileTargetG": 19, "ballastNeededG": round(19 - bare, 1), "ballastRoomCm3": round(room, 2), "ballastDensityNeeded": round((19 - bare) / room, 1), "blankWithLeavesAndLipG": round(grams("blank-cover") + 2 * grams("leaf-nominal") + grams("lip-gasket"), 1), "blankInStructure": g.SJ["mass"]["per"]["blank"], "postAndCapG": round(grams("post") + grams("post-cap"), 2), "postAndCapStructure": g.SJ["post"]["chosen"]["gramsRodAndCap"], "threeSocketsAsPBT": round((cut.val().Volume() + skinIn.val().Volume()) * g.DENS["PBT"] / 1000, 1), "threeSocketsLimitG": 20, "framePrintedPA12G": round(grams("frame-segment"), 1)}
fl = g.hexa(40.6, 0, 1).val().Volume()
opened = g.hexa(40.6, 15.5, 16.0).cut(cq.Workplane(obj=g.pocket_cuts(S[0])[0].val().moved(g.loc(S[0]).inverse))).val().Volume() * 2
RES["floorOpenPct"] = round(100 * (1 - opened / fl), 0)
RES["skinMissesPocketEdgeByUpToMm"] = round(g.SKIN_MISS, 2)
RES["socketAnglesDeg"] = {f"{S[i]['id']}-{S[j]['id']}": round(math.degrees(math.acos(S[i]["N"] @ S[j]["N"])), 1) for i in range(3) for j in range(i + 1, 3)}
RES["socketCentresMm"] = {f"{S[i]['id']}-{S[j]['id']}": round(float(np.linalg.norm(S[i]["P"] - S[j]["P"])), 1) for i in range(3) for j in range(i + 1, 3)}
need(sorted(round(x) for x in RES["socketAnglesDeg"].values()) == sorted(g.SJ["testPiece"]["anglesDeg"]), "socket angles differ from structure.json")
need(RES["mass"]["ballastNeededG"] >= 0 and RES["mass"]["ballastDensityNeeded"] < 11, "19 g tile cannot be reached with ballast")

if not CHECK:
    import output

    output.write(P, tile, fixed, LEAVES, RES, say)
    with open(os.path.join(HERE, "results.json"), "w") as f:
        json.dump(RES, f, indent=1)
        f.write("\n")
else:
    say("reading files back")
    old = json.load(open(os.path.join(HERE, "results.json")))
    for k in RES:
        need(json.loads(json.dumps(RES[k])) == old.get(k), f"results.json differs in {k}")
    from output import read_stl

    for n, p in P.items():
        if p["stl"]:
            o, v = c.closed(read_stl(os.path.join(HERE, "stl", n + ".stl")))
            need(o == 0 and abs(v / p["solid"].Volume() - 1) < 0.015, f"stl/{n}.stl: {o} open edges or wrong volume")
        s = cq.importers.importStep(os.path.join(HERE, "step", n + ".step")).val()
        need(abs(s.Volume() / p["solid"].Volume() - 1) < 1e-4, f"step/{n}.step: wrong volume")
say("done:", "all checks pass" if not FAIL else f"{len(FAIL)} failures")
sys.exit(1 if FAIL else 0)
