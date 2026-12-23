"""ADS1299 bench reader: pins and USB, for a Raspberry Pi Pico (RP2040) with MicroPython.

Copy reader.py and main.py to the board. The PC side is record.py. See README.md.
"""
import json
import select
import sys
import time

from machine import SPI, Pin

from reader import Ads1299, Capture

SCK, MOSI, MISO, CS, DRDY, RESET, START = 18, 19, 16, 17, 20, 21, 22

spi = SPI(0, baudrate=2_000_000, polarity=0, phase=1, sck=Pin(SCK), mosi=Pin(MOSI), miso=Pin(MISO))
cs, reset, start = Pin(CS, Pin.OUT, value=1), Pin(RESET, Pin.OUT, value=1), Pin(START, Pin.OUT, value=0)
drdy = Pin(DRDY, Pin.IN)
adc = Ads1299(spi, cs, reset, start, time.sleep_us)
poll = select.poll()
poll.register(sys.stdin, select.POLLIN)


def say(**kw):
    print("#" + json.dumps(kw))


def stream(mode):
    ident = adc.configure(mode)
    cap = Capture(spi, cs, time.ticks_us)
    say(ok=True, id=ident, mode=mode)
    out = sys.stdout.buffer
    adc.run()
    drdy.irq(cap.on_drdy, Pin.IRQ_FALLING, hard=True)
    try:
        while not poll.poll(0):             # any byte from the PC stops it
            frame = cap.next_frame()
            while frame is not None:
                out.write(frame)
                frame = cap.next_frame()
    finally:
        drdy.irq(None)
        adc.stop()


while True:
    words = sys.stdin.readline().split()
    if not words:
        continue
    try:
        if words[0] == "start" and len(words) == 2:
            stream(words[1])
        elif words[0] == "hello":
            say(ok=True, reader="ads1299-bench", version=1)
        else:
            say(ok=False, error="commands: hello, start short, start input")
    except Exception as e:                  # report it: the PC is the only display
        say(ok=False, error=str(e))
