#!/usr/bin/env python3
"""Reads contact.log. How wrong is a contact reading, when the current is measured in the same moment (sense)?
Zero is stored once at 0 ohm in the electrode's place: k0 = reading / sense. Then electrode = R x (k / k0 - 1)."""
import math
import re

R = {"site": 301.0, "ref": 301.0, "bias": 200.0}                 # kohm in the path before the electrode
text = open("contact.log").read()
rows = re.findall(r"CASE (\w+) electrode (\S+) ohm (\S+) Hz body (50p|1n)\n\w+ = ([\d.]+e[+-]\d\d)\nsense = ([\d.]+e[+-]\d\d)", text)
kohm = {"1": 0.0, "5k": 5.0, "10k": 10.0, "20k": 20.0, "100k": 100.0, "1meg": 1000.0}
k = {(p, z, f, b): float(v) / float(s) for p, z, f, b, v, s in rows}
worst = {}
for f in ("7.8125", "31.25"):
    for p in R:
        out = []
        for z in ("5k", "10k", "20k", "100k"):
            # zero stored at one body capacitance, used at the other: the worst mix
            got = [R[p] * (k[p, z, f, b] / k[p, "1", f, c] - 1) for b in ("50p", "1n") for c in ("50p", "1n")]
            out.append(f"{z} reads {min(got):.1f} to {max(got):.1f}k")
            if z == "10k":
                worst[f] = max(worst.get(f, 0), max(abs(g - 10) for g in got))
        print(f"CONTACT {f} Hz, {p}:", "; ".join(out))
    print(f"CONTACT {f} Hz: the body's own capacitance moves a 10k reading by at most {worst[f]:.1f}k")

# Error budget at 7.8 Hz for 10k behind 301k, in kohm. Shares marked J are judgement.
ppm, dT = 200, 20                      # maker's class for the plug resistors (to be checked); room to body side, J
parts = {"plug resistors drift apart with heat (two at opposite ends of 200 ppm/K, 20 K)": 301 * 2 * ppm * dT * 1e-6,
         "body capacitance": worst["7.8125"], "stored zero, 0.2 % (J)": 301 * .002, "noise and EEG at the test frequency, 3 uV (J)": 3 / 6.0}
for n, v in parts.items():
    print(f"CONTACT error, {n}: {v:.1f}k")
tot, rss = sum(parts.values()), math.sqrt(sum(v * v for v in parts.values()))
print(f"CONTACT error on 10k, all against us {tot:.1f}k, combined as squares {rss:.1f}k")
print(f"CONTACT a resistive electrode may be called good up to a reading of {10 - tot:.1f}k")
print(f"CONTACT if the electrode may lag by 45 degrees: {10 * math.cos(math.radians(45)) - tot:.1f}k")
print(f"CONTACT without sense: data sheet +-20 % gives +-{311 * .2:.0f}k; every 1 % of drift since a bench calibration gives {3.11:.1f}k")
