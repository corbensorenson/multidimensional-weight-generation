//! Mirror-tied integer evaluation. Each request changes two 64-unit
//! halves of the accumulator in each of two colour perspectives.
use crate::board::*;
const H: usize = 64;
pub const U: usize = 2 * H;
const _: () = assert!(H % 4 == 0, "H must be a multiple of 4");
const QA: i32 = 255;
/// round(400 * 2^32 / (255^2 * 1024))
const K: i64 = (400i64 * (1i64 << 32) + (255 * 255 * 1024) / 2) / (255 * 255 * 1024);

#[repr(C, align(16))]
struct Aligned<B: ?Sized>(B);
static NET: &Aligned<[u8]> = &Aligned(*include_bytes!(env!("ROOK_PACKET")));
#[cfg(reader = "full")]
const END: usize = 8 + 768 * H * 2;
#[cfg(not(reader = "full"))]
const START: usize = 16;
#[cfg(not(reader = "full"))]
const OUTER_SIZE: usize = 112 * H * 2;
#[cfg(not(reader = "full"))]
const END: usize = START + OUTER_SIZE;

pub fn check_net() -> bool {
    let n = &NET.0;
    if n.len() != END + 3 * H * 2 + 4 {
        return false;
    }
    #[cfg(reader = "full")]
    {
        &n[..4] == b"SD06"
    }
    #[cfg(not(reader = "full"))]
    {
        &n[..8] == b"SQ13\x40\x04\x0c\x22"
            && u32::from_le_bytes(n[8..12].try_into().unwrap()) as usize == n.len()
    }
}
#[cfg(any(reader = "q48", reader = "q80"))]
#[path = "cache.rs"]
mod cache;
#[cfg(not(reader = "full"))]
#[path = "generate.rs"]
mod generate;

pub fn kept() -> usize {
    #[cfg(any(reader = "q48", reader = "q80"))]
    {
        NET.0.len() + cache::bytes()
    }
    #[cfg(any(reader = "q0", reader = "full"))]
    {
        NET.0.len()
    }
}

#[inline(always)]
fn linear(offset: usize) -> &'static [i16] {
    let n = &NET.0;
    // SAFETY: NET is aligned to 16 bytes. END and the only permitted offsets
    // are even. The exact length is checked above. The static file is immutable.
    let start = END + 2 * H * offset;
    let section = &n[start..start + 2 * H];
    const _: () = assert!(cfg!(target_endian = "little"));
    unsafe { std::slice::from_raw_parts(section.as_ptr().cast::<i16>(), H) }
}

fn bias() -> &'static [i16] {
    linear(0)
}
fn out_w(view: usize) -> &'static [i16] {
    linear(view + 1)
}
fn out_bias() -> i32 {
    i32::from_le_bytes(NET.0[END + H * 6..].try_into().unwrap())
}

#[cfg(reader = "full")]
fn row(id: usize) -> &'static [i16; H] {
    let start = 8 + id * H * 2;
    let bytes = &NET.0[start..start + H * 2];
    // The immutable table starts eight bytes into a 16-aligned little-endian packet.
    unsafe { &*bytes.as_ptr().cast::<[i16; H]>() }
}
#[derive(Clone, Copy)]
#[repr(C, align(8))]
pub struct Acc {
    /// [view][unit]: view 0 = White's, 1 = Black's
    pub v: [[i16; U]; 2],
}
impl Acc {
    pub fn refresh(b: &Board) -> Acc {
        assert!(b.occ().count_ones() <= 32);
        let mut a = Acc { v: [[0; U]; 2] };
        let bs = bias();
        for view in 0..2 {
            for j in 0..H {
                a.v[view][j] = bs[j] ^ i16::MIN;
                a.v[view][H + j] = bs[j] ^ i16::MIN;
            }
        }
        let mut occ = b.occ();
        while occ != 0 {
            let s = occ.trailing_zeros() as usize;
            occ &= occ - 1;
            a.add(b.sq[s] as usize, s);
        }
        a
    }

    /// Four biased state digits plus one pre-encoded signed displacement.
    #[inline(always)]
    fn apply<const ADD: bool>(&mut self, code: usize, sq: usize) {
        let id = code * 64 + sq;
        #[cfg(any(reader = "q48", reader = "q80"))]
        cache::access(id, ADD, |rows| self.accumulate::<ADD>(rows));

        #[cfg(any(reader = "q0", reader = "full"))]
        {
            let other = (if id < 384 { id + 384 } else { id - 384 }) ^ 56;
            crate::record(id, ADD, 0, cfg!(reader = "q0"));
            #[cfg(reader = "q0")]
            {
                let mut group = [[0i16; H]; 4];
                generate::paired(&mut group[..2], id);
                generate::paired(&mut group[2..], other);
                self.accumulate::<ADD>(group.each_ref());
            }
            #[cfg(reader = "full")]
            self.accumulate::<ADD>([row(id), row(id ^ 7), row(other), row(other ^ 7)]);
        }
    }

    fn accumulate<const ADD: bool>(&mut self, rows: [&[i16; H]; 4]) {
        // Acc is eight-byte aligned. Each half contains exactly H/4 words.
        // Static and cached rows need only be i16 aligned, so read them unaligned.
        for (k, r) in rows.iter().enumerate() {
            // destination: view k / 2, units (k % 2) * H ..
            let dst = unsafe { (self.v[k / 2].as_mut_ptr().add((k % 2) * H)) as *mut u64 };
            let src = r.as_ptr() as *const u64;
            for c in 0..H / 4 {
                unsafe {
                    let a = dst.add(c).read();
                    let b = src.add(c).read_unaligned();
                    let z = if ADD {
                        a.wrapping_add(b)
                    } else {
                        a.wrapping_sub(b)
                    };
                    dst.add(c).write(z);
                }
            }
        }
    }
    #[inline(always)]
    fn add(&mut self, code: usize, sq: usize) {
        self.apply::<true>(code, sq);
    }
    #[inline(always)]
    fn sub(&mut self, code: usize, sq: usize) {
        self.apply::<false>(code, sq);
    }

    /// Updates a copy of the parent's accumulator for move m played from position b (the parent).
    #[inline(always)]
    pub fn update_from(&mut self, parent: &Acc, b: &Board, m: Move) {
        *self = *parent;
        let (from, to, f) = (from_sq(m), to_sq(m), flag(m));
        let code = b.sq[from] as usize;
        let us = b.stm;
        if f == F_EP {
            self.sub((us ^ 1) * 6 + PAWN, to ^ 8);
        } else if b.sq[to] != NONE {
            self.sub(b.sq[to] as usize, to);
        }
        self.sub(code, from);
        let placed = if is_promo(m) {
            us * 6 + promo_type(m)
        } else {
            code
        };
        self.add(placed, to);
        if f == F_OO {
            self.sub(us * 6 + ROOK, to + 1);
            self.add(us * 6 + ROOK, to - 1);
        } else if f == F_OOO {
            self.sub(us * 6 + ROOK, to - 2);
            self.add(us * 6 + ROOK, to + 1);
        }
    }

    /// Centipawns for the side to move
    #[inline(always)]
    pub fn evaluate(&self, stm: usize) -> i32 {
        let us = &self.v[stm];
        let them = &self.v[stm ^ 1];
        let (v0, v1) = (out_w(0), out_w(1));
        let mut sum: i64 = 0;
        for j in 0..H {
            let a = ((us[j] ^ i16::MIN) as i32).clamp(0, QA);
            let b = ((us[H + j] ^ i16::MIN) as i32).clamp(0, QA);
            let c = ((them[j] ^ i16::MIN) as i32).clamp(0, QA);
            let d = ((them[H + j] ^ i16::MIN) as i32).clamp(0, QA);
            sum += (a * a + b * b) as i64 * v0[j] as i64 + (c * c + d * d) as i64 * v1[j] as i64;
        }
        ((sum * K) >> 32) as i32 + out_bias()
    }
}
