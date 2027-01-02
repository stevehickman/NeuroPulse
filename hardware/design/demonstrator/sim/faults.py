#!/usr/bin/env python3
"""Current through the wearer, design C, and the choices it was picked from. Writes faults.cir (one circuit per case)
and prints the same cases by hand formula, so that two methods can be compared.

Bound: the highest voltage the box can hold, over one electrode's own chain. No arrangement of faults can pass it.
Pattern: that electrode against the other ten. Body and electrodes at zero ohms. Resistors 1 % low."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
R = 99e3                                  # one 100k resistor, 1 % low
LITHIUM = 1.83                            # freshest AA primary cell of 1.5 V kind (general knowledge)
LIION = 4.2                               # lithium-ion cell of AA size, full
PUMP = 1.9                                # the converter's own inner supply above its feed (forum figure, sister part)
TRIP = 2.541 * (1 + 20.5 * 1.001 / (10 * .999)) + 4e-6 * 20.5e3        # cut-off, highest (TL431B with all its heat drift, 0.1 % resistors)
TRIP_LOW = 2.438 * (1 + 20.5 * .999 / (10 * 1.001))
CLAMP = 10.0                              # D6 at a few amperes: breakdown at most 9.83 V (general knowledge for 8.0 V parts) plus a little
VBOX = TRIP + PUMP                        # the most that the cut-off lets pass, plus the pump
LIMIT = 50.0
ua = lambda v, n: 1e6 * v / (n * R)
pattern = lambda v, own, back: 1e6 * v / ((own + back / 10) * R)

# name, volts, resistors left in the worst chain, resistors in each other chain, must it stay under the limit?
CASES = [("converter-fails-good-cells", 5.05 + PUMP, 6, 6, 1), ("supply-shorts-and-breaks-chips", 4 * LITHIUM + PUMP, 6, 6, 1),
         ("anything-at-all-in-the-box", VBOX, 6, 6, 1), ("one-resistor-shorted-unseen-then-anything", VBOX, 5, 6, 1),
         ("block-flooded-and-anything", VBOX, 3, 3, 1), ("all-beads-flooded-and-anything", VBOX, 3, 3, 1),
         ("one-resistor-shorted-unseen-then-the-other-place-floods", VBOX, 2, 3, 1),
         ("lithium-ion-cells-cut-off-dead", 4 * LIION + PUMP, 6, 6, 1), ("lithium-ion-cells-cut-off-dead-one-resistor-shorted", 4 * LIION + PUMP, 5, 6, 1),
         ("lithium-ion-cells-cut-off-dead-one-place-flooded", 4 * LIION + PUMP, 3, 3, 0),
         ("lithium-ion-cells-one-place-flooded-raw-cell-contact-on-a-line", 4 * LIION, 3, 3, 0), ("lithium-ion-cells-clamped-by-D6-one-place-flooded", CLAMP + PUMP, 3, 3, 1),
         ("plug-cable-worn-and-wet-1k-to-skin-then-anything", VBOX, 1e3 / R, 6, 0), ("plug-cable-worn-and-wet-100k-to-skin-then-anything", VBOX, 100e3 / R, 6, 0),
         ("plug-cable-worn-and-wet-healthy-box-half-supply-through-the-bias-electrode", 2.6, 6, 1e-6, 1), ("block-and-bead-both-flooded-1k-left", VBOX, 1e3 / R, 1e3 / R, 0)]
# choices: name, cells, resistors in a chain, of these behind the smaller seal, pump, cut-off fitted
CHOICES = [("B: six cells, 3 in one block", 6, 3, 0), ("six cells, 4, two seals", 6, 4, 2), ("four cells, 3 in one block", 4, 3, 0), ("four cells, 4, two seals", 4, 4, 2),
           ("four cells, 5, seals of 2 and 3", 4, 5, 2), ("C: four cells, 6, two seals", 4, 6, 3)]
if __name__ == "__main__":
    deck, names = ["* Written by faults.py. Current in the worst electrode, one circuit per case. Body at zero ohms."], []
    bad = False
    for i, (n, v, own, back, must) in enumerate(CASES, 1):
        deck += [f"* case {i}: {n}", f"V{i} a{i} 0 {v:.4f}", f"Ra{i} a{i} b{i} {own * R:.1f}"] + [f"Rb{i}x{k} b{i} 0 {back * R:.1f}" for k in range(10)]
        names.append(f"let c{i}=-v{i}#branch*1e6\nprint c{i}")
        b = ua(v, own)
        bad |= bool(must and b >= LIMIT)
        print(f"FAULT c{i} {n}: {v:.2f} V, pattern {pattern(v, own, back):.1f}, bound {b:.1f} uA, {'under' if b < LIMIT else 'OVER'} 50")
    # the bias electrode in full: 3 beads, 2 shared, then two branches of 2, both ends high; it must equal the six of a site
    deck += [f"Vk k0 0 {VBOX:.4f}", f"Rk1 k0 k1 {2 * R}", f"Rk2 k0 k1 {2 * R}", f"Rk3 k1 kb {5 * R}", "Rk4 kb 0 1m", ".op", ".control", "set noaskquit", "op", *names,
             "let bias=-vk#branch*1e6", "print bias", "quit", ".endc", ".end"]
    with open(os.path.join(HERE, "faults.cir"), "w") as f:
        f.write("\n".join(deck) + "\n")
    print(f"cut-off opens between {TRIP_LOW:.2f} and {TRIP:.2f} V; four fresh lithium primaries {4 * LITHIUM:.2f} V; bound voltage {VBOX:.2f} V")
    print(f"mains on the box, case cut open: 120 V {120e3 / (6 * R):.2f} mA per electrode, {11 * 120e3 / (6 * R):.1f} in all; 240 V {240e3 / (6 * R):.2f} and {11 * 240e3 / (6 * R):.1f} mA")
    print(f"finger on a cell contact while worn: {11 * ua(4 * LITHIUM, 6):.0f} uA through the finger")
    for v, r in ((4 * LIION, .5), (4 * LIION, 1.0), (4 * 3.0, .5)):          # cells, fuse 0.13, leads; 0.085 inside D6. F0 melts at 0.256 A2s (distributor figure)
        i = (v - 9.83) / (r + .085)
        print(f"D6 and F0 with lithium-ion cells at {v:.1f} V, {r} ohm of cells and lead: {i:.1f} A, F0 opens in about {256 / i ** 2:.0f} ms, D6 takes {i * CLAMP * .256 / i ** 2:.2f} J")
    print("CHOICE name; volts with pump; any event; after one hidden short; one seal flooded; flooded after a hidden short; lithium-ion with no cut-off")
    for n, cells, k, seal in CHOICES:
        v, w = cells * LITHIUM + PUMP, cells * LIION + PUMP
        fl = f"{ua(v, seal):.0f}" if seal else "no limit"
        fh = (f"{ua(v, seal - 1):.0f}" if seal > 1 else "no limit")
        print(f"CHOICE {n}; {v:.1f}; {ua(v, k):.1f}; {ua(v, k - 1):.1f}; {fl}; {fh}; {ua(w, k):.0f}")
    sys.exit(bad)
