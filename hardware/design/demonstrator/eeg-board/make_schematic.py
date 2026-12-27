#!/usr/bin/env python3
"""Writes the EEG amplifier board schematic in KiCad 7 format, with its symbol library and parts list.

Drawing and netlist come from one description, so they cannot differ. Pin numbers and names of the
ADS1299 follow TI SBAS499C section 6. Run check_netlist.py afterwards.
"""
import csv
import os
import uuid

HERE = os.path.dirname(os.path.abspath(__file__))
NAME = "np-eeg-demo"
G = 2.54
NS = uuid.UUID("6f1d2c9e-6f0b-4b0e-9d6a-2f5c1a7e0001")
_n = [0]


def uid(tag=""):
    _n[0] += 1
    return str(uuid.uuid5(NS, f"{tag}{_n[0]}"))


# ---------------------------------------------------------------- symbols
SYM = {}          # name -> (graphics, pins, ref offset, value offset)


def sym(name, gfx, pins, ref=(0, 3.8), val=(0, -3.8)):
    """pins: (number, name, type, x, y, angle, length); symbol y is up."""
    SYM[name] = (gfx, pins, ref, val)


def rect(x1, y1, x2, y2, fill="none"):
    return f"(rectangle (start {x1} {y1}) (end {x2} {y2}) (stroke (width 0.254) (type default)) (fill (type {fill})))"


def line(*pts):
    p = " ".join(f"(xy {x} {y})" for x, y in pts)
    return f"(polyline (pts {p}) (stroke (width 0.254) (type default)) (fill (type none)))"


P = "passive"
sym("R", rect(-2.54, 1.016, 2.54, -1.016), [("1", "~", P, -5.08, 0, 0, 2.54), ("2", "~", P, 5.08, 0, 180, 2.54)], (0, 2.0), (0, -2.2))
sym("C", line((-1.8, .6), (1.8, .6)) + line((-1.8, -.6), (1.8, -.6)),
    [("1", "~", P, 0, 2.54, 270, 1.94), ("2", "~", P, 0, -2.54, 90, 1.94)], (2.0, 1.1), (2.0, -1.1))
sym("TVS", line((-1.27, -1.27), (0, 1), (1.27, -1.27), (-1.27, -1.27)) + line((-1.8, .5), (-1.27, 1), (1.27, 1), (1.8, 1.5)),
    [("1", "K", P, 0, 3.81, 270, 2.81), ("2", "A", P, 0, -3.81, 90, 2.54)], (2.4, 1.1), (2.4, -1.1))
sym("PFET", line((-2.54, 0), (-1, 0)) + line((-1, 1.9), (-1, -1.9)) + line((-.4, 1.9), (-.4, -1.9)) + line((-.4, 1.4), (2.54, 1.4), (2.54, 2.54))
    + line((-.4, -1.4), (2.54, -1.4), (2.54, -2.54)),
    [("1", "G", "input", -5.08, 0, 0, 2.54), ("2", "S", P, 2.54, -5.08, 90, 2.54), ("3", "D", P, 2.54, 5.08, 270, 2.54)], (4, 1.2), (4, -1.2))
sym("SJ", rect(-1.5, 1, 1.5, -1), [("1", "A", P, -3.81, 0, 0, 2.31), ("2", "B", P, 3.81, 0, 180, 2.31)], (0, 2.0), (0, -2.2))
sym("TP", "(circle (center 0 0) (radius 0.9) (stroke (width 0.254) (type default)) (fill (type none)))", [("1", "~", P, -3.81, 0, 0, 2.9)], (1.8, 0.9), (1.8, -0.9))


def box(name, left, right, w=20.32):
    """Box symbol. left/right: list of (number, name, type) or None for a gap."""
    n = max(len(left), len(right))
    top = (n // 2) * G
    pins = [(p[0], p[1], p[2], -w / 2 - G, top - i * G, 0, G) for i, p in enumerate(left) if p]
    pins += [(p[0], p[1], p[2], w / 2 + G, top - i * G, 180, G) for i, p in enumerate(right) if p]
    y1, y2 = top + G, top - n * G
    sym(name, rect(-w / 2, y1, w / 2, y2, "background"), pins, (0, y1 + 1.5), (0, y2 - 1.5))


I, O, B, PI, PO, NCN = "input", "output", "bidirectional", "power_in", "power_out", "no_connect"
left = []
for k in range(1, 9):
    left += [(str(18 - 2 * k), f"IN{k}P", I), (str(17 - 2 * k), f"IN{k}N", I)]
left += [None, ("17", "SRB1", B), ("18", "SRB2", B), None, ("62", "BIASIN", I), ("61", "BIASINV", B), ("63", "BIASOUT", O), ("60", "BIASREF", I), None,
         ("27", "NC", NCN), ("29", "NC", NCN), ("64", "RESERVED", NCN)]
right = [("19", "AVDD", PI), ("21", "AVDD", PI), ("22", "AVDD", PI), ("56", "AVDD", PI), ("59", "AVDD_CP", PI), ("54", "AVDD1", PI),
         ("48", "DVDD", PI), ("50", "DVDD", PI), ("24", "VREFP", B), ("28", "VCAP1", P), ("30", "VCAP2", P), ("55", "VCAP3", P), ("26", "VCAP4", P),
         None, ("40", "SCLK", I), ("34", "DIN", I), ("43", "DOUT", "tri_state"), ("39", "~{CS}", I), ("47", "~{DRDY}", O), ("38", "START", I),
         ("36", "~{RESET}", I), ("35", "~{PWDN}", I), ("37", "CLK", B), ("52", "CLKSEL", I), ("41", "DAISY_IN", I),
         ("42", "GPIO1", B), ("44", "GPIO2", B), ("45", "GPIO3", B), ("46", "GPIO4", B), None,
         ("20", "AVSS", PI), ("23", "AVSS", PI), ("32", "AVSS", PI), ("57", "AVSS", PI), ("58", "AVSS_CP", PI), ("53", "AVSS1", PI),
         ("25", "VREFN", I), ("33", "DGND", PI), ("49", "DGND", PI), ("51", "DGND", PI), ("31", "RESV1", I)]
box("ADS1299", left, right, 30.48)
box("OPA376", [("3", "+IN", I), ("4", "-IN", I)], [("5", "V+", PI), ("1", "OUT", O), ("2", "V-", PI)], 15.24)
box("LP2985", [("1", "VIN", PI), ("3", "ON/~{OFF}", I), ("2", "GND", PI)], [("5", "VOUT", PO), ("4", "BYPASS", P)], 20.32)
box("TPD4E05U06", [("1", "D1+", P), ("2", "D1-", P), ("4", "D2+", P), ("5", "D2-", P)],
    [("3", "GND", PI), ("8", "GND", PI), ("6", "NC", NCN), ("7", "NC", NCN), ("9", "NC", NCN), ("10", "NC", NCN)], 15.24)
NETPLUG = ["NET_LOOP_A", "EEG_GUARD", "EEG_FP1", "EEG_F3", "EEG_C3", "EEG_P3", "EEG_OZ", "EEG_REF", "EEG_BIAS", "EEG_P4", "EEG_C4",
           "EEG_F4", "EEG_FP2", "EEG_GUARD", "EEG_BMON", "NET_LOOP_B"]
box("NET_SOCKET", [], [(str(i + 1), n, P) for i, n in enumerate(NETPLUG)], 22.86)
ARD_L = [("1", "NC", P), ("2", "IOREF", P), ("3", "NRST", P), ("4", "3V3", PO), ("5", "5V", P), ("6", "GND", PI), ("7", "GND", PI), ("8", "VIN", PI),
         None, ("9", "A0", P), ("10", "A1", P), ("11", "A2", P), ("12", "A3", P), ("13", "A4", P), ("14", "A5", P)]
ARD_R = [("32", "D15", P), ("31", "D14", P), ("30", "AREF", P), ("29", "GND", PI), ("28", "D13 SCK", O), ("27", "D12 MISO", I), ("26", "D11 MOSI", O),
         ("25", "D10", O), ("24", "D9", O), ("23", "D8", O), None, ("22", "D7", O), ("21", "D6", O), ("20", "D5", I), ("19", "D4", I), ("18", "D3", P),
         ("17", "D2", P), ("16", "D1", P), ("15", "D0", P)]
box("NUCLEO_ARDUINO", ARD_L, ARD_R, 30.48)
box("CONN2", [], [("1", "1", P), ("2", "2", P)], 7.62)
PLAIN = ("R", "C", "TVS", "SJ", "TP", "PFET")


def sym_text(name, prefix=""):
    gfx, pins, ref, val = SYM[name]
    s = [f'(symbol "{prefix}{name}" ' + ("(pin_numbers hide) (pin_names hide)" if name in PLAIN else "(pin_names (offset 0.7))") + " (in_bom yes) (on_board yes)"]
    for i, (k, v) in enumerate((("Reference", "U"), ("Value", name), ("Footprint", ""), ("Datasheet", ""))):
        s.append(f'(property "{k}" "{v}" (at 0 0 0) (effects (font (size 1.27 1.27)){" hide" if i > 1 else ""}))')
    s.append(f'(symbol "{name}_0_1" {gfx})')
    s.append(f'(symbol "{name}_1_1"')
    for num, nm, ty, x, y, a, ln in pins:
        s.append(f'(pin {ty} line (at {x:g} {y:g} {a}) (length {ln:g}) (name "{nm}" (effects (font (size 1.1 1.1)))) (number "{num}" (effects (font (size 1.0 1.0)))))')
    s.append("))")
    return "\n".join(s)


# ---------------------------------------------------------------- sheets
class Sheet:
    def __init__(self, fname, title, page):
        self.fname, self.title, self.page, self.path = fname, title, page, ""
        self.items, self.used, self.uuid = [], set(), uid("sheet")

    def part(self, lib, ref, value, x, y, fp="", mpn="", maker="", alt=""):
        gfx, pins, ro, vo = SYM[lib]
        self.used.add(lib)
        just = "(justify left)" if lib in ("C", "TVS", "PFET", "TP", "TL431") else ""
        s = [f'(symbol (lib_id "np_eeg:{lib}") (at {x:g} {y:g} 0) (unit 1) (in_bom {"no" if lib in ("TP", "ELECTRODE") else "yes"}) (on_board yes) (dnp no) (uuid {uid(ref)})']
        for k, v, ox, oy, h in (("Reference", ref, ro[0], ro[1], 0), ("Value", value, vo[0], vo[1], 0), ("Footprint", fp, 0, 0, 1),
                                ("Datasheet", "", 0, 0, 1), ("MPN", mpn, 0, 0, 1), ("Maker", maker, 0, 0, 1), ("Second source", alt, 0, 0, 1)):
            s.append(f'(property "{k}" "{v}" (at {x + ox:g} {y - oy:g} 0) (effects (font (size 1.2 1.2)) {just if not h else ""}{" hide" if h else ""}))')
        for p in pins:
            s.append(f'(pin "{p[0]}" (uuid {uid(ref + p[0])}))')
        s.append(f'(instances (project "{NAME}" (path "{self.path}" (reference "{ref}") (unit 1)))))')
        self.items.append("\n".join(s))
        PARTS.append(dict(ref=ref, value=value, lib=lib, fp=fp, mpn=mpn, maker=maker, alt=alt))
        return {p[0]: (x + p[3], y - p[4]) for p in pins}

    def wire(self, *pts):
        for a, b in zip(pts, pts[1:]):
            self.items.append(f'(wire (pts (xy {a[0]:g} {a[1]:g}) (xy {b[0]:g} {b[1]:g})) (stroke (width 0) (type default)) (uuid {uid("w")}))')

    def dot(self, p):
        self.items.append(f'(junction (at {p[0]:g} {p[1]:g}) (diameter 0) (color 0 0 0 0) (uuid {uid("j")}))')

    def label(self, net, p, d="R", stub=G):
        """Global label. d: side the label sits on. A stub wire joins it to p."""
        q = {"R": (p[0] + stub, p[1]), "L": (p[0] - stub, p[1]), "U": (p[0], p[1] - stub), "D": (p[0], p[1] + stub)}[d]
        self.wire(p, q)
        a, j = {"R": (0, "left"), "L": (180, "right"), "U": (90, "left"), "D": (270, "right")}[d]
        self.items.append(f'(global_label "{net}" (shape passive) (at {q[0]:g} {q[1]:g} {a}) (effects (font (size 1.1 1.1)) (justify {j})) (uuid {uid("l")})'
                          f' (property "Intersheetrefs" "${{INTERSHEET_REFS}}" (at 0 0 0) (effects (font (size 1 1)) hide)))')

    def nc(self, p):
        self.items.append(f'(no_connect (at {p[0]:g} {p[1]:g}) (uuid {uid("n")}))')

    def text(self, t, x, y, size=1.5):
        t = t.replace("\n", "\\n")
        self.items.append(f'(text "{t}" (at {x:g} {y:g} 0) (effects (font (size {size} {size})) (justify left top)) (uuid {uid("t")}))')

    def two(self, lib, ref, value, x, y, n1, n2, **kw):
        """Two-pin part with a label on each pin."""
        p = self.part(lib, ref, value, x, y, **kw)
        a, b = ("L", "R") if lib in ("R", "SJ") else ("U", "D")
        self.label(n1, p["1"], a, 1.27)
        self.label(n2, p["2"], b, 1.27)

    def write(self, extra="", root=False):
        libs = "\n".join(sym_text(n, "np_eeg:") for n in sorted(self.used))
        body = "\n".join(self.items)
        with open(os.path.join(HERE, self.fname), "w") as f:
            f.write(f'(kicad_sch (version 20230121) (generator np_make_schematic)\n(uuid {self.uuid})\n(paper "A3")\n(title_block (title "{self.title}") (date "2026-12-27")'
                    f' (rev "B draft") (company "EEG demonstrator, EEG amplifier board") (comment 1 "Do not connect a person before the independent safety review"))\n'
                    f'(lib_symbols\n{libs}\n)\n{body}\n{extra}\n{chr(40) + "sheet_instances (path " + chr(34) + "/" + chr(34) + " (page " + chr(34) + "1" + chr(34) + ")))" if root else ""}\n)\n')


PARTS = []
R6, R12, C6, C8, C12 = ("Resistor_SMD:R_0603_1608Metric", "Resistor_SMD:R_1206_3216Metric", "Capacitor_SMD:C_0603_1608Metric",
                        "Capacitor_SMD:C_0805_2012Metric", "Capacitor_SMD:C_1206_3216Metric")
SOT5 = "Package_TO_SOT_SMD:SOT-23-5"
JST = "Connector_JST:JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical"


def r(mpn, alt, fp=R6):
    return dict(fp=fp, mpn=mpn, maker="Yageo", alt=alt)


def rc(v):
    return r(f"RC0603FR-07{v}L", f"Vishay CRCW0603 {v}, 1 %")


R100K, R10K, R330, R1K, R47, R220K, R1M, R300K, R49R9, R4K7, R1R = (rc(v) for v in ("100K", "10K", "330R", "1K", "47R", "220K", "1M", "300K", "49R9", "4K7", "1R"))
R100K_TF = r("RT0603BRD07100KL", "Vishay TNPW0603 100k 0.1 %")
R30K9 = r("RT0603BRD0730K9L", "Vishay TNPW0603 30.9k 0.1 %")
RSKIN = r("RV1206FR-07100KL", "any 1206 high-voltage thick film, 100k 1 %, 500 V", R12)
R10_12 = r("RC1206FR-0710RL", "Vishay CRCW1206 10R, 1 %", R12)


def c(mpn, alt, fp=C6, maker="Samsung"):
    return dict(fp=fp, mpn=mpn, maker=maker, alt=alt)


C2P2 = c("C0603C229C5GACTU", "KEMET C0603C229B5GACTU", maker="KEMET")
C15P = c("CL10C150JB8NNNC", "TDK C1608C0G1H150J080AA")
C470P = c("CL10C471JB8NNNC", "Samsung CL10C471JB8NFNC")
C10N = c("CL10B103KB8NNNC", "TDK C1608X7R1H103K080AA")
C100N = c("CL10B104KB8NNNC", "Samsung CL10B104KC8NNNC, 100 V")
C1U = c("CL10B105KA8NNNC", "Samsung CL10B105KA8NFNC")
C10U = c("GRM21BR61E106KA73L", "TDK C2012X5R1E106K085AC", C8, "Murata")
C22N = c("GRM3195C1H223JA01D", "Samsung CL31C223JBHNNNE", C12, "Murata")
C100U = c("GRM32ER61A107ME20L", "a B-case 100 uF tantalum fits these pads", "Capacitor_SMD:C_1210_3225Metric", "Murata")
JSTP = (JST, "B2B-PH-K-S(LF)(SN)", "JST", "none looked for")

box("LP2951", [("8", "INPUT", PI), ("3", "SHUTDOWN", I), ("4", "GND", PI)], [("1", "OUTPUT", PO), ("7", "FEEDBACK", I), ("2", "SENSE", NCN), ("6", "VTAP", NCN), ("5", "~{ERROR}", NCN)], 20.32)
sym("TL431", line((-1.27, -1.27), (0, 1), (1.27, -1.27), (-1.27, -1.27)) + line((-1.8, .5), (-1.27, 1), (1.27, 1), (1.8, 1.5)) + line((-2.54, 0), (-.6, 0)),
    [("1", "K", P, 0, 3.81, 270, 2.81), ("3", "A", P, 0, -3.81, 90, 2.54), ("2", "REF", "input", -5.08, 0, 0, 2.54)], (2.4, 1.6), (2.4, -1.6))
sym("ELECTRODE", "(circle (center 0 0) (radius 1.5) (stroke (width 0.254) (type default)) (fill (type background)))", [("1", "SKIN", P, 3.81, 0, 180, 2.31)], (-9, 0.9), (-9, -0.9))
KIT_PINS = ["VBAT", "GND", "GND", "GND", "KIT_3V3", "GND", "K_SCLK", "GND", "K_DIN", "GND", "K_DOUT", "GND", "K_CS1", "K_CS2", "K_START", "K_RESET", "K_PWDN", "GND",
            "K_DRDY1", "K_DRDY2", "NET_LOOP", "GND", "PAIR_BTN", "K_LIGHT", "BAT_SENSE", "VPRE_SENSE"]
box("KIT_HEADER", [], [(str(i + 1), n, P) for i, n in enumerate(KIT_PINS)], 20.32)
PLAIN = PLAIN + ("TL431", "ELECTRODE")

root = Sheet(f"{NAME}.kicad_sch", "Power, battery and processor kit", "1")
root.path = "/" + root.uuid
s5, s2, s3, s4 = (Sheet(f, t, p) for f, t, p in ((f"{NAME}-plug.kicad_sch", "Net plug: every resistor that joins the box to the wearer", "2"),
              (f"{NAME}-inputs.kicad_sch", "Net socket and input networks", "3"),
              (f"{NAME}-u1.kicad_sch", "Converter U1, eight sites", "4"), (f"{NAME}-u2.kicad_sch", "Converter U2: ninth site, monitors, body bias drive", "5")))
SUBS = (s5, s2, s3, s4)
sheet_uuid = {s: uid("sheetsym") for s in SUBS}
for s in SUBS:
    s.path = f"/{root.uuid}/{sheet_uuid[s]}"

# ---------------------------------------------------------------- page 1: power and processor kit
S = root
S.text("Six AA cells, at most 11.0 V. No charger, no USB on this board or in the case wall. BT1, F0 and K1 are not on the board.", 20, 14, 1.8)
p = S.part("CONN2", "BT1", "6 x AA holder", 22.86, 33.02, "", "BH26AAW", "Memory Protection Devices", "any 6 x AA holder with wires")
S.label("BAT_CELL", p["1"]); S.label("GND", p["2"])
S.two("R", "F0", "1 A fuse, in the lead", 66.04, 30.48, "BAT_CELL", "BAT_IN", fp="", mpn="0251001.MXL", maker="Littelfuse", alt="any 1 A axial fuse, 32 V or more")
p = S.part("CONN2", "J2", "Battery lead", 22.86, 50.8, *JSTP)
S.label("BAT_IN", p["1"]); S.label("GND", p["2"])
S.two("R", "F1", "PTC 0.5 A 15 V", 66.04, 48.26, "BAT_IN", "BAT_F", fp="Fuse:Fuse_1206_3216Metric", mpn="1206L050/15YR", maker="Littelfuse", alt="Bourns MF-NSMF050-2, 13.2 V")
q = S.part("PFET", "Q1", "AO3401A", 109.22, 45.72, "Package_TO_SOT_SMD:SOT-23", "AO3401A", "Alpha and Omega", "any SOT-23 P-channel, 20 V, gate 8 V or more")
S.label("BAT_F", q["3"], "U"); S.label("BAT_P", q["2"], "D"); S.label("Q1_G", q["1"], "L")
S.two("R", "R1", "100k", 147.32, 38.1, "Q1_G", "GND", **R100K)
S.two("R", "R2", "220k", 147.32, 48.26, "Q1_G", "BAT_P", **R220K)
p = S.part("CONN2", "J3", "Panel switch, plastic", 22.86, 68.58, *JSTP)
S.label("BAT_P", p["1"]); S.label("VBAT", p["2"])
S.text("Q1 blocks a reversed battery. R1 and R2\nkeep its gate at two thirds of the battery.", 175, 34)
S.two("R", "F2", "PTC 0.125 A 30 V", 27.94, 93.98, "VBAT", "VIN_F", fp="Fuse:Fuse_1206_3216Metric", mpn="1206L012WR", maker="Littelfuse", alt="Littelfuse 1206L010-60WR")
S.two("R", "R3", "10R", 58.42, 93.98, "VIN_F", "VIN_A", **R10_12)
S.two("C", "C1", "10u 25V", 78.74, 99.06, "VIN_A", "GND", **C10U)
u = S.part("LP2951", "U5", "LP2951DR", 111.76, 99.06, "Package_SO:SOIC-8_3.9x4.9mm_P1.27mm", "LP2951DR", "Texas Instruments", "none looked for")
S.label("VIN_A", u["8"], "L"); S.label("GND", u["3"], "L"); S.label("GND", u["4"], "L"); S.label("VPRE", u["1"]); S.label("FB_PRE", u["7"])
for n in ("2", "5", "6"):
    S.nc(u[n])
S.two("R", "R4", "100k", 152.4, 91.44, "VPRE", "FB_PRE", **R100K_TF)
S.two("R", "R5", "30.9k", 152.4, 101.6, "FB_PRE", "GND", **R30K9)
S.two("R", "R35", "1R", 182.88, 91.44, "VPRE", "VPRE_C", **R1R)
S.two("C", "C2", "10u 25V", 200.66, 99.06, "VPRE_C", "GND", **C10U)
u = S.part("LP2985", "U4", "LP2985-50DBVR", 233.68, 99.06, SOT5, "LP2985-50DBVR", "Texas Instruments", "Texas Instruments LP2985A-50DBVR")
S.label("VPRE", u["1"], "L"); S.label("VPRE", u["3"], "L"); S.label("GND", u["2"], "L"); S.label("AVDD", u["5"]); S.label("LDO_BYP", u["4"])
S.two("C", "C3", "10n", 269.24, 104.14, "LDO_BYP", "GND", **C10N)
S.two("C", "C4", "10u 25V", 289.56, 104.14, "AVDD", "GND", **C10U)
S.text("Two regulators in series, of two types. The first gives 5.2 V, never more than 5.40 V. If either one shorts,\nthe converters stay under their 5.5 V limit. The kit reads VPRE, so that a lost first stage is seen.", 20, 113)
u = S.part("NUCLEO_ARDUINO", "K1", "NUCLEO-WBA55CG, sockets CN5 to CN8", 78.74, 187.96, "", "NUCLEO-WBA55CG", "STMicroelectronics", "none")
for n in ("1", "2", "3", "5", "24", "32", "31", "30", "18", "17", "16", "15"):
    S.nc(u[n])
for n, net, d in (("4", "KIT_3V3", "L"), ("6", "GND", "L"), ("7", "GND", "L"), ("8", "VBAT", "L"), ("9", "BAT_SENSE", "L"), ("10", "K_DRDY2", "L"),
                  ("11", "PAIR_BTN", "L"), ("12", "K_LIGHT", "L"), ("14", "VPRE_SENSE", "L"),
                  ("29", "GND", "R"), ("28", "K_SCLK", "R"), ("27", "K_DOUT", "R"), ("26", "K_DIN", "R"), ("25", "K_CS1", "R"), ("13", "K_CS2", "L"),
                  ("23", "K_START", "R"), ("22", "K_RESET", "R"), ("21", "K_PWDN", "R"), ("20", "K_DRDY1", "R"), ("19", "NET_LOOP", "R")):
    S.label(net, u[n], d)
S.text("K1 stands beside the board and joins J4 by a 26-way ribbon, 100 mm. Kit jumper JP1 on VIN (5-6). Never feed 5 V or 3.3 V into it (ST UM3301).", 20, 226)
u = S.part("KIT_HEADER", "J4", "Ribbon to the kit, 26 way", 154.94, 167.64, "Connector_IDC:IDC-Header_2x13_P2.54mm_Vertical", "302-S261", "On Shore Technology", "any 2 x 13 shrouded header, 2.54 mm")
for i, n in enumerate(KIT_PINS):
    S.label(n, u[str(i + 1)])
y = 129.54
for i, (a, b) in enumerate((("K_SCLK", "SCLK"), ("K_DIN", "DIN"), ("K_CS1", "CS1_N"), ("K_CS2", "CS2_N"), ("K_START", "START"), ("K_RESET", "RESET_N"),
                            ("K_PWDN", "PWDN_N"), ("DOUT", "K_DOUT"), ("DRDY1_N", "K_DRDY1"), ("DRDY2_N", "K_DRDY2"))):
    S.two("R", f"R{12 + i}", "330R", 210.82, y + i * 7.62, a, b, **R330)
for i, (n, to, v, kw) in enumerate((("CS1_N", "DVDD", "100k", R100K), ("CS2_N", "DVDD", "100k", R100K), ("START", "GND", "10k", R10K), ("RESET_N", "GND", "10k", R10K),
                                    ("PWDN_N", "GND", "10k", R10K), ("CLK", "GND", "100k", R100K), ("SCLK", "GND", "100k", R100K), ("DIN", "GND", "100k", R100K))):
    S.two("R", f"R{22 + i}", v, 256.54, y + i * 7.62, n, to, **kw)
S.text("10k pull-downs hold both\nconverters off until firmware\nstarts them, even at 10 uA\nof pin leakage.", 240, 189, 1.3)
S.two("R", "R10", "47R", 307.34, 129.54, "KIT_3V3", "DVDD", **R47)
S.two("C", "C7", "10u 25V", 332.74, 134.62, "DVDD", "GND", **C10U)
t = S.part("TL431", "D5", "TL431BIDBZR", 375.92, 137.16, "Package_TO_SOT_SMD:SOT-23", "TL431BIDBZR", "Texas Instruments", "Texas Instruments TL431ACDBZR")
S.label("DVDD", t["1"], "U"); S.label("GND", t["3"], "D"); S.label("CL_REF", t["2"], "L")
S.two("R", "R11", "4.7k", 307.34, 149.86, "DVDD", "CL_REF", **R4K7)
S.two("R", "R36", "10k", 307.34, 157.48, "CL_REF", "GND", **R10K)
S.text("D5 holds the 3.3 V side under 3.75 V\nif the kit's own regulator fails.", 345, 152)
S.two("R", "R8", "300k", 307.34, 170.18, "VBAT", "BAT_SENSE", **R300K)
S.two("R", "R9", "100k", 307.34, 177.8, "BAT_SENSE", "GND", **R100K)
S.two("C", "C6", "100n", 340.36, 172.72, "BAT_SENSE", "GND", **C100N)
S.two("R", "R6", "100k", 307.34, 187.96, "VPRE", "VPRE_SENSE", **R100K)
S.two("R", "R7", "100k", 307.34, 195.58, "VPRE_SENSE", "GND", **R100K)
S.two("C", "C5", "100n", 368.3, 193.04, "VPRE_SENSE", "GND", **C100N)
p = S.part("CONN2", "J5", "Pairing button, plastic", 218.44, 210.82, *JSTP)
S.label("PAIR_SW", p["1"]); S.label("GND", p["2"])
S.two("R", "R32", "1k", 259.08, 208.28, "PAIR_SW", "PAIR_BTN", **R1K)
S.two("R", "R33", "100k", 259.08, 215.9, "PAIR_BTN", "DVDD", **R100K)
p = S.part("CONN2", "J6", "Status light, plastic", 218.44, 231.14, *JSTP)
S.label("LIGHT_A", p["1"]); S.label("GND", p["2"])
S.two("R", "R34", "1k", 259.08, 228.6, "K_LIGHT", "LIGHT_A", **R1K)
for i, n in enumerate(("AVDD", "DVDD", "GND", "REF_BUF", "BIAS_OUT", "CLK", "VBAT", "VPRE")):
    t = S.part("TP", f"TP{i + 1}", n, 309.88, 205.74 + i * 5.08, "TestPoint:TestPoint_THTPad_D1.5mm_Drill0.7mm")
    S.label(n, t["1"], "L", 1.27)
extra = ""
for i, s in enumerate(SUBS):
    X, Y = 330, 24 + i * 24
    extra += (f'(sheet (at {X} {Y}) (size 60 12) (fields_autoplaced) (stroke (width 0.2) (type solid)) (fill (color 0 0 0 0)) (uuid {sheet_uuid[s]})'
              f' (property "Sheetname" "{s.title.split(",")[0].split(":")[0]}" (at {X} {Y - 0.8} 0) (effects (font (size 1.4 1.4)) (justify left bottom)))'
              f' (property "Sheetfile" "{s.fname}" (at {X} {Y + 12.6} 0) (effects (font (size 1.2 1.2)) (justify left top)))'
              f' (instances (project "{NAME}" (path "/{root.uuid}" (page "{s.page}")))))\n')

# ---------------------------------------------------------------- page 2: the net plug
S = s5
S.text("NET PLUG. A small board, potted in the plug of every net. These resistors are the ONLY way from the box to the wearer.", 15, 15, 1.8)
S.text("Each electrode meets 300k before anything that belongs to the box. Three separate resistors: if one shorts, 200k remain.\n"
       "At 11.0 V, the most the cells can give, 300k passes 37 uA at worst, whatever has failed in the box. Values rest on sim/faults.py.", 15, 20, 1.4)
SITES = ["FP1", "F3", "C3", "P3", "P4", "C4", "F4", "FP2", "OZ"]
for i, n in enumerate(SITES + ["REF"]):
    y = 40.64 + i * 17.78
    e = S.part("ELECTRODE", f"E{i + 1}", {"REF": "FCz, reference"}.get(n, n), 35.56, y, "", "", "", "")
    prev = e["1"]
    S.label(f"SK_{n}", (45.72, y), "U", 2.54); S.wire(prev, (45.72, y)); S.dot((45.72, y)); prev = (45.72, y)
    for k in range(3):
        q = S.part("R", f"R{100 + 10 * i + k + 1}", "100k", 66.04 + 30.48 * k, y, **RSKIN)
        S.wire(prev, q["1"]); prev = q["2"]
    S.label(f"EEG_{n}", prev, "R", 7.62)
y = 55.88
S.text("Bias electrode, on the skin behind the right ear. Two box contacts share two resistors:\none drives, one listens. Seen from the skin it is still 300k.", 190, 34, 1.4)
e = S.part("ELECTRODE", "E11", "BIAS", 205.74, y, "", "", "", "")
S.wire(e["1"], (215.9, y)); S.label("SK_BIAS", (215.9, y), "U", 2.54); S.dot((215.9, y)); prev = (215.9, y)
for k in range(2):
    q = S.part("R", f"R{201 + k}", "100k", 233.68 + 30.48 * k, y, **RSKIN)
    S.wire(prev, q["1"]); prev = q["2"]
node = (281.94, y)
S.wire(prev, node); S.dot(node)
for row, (yy, net) in enumerate(((y, "EEG_BIAS"), (y + 17.78, "EEG_BMON"))):
    prev = (node[0], yy)
    if row:
        S.wire(node, prev)
    for k in range(2):
        q = S.part("R", f"R{203 + 2 * row + k}", "100k", 304.8 + 30.48 * k, yy, **RSKIN)
        S.wire(prev, q["1"]); prev = q["2"]
    S.label(net, prev, "R", 7.62)
u = S.part("NET_SOCKET", "P1", "Net plug, 16 way", 210.82, 147.32, "", "S42MC7-P16MFG0-927S", "ODU", "ask ODU for the break-away form and a keying used by nobody else here")
for i, n in enumerate(NETPLUG):
    S.label({"NET_LOOP_B": "GND"}.get(n, n), u[str(i + 1)])
u = S.part("NET_SOCKET", "X1", "Net socket in the lid, 16 way", 297.18, 147.32, "", "G42MC7-P16LFG0-0071", "ODU", "ask ODU for the break-away form and a keying used by nobody else here")
for i, n in enumerate(NETPLUG):
    S.label({"NET_LOOP_B": "GND"}.get(n, n), u[str(i + 1)])
S.text("P1 pins 1 and 16 are joined in the plug: the box then knows that the net is in. No guard wire leaves the plug.\n"
       "X1 is fixed in the lid. A rigid strip on the lid meets J1 when the lid is closed. Lid off means socket gone.\n"
       "All parts on this page stand outside the main board. Potting: medical or electrical epoxy, no voids.", 190, 190, 1.4)

# ---------------------------------------------------------------- page 3: inputs
S = s2
S.text("Everything on this page is already behind the 300k of the net plug. The 1k resistors only protect the chips against static.", 15, 14, 1.5)
u = S.part("NET_SOCKET", "J1", "To the net socket in the lid", 30.48, 45.72, "Connector_IDC:IDC-Header_2x08_P2.54mm_Vertical", "302-S161", "On Shore Technology", "any 2 x 8 shrouded header, 2.54 mm")
for i, n in enumerate(NETPLUG):
    S.label({"NET_LOOP_B": "GND"}.get(n, n), u[str(i + 1)])
esd = [("EEG_FP1", "EEG_F3", "EEG_C3", "EEG_P3"), ("EEG_OZ", "EEG_REF", "EEG_BIAS", "EEG_P4"), ("EEG_C4", "EEG_F4", "EEG_FP2", "EEG_BMON"), ("NET_LOOP_A", "EEG_GUARD", "PAIR_SW", "LIGHT_A")]
for i, four in enumerate(esd):
    u = S.part("TPD4E05U06", f"D{i + 1}", "TPD4E05U06DQAR", 40.64, 86.36 + i * 25.4, "Package_SON:USON-10_2.5x1.0mm_P0.5mm", "TPD4E05U06DQAR", "Texas Instruments", "any pin-compatible USON-10 array, 5.5 V, 10 nA or less")
    for pin, net in zip(("1", "2", "4", "5"), four):
        S.label(net, u[pin], "L", 1.27)
    S.label("GND", u["3"], "R", 1.27); S.label("GND", u["8"], "R", 1.27)
    for n in ("6", "7", "9", "10"):
        S.nc(u[n])
S.two("R", "R30", "100k", 45.72, 193.04, "NET_LOOP", "DVDD", **R100K)
S.two("R", "R31", "1k", 45.72, 203.2, "NET_LOOP", "NET_LOOP_A", **R1K)
S.text("The loop closes to ground through pin 16 in\nthe net plug. Low means that the plug is home.", 15, 210)
rn, cn = 40, 10
for i, s in enumerate(SITES):
    y = 27.94 + i * 20.32
    a = S.part("R", f"R{rn}", "1k", 109.22, y, **R1K)
    S.label(f"EEG_{s}", a["1"], "L")
    e1, e2 = (124.46, y), (149.86, y)
    S.wire(a["2"], e1, e2); S.dot(e1); S.dot(e2)
    c1 = S.part("C", f"C{cn}", "470p C0G", e1[0], y + 5.08, **C470P)
    S.wire(e1, c1["1"]); S.label("REF_BUF", c1["2"], "L", 1.27)
    c2 = S.part("C", f"C{cn + 1}", "15p C0G", e2[0], y + 5.08, **C15P)
    S.wire(e2, c2["1"]); S.label("GND", c2["2"], "L", 1.27)
    S.label(f"IN_{s}", e2, "R", 7.62)
    rn += 1; cn += 2
S.text("Sites: 470 pF filters against REF_BUF, not ground. 15 pF makes each site's\ncapacitance equal to the reference's, so that hum common to all cancels.", 85, 208)
y = 38.1
a = S.part("R", "R49", "1k", 213.36, y, **R1K)
S.label("EEG_REF", a["1"], "L")
u = S.part("OPA376", "U3", "OPA376AIDBVR", 271.78, y + 2.54, SOT5, "OPA376AIDBVR", "Texas Instruments", "Texas Instruments OPA320AIDBVR; check noise")
e1, e2 = (228.6, y), (248.92, y)
S.wire(a["2"], e1, e2, u["3"]); S.dot(e1); S.dot(e2)
c1 = S.part("C", "C28", "2.2p, set on test", e1[0], y + 10.16, **C2P2)
S.wire(e1, c1["1"]); S.label("GND", c1["2"], "D", 1.27)
S.label("REF_IN", e2, "D", 12.7)
S.label("REF_O", u["4"], "L", 1.27); S.label("AVDD", u["5"], "R", 1.27); S.label("REF_O", u["1"], "R", 1.27); S.label("GND", u["2"], "R", 1.27)
S.two("R", "R50", "49.9R", 320.04, 40.64, "REF_O", "REF_BUF", **R49R9)
S.two("R", "R51", "100k", 320.04, 50.8, "REF_BUF", "EEG_GUARD", **R100K)
S.two("C", "C29", "100n", 350.52, 43.18, "AVDD", "GND", **C100N)
S.text("Reference (FCz) into a buffer that feeds every negative input. REF_IN also goes to U2 pin 14: that input adds\nthe same 20 pF as each site has, and can send test current through the reference electrode alone.", 200, 16)
y = 88.9
a = S.part("R", "R52", "1k", 213.36, y, **R1K)
S.label("EEG_BMON", a["1"], "L")
e = (241.3, y)
S.wire(a["2"], e); S.dot(e)
c1 = S.part("C", "C30", "470p C0G", 241.3, y + 5.08, **C470P)
S.wire(e, c1["1"]); S.label("REF_BUF", c1["2"], "L", 1.27); S.label("BIAS_MON", e, "R", 7.62)
S.text("Bias monitor. It listens at the skin side of the drive's own resistors, so it sees the bias electrode.", 200, 78)
y = 124.46
a = S.part("R", "R53", "1k", 213.36, y, **R1K)
S.label("BIAS_OUT", a["1"], "L"); S.label("EEG_BIAS", a["2"], "R")
S.text("Body bias drive. Its 400k are in the net plug.", 200, 114)
S.text("Layout: ground screen can over J1 to U1 and U2 pins 1 to 16, both sides. These lines are 300k high and pick up hum.", 200, 142)


# ---------------------------------------------------------------- pages 4 and 5: converters
def converter(S, ref, value, alt, inputs, cs, drdy, bias, rn, cn, clk_master):
    u = S.part("ADS1299", ref, value, 111.76, 119.38, "Package_QFP:TQFP-64_10x10mm_P0.5mm", value, "Texas Instruments", alt)
    for k in range(1, 9):
        S.label(inputs[k - 1][0], u[str(18 - 2 * k)], "L"); S.label(inputs[k - 1][1], u[str(17 - 2 * k)], "L")
    for n in ("17", "18", "60", "27", "29", "64"):
        S.nc(u[n])
    if bias:
        S.label("BIAS_OUT", u["62"], "L"); S.label("BIAS_INV", u["61"], "L"); S.label("BIAS_OUT", u["63"], "L")
    else:
        S.label("GND", u["62"], "L"); S.nc(u["61"]); S.nc(u["63"])
    for n in ("19", "21", "22", "56", "59", "54"):
        S.label("AVDD", u[n])
    for n in ("48", "50"):
        S.label("DVDD", u[n])
    for n, nm in {"24": "VREFP", "28": "VCAP1", "30": "VCAP2", "55": "VCAP3", "26": "VCAP4"}.items():
        S.label(f"{ref}_{nm}", u[n])
    for n, nm in (("40", "SCLK"), ("34", "DIN"), ("43", "DOUT"), ("39", cs), ("47", drdy), ("38", "START"), ("36", "RESET_N"), ("35", "PWDN_N"),
                  ("37", f"{ref}_CLK"), ("52", f"{ref}_CLKSEL"), ("41", "GND")):
        S.label(nm, u[n])
    for n in ("42", "44", "45", "46"):
        S.label(f"{ref}_GPIO", u[n])
    for n in ("20", "23", "32", "57", "58", "53", "25", "33", "49", "51", "31"):
        S.label("GND", u[n])
    for i, (net, val, kw, pin) in enumerate(CAPS):
        x, y = 215.9 + (i % 5) * 35.56, 40.64 + (i // 5) * 30.48
        net = net if net in ("AVDD", "DVDD") else f"{ref}_{net}"
        S.two("C", f"C{cn}", val, x, y, net, "GND", **kw)
        CAP_PIN[f"C{cn}"] = (ref, pin); cn += 1
        S.text(f"pin {pin}", x + 2.0, y + 3.0, 1.1)
    S.text("Each capacitor sits at its pin (SBAS499C section 6). Pins 54, 56 and 59 join AVDD at one star point.", 200, 22)
    y = 177.8
    S.two("R", f"R{rn}", "10k", 231.14, y, f"{ref}_CLKSEL", "DVDD" if clk_master else "GND", **R10K)
    S.two("R", f"R{rn + 1}", "10k", 231.14, y + 10.16, f"{ref}_GPIO", "GND", **R10K)
    S.two("R", f"R{rn + 2}", "49.9R", 231.14, y + 20.32, f"{ref}_CLK", "CLK", **R49R9)
    return rn + 3, cn


CAPS = [("AVDD", "1u", C1U, 21), ("AVDD", "100n", C100N, 19), ("AVDD", "1u", C1U, 56), ("AVDD", "100n", C100N, 56), ("AVDD", "1u", C1U, 59),
        ("AVDD", "100n", C100N, 59), ("AVDD", "1u", C1U, 54), ("AVDD", "100n", C100N, 54), ("AVDD", "10u 25V", C10U, 22), ("DVDD", "1u", C1U, 48),
        ("DVDD", "100n", C100N, 50), ("VREFP", "100n", C100N, 24), ("VREFP", "10u 25V", C10U, 24), ("VCAP1", "100u 10V", C100U, 28), ("VCAP2", "1u", C1U, 30),
        ("VCAP3", "100n", C100N, 55), ("VCAP3", "1u", C1U, 55), ("VCAP4", "1u", C1U, 26)]
CAP_PIN = {}
rn, cn = converter(s3, "U1", "ADS1299IPAGR", "none; one maker (OI-EEGNET-29)", [(f"IN_{n}", "REF_BUF") for n in SITES[:8]], "CS1_N", "DRDY1_N", False, 54, 40, True)
s3.two("SJ", "JP1", "Bench: outside clock", 299.72, 177.8, "U1_CLKSEL", "GND", fp="Jumper:SolderJumper-2_P1.3mm_Open_RoundedPad1.0x1.5mm")
s3.text("U1 makes the 2.048 MHz clock and gives it to U2 (CLK_EN bit).\nClose JP1 only for the converter noise bench test, and feed TP6.", 210, 208)
s3.text("U1's bias amplifier is powered down. Its pins stay open (SBAS499C 10.1.1).\nSRB1 stays off: the reference is wired to each negative input.", 210, 220)
rn, cn = converter(s4, "U2", "ADS1299-4PAGR", "TI ADS1299IPAGR, same footprint, no other change",
                   [("IN_OZ", "REF_BUF"), ("REF_IN", "REF_BUF"), ("BIAS_MON", "BIAS_OUT"), ("BIAS_MON", "REF_BUF")] + [(f"SPARE{k}", f"SPARE{k}") for k in (5, 6, 7, 8)],
                   "CS2_N", "DRDY2_N", True, rn, cn, False)
for i, k in enumerate((5, 6, 7, 8)):
    s4.two("R", f"R{70 + i}", "100k", 231.14 + (i % 2) * 50.8, 210.82 + (i // 2) * 7.62, f"SPARE{k}", "AVDD", **R100K)
s4.text("Pins 1 to 8 of the four-channel part: TI's table is silent, and its forum answers differ. Through 100k each pair is\nheld at AVDD if it is an input, and passes only 0.05 mA if it is tied to ground inside.", 200, 222)
s4.two("R", "R60", "1M", 60.96, 210.82, "BIAS_INV", "BIAS_OUT", **R1M)
s4.two("C", "C90", "22n C0G", 101.6, 210.82, "BIAS_INV", "BIAS_OUT", **C22N)
s4.text("Channel 2 (reference against its buffer) alone feeds the bias amplifier (BIAS_SENSP2, BIAS_SENSN2), and shows the\nboard's own noise. Channel 3 is the ammeter: test current from any electrode goes home through R53, R203 and\nR204, and is read across them. Channel 4 reads the bias electrode. Loop: sim/bias-loop.cir; contact: sim/contact.cir.", 20, 228)

for s in SUBS:
    s.write()
root.write(extra, root=True)
with open(os.path.join(HERE, "cap-pins.csv"), "w") as f:
    f.write("Capacitor,Chip,Pin\n" + "".join(f"{k},{a},{b}\n" for k, (a, b) in CAP_PIN.items()))
with open(os.path.join(HERE, "np_eeg.kicad_sym"), "w") as f:
    f.write("(kicad_symbol_lib (version 20220914) (generator np_make_schematic)\n" + "\n".join(sym_text(n) for n in SYM) + "\n)\n")
with open(os.path.join(HERE, "sym-lib-table"), "w") as f:
    f.write('(sym_lib_table\n  (lib (name "np_eeg")(type "KiCad")(uri "${KIPRJMOD}/np_eeg.kicad_sym")(options "")(descr "EEG demonstrator"))\n)\n')
with open(os.path.join(HERE, f"{NAME}.kicad_pro"), "w") as f:
    f.write('{\n  "meta": { "filename": "np-eeg-demo.kicad_pro", "version": 1 },\n  "sheets": [],\n  "text_variables": {}\n}\n')

# ---------------------------------------------------------------- parts list
PRICE = {}
with open(os.path.join(HERE, "prices.csv")) as f:
    for row in csv.DictReader(f):
        PRICE[row["Part"]] = (float(row["Each, USD"]), row["Basis"], row["Number checked"])


def place_of(ref):
    if ref == "P1" or (ref[0] == "R" and int(ref[1:]) > 100):
        return "Net plug"
    return "Box" if ref in ("BT1", "F0", "K1", "X1") else "Main board"


groups = {}
for q in PARTS:
    if q["lib"] in ("TP", "SJ", "ELECTRODE"):
        continue
    groups.setdefault((place_of(q["ref"]), q["mpn"], q["value"]), []).append(q)
total = {"Main board": 0.0, "Box": 0.0, "Net plug": 0.0}
with open(os.path.join(HERE, "bom.csv"), "w", newline="") as f:
    w = csv.writer(f, lineterminator="\n")
    w.writerow(["Where", "Number", "References", "Value", "Maker", "Maker's part number", "Second source", "Footprint", "Each, USD", "Line, USD", "Price basis", "Number checked"])
    for (where, mpn, val), qs in sorted(groups.items(), key=lambda g: list(total).index(g[0][0])):
        each, basis, seen = PRICE[mpn]
        total[where] += each * len(qs)
        w.writerow([where, len(qs), " ".join(q["ref"] for q in qs), val, qs[0]["maker"], mpn, qs[0]["alt"], qs[0]["fp"].split(":")[-1], f"{each:.2f}", f"{each * len(qs):.2f}", basis, seen])
    for where, t in total.items():
        w.writerow([where, "", "", f"Total, {where.lower()}", "", "", "", "", "", f"{t:.2f}", "", ""])
print(f"{sum(len(v) for v in groups.values())} parts, {len(groups)} kinds;", ", ".join(f"{k} ${v:.2f}" for k, v in total.items()))
