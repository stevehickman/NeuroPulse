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
box("OPA388", [("3", "+IN", I), ("4", "-IN", I)], [("5", "V+", PI), ("1", "OUT", O), ("2", "V-", PI)], 15.24)
box("LP2985", [("1", "VIN", PI), ("3", "ON/~{OFF}", I), ("2", "GND", PI)], [("5", "VOUT", PO), ("4", "BYPASS", P)], 20.32)
box("TPD4E05U06", [("1", "D1+", P), ("2", "D1-", P), ("4", "D2+", P), ("5", "D2-", P)],
    [("3", "GND", PI), ("8", "GND", PI), ("6", "NC", NCN), ("7", "NC", NCN), ("9", "NC", NCN), ("10", "NC", NCN)], 15.24)
NETPLUG = ["NET_LOOP_A", "EEG_GUARD", "EEG_FP1", "EEG_F3", "EEG_C3", "EEG_P3", "EEG_OZ", "EEG_REF", "EEG_BIAS", "EEG_P4", "EEG_C4",
           "EEG_F4", "EEG_FP2", "EEG_GUARD", "NET_ID", "NET_LOOP_B"]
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
        just = "(justify left)" if lib in ("C", "TVS", "PFET", "TP") else ""
        s = [f'(symbol (lib_id "np_eeg:{lib}") (at {x:g} {y:g} 0) (unit 1) (in_bom {"no" if lib == "TP" else "yes"}) (on_board yes) (dnp no) (uuid {uid(ref)})']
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
                    f' (rev "A draft") (company "EEG demonstrator, EEG amplifier board") (comment 1 "Do not connect a person before the independent safety review"))\n'
                    f'(lib_symbols\n{libs}\n)\n{body}\n{extra}\n{chr(40) + "sheet_instances (path " + chr(34) + "/" + chr(34) + " (page " + chr(34) + "1" + chr(34) + ")))" if root else ""}\n)\n')


PARTS = []
R6, C6, C8 = "Resistor_SMD:R_0603_1608Metric", "Capacitor_SMD:C_0603_1608Metric", "Capacitor_SMD:C_0805_2012Metric"
SOT5 = "Package_TO_SOT_SMD:SOT-23-5"
JST = "Connector_JST:JST_PH_B2B-PH-K_1x02_P2.00mm_Vertical"


def r(mpn, alt):
    return dict(fp=R6, mpn=mpn, maker="Yageo", alt=alt)


R36K = r("RT0603BRD0749K9L", "Vishay TNPW0603 49.9k 0.1 %")
R100K_TF = r("RT0603BRD07100KL", "Vishay TNPW0603 100k 0.1 %")
R4K99 = r("RT0603BRD074K99L", "Vishay TNPW0603 4.99k 0.1 %")
R100K, R10K, R100, R1K, R10, R22, R1M, R300K, R49R9 = (r(f"RC0603FR-07{v}L", f"Vishay CRCW0603 {v}, 1 %")
                                                       for v in ("100K", "10K", "100R", "1K", "10R", "22R", "1M", "300K", "49R9"))


def c(mpn, alt, fp=C6):
    return dict(fp=fp, mpn=mpn, maker="Murata", alt=alt)


C1N = c("GRM1885C1H102JA01D", "TDK C1608C0G1H102J080AA")
C47P = c("GRM1885C1H470JA01D", "TDK C1608C0G1H470J080AA")
C390P = c("GRM1885C1H391JA01D", "TDK C1608C0G1H391J080AA")
C4N7 = c("GRM1885C1H472JA01D", "TDK C1608C0G1H472J080AA")
C10N = c("GRM188R71H103KA01D", "TDK C1608X7R1H103K080AA")
C100N = c("GRM188R71H104KA93D", "TDK C1608X7R1H104K080AA")
C1U = c("GRM188R71E105KA12D", "TDK C1608X7R1E105K080AB")
C10U = c("GRM21BR61E106KA73L", "TDK C2012X5R1E106K125AB", C8)
C100U = c("GRM31CR60J107ME39L", "TDK C3216X5R0J107M160AB", "Capacitor_SMD:C_1206_3216Metric")
SMAJ = dict(fp="Diode_SMD:D_SMA", mpn="SMAJ5.0A", maker="Littelfuse", alt="Bourns SMAJ5.0A")
JSTP = (JST, "B2B-PH-K-S(LF)(SN)", "JST", "none looked for")

root = Sheet(f"{NAME}.kicad_sch", "Power, battery and processor kit", "1")
root.path = "/" + root.uuid
s2, s3, s4 = (Sheet(f, t, p) for f, t, p in ((f"{NAME}-inputs.kicad_sch", "Net socket and electrode input networks", "2"),
              (f"{NAME}-u1.kicad_sch", "Converter U1, eight sites", "3"), (f"{NAME}-u2.kicad_sch", "Converter U2: ninth site, monitors, body bias drive", "4")))
sheet_uuid = {s: uid("sheetsym") for s in (s2, s3, s4)}
for s in (s2, s3, s4):
    s.path = f"/{root.uuid}/{sheet_uuid[s]}"

# ---------------------------------------------------------------- page 1: power and processor kit
S = root
S.text("Battery only. No charger and no USB on this board. Six AA cells, 7.0 to 10.2 V, charged outside the case.", 20, 16, 1.8)
p = S.part("CONN2", "J2", "Battery, 6 x AA", 27.94, 45.72, *JSTP)
S.label("BAT_IN", p["1"]); S.label("GND", p["2"])
S.two("R", "F1", "PTC 0.5 A hold", 71.12, 43.18, "BAT_IN", "BAT_F", fp="Fuse:Fuse_1206_3216Metric", mpn="1206L050YRHF", maker="Littelfuse", alt="Bourns MF-NSMF050-2; check voltage rating")
q = S.part("PFET", "Q1", "AO3401A", 109.22, 48.26, "Package_TO_SOT_SMD:SOT-23", "AO3401A", "Alpha and Omega", "Vishay SI2301CDS; check gate rating")
S.label("BAT_F", q["3"], "U"); S.label("BAT_P", q["2"], "D"); S.label("Q1_G", q["1"], "L")
S.two("R", "R1", "10k", 149.86, 43.18, "Q1_G", "GND", **R10K)
p = S.part("CONN2", "J3", "Panel switch", 27.94, 66.04, *JSTP)
S.label("BAT_P", p["1"]); S.label("VBAT", p["2"])
S.text("Q1 blocks a reversed battery.\nJ3 goes to a panel switch on the case.", 180, 40)
S.two("R", "R2", "22R", 38.1, 96.52, "VBAT", "VIN_A", **R22)
S.two("C", "C1", "10u 25V", 63.5, 99.06, "VIN_A", "GND", **C10U)
u = S.part("LP2985", "U4", "LP2985-50DBVR", 101.6, 99.06, SOT5, "LP2985-50DBVR", "Texas Instruments", "Microchip MIC5205-5.0YM5-TR")
S.label("VIN_A", u["1"], "L"); S.label("VIN_A", u["3"], "L"); S.label("GND", u["2"], "L"); S.label("AVDD", u["5"]); S.label("LDO_BYP", u["4"])
S.two("C", "C2", "10n", 139.7, 104.14, "LDO_BYP", "GND", **C10N)
S.two("C", "C3", "10u 25V", 160.02, 104.14, "AVDD", "GND", **C10U)
S.two("TVS", "D4", "SMAJ5.0A", 180.34, 104.14, "AVDD", "GND", **SMAJ)
S.text("D4 and D5 hold the converter supplies near 7 V if a regulator\nfails short. F1 and R2 limit the current. See safety.md.", 205, 96)
u = S.part("NUCLEO_ARDUINO", "J4", "NUCLEO-WBA55CG, sockets CN5 to CN8", 78.74, 175.26, "Module:Arduino_UNO_R3", "PRT-11417 stacking header set", "SparkFun", "any 2.54 mm Uno header set")
for n in ("1", "2", "3", "5", "14", "24", "32", "31", "30", "18", "17", "16", "15"):
    S.nc(u[n])
for n, net, d in (("4", "KIT_3V3", "L"), ("6", "GND", "L"), ("7", "GND", "L"), ("8", "VBAT", "L"), ("9", "BAT_SENSE", "L"), ("10", "K_DRDY2", "L"),
                  ("11", "PAIR_BTN", "L"), ("12", "K_LIGHT", "L"),
                  ("29", "GND", "R"), ("28", "K_SCLK", "R"), ("27", "K_DOUT", "R"), ("26", "K_DIN", "R"), ("25", "K_CS1", "R"), ("13", "K_CS2", "L"),
                  ("23", "K_START", "R"), ("22", "K_RESET", "R"), ("21", "K_PWDN", "R"), ("20", "K_DRDY1", "R"), ("19", "NET_LOOP", "R")):
    S.label(net, u[n], d)
S.text("Kit jumper JP1 on VIN (5-6). Never feed 5 V or 3.3 V into the kit from here\n(ST UM3301, operating voltage). D9 is left open: it needs a solder change on the kit. D13 also drives the kit's light LD1.", 20, 215)
y = 137.16
for i, (a, b) in enumerate((("K_SCLK", "SCLK"), ("K_DIN", "DIN"), ("K_CS1", "CS1_N"), ("K_CS2", "CS2_N"), ("K_START", "START"), ("K_RESET", "RESET_N"),
                            ("K_PWDN", "PWDN_N"), ("DOUT", "K_DOUT"), ("DRDY1_N", "K_DRDY1"), ("DRDY2_N", "K_DRDY2"))):
    S.two("R", f"R{3 + i}", "100R", 162.56, y + i * 7.62, a, b, **R100)
for i, (n, to) in enumerate((("CS1_N", "DVDD"), ("CS2_N", "DVDD"), ("START", "GND"), ("RESET_N", "GND"), ("PWDN_N", "GND"))):
    S.two("R", f"R{13 + i}", "100k", 218.44, y + i * 7.62, n, to, **R100K)
S.text("Pull-downs keep both converters off until firmware starts them.", 202, 175)
S.two("R", "R18", "10R", 218.44, 185.42, "KIT_3V3", "DVDD", **R10)
S.two("C", "C4", "10u 25V", 251.46, 187.96, "DVDD", "GND", **C10U)
S.two("TVS", "D5", "SMAJ5.0A", 274.32, 187.96, "DVDD", "GND", **SMAJ)
S.two("R", "R19", "300k", 218.44, 203.2, "VBAT", "BAT_SENSE", **R300K)
S.two("R", "R20", "100k", 218.44, 210.82, "BAT_SENSE", "GND", **R100K)
S.two("C", "C5", "100n", 251.46, 217.17, "BAT_SENSE", "GND", **C100N)
p = S.part("CONN2", "J5", "Pairing button on case", 299.72, 195.58, *JSTP)
S.label("PAIR_SW", p["1"]); S.label("GND", p["2"])
S.two("R", "R21", "1k", 350.52, 193.04, "PAIR_SW", "PAIR_BTN", **R1K)
S.two("R", "R22", "100k", 350.52, 203.2, "PAIR_BTN", "DVDD", **R100K)
p = S.part("CONN2", "J6", "Status light on case", 299.72, 218.44, *JSTP)
S.label("LIGHT_A", p["1"]); S.label("GND", p["2"])
S.two("R", "R23", "1k", 350.52, 215.9, "K_LIGHT", "LIGHT_A", **R1K)
for i, n in enumerate(("AVDD", "DVDD", "GND", "REF_BUF", "BIAS_OUT", "CLK", "VBAT")):
    t = S.part("TP", f"TP{i + 1}", n, 299.72, 137.16 + i * 6.35 // 1.27 * 1.27, "TestPoint:TestPoint_THTPad_D1.5mm_Drill0.7mm")
    S.label(n, t["1"], "L", 1.27)
extra = ""
for i, s in enumerate((s2, s3, s4)):
    X, Y = 320, 30 + i * 30
    extra += (f'(sheet (at {X} {Y}) (size 60 14) (fields_autoplaced) (stroke (width 0.2) (type solid)) (fill (color 0 0 0 0)) (uuid {sheet_uuid[s]})'
              f' (property "Sheetname" "{s.title.split(",")[0].split(":")[0]}" (at {X} {Y - 0.8} 0) (effects (font (size 1.4 1.4)) (justify left bottom)))'
              f' (property "Sheetfile" "{s.fname}" (at {X} {Y + 14.6} 0) (effects (font (size 1.2 1.2)) (justify left top)))'
              f' (instances (project "{NAME}" (path "/{root.uuid}" (page "{s.page}")))))\n')

# ---------------------------------------------------------------- page 2: inputs
S = s2
S.text("Net socket, pin order of interfaces/electrical.md section 4.1. Skin to chip: 100k at a site, 10k at the reference, 200k at the bias electrode.", 15, 14, 1.5)
u = S.part("NET_SOCKET", "J1", "Net socket, 16 way", 30.48, 55.88, "Connector_IDC:IDC-Header_2x08_P2.54mm_Vertical", "302-S161", "On Shore Technology", "Amphenol T821116A1S100CEU")
for i, n in enumerate(NETPLUG):
    net = {"NET_LOOP_B": "GND", "NET_ID": None}.get(n, n)
    if net:
        S.label(net, u[str(i + 1)])
    else:
        S.nc(u[str(i + 1)])
esd = [("EEG_FP1", "EEG_F3", "EEG_C3", "EEG_P3"), ("EEG_OZ", "EEG_REF", "EEG_BIAS", "EEG_P4"), ("EEG_C4", "EEG_F4", "EEG_FP2", "EEG_GUARD")]
for i, four in enumerate(esd):
    u = S.part("TPD4E05U06", f"D{i + 1}", "TPD4E05U06DQAR", 40.64, 101.6 + i * 27.94, "Package_SON:USON-10_2.5x1.0mm_P0.5mm", "TPD4E05U06DQAR", "Texas Instruments", "any pin-compatible USON-10 array, 5.5 V, 10 nA or less")
    for pin, net in zip(("1", "2", "4", "5"), four):
        S.label(net, u[pin], "L", 1.27)
    S.label("GND", u["3"], "R", 1.27); S.label("GND", u["8"], "R", 1.27)
    for n in ("6", "7", "9", "10"):
        S.nc(u[n])
S.text("Clamps sit at the socket, before the resistors.\n10 nA leakage at most.", 15, 176)
S.two("R", "R24", "100k", 45.72, 190.5, "NET_LOOP", "DVDD", **R100K)
S.two("R", "R25", "1k", 45.72, 200.66, "NET_LOOP", "NET_LOOP_A", **R1K)
S.text("The loop closes to ground through pin 16 in\nthe net plug. Low means that the plug is home.", 15, 208)
rn, cn = 26, 6
for i, s in enumerate(["FP1", "F3", "C3", "P3", "P4", "C4", "F4", "FP2", "OZ"]):
    y = 25.4 + i * 20.32
    a = S.part("R", f"R{rn}", "49.9k", 109.22, y, **R36K)
    b = S.part("R", f"R{rn + 1}", "49.9k", 137.16, y, **R36K)
    S.label(f"EEG_{s}", a["1"], "L")
    m, e = (123.19, y), (149.86, y)
    S.wire(a["2"], m, b["1"]); S.dot(m)
    c1 = S.part("C", f"C{cn}", "1n C0G", m[0], y + 5.08, **C1N)
    S.wire(m, c1["1"]); S.label("REF_BUF", c1["2"], "L", 1.27)
    S.wire(b["2"], e); S.dot(e)
    c2 = S.part("C", f"C{cn + 1}", "47p C0G", e[0], y + 5.08, **C47P)
    S.wire(e, c2["1"]); S.label("GND", c2["2"], "L", 1.27)
    S.label(f"IN_{s}", e, "R", 7.62)
    rn += 2; cn += 2
S.text("Site inputs: 2 x 49.9k. The 1 nF filters against REF_BUF, not ground,\nso unequal contacts do not turn hum into signal.", 85, 207)
y = 30.48
a = S.part("R", f"R{rn}", "4.99k", 205.74, y, **R4K99); b = S.part("R", f"R{rn + 1}", "4.99k", 226.06, y, **R4K99); rn += 2
S.label("EEG_REF", a["1"], "L"); S.wire(a["2"], b["1"])
u = S.part("OPA388", "U3", "OPA388IDBVR", 264.16, 33.02, SOT5, "OPA388IDBVR", "Texas Instruments", "Microchip MCP6V91T-E/OT; check pins and noise")
e = (241.3, y)
S.wire(b["2"], e, u["3"]); S.dot(e)
c1 = S.part("C", f"C{cn}", "390p C0G", 241.3, y + 10.16, **C390P); cn += 1
S.wire(e, c1["1"]); S.label("GND", c1["2"], "D", 1.27)
S.label("REF_O", u["4"], "L", 1.27); S.label("AVDD", u["5"], "R", 1.27); S.label("REF_O", u["1"], "R", 1.27); S.label("GND", u["2"], "R", 1.27)
S.two("R", f"R{rn}", "49.9R", 309.88, 33.02, "REF_O", "REF_BUF", **R49R9); rn += 1
S.two("R", f"R{rn}", "100k", 309.88, 43.18, "REF_BUF", "EEG_GUARD", **R100K_TF); rn += 1
S.two("C", f"C{cn}", "100n", 340.36, 35.56, "AVDD", "GND", **C100N); cn += 1
S.text("Reference (FCz): 2 x 4.99k into a buffer that feeds every negative input. The buffer keeps the\nconverters' test currents off the reference electrode. The guard follows it through 100k.", 200, 15)
for i, (src, dst) in enumerate((("EEG_REF", "REF_MON"), ("EEG_BIAS", "BIAS_MON"))):
    y = 76.2 + i * 20.32
    a = S.part("R", f"R{rn}", "49.9k", 205.74, y, **R36K); b = S.part("R", f"R{rn + 1}", "49.9k", 226.06, y, **R36K); rn += 2
    S.label(src, a["1"], "L"); S.wire(a["2"], b["1"])
    e = (241.3, y)
    S.wire(b["2"], e); S.dot(e)
    c1 = S.part("C", f"C{cn}", "47p C0G", 241.3, y + 5.08, **C47P); cn += 1
    S.wire(e, c1["1"]); S.label("GND", c1["2"], "L", 1.27); S.label(dst, e, "R", 7.62)
S.text("Monitor inputs, for the contact check of the reference and bias electrodes.", 200, 64)
y = 129.54
a = S.part("R", f"R{rn}", "100k", 205.74, y, **R100K_TF); b = S.part("R", f"R{rn + 1}", "100k", 226.06, y, **R100K_TF); rn += 2
S.label("BIAS_OUT", a["1"], "L"); S.wire(a["2"], b["1"]); S.label("EEG_BIAS", b["2"], "R")
S.text("Body bias drive: 200k limits every fault current that returns by this electrode.", 200, 118)
S.text("Resistors in the path to skin are in pairs: if one fails short, the other remains.", 200, 142)


# ---------------------------------------------------------------- pages 3 and 4: converters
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
    caps = [("AVDD", "1u", C1U, "pins 19 to 22"), ("AVDD", "1u", C1U, "pin 56"), ("AVDD", "1u", C1U, "pin 59 to 58"), ("AVDD", "1u", C1U, "pin 54 to 53"),
            ("AVDD", "10u 25V", C10U, "bulk"), ("DVDD", "1u", C1U, "pin 48"), ("DVDD", "100n", C100N, "pin 50"),
            (f"{ref}_VREFP", "10u 25V", C10U, "to pin 25"), (f"{ref}_VREFP", "100n", C100N, "to pin 25"), (f"{ref}_VCAP1", "100u 6.3V", C100U, ""),
            (f"{ref}_VCAP2", "1u", C1U, ""), (f"{ref}_VCAP3", "1u", C1U, ""), (f"{ref}_VCAP3", "100n", C100N, ""), (f"{ref}_VCAP4", "1u", C1U, "")]
    for i, (net, val, kw, note) in enumerate(caps):
        x, y = 215.9 + (i % 5) * 35.56, 48.26 + (i // 5) * 35.56
        S.two("C", f"C{cn}", val, x, y, net, "GND", **kw); cn += 1
        if note:
            S.text(note, x + 2.0, y + 3.0, 1.1)
    S.text("Each capacitor sits at its pin (SBAS499C section 6).", 210, 22)
    y = 160.02
    S.two("R", f"R{rn}", "10k", 231.14, y, f"{ref}_CLKSEL", "DVDD" if clk_master else "GND", **R10K)
    S.two("R", f"R{rn + 1}", "10k", 231.14, y + 10.16, f"{ref}_GPIO", "GND", **R10K)
    S.two("R", f"R{rn + 2}", "49.9R", 231.14, y + 20.32, f"{ref}_CLK", "CLK", **R49R9)
    return rn + 3, cn


names = ["FP1", "F3", "C3", "P3", "P4", "C4", "F4", "FP2"]
rn, cn = converter(s3, "U1", "ADS1299IPAGR", "none; one maker (OI-EEGNET-29)", [(f"IN_{n}", "REF_BUF") for n in names], "CS1_N", "DRDY1_N", False, rn, cn, True)
s3.two("SJ", "JP1", "Bench: outside clock", 294.64, 160.02, "U1_CLKSEL", "GND", fp="Jumper:SolderJumper-2_P1.3mm_Open_RoundedPad1.0x1.5mm")
s3.text("U1 makes the 2.048 MHz clock and gives it to U2 (CLK_EN bit).\nClose JP1 only for the converter noise bench test, and feed TP6.", 210, 190)
s3.text("U1's bias amplifier is powered down. Its pins stay open (SBAS499C 10.1.1).\nSRB1 stays off: the reference is wired to each negative input.", 210, 205)
rn, cn = converter(s4, "U2", "ADS1299-4PAGR", "TI ADS1299IPAGR, same footprint",
                   [("IN_OZ", "REF_BUF"), ("REF_MON", "REF_BUF"), ("BIAS_MON", "REF_BUF"), ("REF_BUF", "REF_BUF")] + [("AVDD", "AVDD")] * 4,
                   "CS2_N", "DRDY2_N", True, rn, cn, False)
s4.two("R", f"R{rn}", "1M", 60.96, 210.82, "BIAS_INV", "BIAS_OUT", **R1M); rn += 1
s4.two("C", f"C{cn}", "4.7n C0G", 101.6, 210.82, "BIAS_INV", "BIAS_OUT", **C4N7); cn += 1
s4.text("Channel 4 has both inputs on REF_BUF. It shows the board's own noise at all times. It alone feeds the bias\namplifier (BIAS_SENSP4, BIAS_SENSN4), so a loose site cannot upset the loop. Loop: sim/bias-loop.cir.", 20, 228)
s4.text("An ADS1299 fits the same pads if the four-channel part is not to be had.", 210, 190)

for s in (s2, s3, s4):
    s.write()
root.write(extra, root=True)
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
        PRICE[row["Part"]] = (float(row["Each, USD"]), row["Basis"])
groups = {}
for q in PARTS:
    if q["lib"] in ("TP", "SJ"):
        continue
    groups.setdefault((q["mpn"], q["value"]), []).append(q)
total = 0.0
with open(os.path.join(HERE, "bom.csv"), "w", newline="") as f:
    w = csv.writer(f, lineterminator="\n")
    w.writerow(["Number", "References", "Value", "Maker", "Maker's part number", "Second source", "Footprint", "Each, USD", "Line, USD", "Price basis"])
    for (mpn, val), qs in groups.items():
        each, basis = PRICE[mpn]
        total += each * len(qs)
        w.writerow([len(qs), " ".join(q["ref"] for q in qs), val, qs[0]["maker"], mpn, qs[0]["alt"], qs[0]["fp"].split(":")[-1], f"{each:.2f}", f"{each * len(qs):.2f}", basis])
    w.writerow(["", "", "Total for one board", "", "", "", "", "", f"{total:.2f}", ""])
print(f"{len([q for q in PARTS if q['lib'] not in ('TP', 'SJ')])} parts, {len(groups)} kinds, ${total:.2f}")
