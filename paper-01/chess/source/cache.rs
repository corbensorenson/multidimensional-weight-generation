//! Second chance on four-row groups. A hit sets the use bit. A miss
//! advances the hand, clearing those bits until an unused slot appears.
//! Each tag stores a one-based slot and a two-bit orientation.
use super::{generate::paired, H};
#[cfg(reader = "q48")]
const SLOTS: usize = 48;
#[cfg(reader = "q80")]
const SLOTS: usize = 80;
type Tag = u16;
use std::cell::RefCell;
type Block = [[i16; H]; 4];
const MAP: usize = 768;
struct Store {
    blocks: [Block; SLOTS],
    tag: [Tag; MAP],
    owner: [Tag; SLOTS],
    used: [u8; SLOTS],
    next: u8,
}

thread_local! {
    static ROWS: RefCell<Store> = const {RefCell::new(Store{
        blocks: [[[0; H];4];SLOTS],
        tag:[0;MAP],owner:[0;SLOTS],used:[0;SLOTS],next:0,
    })};
}
pub(super) fn bytes() -> usize {
    std::mem::size_of::<RefCell<Store>>()
}
#[inline(always)]
fn base_slot(id: usize) -> (usize, usize) {
    let dark = id >= 384;
    let v = if dark { (id - 384) ^ 56 } else { id };
    let right = v & 4 != 0;
    let base = if right { v ^ 7 } else { v };
    let orientation = (dark as usize) * 2 + (right as usize);
    (base, orientation)
}
#[inline(always)]
fn ids(base: usize) -> [usize; 4] {
    let partner = (base + 384) ^ 56;
    [base, base ^ 7, partner, partner ^ 7]
}

impl Store {
    #[inline(never)]
    fn fill(&mut self, id: usize) -> (usize, usize) {
        let (base, flip) = base_slot(id);
        let slot = loop {
            let i = self.next as usize;
            self.next = if i + 1 == SLOTS { 0 } else { (i + 1) as u8 };
            if self.used[i] == 0 {
                break i;
            }
            self.used[i] = 0;
        };
        let evict = self.owner[slot] as usize;
        if evict != 0 {
            for i in ids(evict - 1) {
                self.tag[i] = 0;
            }
        }
        self.owner[slot] = (base + 1) as Tag;
        for (t, i) in ids(base).into_iter().enumerate() {
            self.tag[i] = ((slot + 1) * 4 + t) as Tag;
        }
        let output = &mut self.blocks[slot];
        paired(&mut output[..2], base);
        paired(&mut output[2..], (base + 384) ^ 56);
        (slot, flip)
    }
}
pub(super) fn access(id: usize, add: bool, apply: impl FnOnce([&[i16; H]; 4])) {
    ROWS.with(|memory| {
        let mut store = memory.borrow_mut();
        let tag = store.tag[id] as usize;
        let (slot, flip) = if tag == 0 {
            store.fill(id)
        } else {
            let slot = (tag >> 2) - 1;
            store.used[slot] = 1;
            (slot, tag & 3)
        };
        crate::record(id, add, slot, tag == 0);
        let block = &store.blocks[slot];
        apply([
            &block[flip],
            &block[flip ^ 1],
            &block[flip ^ 2],
            &block[flip ^ 3],
        ]);
    });
}
