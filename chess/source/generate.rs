//! Generate a row and its file mirror from the same piece and rank factors.
use super::{END, H, NET, OUTER_SIZE, START};
#[inline(always)]
fn factors() -> &'static [[i16; H]; 112] {
    // SAFETY: 112 contiguous rows start at byte 16 of a 16-aligned static.
    // A fixed-size slice enforces the exact range. All i16 bit patterns valid.
    const _: () = assert!(H == 64 && cfg!(target_endian = "little"));
    let v: &[u8; OUTER_SIZE] = (&NET.0[START..END]).try_into().unwrap();
    unsafe { &*v.as_ptr().cast::<[[i16; H]; 112]>() }
}

// Four signed triple products fit in 48 bits. The header check requires shift 34.
// Half-way ties choose the even neighbor, including for negative values.
#[inline(always)]
fn signed_round(sum: i64) -> i16 {
    ((sum + ((1_i64 << 33) - 1) + ((sum >> 34) & 1)) >> 34) as i16
}

#[inline(always)]
pub(super) fn paired(rows: &mut [[i16; H]], id: usize) {
    let (p, r, f) = (id / 64, id / 8 % 8, id % 8);
    assert!(p < 12);
    let t = factors();
    for j in 0..H {
        let mut a = 0_i64;
        let mut b = 0_i64;
        for k in 0..4 {
            let x = i32::from(t[12 * k + p][j]);
            let y = i32::from(t[48 + 8 * k + r][j]);
            let w = i64::from(x * y);
            a += w * i64::from(t[80 + 8 * k + f][j]);
            b += w * i64::from(t[80 + 8 * k + (f ^ 7)][j]);
        }
        rows[0][j] = signed_round(a);
        rows[1][j] = signed_round(b);
    }
    signed_deltas(&mut rows[0]);
    signed_deltas(&mut rows[1]);
}
// B = 2^16. A word representing four signed deltas d0..d3 is
// d0 + d1*B + d2*B^2 + d3*B^3, modulo B^4. Remove the implicit
// +B from negative digits, once, at the point of generation.
#[inline]
fn signed_deltas(row: &mut [i16; H]) {
    for lanes in row.chunks_exact_mut(4) {
        let (a, b, c, d) = (lanes[0], lanes[1], lanes[2], lanes[3]);
        let u = (a as u16 as u64)
            | ((b as u16 as u64) << 16)
            | ((c as u16 as u64) << 32)
            | ((d as u16 as u64) << 48);
        let v = u.wrapping_sub((u & 0x8000_8000_8000_8000) << 1);
        lanes[0] = v as i16;
        lanes[1] = (v >> 16) as i16;
        lanes[2] = (v >> 32) as i16;
        lanes[3] = (v >> 48) as i16;
    }
}
