//! Board representation, attack tables, move generation and make-move.
//! Squares: a1 = 0 .. h8 = 63. Pieces: type 0..5 (P N B R Q K), code = colour * 6 + type, 12 = empty.
//! All tables are built at compile time and are small.

pub type Bb = u64;

pub const WHITE: usize = 0;
pub const BLACK: usize = 1;
pub const PAWN: usize = 0;
pub const KNIGHT: usize = 1;
pub const BISHOP: usize = 2;
pub const ROOK: usize = 3;
pub const QUEEN: usize = 4;
pub const KING: usize = 5;
pub const NONE: u8 = 12;
pub const NO_SQ: u8 = 64;

// ---- move encoding: from (6) | to (6) | flag (4) ----
pub type Move = u16;
pub const F_QUIET: u16 = 0;
pub const F_DOUBLE: u16 = 1;
pub const F_OO: u16 = 2;
pub const F_OOO: u16 = 3;
pub const F_CAP: u16 = 4;
pub const F_EP: u16 = 5;
pub const F_PROMO: u16 = 8; // + 0..3 for N B R Q, + 4 if capture

#[inline(always)]
pub fn mv(from: usize, to: usize, flag: u16) -> Move {
    (from as u16) | ((to as u16) << 6) | (flag << 12)
}
#[inline(always)]
pub fn from_sq(m: Move) -> usize {
    (m & 63) as usize
}
#[inline(always)]
pub fn to_sq(m: Move) -> usize {
    ((m >> 6) & 63) as usize
}
#[inline(always)]
pub fn flag(m: Move) -> u16 {
    m >> 12
}
#[inline(always)]
pub fn is_capture(m: Move) -> bool {
    let f = flag(m);
    f == F_CAP || f == F_EP || f >= 12
}
#[inline(always)]
pub fn is_promo(m: Move) -> bool {
    flag(m) >= 8
}
#[inline(always)]
pub fn promo_type(m: Move) -> usize {
    ((flag(m) & 3) + 1) as usize
}

pub fn move_str(m: Move) -> String {
    let name = |s: usize| format!("{}{}", (b'a' + (s & 7) as u8) as char, (s >> 3) + 1);
    let mut s = format!("{}{}", name(from_sq(m)), name(to_sq(m)));
    if is_promo(m) {
        s.push(['n', 'b', 'r', 'q'][promo_type(m) - 1]);
    }
    s
}

// ---- compile-time tables ----
const fn splitmix(state: u64) -> (u64, u64) {
    let s = state.wrapping_add(0x9E37_79B9_7F4A_7C15);
    let mut z = s;
    z = (z ^ (z >> 30)).wrapping_mul(0xBF58_476D_1CE4_E5B9);
    z = (z ^ (z >> 27)).wrapping_mul(0x94D0_49BB_1331_11EB);
    (s, z ^ (z >> 31))
}

pub struct Zobrist {
    pub piece: [[u64; 64]; 12],
    pub castle: [u64; 16],
    pub ep: [u64; 8],
    pub side: u64,
}

const fn make_zobrist() -> Zobrist {
    let mut z = Zobrist {
        piece: [[0; 64]; 12],
        castle: [0; 16],
        ep: [0; 8],
        side: 0,
    };
    let mut st = 0x1234_5678_9ABC_DEF0u64;
    let mut p = 0;
    while p < 12 {
        let mut s = 0;
        while s < 64 {
            let (n, v) = splitmix(st);
            st = n;
            z.piece[p][s] = v;
            s += 1;
        }
        p += 1;
    }
    let mut i = 0;
    while i < 16 {
        let (n, v) = splitmix(st);
        st = n;
        z.castle[i] = v;
        i += 1;
    }
    i = 0;
    while i < 8 {
        let (n, v) = splitmix(st);
        st = n;
        z.ep[i] = v;
        i += 1;
    }
    let (_, v) = splitmix(st);
    z.side = v;
    z
}
pub static ZOB: Zobrist = make_zobrist();

const fn leaper(offsets: &[(i32, i32)]) -> [Bb; 64] {
    let mut t = [0u64; 64];
    let mut s = 0;
    while s < 64 {
        let (f, r) = ((s % 8) as i32, (s / 8) as i32);
        let mut i = 0;
        while i < offsets.len() {
            let (nf, nr) = (f + offsets[i].0, r + offsets[i].1);
            if nf >= 0 && nf < 8 && nr >= 0 && nr < 8 {
                t[s] |= 1u64 << (nr * 8 + nf);
            }
            i += 1;
        }
        s += 1;
    }
    t
}
pub static KNIGHT_ATT: [Bb; 64] = leaper(&[
    (1, 2),
    (2, 1),
    (2, -1),
    (1, -2),
    (-1, -2),
    (-2, -1),
    (-2, 1),
    (-1, 2),
]);
pub static KING_ATT: [Bb; 64] = leaper(&[
    (1, 0),
    (1, 1),
    (0, 1),
    (-1, 1),
    (-1, 0),
    (-1, -1),
    (0, -1),
    (1, -1),
]);
/// PAWN_ATT[c][s]: squares a pawn of colour c on s attacks
pub static PAWN_ATT: [[Bb; 64]; 2] = [leaper(&[(-1, 1), (1, 1)]), leaper(&[(-1, -1), (1, -1)])];

// Rays: directions 0..3 increase the square index (N, NE, E, NW), 4..7 decrease it (S, SW, W, SE).
const DIRS: [(i32, i32); 8] = [
    (0, 1),
    (1, 1),
    (1, 0),
    (-1, 1),
    (0, -1),
    (-1, -1),
    (-1, 0),
    (1, -1),
];
const fn make_rays() -> [[Bb; 64]; 8] {
    let mut t = [[0u64; 64]; 8];
    let mut d = 0;
    while d < 8 {
        let mut s = 0;
        while s < 64 {
            let (mut f, mut r) = ((s % 8) as i32 + DIRS[d].0, (s / 8) as i32 + DIRS[d].1);
            while f >= 0 && f < 8 && r >= 0 && r < 8 {
                t[d][s] |= 1u64 << (r * 8 + f);
                f += DIRS[d].0;
                r += DIRS[d].1;
            }
            s += 1;
        }
        d += 1;
    }
    t
}
pub static RAYS: [[Bb; 64]; 8] = make_rays();

#[inline(always)]
fn ray_pos(d: usize, s: usize, occ: Bb) -> Bb {
    let ray = RAYS[d][s];
    let blk = ray & occ;
    if blk == 0 {
        ray
    } else {
        ray ^ RAYS[d][blk.trailing_zeros() as usize]
    }
}
#[inline(always)]
fn ray_neg(d: usize, s: usize, occ: Bb) -> Bb {
    let ray = RAYS[d][s];
    let blk = ray & occ;
    if blk == 0 {
        ray
    } else {
        ray ^ RAYS[d][63 - blk.leading_zeros() as usize]
    }
}
#[inline(always)]
pub fn rook_att(s: usize, occ: Bb) -> Bb {
    ray_pos(0, s, occ) | ray_pos(2, s, occ) | ray_neg(4, s, occ) | ray_neg(6, s, occ)
}
#[inline(always)]
pub fn bishop_att(s: usize, occ: Bb) -> Bb {
    ray_pos(1, s, occ) | ray_pos(3, s, occ) | ray_neg(5, s, occ) | ray_neg(7, s, occ)
}

/// Castling-rights mask applied for every square a move touches (bits: 1 WK, 2 WQ, 4 BK, 8 BQ).
const fn make_castle_mask() -> [u8; 64] {
    let mut t = [15u8; 64];
    t[0] = 15 & !2;
    t[4] = 15 & !3;
    t[7] = 15 & !1;
    t[56] = 15 & !8;
    t[60] = 15 & !12;
    t[63] = 15 & !4;
    t
}
static CASTLE_MASK: [u8; 64] = make_castle_mask();

// ---- move list ----
pub const MAX_MOVES: usize = 220;
pub struct MoveList {
    pub m: [Move; MAX_MOVES],
    pub n: usize,
}
impl MoveList {
    #[inline(always)]
    pub fn new() -> MoveList {
        MoveList {
            m: [0; MAX_MOVES],
            n: 0,
        }
    }
}
/// Where move generation writes: a fixed list, or a slice of the search's shared move pool
struct Out<'a> {
    m: &'a mut [Move],
    n: usize,
}
impl Out<'_> {
    #[inline(always)]
    fn push(&mut self, m: Move) {
        self.m[self.n] = m;
        self.n += 1;
    }
}

// ---- the position ----
#[derive(Clone, Copy)]
pub struct Board {
    pub pc: [Bb; 6],
    pub col: [Bb; 2],
    pub sq: [u8; 64],
    pub stm: usize,
    pub castle: u8,
    pub ep: u8,
    pub half: u8,
    pub key: u64,
}

impl Board {
    pub fn start() -> Board {
        Board::from_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1").unwrap()
    }

    pub fn from_fen(fen: &str) -> Option<Board> {
        let f: Vec<&str> = fen.split_whitespace().collect();
        if f.len() < 2 {
            return None;
        }
        let mut b = Board {
            pc: [0; 6],
            col: [0; 2],
            sq: [NONE; 64],
            stm: WHITE,
            castle: 0,
            ep: NO_SQ,
            half: 0,
            key: 0,
        };
        let (mut rank, mut file) = (7i32, 0i32);
        for c in f[0].chars() {
            if c == '/' {
                rank -= 1;
                file = 0;
            } else if let Some(d) = c.to_digit(10) {
                file += d as i32;
            } else {
                let t = match c.to_ascii_lowercase() {
                    'p' => 0,
                    'n' => 1,
                    'b' => 2,
                    'r' => 3,
                    'q' => 4,
                    'k' => 5,
                    _ => return None,
                };
                if !(0..8).contains(&rank) || !(0..8).contains(&file) {
                    return None;
                }
                let colour = if c.is_ascii_uppercase() { WHITE } else { BLACK };
                b.put((rank * 8 + file) as usize, (colour * 6 + t) as u8);
                file += 1;
            }
        }
        b.stm = if f[1] == "b" { BLACK } else { WHITE };
        if let Some(c) = f.get(2) {
            for ch in c.chars() {
                b.castle |= match ch {
                    'K' => 1,
                    'Q' => 2,
                    'k' => 4,
                    'q' => 8,
                    _ => 0,
                };
            }
        }
        if let Some(&[fl @ b'a'..=b'h', rk @ b'1'..=b'8']) = f.get(3).map(|s| s.as_bytes()) {
            b.ep = (fl - b'a') + 8 * (rk - b'1');
        }
        b.half = f.get(4).and_then(|s| s.parse().ok()).unwrap_or(0);
        b.key = b.compute_key();
        Some(b)
    }

    pub fn compute_key(&self) -> u64 {
        let mut k = 0;
        for s in 0..64 {
            if self.sq[s] != NONE {
                k ^= ZOB.piece[self.sq[s] as usize][s];
            }
        }
        k ^= ZOB.castle[self.castle as usize];
        if self.ep != NO_SQ {
            k ^= ZOB.ep[(self.ep & 7) as usize];
        }
        if self.stm == BLACK {
            k ^= ZOB.side;
        }
        k
    }

    #[inline(always)]
    fn put(&mut self, s: usize, code: u8) {
        let bit = 1u64 << s;
        self.pc[(code % 6) as usize] |= bit;
        self.col[(code / 6) as usize] |= bit;
        self.sq[s] = code;
    }
    #[inline(always)]
    fn put_k(&mut self, s: usize, code: u8) {
        self.put(s, code);
        self.key ^= ZOB.piece[code as usize][s];
    }
    #[inline(always)]
    fn remove_k(&mut self, s: usize) {
        let code = self.sq[s];
        let bit = !(1u64 << s);
        self.pc[(code % 6) as usize] &= bit;
        self.col[(code / 6) as usize] &= bit;
        self.sq[s] = NONE;
        self.key ^= ZOB.piece[code as usize][s];
    }

    #[inline(always)]
    pub fn occ(&self) -> Bb {
        self.col[0] | self.col[1]
    }
    #[inline(always)]
    pub fn pieces(&self, c: usize, t: usize) -> Bb {
        self.pc[t] & self.col[c]
    }
    #[inline(always)]
    pub fn king_sq(&self, c: usize) -> usize {
        self.pieces(c, KING).trailing_zeros() as usize
    }

    /// Is square s attacked by colour `by`?
    #[inline(always)]
    pub fn attacked(&self, s: usize, by: usize, occ: Bb) -> bool {
        let them = self.col[by];
        (PAWN_ATT[by ^ 1][s] & self.pc[PAWN] & them) != 0
            || (KNIGHT_ATT[s] & self.pc[KNIGHT] & them) != 0
            || (KING_ATT[s] & self.pc[KING] & them) != 0
            || (bishop_att(s, occ) & (self.pc[BISHOP] | self.pc[QUEEN]) & them) != 0
            || (rook_att(s, occ) & (self.pc[ROOK] | self.pc[QUEEN]) & them) != 0
    }

    /// All pieces of both colours attacking s
    #[inline(always)]
    pub fn attackers(&self, s: usize, occ: Bb) -> Bb {
        (PAWN_ATT[BLACK][s] & self.pieces(WHITE, PAWN))
            | (PAWN_ATT[WHITE][s] & self.pieces(BLACK, PAWN))
            | (KNIGHT_ATT[s] & self.pc[KNIGHT])
            | (KING_ATT[s] & self.pc[KING])
            | (bishop_att(s, occ) & (self.pc[BISHOP] | self.pc[QUEEN]))
            | (rook_att(s, occ) & (self.pc[ROOK] | self.pc[QUEEN]))
    }

    #[inline(always)]
    pub fn in_check(&self) -> bool {
        self.attacked(self.king_sq(self.stm), self.stm ^ 1, self.occ())
    }

    /// Pseudo-legal moves (captures and promotions only when `noisy`)
    pub fn gen(&self, list: &mut MoveList, noisy: bool) {
        list.n = self.gen_into(&mut list.m, noisy);
    }
    /// Same, into a slice with room for MAX_MOVES; returns the count
    #[inline(never)]
    pub fn gen_into(&self, out: &mut [Move], noisy: bool) -> usize {
        let mut o = Out { m: out, n: 0 };
        self.gen_out(&mut o, noisy);
        o.n
    }
    #[inline(always)]
    fn gen_out(&self, list: &mut Out, noisy: bool) {
        let us = self.stm;
        let them = us ^ 1;
        let occ = self.occ();
        let own = self.col[us];
        let enemy = self.col[them];
        let targets = if noisy { enemy } else { !own };

        // pawns
        let pawns = self.pieces(us, PAWN);
        let (up, rank7, rank3): (i32, Bb, Bb) = if us == WHITE {
            (8, 0x00FF_0000_0000_0000, 0x0000_0000_00FF_0000)
        } else {
            (-8, 0x0000_0000_0000_FF00, 0x0000_FF00_0000_0000)
        };
        let shift = |b: Bb| if us == WHITE { b << 8 } else { b >> 8 };
        let promo_pawns = pawns & rank7;
        let rest = pawns & !rank7;
        // pushes
        let one = shift(rest) & !occ;
        if !noisy {
            let mut b = one;
            while b != 0 {
                let to = b.trailing_zeros() as usize;
                b &= b - 1;
                list.push(mv((to as i32 - up) as usize, to, F_QUIET));
            }
            let mut b = shift(one & rank3) & !occ;
            while b != 0 {
                let to = b.trailing_zeros() as usize;
                b &= b - 1;
                list.push(mv((to as i32 - 2 * up) as usize, to, F_DOUBLE));
            }
        }
        // captures
        let mut b = rest;
        while b != 0 {
            let from = b.trailing_zeros() as usize;
            b &= b - 1;
            let mut a = PAWN_ATT[us][from] & enemy;
            while a != 0 {
                let to = a.trailing_zeros() as usize;
                a &= a - 1;
                list.push(mv(from, to, F_CAP));
            }
            if self.ep != NO_SQ && PAWN_ATT[us][from] & (1u64 << self.ep) != 0 {
                list.push(mv(from, self.ep as usize, F_EP));
            }
        }
        // promotions (always generated: they are noisy)
        let mut b = promo_pawns;
        while b != 0 {
            let from = b.trailing_zeros() as usize;
            b &= b - 1;
            let to = (from as i32 + up) as usize;
            if occ & (1u64 << to) == 0 {
                for p in (0..4).rev() {
                    if noisy && p != 3 {
                        continue; // quiescence: queen promotions only
                    }
                    list.push(mv(from, to, F_PROMO + p));
                }
            }
            let mut a = PAWN_ATT[us][from] & enemy;
            while a != 0 {
                let to = a.trailing_zeros() as usize;
                a &= a - 1;
                for p in (0..4).rev() {
                    if noisy && p != 3 {
                        continue;
                    }
                    list.push(mv(from, to, F_PROMO + 4 + p));
                }
            }
        }

        // pieces
        for t in KNIGHT..=KING {
            let mut b = self.pieces(us, t);
            while b != 0 {
                let from = b.trailing_zeros() as usize;
                b &= b - 1;
                let att = match t {
                    KNIGHT => KNIGHT_ATT[from],
                    BISHOP => bishop_att(from, occ),
                    ROOK => rook_att(from, occ),
                    QUEEN => bishop_att(from, occ) | rook_att(from, occ),
                    _ => KING_ATT[from],
                };
                let mut a = att & targets;
                while a != 0 {
                    let to = a.trailing_zeros() as usize;
                    a &= a - 1;
                    list.push(mv(
                        from,
                        to,
                        if enemy & (1u64 << to) != 0 {
                            F_CAP
                        } else {
                            F_QUIET
                        },
                    ));
                }
            }
        }

        // castling
        if !noisy && self.castle != 0 {
            let (base, k_bit, q_bit) = if us == WHITE {
                (0usize, 1u8, 2u8)
            } else {
                (56, 4, 8)
            };
            if self.castle & (k_bit | q_bit) != 0 && !self.attacked(base + 4, them, occ) {
                if self.castle & k_bit != 0
                    && occ & (0x60u64 << base) == 0
                    && !self.attacked(base + 5, them, occ)
                    && !self.attacked(base + 6, them, occ)
                {
                    list.push(mv(base + 4, base + 6, F_OO));
                }
                if self.castle & q_bit != 0
                    && occ & (0x0Eu64 << base) == 0
                    && !self.attacked(base + 3, them, occ)
                    && !self.attacked(base + 2, them, occ)
                {
                    list.push(mv(base + 4, base + 2, F_OOO));
                }
            }
        }
    }

    /// Plays a pseudo-legal move. Returns false (board unusable) if it leaves the mover's king in check.
    #[inline(always)]
    pub fn make(&mut self, m: Move) -> bool {
        let (from, to, f) = (from_sq(m), to_sq(m), flag(m));
        let us = self.stm;
        let code = self.sq[from];
        self.key ^= ZOB.castle[self.castle as usize];
        if self.ep != NO_SQ {
            self.key ^= ZOB.ep[(self.ep & 7) as usize];
            self.ep = NO_SQ;
        }
        self.half = self.half.saturating_add(1);
        if f == F_EP {
            self.remove_k(to ^ 8);
            self.half = 0;
        } else if self.sq[to] != NONE {
            self.remove_k(to);
            self.half = 0;
        }
        self.remove_k(from);
        let placed = if f >= 8 {
            (us * 6 + promo_type(m)) as u8
        } else {
            code
        };
        self.put_k(to, placed);
        if (code % 6) as usize == PAWN {
            self.half = 0;
            if f == F_DOUBLE {
                self.ep = ((from + to) / 2) as u8;
                self.key ^= ZOB.ep[(self.ep & 7) as usize];
            }
        }
        if f == F_OO {
            self.remove_k(to + 1);
            self.put_k(to - 1, (us * 6 + ROOK) as u8);
        } else if f == F_OOO {
            self.remove_k(to - 2);
            self.put_k(to + 1, (us * 6 + ROOK) as u8);
        }
        self.castle &= CASTLE_MASK[from] & CASTLE_MASK[to];
        self.key ^= ZOB.castle[self.castle as usize];
        self.stm ^= 1;
        self.key ^= ZOB.side;
        !self.attacked(self.king_sq(us), us ^ 1, self.occ())
    }

    #[inline(always)]
    pub fn make_null(&mut self) {
        if self.ep != NO_SQ {
            self.key ^= ZOB.ep[(self.ep & 7) as usize];
            self.ep = NO_SQ;
        }
        self.stm ^= 1;
        self.key ^= ZOB.side;
        self.half = self.half.saturating_add(1);
    }

    /// Does the side to move have a piece other than pawns and king?
    #[inline(always)]
    pub fn has_non_pawn(&self) -> bool {
        self.col[self.stm] & !(self.pc[PAWN] | self.pc[KING]) != 0
    }

    pub fn parse_move(&self, s: &str) -> Option<Move> {
        let mut list = MoveList::new();
        self.gen(&mut list, false);
        for i in 0..list.n {
            let m = list.m[i];
            if move_str(m) == s {
                let mut b = *self;
                if b.make(m) {
                    return Some(m);
                }
            }
        }
        None
    }
}
