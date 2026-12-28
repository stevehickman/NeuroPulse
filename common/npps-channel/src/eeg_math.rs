//! The few functions the EEG code needs that `core` does not have. Written here, in plain additions, multiplications and
//! divisions of 64-bit floats, so that a phone, a browser and a small chip give the same bits and no crate is added.

use core::f64::consts::PI;

/// Sine and cosine of an angle from 0 to pi, from their series.
pub(crate) fn sin_cos(x: f64) -> (f64, f64) {
    if x > PI / 2.0 {
        let (s, c) = sin_cos(PI - x);
        return (s, -c);
    }
    let (mut s, mut c, mut term) = (0.0, 0.0, 1.0);
    // x^23 / 23! is under 1e-17 at pi/2, below what a 64-bit float can add to 1.
    for n in 0..12 {
        let sign = if n % 2 == 0 { 1.0 } else { -1.0 };
        c += sign * term;
        term *= x / (2 * n + 1) as f64;
        s += sign * term;
        term *= x / (2 * n + 2) as f64;
    }
    (s, c)
}

/// The square root, by Newton's method from a guess within 7 %. A negative number gives 0, never a NaN.
pub(crate) fn sqrt(x: f64) -> f64 {
    if x <= 0.0 {
        return 0.0;
    }
    let mut r = f64::from_bits((x.to_bits() + (1023 << 52)) >> 1);
    for _ in 0..5 {
        r = 0.5 * (r + x / r);
    }
    r
}

/// The strength of `K` chosen tones in one stretch of a signal, a sample at a time and with no buffer: Goertzel's method
/// under a Hann window. Each tone is a whole number of cycles in the stretch, where the window lets nothing of a steady
/// level through, and spreads a tone over its own bin and one bin on each side.
#[derive(Debug, Clone, Copy)]
pub(crate) struct Tones<const K: usize> {
    len: u32,
    taken: u32,
    first: f64,
    /// The window's cosine: twice its step, and its last two values.
    step: f64,
    cos: [f64; 2],
    coef: [f64; K],
    state: [[f64; 2]; K],
}

impl<const K: usize> Tones<K> {
    /// `cycles` are the tones, each in whole cycles in `len` samples, and at most half of `len`.
    pub(crate) fn new(len: u32, cycles: [u32; K]) -> Tones<K> {
        let twice_cos = |k: u32| 2.0 * sin_cos(2.0 * PI * k as f64 / len as f64).1;
        let step = twice_cos(1);
        Tones { len, taken: 0, first: 0.0, step, cos: [step / 2.0, 1.0], coef: cycles.map(twice_cos), state: [[0.0; 2]; K] }
    }

    /// Take a sample. True when the stretch is complete; what comes after it is not taken.
    pub(crate) fn push(&mut self, x: f64) -> bool {
        if self.taken < self.len {
            if self.taken == 0 {
                self.first = x;
            }
            let [before, now] = self.cos;
            // Off the first sample, so that an electrode's steady level, thousands of times the signal, costs no digits.
            let w = (x - self.first) * 0.5 * (1.0 - now);
            self.cos = [now, self.step * now - before];
            for (s, c) in self.state.iter_mut().zip(self.coef) {
                *s = [w + c * s[0] - s[1], s[0]];
            }
            self.taken += 1;
        }
        self.is_full()
    }

    pub(crate) fn is_full(&self) -> bool {
        self.taken == self.len
    }

    /// The first tone's size and place in its cycle, as a real and an imaginary part. One turn that depends on the stretch alone is left in, so
    /// two tones of the same stretch and cycles can be compared with each other, and neither with a clock.
    pub(crate) fn phasor(&self, cycles: u32) -> (f64, f64) {
        let ([a, b], n) = (self.state[0], self.len as f64);
        let sin = sin_cos(2.0 * PI * cycles as f64 / n).0;
        ((a - b * self.coef[0] / 2.0) * 4.0 / n, b * sin * 4.0 / n)
    }

    /// Each tone's amplitude, squared. Only a full stretch means anything.
    pub(crate) fn squares(&self) -> [f64; K] {
        let mut out = [0.0; K];
        for ((o, [a, b]), c) in out.iter_mut().zip(self.state).zip(self.coef) {
            let n = self.len as f64;
            // Never under 0, which rounding alone could give.
            *o = ((a * a + b * b - c * a * b) * 16.0 / (n * n)).max(0.0);
        }
        out
    }
}
