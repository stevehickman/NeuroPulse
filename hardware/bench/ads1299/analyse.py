#!/usr/bin/env python3
"""Noise and tones in bench recordings. Standard library only.

  python analyse.py RECORDING [REPEAT ...] [--control CONTROL]

Noise is referred to the input, in microvolts. With a control, a frequency is "above 3 sigma"
when its power exceeds the control's mean by 3 sigma (NP-EMC-SMPS-001 section 4.5). Several
hundred frequencies are tested on each channel, so a few pass by chance, and repeats that share
one control can share a chance hit. So each is labelled:

  tone      also above the upper limit, the largest amplitude 3 sigma allows at any frequency
  possible  above 3 sigma at its own frequency only: record both conditions again

With repeats, only a frequency present in all of them is listed. No number is a pass or a fail.
"""
import argparse
import cmath
import csv
import json
import math
import os
import sys

N = 1024                        # samples per spectrum: 0.49 Hz per bin at 500 samples/s
SKIP = 3                        # bins next to 0 Hz, which hold the offset
PASSBAND = 0.262                # -3 dB at 131 Hz for 500 samples/s (SBAS499C p. 17)


def fft(x):
    n = len(x)
    if n == 1:
        return x
    even, odd = fft(x[0::2]), fft(x[1::2])
    out = [0j] * n
    for k in range(n // 2):
        t = cmath.exp(-2j * math.pi * k / n) * odd[k]
        out[k], out[k + n // 2] = even[k] + t, even[k] - t
    return out


WINDOW = [0.5 - 0.5 * math.cos(2 * math.pi * i / N) for i in range(N)]


def segments(uv):
    """Per block of N samples: the squared peak amplitude of each frequency, in uV^2."""
    out = []
    for s in range(0, len(uv) - N + 1, N):
        block = uv[s:s + N]
        mean = sum(block) / N
        spec = fft([complex((v - mean) * w) for v, w in zip(block, WINDOW)])
        out.append([(4 * abs(spec[k]) / N) ** 2 for k in range(N // 2)])
    return out


def stats(segs, k):
    v = [s[k] for s in segs]
    m = sum(v) / len(v)
    return m, math.sqrt(sum((x - m) ** 2 for x in v) / (len(v) - 1))


def tones(rec, ctl):
    """({bin: peak uV}, upper limit in peak uV) for one channel."""
    found, limit = {}, 0.0
    for k in range(SKIP, int(PASSBAND * N) + 1):
        m, sd = stats(ctl, k)
        margin = 3 * sd * math.sqrt(1 / len(ctl) + 1 / len(rec))
        excess = sum(s[k] for s in rec) / len(rec) - m
        if excess >= margin:
            found[k] = math.sqrt(excess)
        limit = max(limit, math.sqrt(margin))
    return found, limit


def noise(uv):
    m = sum(uv) / len(uv)
    return math.sqrt(sum((v - m) ** 2 for v in uv) / len(uv)), max(uv) - min(uv)


def load(path):
    with open(os.path.join(path, "meta.json")) as f:
        meta = json.load(f)
    if meta["faults"]:
        raise SystemExit("%s is not usable: %s" % (path, "; ".join(meta["faults"])))
    with open(os.path.join(path, "raw.csv"), newline="") as f:
        rows = list(csv.reader(f))[1:]
    chans = [[int(r[3 + c]) * meta["uv_per_code"] for r in rows] for c in range(8)]
    if len(rows) < 8 * N:
        raise SystemExit("%s is too short: %d samples, %d needed" % (path, len(rows), 8 * N))
    return meta, chans


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("recording", nargs="+")
    ap.add_argument("--control")
    a = ap.parse_args(argv)
    recs = [load(p) for p in a.recording]
    ctl = load(a.control) if a.control else None
    for m, _ in recs[1:] + ([ctl] if ctl else []):
        if (m["fclk_hz"], m["mode"]) != (recs[0][0]["fclk_hz"], recs[0][0]["mode"]):
            raise SystemExit("the recordings differ in clock or input mode, so they cannot be compared")
    rate = recs[0][0]["rate_hz"]
    for c in range(8):
        for path, (_, ch) in zip(a.recording, recs):
            print("ch%d  %-24s %.3f uV RMS  %.2f uVpp" % ((c + 1, os.path.basename(os.path.normpath(path))) + noise(ch[c])))
        if not ctl:
            continue
        base = segments(ctl[1][c])
        got = [tones(segments(ch[c]), base) for _, ch in recs]
        common = set(got[0][0]).intersection(*(g[0] for g in got[1:]))
        limit = max(g[1] for g in got)
        for k in sorted(common):
            amp = min(g[0][k] for g in got)
            print("ch%d    %-8s %7.2f Hz  %.3f uV peak" % (c + 1, "tone" if amp > limit else "possible", k * rate / N, amp))
        print("ch%d    upper limit elsewhere %.3f uV peak" % (c + 1, limit))
    if ctl and len(recs) == 1:
        print("One recording only: record the condition again before believing a tone.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
