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
for i, n in enumerate(("IN_OZ", "REF_MON", "BIAS_MON", "REF_BUF", "AVDD", "AVDD", "AVDD", "AVDD")):
    MUST[("U2", f"IN{i + 1}P")], MUST[("U2", f"IN{i + 1}N")] = n, "REF_BUF" if i < 4 else "AVDD"
CAPS = {"VREFP": 10e-6, "VCAP1": 100e-6, "VCAP2": 1e-6, "VCAP3": 1.1e-6, "VCAP4": 1e-6}   # least total, SBAS499C section 6
OPEN = {"U1": {"17", "18", "60", "27", "29", "64", "61", "63"}, "U2": {"17", "18", "60", "27", "29", "64"}, "J1": {"15"},
        "J4": {"1", "2", "3", "5", "14", "24", "15", "16", "17", "18", "30", "31", "32"}, "D1": {"6", "7", "9", "10"}, "D2": {"6", "7", "9", "10"}, "D3": {"6", "7", "9", "10"}}
SKIN = {f"EEG_{s}": 99.8e3 for s in SITES + ["OZ"]} | {"EEG_REF": 9.98e3, "EEG_BIAS": 99.8e3, "EEG_GUARD": 100e3}


def number(v):
    m = re.match(r"([\d.]+)\s*([pnumkMR]?)", v)
    return float(m[1]) * {"p": 1e-12, "n": 1e-9, "u": 1e-6, "m": 1e-3, "k": 1e3, "M": 1e6}.get(m[2], 1)


def load(path):
    root = ET.parse(path).getroot()
    comps = {c.get("ref"): (c.findtext("value"), c.findtext("footprint"), c.find("libsource").get("part")) for c in root.find("components")}
    lib = {p.get("part"): {q.get("num"): (q.get("name"), q.get("type")) for q in p.find("pins")} for p in root.find("libparts")}
    nets = {}
    for n in root.find("nets"):
        nets[n.get("name").lstrip("/")] = [(x.get("ref"), x.get("pin")) for x in n.findall("node")]
    return comps, lib, nets


def check(comps, lib, nets):
    bad = []
    where = {node: n for n, nodes in nets.items() for node in nodes}
    pin = {(r, p): v for r, (_, _, part) in comps.items() for p, v in lib[part].items()}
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
    # 4. least series resistance from skin to anything that is not a resistor, capacitor or clamp
    ends = {}
    for n, nodes in nets.items():
        for r, p in nodes:
            if comps[r][2] == "R":
                ends.setdefault(r, []).append(n)
    for skin, least in SKIN.items():
        best, todo = {skin: 0.0}, [skin]
        while todo:
            n = todo.pop(0)
            for r, ee in ends.items():
                if n in ee and len(ee) == 2:
                    other = ee[0] if ee[1] == n else ee[1]
                    d = best[n] + number(comps[r][0])
                    if d < best.get(other, 1e18) and other not in ("GND", "AVDD", "DVDD"):
                        best[other] = d; todo.append(other)
        reach = [(d, n, r) for n, d in best.items() for r, _ in nets[n] if comps[r][2] in ("ADS1299", "OPA388", "LP2985", "NUCLEO_ARDUINO")]
        low = min(reach) if reach else (1e18, "", "")
        if low[0] < least * 0.999:
            bad.append(f"{skin}: only {low[0]:.0f} ohm to {low[2]} on {low[1]}, plan {least:.0f}")
        RESULT[skin] = low
        if skin in ("GND", "AVDD") or any(comps[r][2] not in ("R", "TPD4E05U06", "NET_SOCKET") for r, _ in nets[skin]):
            bad.append(f"{skin}: something other than a resistor, clamp or the socket is on the skin side")
    return bad


def footprints(comps, lib):
    """Every symbol pin has a pad of the same number."""
    import pcbnew
    bad = []
    for r, (_, fp, part) in comps.items():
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
for k, (d, n, r) in RESULT.items():
    print(f"  {k}: {d / 1000:.2f} k to {r}")
print("\n".join("FAULT " + b for b in bad) or "No fault found")
if "--selftest" in sys.argv:
    def move(nets, node, to):
        for v in nets.values():
            if node in v:
                v.remove(node)
        nets.setdefault(to, []).append(node)
    trials = {"supply pin on ground": lambda c, l, n: move(n, ("U1", "19"), "GND"), "select lines joined": lambda c, l, n: move(n, ("U2", "39"), "CS1_N"),
              "site resistor bridged": lambda c, l, n: c.__setitem__("R26", ("0R",) + c["R26"][1:]), "bias pin straight to skin": lambda c, l, n: move(n, ("U2", "63"), "EEG_BIAS"),
              "input left open": lambda c, l, n: move(n, ("U1", "16"), "x"), "two sites swapped": lambda c, l, n: (move(n, ("U1", "16"), "IN_F3"), move(n, ("U1", "14"), "IN_FP1")),
              "wrong pin name": lambda c, l, n: l["ADS1299"].__setitem__("52", ("CLK", "input")), "two outputs joined": lambda c, l, n: move(n, ("U2", "47"), "DRDY1_N")}
    missed = 0
    for name, f in trials.items():
        c, l, n = copy.deepcopy(data)
        f(c, l, n)
        found = check(c, l, n)
        missed += not found
        print(f"  self-test, {name}: {'caught' if found else 'MISSED'}")
    bad += ["self-test"] * missed
sys.exit(bool(bad))
