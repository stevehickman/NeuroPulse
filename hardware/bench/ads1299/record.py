#!/usr/bin/env python3
"""Record raw ADS1299 samples from the bench reader. Needs pyserial.

  python record.py PORT OUTDIR --mode short --fclk 2048000 --seconds 60 --set supply=internal --set load=L1

Writes OUTDIR/raw.csv (codes, not microvolts) and OUTDIR/meta.json. A recording with a fault is
kept, marked, and refused by analyse.py.
"""
import argparse
import csv
import json
import os
import sys
import time

from frames import UV_PER_CODE, Parser, faults


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("port")
    ap.add_argument("outdir")
    ap.add_argument("--mode", choices=["short", "input"], required=True,
                    help="short: the part's internal short. input: the connector")
    ap.add_argument("--fclk", type=float, required=True, help="ADS1299 clock in Hz, as set on the synthesiser")
    ap.add_argument("--seconds", type=float, default=60)
    ap.add_argument("--set", action="append", default=[], metavar="KEY=VALUE",
                    help="a condition to record: supply, load, f_sw, asset IDs, temperatures")
    a = ap.parse_args()
    if not 1.5e6 <= a.fclk <= 2.25e6:
        ap.error("--fclk must be 1.5 to 2.25 MHz (SBAS499C p. 8)")
    if any("=" not in s for s in a.set):
        ap.error("--set takes KEY=VALUE")
    os.makedirs(a.outdir)                       # an existing recording is never overwritten
    import serial
    rate = a.fclk / 4096
    with serial.Serial(a.port, 115200, timeout=0.2) as s:
        s.write(b"\n")                          # stops a stream left running
        time.sleep(0.3)
        s.reset_input_buffer()
        s.write(b"start %s\n" % a.mode.encode())
        head, limit = b"", time.time() + 5
        while not (head.startswith(b"#") and head.endswith(b"\n")):
            if time.time() > limit:
                sys.exit("no answer from the reader")
            line = s.readline()
            head = head + line if head.startswith(b"#") else line
        reply = json.loads(head[1:])
        if not reply.get("ok"):
            sys.exit("reader: " + str(reply.get("error")))
        parser, samples, end = Parser(), [], time.time() + a.seconds
        while time.time() < end:
            samples += parser.feed(s.read(4096))
        s.write(b"\n")
    found = faults(samples, rate)
    if parser.bad_bytes:
        found.append("%d byte(s) skipped to find a good frame" % parser.bad_bytes)
    with open(os.path.join(a.outdir, "raw.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["seq", "ticks_us", "status"] + ["ch%d" % c for c in range(1, 9)])
        w.writerows([q, t, "%06X" % st] + codes for q, t, st, codes in samples)
    meta = {"mode": a.mode, "fclk_hz": a.fclk, "rate_hz": rate, "gain": 24, "uv_per_code": UV_PER_CODE,
            "ads1299_id": reply["id"], "samples": len(samples), "faults": found,
            "recorded_utc": time.strftime("%Y-%m-%dT%H:%M:%SZ", time.gmtime()),
            "conditions": dict(s.split("=", 1) for s in a.set)}
    with open(os.path.join(a.outdir, "meta.json"), "w") as f:
        json.dump(meta, f, indent=2)
    print("%d samples in %s" % (len(samples), a.outdir))
    for x in found:
        print("FAULT: " + x)
    return 1 if found else 0


if __name__ == "__main__":
    sys.exit(main())
