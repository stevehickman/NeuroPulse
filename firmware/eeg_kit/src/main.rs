//! The kit's program. **Never run on a chip; nobody wears the kit before the human safety review; resistors, not this program,
//! protect the wearer** (`lib.rs`).

#![cfg_attr(target_os = "none", no_std)]
#![cfg_attr(target_os = "none", no_main)]

#[cfg(target_os = "none")]
mod chip {
    use neurone_eeg_kit::{kit::Kit, queue::Queue, wba55::Wba55};

    /// The bytes U2 sends for one sample (`Amplifier::new`). The first real board decides between 15 and 27.
    const SECOND_FRAME: usize = 15;

    #[cortex_m_rt::entry]
    fn main() -> ! {
        let queue = cortex_m::singleton!(QUEUE: Queue = Queue::new()).expect("taken once, here");
        let board = Wba55::take().expect("taken once, here");
        let mut kit = Kit::new(board, queue, SECOND_FRAME);
        loop {
            kit.poll();
            kit.board().alive();
        }
    }
}

#[cfg(not(target_os = "none"))]
fn main() {
    eprintln!("This is firmware. Build it for thumbv8m.main-none-eabihf; its tests run with `cargo test`.");
}
