#!/usr/bin/env python3
"""Fault currents through the wearer, design B. Writes faults.cir (one small circuit per case) and prints the same
cases worked out by hand formula, so that two methods can be compared.

Everything that joins the box to the person is a resistor chain in the potted net plug. Electrodes and body count as
zero ohms. Resistors are taken 1 % low. The worst pattern is one electrode against the other ten."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
R = 99e3                       # one 100k resistor, 1 % low
CH = 3 * R                     # any electrode to anything in the box; the bias electrode: 2R + (2R parallel 2R)
N = 11                         # electrodes: nine sites, reference, bias
VBAT = 11.0                    # six fresh lithium cells, 1.83 V each, rounded up
VREF = 1.272                   # LP2951, highest reference of either chip version (SLVS582L 5.5)
VPRE = VREF * (1 + 100e3 * 1.001 / (30.9e3 * 0.999)) + 60e-9 * 100e3
VREG = 5.05                    # LP2985-50 new chip, 1 %
VPIN55 = 1.9                   # the converter's own charge pump above its supply (forum figure)
VDD = 2.495 * 1.005 * (1 + 4.7 * 1.01 / (10 * 0.99)) + 4e-6 * 4.7e3
others = lambda k, r=CH: r / k


# name, volts, ohms in the electrode's own branch, ohms of all the return paths, faults, limit
CASES = [
    ("one-input-on-the-supply", VREG, CH, others(10), 1),
    ("converter-fails-own-inner-supply", VREG + VPIN55, CH, others(10), 1),
    ("second-regulator-shorts-and-chips-break", VPRE + VPIN55, CH, others(10), 1),
    ("firmware-largest-test-current-held-by-supply", VREG, CH, others(10), 1),
    ("battery-on-one-line-all-others-low", VBAT, CH, others(10), 1),
    ("battery-on-every-line-but-one", VBAT, CH, others(10), 1),
    ("two-one-resistor-shorted-and-converter-fails", VPRE + VPIN55, 2 * R, others(10), 2),
    ("two-one-resistor-shorted-and-battery-on-line", VBAT, 2 * R, others(10), 2),
    ("two-both-regulators-short-and-chips-break", VBAT + VPIN55, CH, others(10), 2),
    ("two-whole-chain-bypassed-and-converter-fails", VPRE + VPIN55, 1e3, others(10), 2),
    ("two-whole-chain-bypassed-and-battery-on-line", VBAT, 1e3, others(10), 2),
]
if __name__ == "__main__":
    deck = ["* Written by faults.py. Current in the worst electrode, one circuit per case. Body at zero ohms."]
    names = []
    for i, (n, v, own, back, k) in enumerate(CASES, 1):
        deck += [f"* case {i}: {n}", f"V{i} a{i} 0 {v:.4f}", f"Ra{i} a{i} b{i} {own:.1f}", f"Rb{i} b{i} 0 {back:.1f}"]
        names.append(f"let c{i}=-v{i}#branch*1e6\nprint c{i}")
    # a full circuit: eleven chains, bias as a Y, each box end on its own source; every high/low pattern of the bias ends
    deck += ["* case 12: every branch drawn, site 1 at the battery, all else at zero", f"Vf1 f1 0 {VBAT}"]
    deck += [f"Rf{j}a {'f1' if j == 1 else '0'} g{j} {R}\nRf{j}b g{j} h{j} {R}\nRf{j}c h{j} body {R}" for j in range(1, 11)]
    deck += [f"Rba 0 y1 {R}", f"Rbb y1 y {R}", f"Rbc 0 y2 {R}", f"Rbd y2 y {R}", f"Rbe y y3 {R}", f"Rbf y3 body {R}"]
    deck += ["* case 13: the bias electrode against the rest, both of its box ends at the battery", f"Vk k0 0 {VBAT}"]
    deck += [f"Rka k0 k1 {R}", f"Rkb k1 k {R}", f"Rkc k0 k2 {R}", f"Rkd k2 k {R}", f"Rke k k3 {R}", f"Rkf k3 kb {R}", f"Rkr kb 0 {others(10)}"]
    names += ["let c12=-vf1#branch*1e6\nprint c12", "let c13=-vk#branch*1e6\nprint c13"]
    deck += [".op", ".control", "set noaskquit", "op", *names, "quit", ".endc", ".end"]
    with open(os.path.join(HERE, "faults.cir"), "w") as f:
        f.write("\n".join(deck) + "\n")
    print(f"first regulator at most {VPRE:.2f} V, digital clamp at most {VDD:.2f} V")
    worst = {1: 0, 2: 0}
    for i, (n, v, own, back, k) in enumerate(CASES, 1):
        ua = 1e6 * v / (own + back)
        print(f"FAULT c{i} {k} fault {n}: {v:.2f} V, {ua:.1f} uA, {'under' if ua < 50 else 'OVER'} 50")
        if "bypassed" not in n:
            worst[k] = max(worst[k], ua)
    print(f"bound, whatever is wrong in the box: {1e6 * VBAT / CH:.1f} uA; with one resistor shorted {1e6 * VBAT / (2 * R):.1f} uA")
    print(f"mains on the box by a defeated USB rule: 120 V {1e3 * 120 / CH:.2f} mA per electrode, {1e3 * 120 * N / CH:.1f} mA in all; "
          f"240 V {1e3 * 240 / CH:.2f} and {1e3 * 240 * N / CH:.1f} mA")
    print(f"finger on a battery contact while worn: {1e6 * VBAT * N / CH:.0f} uA through the finger, at most {1e6 * VBAT / CH:.0f} uA at each electrode")
    print(f"bias drive at full swing: {2.5 / (4 * R) * 1e6:.1f} uA peak, alternating")
    sys.exit(worst[1] > 40)
