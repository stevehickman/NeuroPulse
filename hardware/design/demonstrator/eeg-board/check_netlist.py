#!/usr/bin/env python3
"""Connection check for the EEG amplifier board. KiCad 7's command line has no electrical rules check
(it came with version 8), so this reads the netlist that KiCad exports and applies the same kinds of rule,
plus rules that KiCad does not know: TI's pin list, and the resistance between skin and any chip.

python3 check_netlist.py             check np-eeg-demo.net.xml
python3 check_netlist.py --selftest  also break the netlist on purpose and require each fault to be caught
"""
import copy
import os
import re
import sys
import xml.etree.ElementTree as ET

HERE = os.path.dirname(os.path.abspath(__file__))
# TI SBAS499C section 6, typed again here by pin number, apart from the symbol, so that a slip in one shows.
ADS = {}
for names, nums in (("IN8N IN8P IN7N IN7P IN6N IN6P IN5N IN5P IN4N IN4P IN3N IN3P IN2N IN2P IN1N IN1P SRB1 SRB2 AVDD AVSS AVDD AVDD AVSS VREFP VREFN VCAP4 NC VCAP1 NC VCAP2 RESV1 AVSS", range(1, 33)),
                    ("DGND DIN PWDN RESET CLK START CS SCLK DAISY_IN GPIO1 DOUT GPIO2 GPIO3 GPIO4 DRDY DVDD DGND DVDD DGND CLKSEL AVSS1 AVDD1 VCAP3 AVDD AVSS AVSS_CP AVDD_CP BIASREF BIASINV BIASIN BIASOUT RESERVED", range(33, 65))):
    ADS.update(zip(map(str, nums), names.split()))
SITES = ["FP1", "F3", "C3", "P3", "P4", "C4", "F4", "FP2"]
MUST = {}                       # (ref, pin name) -> net
for u in ("U1", "U2"):
    MUST.update({(u, n): "GND" for n in ("AVSS", "AVSS1", "AVSS_CP", "DGND", "VREFN", "RESV1", "DAISY_IN")})
    MUST.update({(u, n): "AVDD" for n in ("AVDD", "AVDD1", "AVDD_CP")})
    MUST[(u, "DVDD")] = "DVDD"
for i, s in enumerate(SITES):
    MUST[("U1", f"IN{i + 1}P")], MUST[("U1", f"IN{i + 1}N")] = f"IN_{s}", "REF_BUF"
for i, n in enumerate(("IN_OZ", "REF_IN", "BIAS_MON", "BIAS_MON", "SPARE5", "SPARE6", "SPARE7", "SPARE8")):
    MUST[("U2", f"IN{i + 1}P")], MUST[("U2", f"IN{i + 1}N")] = n, "MID" if i == 2 else "REF_BUF" if i < 4 else n
CAPS = {"VREFP": 10e-6, "VCAP1": 100e-6, "VCAP2": 1e-6, "VCAP3": 1.1e-6, "VCAP4": 1e-6}   # least total, SBAS499C section 6
OPEN = {"U1": {"17", "18", "60", "27", "29", "64", "61", "63"}, "U2": {"17", "18", "60", "27", "29", "64", "61", "63"},
        "K1": {"1", "2", "3", "5", "8", "14", "24", "15", "16", "17", "18", "30", "31", "32"}, **{f"D{i}": {"6", "7", "9", "10"} for i in range(1, 5)}}
# ST UM3301 table 14, typed apart from the symbol: header pin of the kit -> net
KIT = {"4": "KIT_3V3", "6": "GND", "7": "GND", "9": "BAT_SENSE", "10": "K_DRDY2", "11": "PAIR_BTN", "12": "K_LIGHT", "13": "K_CS2",
       "19": "NET_LOOP", "20": "K_DRDY1", "21": "K_PWDN", "22": "K_RESET", "23": "K_START", "25": "K_CS1", "26": "K_DIN", "27": "K_DOUT", "28": "K_SCLK", "29": "GND"}
SKIN = [f"SK_{s}" for s in SITES + ["OZ", "REF", "BIAS"]]
VCELLS = 4 * 1.83               # four fresh lithium primary cells
VBOX = 7.85 + 1.9               # the most the cut-off lets pass (sim/faults.py), plus the converter's inner supply
VWRONG = 4 * 4.2 + 1.9          # four full lithium-ion cells with the cut-off dead
LEAK = [(0, 0), (1, 0), (1.25, 20), (1.5, 50), (1.75, 100), (2, 165), (2.25, 255), (2.495, 400), (99, 400)]          # V at the control pin, uA
LIMIT = 50.0                    # microamps, direct, one fault. To be confirmed by the reviewer
FUSE_V = {"0251001.MXL": 125, "1206L050/24WR": 24, "1206L050/15YR": 15}                  # distributor and maker data
bead = lambda r: r[0] == "R" and 301 <= int(r[1:]) <= 403
ENDED = ("GRM188R71E105KA12D", "GRM188R71H104KA93D", "GRM1885C1H391JA01D", "GRM1885C1H471JA01D", "GRM1885C1H150JA01D", "GRM31CR60J107ME39L", "1206L050YRHF", "SI2301CDS", "OPA388IDBVR")
OFF_BOARD = ("K1", "X1", "X2", "X3", "P1", "BT1", "F0")
off_board = lambda r: r in OFF_BOARD or r[0] == "E" or (r[0] == "R" and int(r[1:]) > 100)


def number(v):
    m = re.match(r"([\d.]+)\s*([pnumkMR]?)", v)
    return float(m[1]) * {"p": 1e-12, "n": 1e-9, "u": 1e-6, "m": 1e-3, "k": 1e3, "M": 1e6}.get(m[2], 1)


def load(path):
    root = ET.parse(path).getroot()
    comps = {c.get("ref"): (c.findtext("value"), c.findtext("footprint") or "", c.find("libsource").get("part"), next((f.text for f in c.iter("field") if f.get("name") == "MPN"), "")) for c in root.find("components")}
    lib = {p.get("part"): {q.get("num"): (q.get("name"), q.get("type")) for q in p.find("pins")} for p in root.find("libparts")}
    nets = {}
    for n in root.find("nets"):
        nets[n.get("name").lstrip("/")] = [(x.get("ref"), x.get("pin")) for x in n.findall("node")]
    return comps, lib, nets


def check(comps, lib, nets):
    bad = []
    where = {node: n for n, nodes in nets.items() for node in nodes}
    pin = {(r, p): v for r, (_, _, part, _) in comps.items() for p, v in lib[part].items()}
    plain = lambda s: re.sub(r"[~{}]", "", s)
    # 1. every pin connected, or meant to be open
    for node in pin:
        n = where.get(node)
        lonely = n is None or len(nets[n]) < 2
        meant = node[1] in OPEN.get(node[0], ())
        if lonely != meant:
            bad.append(f"{node[0]} pin {node[1]} ({pin[node][0]}) is {'open' if lonely else 'connected'}; the plan says the opposite")
    # 2. drivers and supplies, by pin type
    for n, nodes in nets.items():
        if len(nodes) < 2:
            continue
        types = [pin[x][1].split("+")[0] for x in nodes]
        hard = [x for x, t in zip(nodes, types) if t in ("output", "power_out")]
        if len(hard) > 1:
            bad.append(f"net {n}: more than one output, {hard}")
        if "input" in types and not any(t in ("output", "bidirectional", "tri_state", "power_out", "passive") for t in types):
            bad.append(f"net {n}: inputs with nothing to drive them")
        if "power_in" in types and n not in ("GND", "VBAT", "VIN_A", "DVDD") and "power_out" not in types:
            bad.append(f"net {n}: supply pins with no source")
    for need in ("GND", "AVDD", "DVDD", "VBAT", "VIN_A"):
        if need not in nets:
            bad.append(f"net {need} missing")
    # 3. converters against TI's pin list and the plan
    for u in ("U1", "U2"):
        for p, name in ADS.items():
            got = plain(pin[(u, p)][0])
            if got != name:
                bad.append(f"{u} pin {p}: symbol says {got}, TI says {name}")
            want = MUST.get((u, name))
            if want and where.get((u, p)) != want:
                bad.append(f"{u} pin {p} {name}: on {where.get((u, p))}, should be {want}")
        for name, least in CAPS.items():
            net = f"{u}_{name}"
            total = sum(number(comps[r][0]) for r, _ in nets.get(net, []) if r.startswith("C"))
            if total < least * 0.999:
                bad.append(f"{u} {name}: {total:.2e} F, TI asks for {least:.2e}")
    for a, b, d in (("CS1_N", "U1", "39"), ("CS2_N", "U2", "39"), ("DRDY1_N", "U1", "47"), ("DRDY2_N", "U2", "47")):
        if where.get((b, d)) != a:
            bad.append(f"{b} pin {d} not on {a}")
    for n in ("SCLK", "DIN", "DOUT", "START", "RESET_N", "PWDN_N"):
        if {"U1", "U2"} - {r for r, _ in nets.get(n, [])}:
            bad.append(f"net {n} does not reach both converters")
    # 4. skin side: what every electrode sees when the whole box is one lump of metal (findings L1, L2, L3)
    ends = {}
    for n, nodes in nets.items():
        for r, p in nodes:
            if comps[r][2] == "R":
                ends.setdefault(r, []).append(n)
    plug = {r: max(number(comps[r][0]) * 0.99, 1e-3) for r in ends if off_board(r) and r != "F0"}
    for skin in SKIN:
        if skin not in nets:
            bad.append(f"{skin} missing"); continue
        if sorted(comps[r][2] for r, _ in nets[skin]) != ["ELECTRODE", "R"]:
            bad.append(f"{skin}: must join one electrode and one resistor, nothing else")
        def worst(res, places=plug):                            # least ohms with any one resistor shorted
            return min(to_box(skin, {**res, r: 1e-3}, ends) for r in places if res[r] > 1)
        block = {r: 1e-3 if not bead(r) else v for r, v in plug.items()}         # block full of water
        beads = {r: 1e-3 if bead(r) else v for r, v in plug.items()}             # every bead full of water
        cases = {"anything in the box": (to_box(skin, plug, ends), VBOX), "after one hidden short": (worst(plug), VBOX),
                 "block flooded": (to_box(skin, block, ends), VBOX), "beads flooded": (to_box(skin, beads, ends), VBOX),
                 "bead resistor shorted, then block flooded": (worst(block), VBOX),
                 "block resistor shorted, then beads flooded": (worst(beads), VBOX),
                 "lithium-ion cells, cut-off dead": (to_box(skin, plug, ends), VWRONG), "the same after one hidden short": (worst(plug), VWRONG)}
        RESULT[skin] = {k: (o, 1e6 * v / o) for k, (o, v) in cases.items()}
        for k, (o, i_ua) in RESULT[skin].items():
            if i_ua >= LIMIT:
                bad.append(f"L1 {skin}, {k}: {o / 1e3:.0f}k, {i_ua:.0f} uA")
        if any(not bead(r) for r, _ in nets[skin] if r[0] == "R") or f"MD_{skin[3:]}" not in nets:
            bad.append(f"L1 {skin}: the two sealed places are not in order")
        elif sorted(bead(r) for r, _ in nets[f"MD_{skin[3:]}"]) != [False, True]:
            bad.append(f"L1 MD_{skin[3:]}: the tail must join one bead resistor and one block resistor, nothing else")
    for r in comps:
        for n in [n for n, v in nets.items() if any(x[0] == r for x in v)]:
            if n.startswith(("SK_", "MD_")) and not off_board(r):
                bad.append(f"L3 {r}: a part of the main board touches the skin side, net {n}")
    # 5. supply and cut-off (B2)
    val = lambda r: number(comps[r][0])
    outs = {n: [r for r, p in nets.get(n, []) if pin[(r, p)][1] == "power_out"] for n in ("AVDD", "KIT_3V3")}
    if outs != {"AVDD": ["U4"], "KIT_3V3": ["U5"]}:
        bad.append(f"supply: regulators not as planned, {outs}")
    if where.get(("Q2", "2")) != "BAT_S" or where.get(("Q2", "3")) != "VBAT" or where.get(("Q2", "1")) != "Q2_G" or {r for r, _ in nets.get("VBAT", [])} & {"J3", "J2", "Q1", "F1"}:
        bad.append("B2 the battery reaches the regulators without passing the cut-off Q2")
    tol = .001 if all(comps[r][3].startswith("RT0603B") for r in ("R11", "R36")) else .01
    high = 2.541 * (1 + val("R11") * (1 + tol) / (val("R36") * (1 - tol))) + 4e-6 * val("R11")          # reference 2.438 to 2.541 V: grade, heat, cathode voltage
    low = 2.438 * (1 + val("R11") * (1 - tol) / (val("R36") * (1 + tol)))
    if not VCELLS < low < high < VBOX - 1.9 + .01:
        bad.append(f"B2 cut-off opens between {low:.2f} and {high:.2f} V")
    if [where.get(x) for x in (("D5", "1"), ("D5", "2"), ("D5", "3"), ("Q3", "1"), ("Q3", "2"), ("Q3", "3"))] != ["OV_K", "OV_REF", "GND", "OV_B", "BAT_S", "Q2_G"]:
        bad.append("B2 cut-off sense parts not as planned")
    # C1: D5 leaks before it switches (TI SLVS543S figure 6-4, times 1.75 for the worst part). R62 must carry that with Q3 off, warm
    ref = VCELLS * val("R36") / (val("R11") + val("R36"))
    leak = 1.75e-6 * next(b + (d - b) * (ref - a) / (c - a) for (a, b), (c, d) in zip(LEAK, LEAK[1:]) if a <= ref < c)
    if leak * val("R62") * 1.01 > .50:
        bad.append(f"C1 fresh cells switch the box off: D5 leaks {leak * 1e6:.0f} uA, {leak * val('R62'):.2f} V across R62")
    if (low - 3.0) / val("R63") < .8 / val("R62") + 1e-4:
        bad.append("C1 D5 cannot turn Q3 on through R63")
    if sorted(str(where.get(("D6", p))) for p in "12") != ["BAT_IN", "GND"] or comps["D6"][3] != "SMBJ8.0CA":
        bad.append("C3 nothing blows F0 when lithium-ion cells are fitted")
    # the lid: rigid parts, and the battery goes off without it (B4)
    if sorted(ends.get("R60", [])) != ["LID_A", "Q2_G"] or sorted(ends.get("R61", [])) != ["BAT_S", "Q2_G"] or {r for r, _ in nets.get("LID_A", [])} != {"R60", "J7", "X2"}:
        bad.append("B4 the lid link does not cut the battery")
    if "PinSocket" not in comps["J1"][1] or "PinSocket" not in comps["J7"][1] or not {"X1", "X3", "P1", "J1"} <= {r for r, _ in nets.get("EEG_REF", [])}:
        bad.append("B4 the lid board must enter a socket strip, not a ribbon header")
    # 6. kit joined by a cable, its own pins right, nothing over its antenna (L4, L5)
    for p, n in KIT.items():
        if where.get(("K1", p)) != n:
            bad.append(f"L4 kit pin {p}: on {where.get(('K1', p))}, should be {n}")
    if any("Arduino" in v[1] for v in comps.values()) or comps["J4"][1].split(":")[-1] != "IDC-Header_2x13_P2.54mm_Vertical":
        bad.append("L4 L5 the board plugs onto the kit; it must stand beside it on a cable")
    # 7. fuses (L6): rating, and one in the lead before the board
    fused = {r: FUSE_V.get(v[3], 0) for r, v in comps.items() if r[0] == "F"}
    for r, v in fused.items():
        if v < 16.8:
            bad.append(f"L6 {r}: rated {v} V, wrong cells reach 16.8 V")
    if [sorted(ends.get(f, [])) for f in ("F0", "F1")] != [["BAT_CELL", "BAT_IN"], ["BAT_F", "BAT_IN"]]:
        bad.append("L6 fuses not in the lead and at the board edge")
    if "J4" in {r for n in ("VBAT", "BAT_S", "BAT_P", "BAT_IN") for r, _ in nets.get(n, [])}:
        bad.append("B1 the battery is on the ribbon")
    # 8. pull-downs win against 10 uA from each of two chips (L7, M1)
    pull = lambda n, to: min([val(r) for r, e in ends.items() if sorted(e) == sorted((n, to))] or [1e12])
    for n in ("START", "RESET_N", "PWDN_N"):
        if pull(n, "GND") * 20e-6 > 0.66:
            bad.append(f"L7 {n}: pull-down {pull(n, 'GND'):.0f} ohm is too weak")
    for n in ("CLK", "SCLK", "DIN"):
        if pull(n, "GND") > 100e3:
            bad.append(f"M1 {n} floats before the kit starts")
    # 9. no bias drive, and monitors on their own electrodes (W1, W2)
    for u in ("U1", "U2"):
        if len(nets.get(where.get((u, "63")), [])) > 1 or where.get((u, "62")) != "GND":
            bad.append(f"W1 {u}: the bias amplifier is joined to something; there must be no loop")
    if sorted(e for r in ("R64", "R65") for e in ends.get(r, [])) != ["AVDD", "GND", "MID", "MID"]:
        bad.append("W1 mid-supply divider wrong")
    if where.get(("U2", "14")) != "REF_IN" or where.get(("U3", "3")) != "REF_IN":
        bad.append("W2 the reference cannot be given test current on its own")
    if {r for r, _ in nets.get("EEG_BMON", [])} & {r for r, _ in nets.get("EEG_BIAS", [])} - {"P1", "X1", "X3", "J1", "D2", "D3"} or where.get(("U2", "12")) != "BIAS_MON":
        bad.append("W2 the bias monitor listens on the box side of the drive's resistors")
    if where.get(("U2", "11")) != "MID" or sorted(ends.get("R53", [])) != ["EEG_BIAS", "MID"] or where.get(("U2", "10")) != "BIAS_MON":
        bad.append("CAL the contact current is not measured across known resistors")
    # 10. plug and USB (W3, W4)
    for r in ("P1", "X1"):
        if "MC7" not in comps[r][3]:
            bad.append(f"W4 {r}: {comps[r][3]} is not the keyed medical part")
    if not comps["P1"][3].startswith("A5"):
        bad.append("B5 the net plug is not the break-away form")
    if any("USB" in (v[0] + v[1] + v[2] + v[3]).upper() for v in comps.values()) or any("USB" in n or "VBUS" in n for n in nets):
        bad.append("W3 something for USB is in the design")
    # 11. spare pins of the four-channel converter, small capacitors, gate, ended parts (section 11, M3, M4, M6)
    for k in "5678":
        if not 10e3 <= pull(f"SPARE{k}", "AVDD") <= 100e3:
            bad.append(f"U2 spare input {k}: not held by a resistor, so only one reading of TI's table is safe")
    small = {}
    with open(os.path.join(HERE, "cap-pins.csv")) as f:
        for line in list(f)[1:]:
            cc, chip, p = line.strip().split(",")
            if where.get((chip, p)) not in {where.get((cc, "1")), where.get((cc, "2"))}:
                bad.append(f"M6 {cc} is not on {chip} pin {p}")
            elif val(cc) <= 1.01e-7:
                small.setdefault(chip, set()).add(p)
    for u in ("U1", "U2"):
        if not {"54", "56", "59", "55", "24"} <= small.get(u, set()):
            bad.append(f"M6 {u}: a 100 nF is missing at one of pins 24, 54, 55, 56, 59")
    if pull("Q1_G", "GND") > 0.6 * pull("Q1_G", "BAT_P"):
        bad.append("M3 battery switch: gate divider wrong")
    for r, v in comps.items():
        if v[3].startswith(ENDED):
            bad.append(f"M4 {r}: {v[3]} is an ended or wrong part")
    return bad


def to_box(skin, res, ends):
    """Ohms from one skin net to the box, with every contact of the net plug joined to every other."""
    box = lambda n: not n.startswith(("SK_", "MD_", "Net-"))
    known, more = {skin}, True                                    # only the nets that this skin contact can reach
    while more:
        near = {n for r in res if known & set(ends[r]) for n in ends[r] if not box(n)} - known
        known, more = known | near, bool(near)
    res = {r: o for r, o in res.items() if known & set(ends[r])}
    known = sorted(known)
    i = {n: k for k, n in enumerate(known)}
    if box(skin) or not res:
        return 1e-3
    a = [[0.0] * (len(known) + 1) for _ in known]
    for r, ohm in res.items():
        x, y = ends[r]
        for p, q in ((x, y), (y, x)):
            if p in i:
                a[i[p]][i[p]] += 1 / ohm
                if q in i:
                    a[i[p]][i[q]] -= 1 / ohm
    for k in range(len(known)):
        a[k][k] += 1e-12                                          # a net cut loose must not stop the sum
    a[i[skin]][-1] = 1.0
    for k in range(len(known)):                                   # solve by elimination
        t = max(range(k, len(known)), key=lambda m: abs(a[m][k])); a[k], a[t] = a[t], a[k]
        for m in range(len(known)):
            if m != k and a[m][k]:
                f = a[m][k] / a[k][k]
                a[m] = [u - f * v for u, v in zip(a[m], a[k])]
    return a[i[skin]][-1] / a[i[skin]][i[skin]]


def footprints(comps, lib):
    """Every symbol pin has a pad of the same number."""
    import pcbnew
    bad = []
    for r, (_, fp, part, _) in comps.items():
        if off_board(r):
            continue
        d, n = fp.split(":")
        f = pcbnew.FootprintLoad(f"/usr/share/kicad/footprints/{d}.pretty", n)
        if f is None:
            bad.append(f"{r}: footprint {fp} not found")
            continue
        miss = set(lib[part]) - {p.GetNumber() for p in f.Pads()}
        if miss:
            bad.append(f"{r}: pins {sorted(miss)} have no pad in {n}")
    return bad


RESULT = {}
data = load(os.path.join(HERE, "np-eeg-demo.net.xml"))
bad = check(*data) + footprints(data[0], data[1])
print(f"{len(data[0])} parts, {sum(len(v) > 1 for v in data[2].values())} nets, {sum(len(v) for v in data[2].values())} pins read")
print("current in one electrode by the bound, worst electrode; every one of the eleven is worked out")
for k in next(iter(RESULT.values())):
    s = max(RESULT, key=lambda s: RESULT[s][k][1])
    print(f"  {k}: {RESULT[s][k][0] / 1000:.0f}k, {RESULT[s][k][1]:.1f} uA ({s})")
print("\n".join("FAULT " + b for b in bad) or "No fault found")
if "--selftest" in sys.argv:
    def move(nets, node, to):
        for v in nets.values():
            if node in v:
                v.remove(node)
        nets.setdefault(to, []).append(node)
    setv = lambda c, r, v: c.__setitem__(r, (v,) + c[r][1:])
    setm = lambda c, r, m: c.__setitem__(r, c[r][:3] + (m,))
    def swap(n, x, y):
        nx, ny = (next(k for k, v in n.items() if z in v) for z in (x, y))
        move(n, x, ny); move(n, y, nx)
    trials = {"supply pin on ground": ("AVDD", lambda c, l, n: move(n, ("U1", "19"), "GND")), "select lines joined": ("CS2_N", lambda c, l, n: move(n, ("U2", "39"), "CS1_N")),
              "input left open": ("open", lambda c, l, n: move(n, ("U1", "16"), "x")), "two sites swapped": ("IN_F", lambda c, l, n: swap(n, ("U1", "16"), ("U1", "14"))),
              "wrong pin name": ("TI says", lambda c, l, n: l["ADS1299"].__setitem__("52", ("CLK", "input"))), "two outputs joined": ("more than one output", lambda c, l, n: move(n, ("U2", "47"), "DRDY1_N")),
              "L1 bead resistors are 10k": ("L1", lambda c, l, n: [setv(c, r, "10k") for r in ("R391", "R392", "R393")]), "L1 two block resistors bridged at a site": ("L1", lambda c, l, n: (setv(c, "R101", "0R"), setv(c, "R102", "0R"))),
              "L1 bias monitor on its own chain from the skin": ("L1", lambda c, l, n: move(n, ("R205", "1"), "SK_BIAS")), "L1 bias shares only one resistor": ("L1", lambda c, l, n: setv(c, "R201", "0R")),
              "L1 tails joined": ("L1", lambda c, l, n: move(n, ("R101", "1"), "MD_F3")), "L3 clamp on the skin side": ("L3", lambda c, l, n: move(n, ("D1", "1"), "SK_FP1")),
              "B1 battery on the ribbon": ("B1", lambda c, l, n: move(n, ("J4", "1"), "VBAT")), "B2 cut-off bypassed": ("B2", lambda c, l, n: move(n, ("J3", "2"), "VBAT")),
              "B2 cut-off set too high": ("B2", lambda c, l, n: setv(c, "R11", "30k")), "B2 cut-off set too low": ("B2", lambda c, l, n: setv(c, "R11", "18k")),
              "B2 loose resistor at the cut-off": ("B2", lambda c, l, n: setm(c, "R11", "RC0603FR-0720K5L")), "C1 draft C's R62, fresh cells cut off": ("C1", lambda c, l, n: setv(c, "R62", "4.7k")),
              "C1 R63 too high to switch": ("C1", lambda c, l, n: setv(c, "R63", "10k")), "C3 clamp D6 left off": ("C3", lambda c, l, n: move(n, ("D6", "1"), "x")),
              "B4 gate tied to ground, lid ignored": ("B4", lambda c, l, n: move(n, ("R60", "2"), "GND")), "B4 ribbon header at the lid": ("B4", lambda c, l, n: c.__setitem__("J1", (c["J1"][0], "Connector_IDC:IDC-Header_2x08_P2.54mm_Vertical") + c["J1"][2:])),
              "B5 push-pull plug": ("B5", lambda c, l, n: setm(c, "P1", "S42MC7-P16MFG0-927S")), "L4 two kit pins mirrored": ("L4", lambda c, l, n: swap(n, ("K1", "28"), ("K1", "25"))),
              "L5 shield footprint back": ("L5", lambda c, l, n: c.__setitem__("J4", (c["J4"][0], "Module:Arduino_UNO_R3") + c["J4"][2:])), "L6 fuse too weak for wrong cells": ("L6", lambda c, l, n: setm(c, "F1", "1206L050/15YR")),
              "L6 no fuse in the lead": ("L6", lambda c, l, n: move(n, ("F0", "2"), "BAT_CELL")), "L7 weak pull-down": ("L7", lambda c, l, n: setv(c, "R24", "100k")),
              "M1 clock pull-down gone": ("M1", lambda c, l, n: setv(c, "R27", "10M")), "W1 bias amplifier joined again": ("W1", lambda c, l, n: move(n, ("U2", "63"), "MID")),
              "W2 bias monitor behind the drive": ("W2", lambda c, l, n: move(n, ("U2", "12"), "MID")), "CAL current sense taken off the bias output": ("CAL", lambda c, l, n: move(n, ("U2", "11"), "REF_BUF")), "W3 USB socket added": ("W3", lambda c, l, n: c.__setitem__("J9", ("USB-C", "x:y", "CONN2", ""))),
              "W4 ribbon plug on the net": ("W4", lambda c, l, n: setm(c, "P1", "302-S161")), "spare pins straight to the supply": ("spare", lambda c, l, n: setv(c, "R70", "0R")),
              "M3 gate at full battery": ("M3", lambda c, l, n: setv(c, "R1", "470k")), "M4 ended part": ("M4", lambda c, l, n: setm(c, "C1", "GRM188R71E105KA12D")),
              "M6 small capacitor off its pin": ("M6", lambda c, l, n: move(n, ("C47", "1"), "DVDD"))}
    missed = 0
    for name, (word, f) in trials.items():
        c, l, n = copy.deepcopy(data)
        f(c, l, n)
        found = any(word in x for x in check(c, l, n))          # caught by the right rule, not by any rule
        missed += not found
        print(f"  self-test, {name}: {'caught' if found else 'MISSED'}")
    bad += ["self-test"] * missed
sys.exit(bool(bad))
