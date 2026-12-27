#!/usr/bin/env python3
"""Net sizes: strap lengths between electrode sites on a sphere of the head's circumference, and the drawings.
Site angles are the usual spherical ones for the 10-20 system: angle down from the crown, then round from the front.
A sphere is a simplification: a real head is longer than wide. The straps stretch, and each site is checked by tape."""
import csv
import math
import os

HERE = os.path.dirname(os.path.abspath(__file__))
FIG = os.path.join(HERE, "..", "figures")
S = {"Fp1": (92, -18), "Fpz": (92, 0), "Fp2": (92, 18), "F3": (60, -39), "F4": (60, 39), "FCz": (23, 0), "Cz": (0, 0), "C3": (46, -90), "C4": (46, 90),
     "P3": (60, -141), "P4": (60, 141), "Oz": (92, 180), "EarL": (100, -90), "EarR": (100, 90), "Pz": (46, 180), "Bias": (104, 114)}
ELECTRODES = ["Fp1", "Fp2", "F3", "F4", "FCz", "C3", "C4", "P3", "P4", "Oz", "Bias"]      # Fpz, Cz and Pz only join straps
HOLDER, LEAST_SKIN = 22, 20      # holder width, and least bare skin wanted between two holders, mm
STRUTS = [("Fpz", "Fp1"), ("Fpz", "FCz"), ("FCz", "Cz"), ("Cz", "Pz"), ("Pz", "Oz"), ("Fp1", "F3"), ("F3", "FCz"), ("F3", "C3"), ("C3", "Cz"), ("C3", "P3"), ("P3", "Pz"),
          ("P3", "Oz"), ("C3", "EarL"), ("Fp1", "EarL"), ("Oz", "EarL"), ("Bias", "EarR")]
SIZES = [("Small", 520, 551), ("Medium", 551, 585), ("Large", 585, 620)]


def vec(n):
    t, p = map(math.radians, S[n])
    return math.sin(t) * math.sin(p), math.sin(t) * math.cos(p), math.cos(t)


def arc(a, b, c):
    d = sum(x * y for x, y in zip(vec(a), vec(b)))
    return c / (2 * math.pi) * math.acos(max(-1, min(1, d)))


with open(os.path.join(HERE, "strap-lengths.csv"), "w", newline="") as f:
    w = csv.writer(f, lineterminator="\n")
    w.writerow(["From", "To", "Mirror strap too"] + [f"{n}: cut length between site centres, mm" for n, _, _ in SIZES])
    for a, b in STRUTS:
        mirror = "yes" if "Bias" not in (a, b) and any(x in S and S[x][1] not in (0, 180) for x in (a, b)) else "no"
        w.writerow([a, b, mirror] + [round(arc(a, b, lo)) for _, lo, _ in SIZES])
for n, lo, hi in SIZES:
    print(n, lo, hi, f"stretch at the top {100 * (hi / lo - 1):.1f} %")
d, a, b = min((arc(a, b, SIZES[0][1]), a, b) for a in ELECTRODES for b in ELECTRODES if a < b)
print(f"closest electrodes, small size: {a} to {b}, {d:.0f} mm between middles, {d - HOLDER:.0f} mm of skin between holders")
if d - HOLDER < LEAST_SKIN:
    raise SystemExit("holders too near each other: a salt-water bridge is likely")


STY = '<style>text{font:13px sans-serif;fill:#1b1f24}.s{font-size:11px;fill:#4a5260}.h{font-size:16px;font-weight:bold}</style>'


def svg(name, w, h, body):
    with open(os.path.join(FIG, name), "w") as f:
        f.write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {w} {h}" width="{w}" height="{h}">{STY}<rect width="{w}" height="{h}" fill="#fff"/>{body}</svg>\n')


def T(x, y, t, c="", a="start"):
    return f'<text x="{x}" y="{y}" class="{c}" text-anchor="{a}">{t}</text>'


# ------------------------------------------------ net, seen from above, flattened
def flat(n):
    t, p = S[n]
    r = 2.35 * t
    return 330 + r * math.sin(math.radians(p)), 300 - r * math.cos(math.radians(p))


b = T(20, 28, "Electrode net, seen from above and laid flat. Front of the head at the top.", "h")
b += '<path d="M318 78 L330 60 L342 78" fill="none" stroke="#8a93a0" stroke-width="2"/>' + T(348, 68, "nose", "s")
b += '<circle cx="330" cy="300" r="216.2" fill="#f4f6f8" stroke="#c4cad2"/>'
both = STRUTS + [tuple({"Fp1": "Fp2", "F3": "F4", "C3": "C4", "P3": "P4", "EarL": "EarR"}.get(x, x) for x in s) for s in STRUTS if "Bias" not in s]
for a, c in both:
    if "Bias" in (a, c):
        continue
    (x1, y1), (x2, y2) = flat(a), flat(c)
    if "Ear" in a + c and ("Fp" in a + c or "Oz" in a + c):
        sw = 1 if ("L" in a + c) == ("Oz" in a + c) else 0
        side = "L" in c
        r = 235
        f1 = 1 if (("Fp" in a) != side) else 0
        b += f'<path d="M{x1:.0f} {y1:.0f} A{r} {r} 0 0 {f1} {x2:.0f} {y2:.0f}" fill="none" stroke="#7aa6c2" stroke-width="7" stroke-linecap="round"/>'
    else:
        b += f'<line x1="{x1:.0f}" y1="{y1:.0f}" x2="{x2:.0f}" y2="{y2:.0f}" stroke="#7aa6c2" stroke-width="7" stroke-linecap="round"/>'
for n in S:
    x, y = flat(n)
    if n in ("Cz", "Pz", "Fpz"):
        b += f'<circle cx="{x:.0f}" cy="{y:.0f}" r="6" fill="#7aa6c2"/>'
    elif "Ear" in n:
        b += f'<rect x="{x - 9:.0f}" y="{y - 16:.0f}" width="18" height="32" rx="6" fill="#dfe5ea" stroke="#4a5260"/>'
        b += T(x + (-16 if "L" in n else 16), y + 40, "ear tab", "s", "end" if "L" in n else "start")
    else:
        k = {"FCz": "#d08a1d", "Bias": "#7a4fa3"}.get(n, "#1f6f8b")
        nm = {"FCz": "REF", "Bias": "BIAS"}.get(n, n)
        b += f'<circle cx="{x:.0f}" cy="{y:.0f}" r="19" fill="{k}"/><text x="{x:.0f}" y="{y + 4:.0f}" text-anchor="middle" style="fill:#fff;font-size:12px;font-weight:bold">{nm}</text>'
b += '<path d="M330 535 C330 575 360 590 400 592" fill="none" stroke="#333" stroke-width="6"/>' + T(408, 597, "one bundle, 600 mm, then beads, block and plug: see chain.svg", "s")
x = 640
for i, (k, t) in enumerate((("#1f6f8b", "Nine recording sites"), ("#d08a1d", "Reference, at FCz"), ("#7a4fa3", "Body bias, on bare skin behind the right ear"))):
    b += f'<circle cx="{x}" cy="{110 + i * 28}" r="9" fill="{k}"/>' + T(x + 18, 115 + i * 28, t)
b += f'<line x1="{x - 9}" y1="198" x2="{x + 9}" y2="198" stroke="#7aa6c2" stroke-width="7"/>' + T(x + 18, 203, "Soft elastic strap, 10 mm")
b += T(x - 9, 250, "Sizes, head circumference in mm")
for i, (n, lo, hi) in enumerate(SIZES):
    b += T(x - 9, 274 + i * 21, f"{n}: {lo} to {hi}")
b += T(x - 9, 350, "Leads run along the straps and never", "s") + T(x - 9, 366, "make a closed loop round the head.", "s")
b += T(x - 9, 392, "No metal can be touched from outside.", "s")
svg("net-top.svg", 960, 620, b)

# ------------------------------------------------ electrode, section, 16 px per mm
k, cx, cy = 16, 330, 210
b = T(20, 28, "Electrode and soft holder, cut through the middle. Sizes in mm.", "h")


def R(x1, y1, x2, y2, fill, st="#333"):   # y up from the skin
    return f'<rect x="{cx + x1 * k}" y="{cy - y2 * k}" width="{(x2 - x1) * k}" height="{(y2 - y1) * k}" fill="{fill}" stroke="{st}"/>'


b += R(-11, 0.4, 11, 4.0, "#cfe3ec") + R(-6.5, 0.4, 6.5, 3.4, "#9aa1a9") + R(-3, 0.4, 3, 3.4, "#fbe7a6", "none") + R(-3, 0, 3, 0.9, "#fbe7a6", "none") + R(-2.2, 4.0, 2.2, 4.01, "#fff")
b += f'<path d="M{cx + 6.5 * k} {cy - 2.4 * k} L{cx + 15 * k} {cy - 2.4 * k}" stroke="#b5481f" stroke-width="4"/>'
b += f'<rect x="{cx - 14 * k}" y="{cy}" width="{28 * k}" height="26" fill="#f1d9c8"/>' + T(cx - 13.5 * k, cy + 18, "skin")
b += f'<rect x="{cx - 13 * k}" y="{cy - 5.0 * k}" width="{26 * k}" height="{1.0 * k}" fill="#7aa6c2"/>'


def note(x1, y1, x2, y2, t, anchor="start"):
    return f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#4a5260"/>' + T(x2 + (4 if anchor == "start" else -4), y2 + 4, t, "", anchor)


b += note(cx + 9 * k, cy - 4.5 * k, 610, 112, "Elastic strap, sewn on, 1.0")
b += note(cx + 9 * k, cy - 1.2 * k, 610, 205, "Silicone holder, 30 Shore A, 22 wide")
b += note(cx + 14 * k, cy - 2.4 * k, 610, 160, "Insulated lead, moulded in, never at the edge")
b += note(cx - 5 * k, cy - 2 * k, 95, 100, "Sintered silver ring, 13 outside, 6 inside, 3 high")
b += note(cx, cy - .5 * k, 210, 285, "Sponge, wet with salt water, 6 wide")
b += f'<line x1="75" x2="75" y1="{cy}" y2="{cy - 4 * k}" stroke="#333"/><line x1="68" x2="82" y1="{cy}" y2="{cy}" stroke="#333"/><line x1="68" x2="82" y1="{cy - 4 * k}" y2="{cy - 4 * k}" stroke="#333"/>' + T(30, cy - 28, "4.0")
b += T(20, 325, "Ring sizes are a working choice near the thin rings on sale (3 to 3.8 mm high). Set them from the ring bought, before cutting the mould.", "s")
svg("electrode.svg", 900, 345, b)

# ------------------------------------------------ case, cut from the side
b = T(20, 28, "Box, cut from the side: no USB opening, and no way to open it with the net in", "h")
for i, worn in enumerate((True, False)):
    x = 40 + i * 470
    up = 0 if worn else 58
    b += T(x, 58, "Closed. Net in: worn" if worn else "Open for cells or programming: socket gone, battery cut")
    b += f'<path d="M{x} 210 V340 H{x + 400} V210" fill="none" stroke="#333" stroke-width="5"/>'
    b += f'<rect x="{x - 4}" y="{198 - up}" width="408" height="10" fill="#cfd6dc" stroke="#333"/>'
    b += f'<rect x="{x + 95}" y="{186 - up}" width="50" height="34" fill="#1f6f8b"/><rect x="{x + 50}" y="{220 - up}" width="140" height="7" fill="#5b8c3a"/>'      # socket on the lid board
    b += "".join(f'<rect x="{x + q}" y="{227 - up}" width="4" height="30" fill="#8a93a0"/>' for q in (62, 72, 105, 115, 125, 135))                                    # its pins
    b += "".join(f'<rect x="{x + q}" y="{206 - up}" width="7" height="14" fill="#b9c2ca" stroke="#333"/>' for q in (52, 180))                                             # posts
    b += f'<rect x="{x + 100}" y="250" width="44" height="22" fill="#555"/><rect x="{x + 57}" y="250" width="24" height="22" fill="#b5481f"/><rect x="{x + 20}" y="272" width="185" height="7" fill="#5b8c3a"/>'
    b += T(x + 25, 297, "our board", "s")
    b += f'<rect x="{x + 225}" y="272" width="70" height="7" fill="#c9732b"/><rect x="{x + 285}" y="262" width="14" height="10" fill="#333"/>' + T(x + 222, 297, "kit, USB inside", "s")
    b += f'<line x1="{x + 308}" y1="212" x2="{x + 308}" y2="338" stroke="#333" stroke-width="4"/><rect x="{x + 322}" y="250" width="66" height="60" rx="8" fill="#f0f7ec" stroke="#5b8c3a"/>' + T(x + 355, 285, "4 cells", "s", "middle")
    if worn:
        b += f'<rect x="{x + 100}" y="122" width="40" height="66" rx="6" fill="#7a4fa3" stroke="#333"/><path d="M{x + 120} 122 C{x + 120} 95 {x + 60} 100 {x + 20} 78" fill="none" stroke="#333" stroke-width="5"/>'
        b += T(x + 152, 140, "Light plug, held by the socket only.", "s") + T(x + 152, 156, "It pulls out if the net catches.", "s")
    else:
        b += T(x + 215, 172, "One rigid board in the lid holds socket", "s") + T(x + 215, 188, "and pins. No wire, no ribbon.", "s") + T(x + 150, 236, "Nothing left to plug a net into.", "s")
b += '<rect x="40" y="360" width="14" height="14" fill="#b5481f"/>' + T(62, 373, "lid link: no lid, no power", "s") + T(240, 373, "The cells have their own dry space behind a wall with a sealing strip. Drawn to explain, not to scale.", "s")
svg("case-lid.svg", 930, 390, b)

# ------------------------------------------------ block diagram
def B(x, y, w, h, t, sub=(), f="#eef4f7", st="#1f6f8b"):
    o = f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="6" fill="{f}" stroke="{st}" stroke-width="1.6"/>' + f'<text x="{x + w / 2}" y="{y + 21}" text-anchor="middle" style="font-weight:bold">{t}</text>'
    return o + "".join(T(x + w / 2, y + 39 + 15 * i, s, "s", "middle") for i, s in enumerate(sub))


def A(x1, y1, x2, y2, t="", dy=-7, dash="", both=False):
    m = (x1 + x2) / 2
    return (f'<line x1="{x1}" y1="{y1}" x2="{x2}" y2="{y2}" stroke="#333" stroke-width="1.8" marker-end="url(#a)" {"marker-start=" + chr(34) + "url(#a)" + chr(34) if both else ""} {dash}/>'
            + (T(m, (y1 + y2) / 2 + dy, t, "s", "middle") if t else ""))


b = '<defs><marker id="a" viewBox="0 0 10 10" refX="9" refY="5" markerWidth="7" markerHeight="7" orient="auto-start-reverse"><path d="M0 0L10 5L0 10z" fill="#333"/></marker></defs>'
b += T(20, 28, "EEG demonstrator", "h")
b += f'<rect x="200" y="52" width="620" height="330" rx="12" fill="#fafbfc" stroke="#8a93a0" stroke-dasharray="6 4"/>' + T(212, 72, "Plastic case, worn at the waist or upper back. No opening for a charger or for USB.", "s")
b += B(20, 115, 130, 140, "Soft net", ("9 sites", "reference", "body bias", "", "600 k in every line,", "in two sealed places"))
b += B(225, 95, 150, 180, "Clamps, filters", ("reference buffer", "guard on the board", "screen can", "", "Our board"))
b += B(425, 95, 140, 70, "Converter 1", ("8 sites", "makes the clock")) + B(425, 195, 140, 80, "Converter 2", ("Oz, reference, bias,", "test current"))
b += B(630, 110, 165, 150, "Radio kit", ("NUCLEO-WBA55CG", "reads, numbers,", "encrypts, sends", "", "Bought board"), "#fdf3e7", "#c9732b")
b += B(225, 310, 150, 56, "4 AA cells", ("alkaline",), "#f0f7ec", "#5b8c3a") + B(425, 310, 140, 56, "Fuses, cut-off", ("lid link, 5 V, 3.3 V",), "#f0f7ec", "#5b8c3a")
b += B(900, 110, 170, 150, "Our app", ("Mac laptop on battery", "live trace, contact,", "gaps shown, recording", "sealed on disk"))
b += A(150, 170, 225, 170) + A(225, 222, 150, 222) + T(187, 162, "in", "s", "middle") + T(187, 238, "mid-supply", "s", "middle")
b += A(375, 130, 425, 130) + A(375, 225, 425, 225) + A(425, 258, 375, 258) + A(495, 165, 495, 195) + T(502, 184, "clock", "s") + A(565, 130, 630, 150) + A(565, 235, 630, 215)
b += A(795, 185, 900, 185, "Bluetooth", -9, 'stroke-dasharray="7 5"', True) + T(847, 203, "encrypted twice", "s", "middle")
b += A(375, 338, 425, 338) + A(495, 310, 495, 275) + A(565, 338, 710, 338) + A(710, 338, 710, 260) + T(640, 330, "3.3 V to the kit", "s", "middle")
svg("block.svg", 1090, 400, b)

# ------------------------------------------------ the chain of resistors
b = T(20, 28, "From skin to box: six resistors in every lead, in two places that are sealed apart. Not to scale.", "h")
for i, n in enumerate(("site 1", "site 2", "...", "bias")):
    y = 90 + 46 * i
    b += f'<path d="M80 {y} H250 M370 {y} C450 {y} 470 {y + 70} 520 {y + 70} C570 {y + 70} 570 {130 + 18 * i} 640 {130 + 18 * i}" fill="none" stroke="#333" stroke-width="3"/>'
    b += f'<circle cx="70" cy="{y}" r="11" fill="{"#7a4fa3" if n == "bias" else "#1f6f8b"}"/>' + T(52, y + 4, n, "s", "end")
    b += f'<rect x="250" y="{y - 13}" width="120" height="26" rx="12" fill="#fbe7a6" stroke="#333"/>' + "".join(f'<rect x="{268 + 30 * j}" y="{y - 5}" width="22" height="10" fill="#333"/>' for j in range(3))
b += '<rect x="640" y="100" width="150" height="120" rx="10" fill="#fbe7a6" stroke="#333"/>' + "".join(f'<rect x="{662 + 38 * j}" y="{125 + 18 * i}" width="26" height="9" fill="#333"/>' for i in range(4) for j in range(3))
b += '<rect x="628" y="88" width="296" height="144" rx="16" fill="none" stroke="#b5481f" stroke-width="3" stroke-dasharray="8 4"/><path d="M790 160 H850" stroke="#333" stroke-width="6"/><rect x="850" y="143" width="66" height="34" rx="6" fill="#7a4fa3"/><rect x="930" y="125" width="110" height="80" rx="8" fill="#cfd6dc" stroke="#333"/>' + T(985, 170, "box", "", "middle")
b += T(310, 60, "11 beads, one for each lead", "", "middle") + T(310, 270, "3 x 100 k, epoxy, own tube", "s", "middle") + T(715, 76, "One block, 3 x 100 k for each lead", "", "middle") + T(776, 250, "block, 60 mm of cable and plug rear: ONE sealed cover, clipped to the clothes", "s", "middle")
b += T(883, 200, "plug,", "s", "middle") + T(883, 215, "pulls out", "s", "middle") + T(505, 326, "150 mm of tail: a loop that sheds drops, clipped so that it cannot swing", "s", "middle") + T(820, 140, "60 mm", "s", "middle")
b += T(20, 360, "Worst current in one electrode, box at 9.7 V: all sound 16 microamps; every bead or the whole block full of salt water 33; one resistor shorted unseen as well 49. Limit 50.")
b += T(20, 382, "Not covered: both places full of salt water, or the cover worn and wet at the cable, and then a box fault. The cover is the third seal.")
svg("chain.svg", 1060, 400, b)
