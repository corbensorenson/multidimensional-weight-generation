// Single-threaded WebAssembly. Each displayed search owns a fresh instance.
//! Input is a shipped position command. Use a new instance for every run.
mod board;

mod nnue;
mod search;
use board::*;
use search::Search;
use std::cell::RefCell;
thread_local! {
    static TRACE: RefCell<Vec<u32>> = const {RefCell::new(Vec::new())};
}
// Bits 0..9 identify the feature. Bits 10 and 11 mean add and fill.
// The high bits record the slot chosen by the bounded readers.
fn record(id: usize, add: bool, slot: usize, miss: bool) {
    TRACE.with(|v| {
        v.borrow_mut()
            .push((id | ((add as usize) << 10) | ((miss as usize) << 11) | (slot << 12)) as u32)
    });
}
// Single-threaded Wasm. The host writes INPUT before solve and reads OUT
// and the trace after it returns. There are no imports or callbacks.
static mut INPUT: [u8; 2048] = [0; 2048];
static mut OUT: [i32; 72] = [0; 72];
#[no_mangle]
pub fn addr() -> *mut u8 {
    std::ptr::addr_of_mut!(INPUT).cast()
}
#[no_mangle]
pub fn trace() -> *const u32 {
    TRACE.with(|v| v.borrow().as_ptr())
}
#[no_mangle]
pub fn solve(n: usize, mode: u32) -> *const i32 {
    assert!(n <= 2048 && nnue::check_net());
    let text = std::str::from_utf8(unsafe { std::slice::from_raw_parts(addr(), n) }).unwrap();
    let mut s = Search::new(16);

    let b = if text.starts_with("startpos") {
        let mut b = Board::start();

        for item in text.split_whitespace().skip(2) {
            let m = b.parse_move(item).unwrap();
            s.keys.push(b.key);
            assert!(b.make(m));
        }
        b
    } else {
        Board::from_fen(text).unwrap()
    };
    TRACE.with(|v| v.borrow_mut().clear());
    // move, score, nodes, requests, turn, retained bytes, two reserved, board
    let mut out = [0i32; 72];
    if mode == 0 {
        out[1] = nnue::Acc::refresh(&b).evaluate(b.stm);
    } else {
        let m = s.go(&b);
        out[0] = m as i32;
        out[1] = s.last_score;
        out[2] = s.nodes as i32;
    }
    out[3] = TRACE.with(|v| v.borrow().len() as i32);
    out[4] = b.stm as i32;
    out[5] = nnue::kept() as i32;
    for j in 0..64 {
        out[8 + j] = b.sq[j] as i32;
    }
    unsafe {
        OUT = out;
    }
    std::ptr::addr_of!(OUT).cast()
}
