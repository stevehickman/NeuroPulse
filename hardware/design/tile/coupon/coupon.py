"""LED test coupons on one aluminium panel. Python is approved for CAD in hardware/design/ only. Needs KiCad 7 (system python3 with pcbnew).

  python3 hardware/design/tile/coupon/coupon.py           writes the board, design rule report, Gerbers, drills, position file and pictures
  python3 hardware/design/tile/coupon/coupon.py --check   rebuilds in a scratch folder: same copper, no rule errors, nothing unconnected

20 coupons, 20 x 20 mm: 14 near-infrared (SST-10) and 6 red (XP-L). Lands are the makers' own drawings: Luminus PDS-003127 Rev 05 page 11,
Cree CLD-DS349 Rev 1A page 12. Seen from the light side, the cathode is on the left and the anode on the right on every coupon.
"""
import csv
import json
import os
import re
import subprocess
import sys
import tempfile

import pcbnew as p

HERE = os.path.dirname(os.path.abspath(__file__))
MM, NX, NY, S, RAIL = p.FromMM, 5, 4, 20.0, 5.0
W, H, OX, OY = NX * S, NY * S + 2 * RAIL, 50.0, 40.0  # panel size, and its corner on the sheet
NIR = 14
EDGE = 0.8  # copper to coupon edge, for the V score
LED = {
    # pads: outer x centre, outer width, inner width, length; paste openings as (x, y, w, h)
    "SST10": dict(value="SST-10-IRD-B130H-V810", px=1.10, pw=0.50, tw=1.00, ln=2.70, body=3.45,
                  paste=[(s * 1.10, 0, 0.50, 2.70) for s in (-1, 1)] + [(0, y, 0.90, 0.55) for y in (-0.80, 0, 0.80)]),
    "XPL": dict(value="XPLAPR-LS-0000-00H01", px=1.40, pw=0.50, tw=1.30, ln=3.30, body=3.45,
                paste=[(s * 1.40, y, 0.50, 0.43) for s in (-1, 1) for y in (-1.435, -0.7175, 0, 0.7175, 1.435)]
                + [(x, y, 0.56, 0.64) for x in (-0.33, 0.33) for y in (-1.23, -0.41, 0.41, 1.23)]),
}


def V(x, y):
    return p.VECTOR2I(MM(x), MM(y))


def layers(*ids):
    s = p.LSET()
    for i in ids:
        s.AddLayer(i)
    return s


class Panel:
    def __init__(self):
        self.b = b = p.BOARD()
        b.SetCopperLayerCount(2)  # KiCad has no one-layer board. Only F.Cu is used and only F.Cu is sent out
        d = b.GetDesignSettings()
        d.m_TrackMinWidth, d.m_MinClearance, d.m_CopperEdgeClearance = MM(0.25), MM(0.25), MM(0.5)
        d.m_MinThroughDrill, d.m_HoleClearance, d.m_SolderMaskMinWidth = MM(1.0), MM(0.9), MM(0.1)
        self.nets = {}

    def net(self, name):
        if name not in self.nets:
            n = p.NETINFO_ITEM(self.b, name)
            self.b.Add(n)
            self.nets[name] = n
        return self.nets[name]

    def line(self, a, c, layer, w=0.1):
        s = p.PCB_SHAPE(self.b)
        s.SetShape(p.SHAPE_T_SEGMENT)
        s.SetStart(V(*a)); s.SetEnd(V(*c)); s.SetLayer(layer); s.SetWidth(MM(w))
        self.b.Add(s)

    def text(self, x, y, t, size=1.0, layer=p.F_SilkS):
        s = p.PCB_TEXT(self.b)
        s.SetText(t); s.SetPosition(V(x, y)); s.SetLayer(layer); s.SetTextSize(V(size, size)); s.SetTextThickness(MM(max(0.15, size * 0.16)))
        self.b.Add(s)

    def track(self, pts, net, w):
        for a, c in zip(pts, pts[1:]):
            t = p.PCB_TRACK(self.b)
            t.SetStart(V(*a)); t.SetEnd(V(*c)); t.SetWidth(MM(w)); t.SetLayer(p.F_Cu); t.SetNet(self.net(net))
            self.b.Add(t)

    def zone(self, pts, net, first=0):
        z = p.ZONE(self.b)
        z.SetLayer(p.F_Cu); z.SetNet(self.net(net)); z.SetLocalClearance(MM(0.25)); z.SetMinThickness(MM(0.25)); z.SetPadConnection(p.ZONE_CONNECTION_FULL); z.SetAssignedPriority(first)
        o = z.Outline(); o.NewOutline()
        for q in pts:
            o.Append(MM(q[0]), MM(q[1]))
        self.b.Add(z)

    def footprint(self, ref, value, x, y, pads, body=None, place=True):
        """pads: (number, dx, dy, w, h, net or None, kind). kind: land, paste, hole."""
        f = p.FOOTPRINT(self.b)
        f.SetReference(ref); f.SetValue(value)
        f.SetPosition(V(x, y))
        for no, dx, dy, w, h, net, kind in pads:
            a = p.PAD(f)
            a.SetNumber(no)
            if kind == "hole":
                a.SetAttribute(p.PAD_ATTRIB_NPTH); a.SetShape(p.PAD_SHAPE_CIRCLE); a.SetDrillSize(V(w, w)); a.SetLayerSet(a.UnplatedHoleMask())
            else:
                a.SetAttribute(p.PAD_ATTRIB_SMD); a.SetShape(p.PAD_SHAPE_CIRCLE if kind == "fid" else p.PAD_SHAPE_RECT)
                a.SetLayerSet(layers(p.F_Paste) if kind == "paste" else layers(p.F_Cu, p.F_Mask))
            a.SetSize(V(w, h)); a.SetPos0(V(dx, dy)); a.SetPosition(V(x + dx, y + dy))
            if net:
                a.SetNet(self.net(net))
            if kind == "fid":
                a.SetLocalSolderMaskMargin(MM(0.5))
            f.Add(a)
        if body:
            for layer, k, wd in ((p.F_Fab, body / 2, 0.1), (p.F_CrtYd, body / 2 + 0.25, 0.05)):
                r = p.FP_SHAPE(f, p.SHAPE_T_RECT)
                r.SetStart0(V(-k, -k)); r.SetEnd0(V(k, k)); r.SetLayer(layer); r.SetWidth(MM(wd)); r.SetDrawCoord()
                f.Add(r)
        f.Reference().SetLayer(p.F_Fab); f.Value().SetLayer(p.F_Fab); f.Value().SetVisible(False); f.Reference().SetVisible(False)
        f.SetAttributes(p.FP_SMD if place else p.FP_EXCLUDE_FROM_POS_FILES | p.FP_EXCLUDE_FROM_BOM)
        self.b.Add(f)
        return f

    def coupon(self, i, cx, cy):
        kind, n = ("SST10", i + 1) if i < NIR else ("XPL", i - NIR + 1)
        q, tag = LED[kind], ("N%02d" % n if i < NIR else "R%02d" % n)
        K, A, T = tag + "_K", tag + "_A", tag + "_T"
        at = lambda x, y: (cx + x, cy + y)
        lands = [("1", -q["px"], 0, q["pw"], q["ln"], K, "land"), ("2", q["px"], 0, q["pw"], q["ln"], A, "land"), ("3", 0, 0, q["tw"], q["ln"], T, "land")]
        self.footprint(tag, q["value"], cx, cy, lands + [("",) + tuple(o) + (None, "paste") for o in q["paste"]], q["body"])
        self.footprint("P" + tag, "Wire pads", cx, cy, [
            ("1", -7.0, -6.0, 4.0, 3.0, K, "land"), ("2", 7.0, 6.0, 4.0, 3.0, A, "land"),        # current
            ("3", -7.0, 1.8, 4.0, 2.0, K, "land"), ("4", 7.0, -1.8, 4.0, 2.0, A, "land"),        # voltage
            ("5", 0, 6.0, 2.6, 2.6, T, "land"),                                                    # thermocouple
        ], place=False)
        self.footprint("H" + tag, "M3 clear", cx, cy, [("", -7.0, 7.0, 3.2, 3.2, None, "hole"), ("", 7.0, -7.0, 3.2, 3.2, None, "hole")], place=False)
        e, o, h = S / 2 - EDGE, q["px"] - q["pw"] / 2, q["ln"] / 2
        # current runs in wide copper to the outer edge of the LED pad; the voltage trace leaves the pad's far end on its own, and touches nothing else
        for s, net in ((-1, K), (1, A)):
            self.zone([at(s * a, s * c) for a, c in ((e, e), (3.2, e), (o, h), (o, -h + 0.9), (3.2, -h + 0.9), (e, 1.6))], net)
            x = s * q["px"]
            self.track([at(x, -s * (h - 0.2)), at(x, -s * (h + 0.5)), at(s * 4.0, -s * (h + 0.5)), at(s * 5.4, -s * 1.8), at(s * 7.0, -s * 1.8)], net, 0.3)
        # heat pad: copper runs out both ways between the two electrodes
        t = q["tw"] / 2
        self.zone([at(*c) for c in ((-t, -h), (-t, -h - 0.9), (-2.4, -4.4), (-2.4, -e), (4.6, -e), (4.6, -3.9), (2.4, -3.9), (t, -h - 0.9), (t, h + 0.9), (2.4, 4.4), (2.4, e), (-4.6, e), (-4.6, 3.9), (-2.4, 3.9), (-t, h + 0.9))], T, 1)
        self.text(*at(-7.0, -3.6), "K I", 1.1); self.text(*at(7.0, 3.6), "A I", 1.1); self.text(*at(-7.0, 3.6), "K V", 1.1); self.text(*at(7.0, -3.6), "A V", 1.1)
        self.text(*at(0, 8.3), "TC", 1.0); self.text(*at(0.9, -7.6), tag, 1.5)
        for y in (-2.1, 2.1):
            self.line(at(-0.5, y * 1.0), at(0.5, y), p.F_Fab)
        for sx in (-1, 1):
            for sy in (-1, 1):
                self.line(at(sx * 2.15, sy * 2.15), at(sx * 2.15, sy * 1.75), p.F_SilkS, 0.15)
        return tag, kind

    def build(self):
        rows = []
        for i in range(NX * NY):
            rows.append(self.coupon(i, OX + S * (i % NX) + S / 2, OY + RAIL + S * (i // NX) + S / 2))
        c = [(OX, OY), (OX + W, OY), (OX + W, OY + H), (OX, OY + H)]
        for a, d in zip(c, c[1:] + c[:1]):
            self.line(a, d, p.Edge_Cuts)
        for k in range(1, NX):
            self.line((OX + k * S, OY), (OX + k * S, OY + H), p.User_1)
        for k in range(NY + 1):
            self.line((OX, OY + RAIL + k * S), (OX + W, OY + RAIL + k * S), p.User_1)
        for k, (x, y) in enumerate(((3, 2.5), (W - 3, 2.5), (3, H - 2.5))):
            self.footprint("FID%d" % (k + 1), "Fiducial", OX + x, OY + y, [("1", 0, 0, 1.0, 1.0, None, "fid")], place=False)
        self.text(OX + W / 2, OY + 2.5, "LED test coupons. 14 near-infrared N, 6 red R. Aluminium 1.6 mm, one layer", 1.2)
        self.text(OX + W / 2, OY + H - 2.5, "Cathode left, anode right. I = current wire, V = voltage wire, TC = thermocouple", 1.2)
        self.text(OX + W / 2, OY + H + 3, "User.1 lines are V scores: 8 lines, score both faces", 1.2, p.Cmts_User)
        return rows


def make(out):
    q = Panel()
    rows = q.build()
    f = os.path.join(out, "led-coupon.kicad_pcb")
    p.SaveBoard(f, q.b)
    # the footprints are made here and not taken from a library, so the one rule about libraries is switched off; every other rule stays on
    pro = os.path.join(out, "led-coupon.kicad_pro")
    j = json.load(open(pro))
    j["board"]["design_settings"]["rule_severities"]["lib_footprint_issues"] = "ignore"
    json.dump(j, open(pro, "w"), indent=2)
    p.GetSettingsManager().UnloadProject(p.GetSettingsManager().GetProject(pro), False) if hasattr(p, "GetSettingsManager") else None
    b = p.LoadBoard(f)  # the filler crashes on a board that was never loaded
    b.BuildConnectivity()
    p.ZONE_FILLER(b).Fill(b.Zones())
    p.SaveBoard(f, b)
    b = p.LoadBoard(f)
    rep = os.path.join(out, "drc.rpt")
    p.WriteDRCReport(b, rep, p.EDA_UNITS_MILLIMETRES, True)
    t = open(rep).read()
    t = re.sub(r"\*\* Drc report for .*\*\*", "** Drc report for led-coupon.kicad_pcb **", t)
    t = re.sub(r"\*\* Created on .*\*\*\n", "", t)
    open(rep, "w").write(t)
    found = [int(x) for x in re.findall(r"\*\* Found (\d+)", t)]
    # voltage and current copper must meet only at the LED pad: the voltage trace may not touch a zone
    b.BuildConnectivity()
    meet = []
    for tr in b.GetTracks():
        for z in b.Zones():
            if tr.GetNetname() == z.GetNetname() and z.GetFilledPolysList(p.F_Cu).Collide(tr.GetEffectiveShape(p.F_Cu), 0):
                meet.append((tr.GetNetname(), tr.GetStart(), tr.GetEnd()))
    return b, rows, t, found, meet


def shape(b):
    """Everything that is fabricated, without ids or dates."""
    s = []
    for f in b.GetFootprints():
        for a in f.Pads():
            s.append(("pad", f.GetReference(), a.GetNumber(), tuple(a.GetPosition()), tuple(a.GetSize()), a.GetLayerSet().FmtHex()))
    for t in b.GetTracks():
        s.append(("trk", tuple(t.GetStart()), tuple(t.GetEnd()), t.GetWidth()))
    for z in b.Zones():
        s.append(("zone", z.GetNetname(), round(z.GetFilledArea() / 1e12, 3)))
    for d in b.GetDrawings():
        s.append(("drw", d.GetLayer(), str(d.GetBoundingBox().GetCenter())))
    return sorted(map(str, s))


def run(*a):
    r = subprocess.run(["kicad-cli", *a], capture_output=True, text=True)
    if r.returncode:
        sys.exit(r.stdout + r.stderr)


def main():
    if "--check" in sys.argv:
        with tempfile.TemporaryDirectory() as t:
            b, rows, rep, found, meet = make(t)
            old = shape(p.LoadBoard(os.path.join(HERE, "led-coupon.kicad_pcb")))
            ok = [("same as the saved board", shape(b) == old), ("rule errors and open links: %s" % found, found and not any(found)), ("voltage traces keep clear of the current copper", not meet)]
            for m, k in ok:
                print("pass" if k else "FAIL", m)
            sys.exit(0 if all(k for _, k in ok) else 1)
    b, rows, rep, found, meet = make(HERE)
    print("rule check:", found, "Kelvin clashes:", len(meet)); print(rep[:3000])
    f, g = os.path.join(HERE, "led-coupon.kicad_pcb"), os.path.join(HERE, "gerbers")
    os.makedirs(g, exist_ok=True)
    prl = os.path.join(HERE, "led-coupon.kicad_prl")
    if os.path.exists(prl):
        os.remove(prl)
    run("pcb", "export", "gerbers", "-o", g + "/", "-l", "F.Cu,F.Mask,F.Paste,F.Silkscreen,Edge.Cuts,User.1", "--no-x2", f)
    run("pcb", "export", "drill", "-o", g + "/", "--format", "excellon", f)
    run("pcb", "export", "pos", "-o", os.path.join(HERE, "led-coupon-positions.csv"), "--format", "csv", "--units", "mm", "--side", "front", "--exclude-fp-th", f)
    run("pcb", "export", "svg", "-o", os.path.join(HERE, "led-coupon-panel.svg"), "-l", "F.Cu,F.Mask,F.Silkscreen,F.Fab,Edge.Cuts,User.1", "--page-size-mode", "2", "--exclude-drawing-sheet", f)
    with open(os.path.join(HERE, "led-coupon-parts.csv"), "w", newline="") as h:
        w = csv.writer(h, lineterminator="\n")
        w.writerow(["Designator", "Quantity a panel", "Maker", "Part", "Note"])
        for kind, maker, note in (("SST10", "Luminus", "810 nm. Turn so that the anode mark is on the right"), ("XPL", "Cree LED", "650 to 670 nm. Anode on the right")):
            w.writerow([" ".join(t for t, k in rows if k == kind), sum(k == kind for _, k in rows), maker, LED[kind]["value"], note])
    sys.exit(1 if any(found) or meet else 0)


main()
