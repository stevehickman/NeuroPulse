# ADS1299 bench reader

Records raw samples from any board that carries a TI ADS1299, for the converter noise test of
[`NP-EMC-SMPS-001`](../../../docs/np_emc_smps_001.md) §4. It needs nothing from TI's evaluation kit: not its motherboard, and
not its software, which TI offers only for Windows XP and Windows 7.

**Bench tool only.** It is not device software. **No person is connected to any input.** Inputs are shorted or driven from a
resistor network.

**Not yet run on hardware.** It is tested against a simulated chip.

| File | Runs on | Does |
|---|---|---|
| `main.py`, `reader.py` | Raspberry Pi Pico (RP2040), MicroPython | Sets up the ADS1299 and streams every conversion over USB |
| `record.py`, `frames.py` | PC, Python 3 with `pyserial` | Saves raw codes and the test conditions, and reports every lost sample |
| `analyse.py` | PC, Python 3 alone | Noise in µV, tones against a control, and an upper limit |
| `test_reader.py` | PC | The tests |

## Wiring

The ADS1299 board supplies its own power, with a 3.3 V digital supply. The Pico powers nothing.

| Signal | Pico pin | On TI's front-end board, if one is used (connector J3, SLAU443B Table 8) |
|---|---|---|
| SCLK | GP18 | 3 |
| DIN (to the ADS1299) | GP19 | 11 |
| DOUT (from the ADS1299) | GP16 | 13 |
| CS | GP17 | 7 |
| DRDY | GP20 | 15 |
| RESET | GP21 | 8 |
| START | GP22 | 14 |
| Ground | GND | 4, 10, 18 |
| ADS1299 clock, 1.5 to 2.25 MHz | from the signal generator, not the Pico | 17, with JP18 on 1-2 |

Run the PC as a laptop on its battery, so that its mains supply adds no hum through USB.

## Use

1. Put MicroPython on the Pico and copy `reader.py` and `main.py` to it.
2. Start the signal generator, then the ADS1299 board.
3. Record the control and each condition **twice**:

   ```
   python record.py /dev/ttyACM0 runs/ctl-1 --mode short --fclk 2048000 --set supply=external --set load=L2
   python record.py /dev/ttyACM0 runs/int-1 --mode short --fclk 2048000 --set supply=internal --set load=L2
   ```

4. Compare:

   ```
   python analyse.py runs/int-1 runs/int-2 --control runs/ctl-1
   ```

**First check:** with the inputs shorted inside the chip and the processor board unpowered, TI's typical noise is 0.20 µV RMS
(SBAS499C Table 4, p. 17). If yours is clearly higher, fix the bench first.

`record.py` compares the sample rate with the clock you state, so a mistyped clock is a fault. A recording with any fault is kept
but `analyse.py` refuses it. No figure it prints is a pass or a fail.

## Tests

```
python test_reader.py
micropython test_reader.py     # the Pico's half, under its own interpreter
```
