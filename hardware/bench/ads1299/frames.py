"""PC side: turn the reader's bytes into samples, and find every sample that is missing."""
import struct

FRAME_LEN = 40
TICK_WRAP = 1 << 30                 # MicroPython's ticks_us() period on the RP2040
VREF_UV = 4_500_000.0               # internal reference (SBAS499C section 7.5)
GAIN = 24
UV_PER_CODE = VREF_UV / GAIN / (1 << 23)     # SBAS499C equation 8


class Parser:
    """feed() takes bytes in any pieces and returns (seq, ticks, status, [8 codes]) tuples."""

    def __init__(self):
        self.buf = bytearray()
        self.bad_bytes = 0          # skipped to find the next good frame

    def feed(self, data):
        self.buf += data
        out, i, b = [], 0, self.buf
        while len(b) - i >= FRAME_LEN:
            if b[i] == 0xA5 and b[i + 1] == 0x5A and sum(b[i:i + FRAME_LEN - 1]) & 0xFF == b[i + FRAME_LEN - 1]:
                seq, ticks = struct.unpack_from("<II", b, i + 2)
                d = b[i + 10:i + 37]
                codes = [int.from_bytes(d[k:k + 3], "big", signed=True) for k in range(3, 27, 3)]
                out.append((seq, ticks, int.from_bytes(d[:3], "big"), codes))
                i += FRAME_LEN
            else:
                i += 1
                self.bad_bytes += 1
        del b[:i]
        return out


def faults(samples, rate):
    """Every reason not to trust the recording. An empty list means none was found."""
    out = []
    if len(samples) < 2:
        return ["fewer than two samples"]
    lost = missed = bad_status = 0
    total = 0
    for prev, cur in zip(samples, samples[1:]):
        dt = (cur[1] - prev[1]) % TICK_WRAP
        total += dt
        steps = cur[0] - prev[0]
        lost += steps - 1
        if dt * rate / 1e6 > steps + 0.5:
            missed += 1             # the interrupt itself came too late for a conversion
    for s in samples:
        bad_status += (s[2] >> 20) != 0xC      # the status word starts 1100 (section 9.4.4.2)
    if lost:
        out.append("%d sample(s) lost in the reader or on USB" % lost)
    if missed:
        out.append("%d interval(s) longer than one conversion" % missed)
    if bad_status:
        out.append("%d sample(s) with a wrong status word: check the SPI wiring" % bad_status)
    seen = (samples[-1][0] - samples[0][0]) * 1e6 / total if total else 0.0
    if abs(seen / rate - 1) > 0.005:
        out.append("measured %.2f samples/s, but the stated clock gives %.2f" % (seen, rate))
    return out
