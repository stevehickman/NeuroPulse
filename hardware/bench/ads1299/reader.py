"""ADS1299 bench reader: the part that runs on the reader board, without its pins.

MicroPython (RP2040) and CPython both run this file, so test_reader.py checks the same
code the board runs. main.py supplies the pins and the USB link.

BENCH TOOL. Not device software and never part of a release. No person is connected to
any input (NP-EMC-SMPS-001 section 4.1).

Register values and timing: TI SBAS499C (ADS1299 datasheet, Rev C, January 2017).
"""
import struct
from array import array

# Commands (SBAS499C section 9.5.3)
SDATAC, RDATAC, RREG, WREG = 0x11, 0x10, 0x20, 0x40

ID, CONFIG1, CONFIG2, CONFIG3, CH1SET = 0x00, 0x01, 0x02, 0x03, 0x05
CONFIG1_500SPS = 0x95       # DR = 101: f_CLK / 4096 (p. 46). The reset value, 0x96, is half that
CONFIG2_NO_TEST = 0xC0      # no test signal
CONFIG3_INT_REF = 0xE0      # internal 4.5 V reference on, bias amplifier OFF
CH_GAIN24 = 0x60
MODES = {"input": CH_GAIN24 | 0x00, "short": CH_GAIN24 | 0x01}

DATA_LEN = 27               # 3 status bytes, then 8 channels of 3
FRAME_LEN = 40              # A5 5A, seq u32, ticks u32, data, 2 spare, checksum
SLOTS = 64                  # 128 ms at 500 samples per second


class ReaderError(Exception):
    pass


class Ads1299:
    """spi: mode 1 (CPOL 0, CPHA 1), 2 MHz. At 2 MHz one byte lasts 4 us, longer than the 4 clocks
    the part needs to decode a byte even at its slowest clock, 1.5 MHz (SBAS499C section 9.5.3)."""

    def __init__(self, spi, cs, reset, start, sleep_us):
        self.spi, self.cs, self.reset, self.start, self.sleep_us = spi, cs, reset, start, sleep_us
        cs(1)
        start(0)
        reset(1)

    def _send(self, data):
        self.cs(0)
        self.spi.write(data)
        self.sleep_us(4)
        self.cs(1)
        self.sleep_us(4)

    def read_reg(self, reg):
        out = bytearray(1)
        self.cs(0)
        self.spi.write(bytes((RREG | reg, 0)))
        self.sleep_us(4)
        self.spi.readinto(out)
        self.sleep_us(4)
        self.cs(1)
        self.sleep_us(4)
        return out[0]

    def write_reg(self, reg, value):
        self._send(bytes((WREG | reg, 0, value)))
        got = self.read_reg(reg)
        if got != value:
            raise ReaderError("register 0x%02X reads 0x%02X after 0x%02X was written" % (reg, got, value))

    def configure(self, mode):
        """Reset, identify, set up. Returns the ID byte. The clock must already be running."""
        if mode not in MODES:
            raise ReaderError("mode must be one of: " + ", ".join(sorted(MODES)))
        self.start(0)
        self.sleep_us(200000)       # tPOR is 2^18 clocks: 175 ms at 1.5 MHz (Table 30)
        self.reset(0)
        self.sleep_us(20)
        self.reset(1)
        self.sleep_us(20)           # 18 clocks: 12 us at 1.5 MHz
        self._send(bytes((SDATAC,)))
        ident = self.read_reg(ID)
        if ident & 0x1F != 0x1E:    # reserved 1, DEV_ID 11, NU_CH 10 = eight channels
            raise ReaderError("ID reads 0x%02X, not an 8-channel ADS1299: check wiring, power and clock" % ident)
        self.write_reg(CONFIG3, CONFIG3_INT_REF)
        self.sleep_us(200000)       # the reference settles in 150 ms typical (section 7.5)
        self.write_reg(CONFIG1, CONFIG1_500SPS)
        self.write_reg(CONFIG2, CONFIG2_NO_TEST)
        for ch in range(8):
            self.write_reg(CH1SET + ch, MODES[mode])
        return ident

    def run(self):
        self._send(bytes((RDATAC,)))
        self.start(1)

    def stop(self):
        self.start(0)
        self._send(bytes((SDATAC,)))


class Capture:
    """Reads one conversion per DRDY edge into a ring. on_drdy() runs in a hard interrupt, so it
    allocates nothing. A conversion it could not store still takes a sequence number, and every
    stored one carries its time, so the PC sees every loss."""

    def __init__(self, spi, cs, ticks_us):
        self.spi, self.cs, self.ticks_us = spi, cs, ticks_us
        self.views = [memoryview(bytearray(DATA_LEN)) for _ in range(SLOTS)]
        self.times = array("I", [0] * SLOTS)
        self.seqs = array("I", [0] * SLOTS)
        self.frame = bytearray(FRAME_LEN)
        self.seq = self.wr = self.rd = 0

    def on_drdy(self, _pin=None):
        now = self.ticks_us()
        i = self.wr
        n = (i + 1) % SLOTS
        seq = self.seq
        self.seq = seq + 1
        if n == self.rd:
            return                  # full: the gap in seq reports it
        self.cs(0)
        self.spi.readinto(self.views[i])
        self.cs(1)
        self.times[i] = now
        self.seqs[i] = seq
        self.wr = n

    def next_frame(self):
        """The oldest stored conversion as one frame, or None. The buffer is reused."""
        i = self.rd
        if i == self.wr:
            return None
        f = self.frame
        struct.pack_into("<BBII", f, 0, 0xA5, 0x5A, self.seqs[i], self.times[i])
        f[10:10 + DATA_LEN] = self.views[i]
        f[FRAME_LEN - 1] = sum(memoryview(f)[:FRAME_LEN - 1]) & 0xFF
        self.rd = (i + 1) % SLOTS
        return f
