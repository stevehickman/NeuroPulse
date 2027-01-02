//! The samples waiting for the radio (`REQ-FWEEG-04`). When it is full, the new ones are thrown away and counted, and show as a gap in
//! the numbers. Everything here is the wearer's (UHDR), so what has been sent, or will not be, is wiped (`REQ-FWHUB-84`).

use neurone_npps_channel::eeg_message::{Sample, Source, CHANNELS, SAMPLE_LEN};
use zeroize::Zeroize;

/// `UC-492`. A second and a half: how long the radio may stop without a gap. The chip's memory allows little more.
pub const CAPACITY: usize = 768;

#[derive(Clone, Copy)]
struct Kept {
    number: u32,
    source: u8,
    readings: [u8; SAMPLE_LEN],
}

const EMPTY: Kept = Kept { number: 0, source: 0, readings: [0; SAMPLE_LEN] };

pub struct Queue {
    kept: [Kept; CAPACITY],
    first: usize,
    len: usize,
    dropped: u32,
}

impl Queue {
    pub const fn new() -> Queue {
        Queue { kept: [EMPTY; CAPACITY], first: 0, len: 0, dropped: 0 }
    }

    pub fn len(&self) -> usize {
        self.len
    }

    pub fn is_empty(&self) -> bool {
        self.len == 0
    }

    /// Samples thrown away since the last [`Queue::wipe`].
    pub fn dropped(&self) -> u32 {
        self.dropped
    }

    pub fn push(&mut self, number: u32, source: Source, sample: &Sample) {
        if self.len == CAPACITY {
            self.dropped = self.dropped.saturating_add(1);
            return;
        }
        let k = &mut self.kept[(self.first + self.len) % CAPACITY];
        k.number = number;
        k.source = source as u8;
        for (to, v) in k.readings.chunks_exact_mut(3).zip(sample) {
            to.copy_from_slice(&v.to_be_bytes()[1..]);
        }
        self.len += 1;
    }

    /// How many of the oldest samples, `most` at most, follow each other with no gap and share a source.
    pub fn run(&self, most: usize) -> usize {
        let at = |i: usize| &self.kept[(self.first + i) % CAPACITY];
        (0..self.len.min(most)).take_while(|i| at(*i).number == at(0).number.wrapping_add(*i as u32) && at(*i).source == at(0).source).count()
    }

    /// Whether the oldest run ends in the queue, so that waiting would not make it longer.
    pub fn run_is_closed(&self, run: usize) -> bool {
        run < self.len
    }

    /// Take the oldest samples out, `out.len()` of them, wiping each. The first one's number and source.
    pub fn pop(&mut self, out: &mut [Sample]) -> Option<(u32, Source)> {
        let head = &self.kept[self.first];
        if out.is_empty() || out.len() > self.len {
            return None;
        }
        let number = head.number;
        let source = [Source::Electrodes, Source::TestSignal, Source::ContactCheck].into_iter().find(|s| *s as u8 == head.source)?;
        for sample in out {
            let k = &mut self.kept[self.first];
            for (v, b) in sample.iter_mut().zip(k.readings.chunks_exact(3)) {
                *v = i32::from_be_bytes([b[0], b[1], b[2], 0]) >> 8;
            }
            k.readings.zeroize();
            self.first = (self.first + 1) % CAPACITY;
            self.len -= 1;
        }
        Some((number, source))
    }

    /// Throw everything away and wipe it.
    pub fn wipe(&mut self) {
        for k in &mut self.kept {
            k.number.zeroize();
            k.source.zeroize();
            k.readings.zeroize();
        }
        (self.first, self.len, self.dropped) = (0, 0, 0);
    }

    /// Whether any reading is still held, sent or not.
    pub fn holds_nothing(&self) -> bool {
        self.kept.iter().all(|k| k.readings == [0; SAMPLE_LEN])
    }
}

impl Default for Queue {
    fn default() -> Queue {
        Queue::new()
    }
}

const _: () = assert!(SAMPLE_LEN == CHANNELS * 3);
