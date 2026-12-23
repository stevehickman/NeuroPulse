#!/usr/bin/env python3
"""Tests of the bench reader. `python test_reader.py` runs all of them. `micropython test_reader.py`
runs the ones for the code on the reader board, under the interpreter it uses.

They verify no requirement: this is a bench instrument, not device software.
"""
import sys

import reader
from reader import FRAME_LEN, SLOTS, Ads1299, Capture, ReaderError

MICRO = sys.implementation.name == "micropython"


class FakeChip:
    """An ADS1299 on SPI: registers, commands, and one conversion per read in RDATAC mode."""

    def __init__(self, ident=0x3E, stuck=None):
        self.regs = bytearray(24)
        self.regs[0] = ident
        self.stuck = stuck
        self.reading = True             # wakes in RDATAC (SBAS499C Figure 67)
        self.selected = False
        self.out = b""
        self.data = bytes(27)

    def period_us(self, fclk=2048000):
        """Between conversions, from the DR bits: f_CLK / 2 / (64 << DR) (SBAS499C p. 46)."""
        return (128 << (self.regs[1] & 7)) * 1000000 // fclk

    def cs(self, v):
        self.selected = not v

    def write(self, b):
        assert self.selected
        op = b[0]
        if op == reader.SDATAC:
            self.reading = False
        elif op == reader.RDATAC:
            self.reading = True
        elif self.reading:
            pass                        # register commands are ignored in RDATAC
        elif op & 0xE0 == reader.RREG:
            self.out = bytes((self.regs[op & 0x1F],))
        elif op & 0xE0 == reader.WREG and (op & 0x1F) != self.stuck:
            self.regs[op & 0x1F] = b[2]

    def readinto(self, buf):
        assert self.selected
        src = self.data if self.reading else self.out
        for i in range(len(buf)):
            buf[i] = src[i] if i < len(src) else 0


def chip(**kw):
    c = FakeChip(**kw)
    pins = {"start": 0}
    return c, Ads1299(c, c.cs, lambda v: None, lambda v: pins.update(start=v), lambda us: None), pins


def chip_on(c):
    return Ads1299(c, c.cs, lambda v: None, lambda v: None, lambda us: None)


def raises(fn, text):
    try:
        fn()
    except ReaderError as e:
        assert text in str(e), str(e)
        return
    assert False, "no error"


# @verifies-none bench instrument, not device software
def test_configure_sets_gain_24_and_no_test_signal():
    c, a, pins = chip()
    assert a.configure("short") == 0x3E
    assert bytes(c.regs[1:4]) == bytes((0x95, 0xC0, 0xE0))
    assert c.period_us() == 2000        # 500 samples per second, the rate record.py expects
    assert bytes(c.regs[5:13]) == bytes((0x61,)) * 8
    a.configure("input")
    assert bytes(c.regs[5:13]) == bytes((0x60,)) * 8
    a.run()
    assert c.reading and pins["start"] == 1
    a.stop()
    assert not c.reading and pins["start"] == 0


# @verifies-none bench instrument, not device software
def test_a_wrong_or_missing_chip_is_refused():
    raises(lambda: chip(ident=0x00)[1].configure("short"), "ID reads 0x00")
    raises(lambda: chip(ident=0xFF)[1].configure("short"), "ID reads 0xFF")
    raises(lambda: chip(ident=0x3C)[1].configure("short"), "ID reads 0x3C")      # the 4-channel part
    raises(lambda: chip(stuck=0x05)[1].configure("short"), "register 0x05")
    raises(lambda: chip()[1].configure("bias"), "mode must be")


def capture():
    c = FakeChip()
    t = [0]
    return c, t, Capture(c, c.cs, lambda: t[0])


# @verifies-none bench instrument, not device software
def test_frames_come_out_in_order_and_a_full_ring_leaves_a_gap():
    c, t, cap = capture()
    for i in range(SLOTS + 5):
        t[0] = 2000 * i
        c.data = bytes((0xC0, 0, 0)) + bytes((i,)) * 24
        cap.on_drdy()
    seqs = []
    f = cap.next_frame()
    while f is not None:
        assert len(f) == FRAME_LEN and f[12 + 8] == f[2]
        seqs.append(f[2])
        f = cap.next_frame()
    assert seqs == list(range(SLOTS - 1))
    cap.on_drdy()
    assert cap.next_frame()[2] == SLOTS + 5


TESTS = [test_configure_sets_gain_24_and_no_test_signal, test_a_wrong_or_missing_chip_is_refused,
         test_frames_come_out_in_order_and_a_full_ring_leaves_a_gap]

if not MICRO:
    import contextlib
    import csv
    import io
    import json
    import math
    import os
    import random
    import tempfile

    import analyse
    from frames import TICK_WRAP, UV_PER_CODE, Parser, faults

    def stream(n, start=0, codes=None):
        c, t, cap = capture()
        chip_on(c).configure("short")      # so the stream runs at the rate the reader really sets
        period = c.period_us()
        c.reading = True
        out = []
        for i in range(n):
            t[0] = (start + period * i) % TICK_WRAP
            v = codes[i] if codes else [i] * 8
            c.data = b"\xC0\x00\x00" + b"".join(x.to_bytes(3, "big", signed=True) for x in v)
            cap.on_drdy()
            out.append(bytes(cap.next_frame()))
        return out

    # @verifies-none bench instrument, not device software
    def test_samples_survive_the_link_with_sign_and_scale():
        v = [0, 1, -1, 8388607, -8388608, 1000, -1000, 5]
        got = Parser().feed(b"".join(stream(3, codes=[v] * 3)))
        assert [g[3] for g in got] == [v] * 3
        assert abs((1 << 23) * UV_PER_CODE - 187500) < 1e-6       # 4.5 V / 24

    # @verifies-none bench instrument, not device software
    def test_a_split_or_damaged_stream_is_resynchronised_and_counted():
        f = stream(20)
        p, got = Parser(), []
        for b in b"\x00\xA5\x5A" + b"".join(f):
            got += p.feed(bytes((b,)))
        assert [g[0] for g in got] == list(range(20)) and p.bad_bytes == 3
        f[7] = f[7][:20] + b"\xEE" + f[7][21:]
        p = Parser()
        got = p.feed(b"".join(f))
        assert [g[0] for g in got] == [i for i in range(20) if i != 7] and p.bad_bytes == FRAME_LEN
        assert any("lost" in x for x in faults(got, 500))

    # @verifies-none bench instrument, not device software
    def test_every_kind_of_loss_is_a_fault():
        good = Parser().feed(b"".join(stream(500, start=TICK_WRAP - 100000)))      # the timer wraps
        assert faults(good, 500) == []
        assert any("lost" in x for x in faults(good[:9] + good[10:], 500))
        late = [(s, t + (2000 if s > 9 else 0), st, c) for s, t, st, c in good]
        assert any("longer than one" in x for x in faults(late, 500))
        assert any("status" in x for x in faults(good[:5] + [(5, good[5][1], 0, [0] * 8)] + good[6:], 500))
        assert any("stated clock" in x for x in faults(good, 390.625))              # 1.6 MHz stated, 2.048 fed
        assert faults([], 500)

    def write(path, uv, fclk=2048000, bad=()):
        os.makedirs(path)
        with open(os.path.join(path, "raw.csv"), "w", newline="") as f:
            w = csv.writer(f)
            w.writerow(["seq", "ticks_us", "status"] + ["ch"] * 8)
            w.writerows([i, i, "C00000"] + [round(x / UV_PER_CODE)] * 8 for i, x in enumerate(uv))
        with open(os.path.join(path, "meta.json"), "w") as f:
            json.dump({"mode": "short", "fclk_hz": fclk, "rate_hz": fclk / 4096, "uv_per_code": UV_PER_CODE,
                       "faults": list(bad)}, f)

    def run(*argv):
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            analyse.main(list(argv))
        return out.getvalue()

    # @verifies-none bench instrument, not device software
    def test_analysis_finds_a_real_tone_and_reports_a_limit_without_one():
        rnd = random.Random(1)
        n, hz, amp = 30000, 82 * 500 / 1024, 0.06
        def rec(a):
            return [40 + rnd.gauss(0, 0.2) + a * math.sin(2 * math.pi * hz * i / 500) for i in range(n)]
        with tempfile.TemporaryDirectory() as d:
            p = [os.path.join(d, x) for x in ("a", "b", "control", "c1", "c2", "bad", "clock")]
            for path, a in zip(p, (amp, amp, 0, 0, 0)):
                write(path, rec(a))
            write(p[5], rec(0), bad=["1 sample(s) lost"])
            write(p[6], rec(0), fclk=1600000)
            text = run(p[0], p[1], "--control", p[2])
            ch1 = [x for x in text.splitlines() if x.startswith("ch1 ")]
            tone = [float(x.split()[4]) for x in ch1 if " tone " in x]
            # a tone spreads over the bins next to its own, at half amplitude
            assert len(tone) in (1, 2, 3) and any("40.04 Hz" in x for x in ch1) and abs(max(tone) / amp - 1) < 0.25, ch1
            assert abs(float(ch1[0].split()[2]) - math.hypot(0.2, amp / math.sqrt(2))) < 0.01, ch1[0]
            quiet = run(p[3], p[4], "--control", p[2])
            limits = [float(x.split()[4]) for x in quiet.splitlines() if "upper limit" in x]
            assert len(limits) == 8 and all(0 < x < amp for x in limits) and " tone " not in quiet, quiet
            for args in ([p[5]], [p[0], "--control", p[6]]):
                try:
                    run(*args)
                except SystemExit as e:
                    assert "not usable" in str(e) or "cannot be compared" in str(e)
                else:
                    assert False, args

    TESTS += [test_samples_survive_the_link_with_sign_and_scale,
              test_a_split_or_damaged_stream_is_resynchronised_and_counted,
              test_every_kind_of_loss_is_a_fault,
              test_analysis_finds_a_real_tone_and_reports_a_limit_without_one]

for t in TESTS:
    t()
    print("ok  " + t.__name__)
print("%d tests passed (%s)" % (len(TESTS), sys.implementation.name))
