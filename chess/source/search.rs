//! Alpha-beta search: iterative deepening, principal variation search,
//! a small transposition table, null move, late move reductions, reverse futility pruning,
//! killers and history, quiescence search with static exchange pruning.

use crate::board::*;

pub const MATE: i32 = 30_000;
pub const INF: i32 = 31_000;
const MAX_PLY: usize = 100;
/// move pool entries (6 bytes each); a node that would overflow it is scored statically
const POOL: usize = 4096;
const SEE_VAL: [i32; 6] = [100, 320, 330, 500, 950, 20_000];

// ---- transposition table: one u64 per entry ----
// key16 | move16 | score16 | depth8 | bound2
const B_EXACT: u64 = 1;
const B_LOWER: u64 = 2;
const B_UPPER: u64 = 3;

pub struct Tt {
    pub t: Vec<u64>,
    mask: usize,
}
impl Tt {
    pub fn new(log2: u32) -> Tt {
        Tt {
            t: vec![0; 1 << log2],
            mask: (1 << log2) - 1,
        }
    }
    #[inline(always)]
    fn probe(&self, key: u64) -> Option<(Move, i32, i32, u64)> {
        let e = self.t[key as usize & self.mask];
        if e == 0 || (e >> 48) != (key >> 48) {
            return None;
        }
        let m = (e >> 32) as u16;
        let score = (e >> 16) as u16 as i16 as i32;
        let depth = ((e >> 8) & 0xFF) as i8 as i32;
        Some((m, score, depth, e & 3))
    }
    #[inline(always)]
    fn store(&mut self, key: u64, m: Move, score: i32, depth: i32, bound: u64) {
        let i = key as usize & self.mask;
        let old = self.t[i];
        // keep a deeper entry for the same position unless this one is exact
        if old != 0
            && (old >> 48) == (key >> 48)
            && ((old >> 8) & 0xFF) as i8 as i32 > depth
            && bound != B_EXACT
        {
            return;
        }
        let m = if m == 0 && (old >> 48) == (key >> 48) {
            (old >> 32) as u16
        } else {
            m
        };
        self.t[i] = (key & 0xFFFF_0000_0000_0000)
            | ((m as u64) << 32)
            | (((score as i16) as u16 as u64) << 16)
            | (((depth.clamp(-1, 127) as i8) as u8 as u64) << 8)
            | bound;
    }
}

#[inline(always)]
fn score_to_tt(s: i32, ply: usize) -> i32 {
    if s > MATE - 200 {
        s + ply as i32
    } else if s < -MATE + 200 {
        s - ply as i32
    } else {
        s
    }
}
#[inline(always)]
fn score_from_tt(s: i32, ply: usize) -> i32 {
    if s > MATE - 200 {
        s - ply as i32
    } else if s < -MATE + 200 {
        s + ply as i32
    } else {
        s
    }
}

/// Static exchange evaluation of a capture on its target square
pub fn see(b: &Board, m: Move) -> i32 {
    let (from, to) = (from_sq(m), to_sq(m));
    let mut occ = b.occ() ^ (1u64 << from);
    let mut gain = [0i32; 32];
    gain[0] = if flag(m) == F_EP {
        SEE_VAL[PAWN]
    } else if b.sq[to] != NONE {
        SEE_VAL[(b.sq[to] % 6) as usize]
    } else {
        0
    };
    let mut attacker = (b.sq[from] % 6) as usize;
    if is_promo(m) {
        attacker = promo_type(m);
        gain[0] += SEE_VAL[attacker] - SEE_VAL[PAWN];
    }
    let mut side = b.stm ^ 1;
    let mut attackers = b.attackers(to, occ) & occ;
    let mut d = 0;
    loop {
        d += 1;
        gain[d] = SEE_VAL[attacker] - gain[d - 1];
        let mine = attackers & b.col[side];
        if mine == 0 || d >= 31 {
            break;
        }
        let mut next = KING;
        for t in PAWN..=KING {
            if mine & b.pc[t] != 0 {
                next = t;
                break;
            }
        }
        let bit = mine & b.pc[next];
        occ ^= bit & bit.wrapping_neg();
        attackers = b.attackers(to, occ) & occ;
        attacker = next;
        side ^= 1;
    }
    while d > 1 {
        d -= 1;
        gain[d - 1] = -((-gain[d - 1]).max(gain[d]));
    }
    gain[0]
}

pub struct Search {
    pub tt: Tt,
    killers: [[Move; 2]; MAX_PLY + 1],
    history: [[i32; 64]; 12],
    /// keys of the game so far and of the current search path
    pub keys: Vec<u64>,
    pub nodes: u64,
    lmr: [[u8; 64]; 64],
    root_best: Move,
    /// shared move pool: each ply uses only the moves it generated, so stack frames stay small
    pm: Vec<Move>,
    ps: Vec<i32>,
    top: usize,
    accs: Vec<crate::nnue::Acc>,
    /// score of the last completed iteration of the last search (side to move, centipawns)
    pub last_score: i32,
}

impl Search {
    pub fn new(tt_log2: u32) -> Search {
        let mut lmr = [[0u8; 64]; 64];
        for d in 1..64 {
            for n in 1..64 {
                lmr[d][n] = (0.75 + (d as f64).ln() * (n as f64).ln() / 2.25) as u8;
            }
        }
        Search {
            tt: Tt::new(tt_log2),
            killers: [[0; 2]; MAX_PLY + 1],
            history: [[0; 64]; 12],
            keys: Vec::with_capacity(512),
            nodes: 0,
            lmr,
            root_best: 0,
            pm: vec![0; POOL],
            ps: vec![0; POOL],
            top: 0,
            accs: vec![
                crate::nnue::Acc {
                    v: [[0; crate::nnue::U]; 2]
                };
                MAX_PLY + 2
            ],
            last_score: 0,
        }
    }

    #[inline(always)]
    fn is_repetition(&self, key: u64, half: u8) -> bool {
        let n = self.keys.len();
        let back = (half as usize).min(n);
        let mut i = 2;
        while i <= back {
            if self.keys[n - i] == key {
                return true;
            }
            i += 2;
        }
        false
    }

    fn eval(&self, b: &Board, ply: usize) -> i32 {
        self.accs[ply].evaluate(b.stm)
    }

    /// Child accumulator for move m from b (at ply) into ply + 1
    #[inline(always)]
    fn push_acc(&mut self, ply: usize, b: &Board, m: Move) {
        let (lo, hi) = self.accs.split_at_mut(ply + 1);
        hi[0].update_from(&lo[ply], b, m);
    }

    /// Generates moves into the pool; None if the pool is too full (the caller scores the node statically)
    #[inline(always)]
    fn gen_pool(&mut self, b: &Board, noisy: bool) -> Option<(usize, usize)> {
        let base = self.top;
        if base + MAX_MOVES > POOL {
            return None;
        }
        let n = b.gen_into(&mut self.pm[base..base + MAX_MOVES], noisy);
        self.top = base + n;
        Some((base, base + n))
    }

    fn order(&mut self, b: &Board, base: usize, end: usize, tt_move: Move, ply: usize) {
        for i in base..end {
            let m = self.pm[i];
            self.ps[i] = if m == tt_move {
                1 << 30
            } else if is_capture(m) {
                let victim = if flag(m) == F_EP {
                    PAWN
                } else {
                    (b.sq[to_sq(m)] % 6) as usize
                };
                let s = (1 << 20) + SEE_VAL[victim] * 8 - (b.sq[from_sq(m)] % 6) as i32;
                if see(b, m) >= 0 {
                    s + (1 << 24)
                } else {
                    s
                }
            } else if is_promo(m) {
                (1 << 23) + promo_type(m) as i32
            } else if m == self.killers[ply][0] {
                (1 << 22) + 1
            } else if m == self.killers[ply][1] {
                1 << 22
            } else {
                self.history[b.sq[from_sq(m)] as usize][to_sq(m)]
            };
        }
    }

    /// Selection sort step: brings the best remaining move to position i
    #[inline(always)]
    fn pick(&mut self, i: usize, end: usize) -> (Move, i32) {
        let mut best = i;
        for j in i + 1..end {
            if self.ps[j] > self.ps[best] {
                best = j;
            }
        }
        self.pm.swap(i, best);
        self.ps.swap(i, best);
        (self.pm[i], self.ps[i])
    }

    fn qsearch(&mut self, b: &Board, ply: usize, mut alpha: i32, beta: i32) -> i32 {
        self.nodes += 1;
        let in_check = b.in_check();
        let stand = if in_check {
            -MATE + ply as i32
        } else {
            self.eval(b, ply)
        };
        if !in_check {
            if stand >= beta {
                return stand;
            }
            if stand > alpha {
                alpha = stand;
            }
        }
        if ply >= MAX_PLY {
            return stand;
        }
        let Some((base, end)) = self.gen_pool(b, !in_check) else {
            return if in_check { self.eval(b, ply) } else { stand };
        };
        self.order(b, base, end, 0, ply);
        let mut best = stand;
        let mut legal = 0;
        for i in base..end {
            let (m, score) = self.pick(i, end);
            if !in_check && is_capture(m) && score < (1 << 24) && !is_promo(m) {
                continue; // losing capture by exchange evaluation
            }
            let mut nb = *b;
            if !nb.make(m) {
                continue;
            }
            legal += 1;
            self.push_acc(ply, b, m);
            let s = -self.qsearch(&nb, ply + 1, -beta, -alpha);
            if s > best {
                best = s;
                if s > alpha {
                    alpha = s;
                    if s >= beta {
                        break;
                    }
                }
            }
        }
        self.top = base;
        if in_check && legal == 0 {
            return -MATE + ply as i32;
        }
        best
    }

    fn negamax(
        &mut self,
        b: &Board,
        mut depth: i32,
        ply: usize,
        mut alpha: i32,
        beta: i32,
        can_null: bool,
    ) -> i32 {
        let pv = beta - alpha > 1;
        if ply > 0 {
            if b.half >= 100 || self.is_repetition(b.key, b.half) {
                return 0;
            }
            // mate distance pruning
            let a = alpha.max(-MATE + ply as i32);
            let bt = beta.min(MATE - ply as i32 - 1);
            if a >= bt {
                return a;
            }
        }
        let in_check = b.in_check();
        if in_check {
            depth += 1;
        }
        if depth <= 0 || ply >= MAX_PLY {
            return self.qsearch(b, ply, alpha, beta);
        }
        self.nodes += 1;

        let mut tt_move = 0;
        if let Some((m, s, d, bound)) = self.tt.probe(b.key) {
            tt_move = m;
            let s = score_from_tt(s, ply);
            if !pv && d >= depth && ply > 0 {
                if bound == B_EXACT
                    || (bound == B_LOWER && s >= beta)
                    || (bound == B_UPPER && s <= alpha)
                {
                    return s;
                }
            }
        }

        let eval = if in_check { -INF } else { self.eval(b, ply) };
        if !pv && !in_check {
            // reverse futility pruning
            if depth <= 6 && eval - 90 * depth >= beta && eval.abs() < MATE - 200 {
                return eval;
            }
            // null move
            if can_null && depth >= 3 && eval >= beta && b.has_non_pawn() {
                let r = 3 + depth / 4;
                let mut nb = *b;
                nb.make_null();
                self.accs[ply + 1] = self.accs[ply];
                self.keys.push(b.key);
                let s = -self.negamax(&nb, depth - 1 - r, ply + 1, -beta, -beta + 1, false);
                self.keys.pop();
                if s >= beta {
                    return if s > MATE - 200 { beta } else { s };
                }
            }
        }
        // internal iterative reduction: no move to try first
        if tt_move == 0 && depth >= 5 && pv {
            depth -= 1;
        }

        let Some((base, end)) = self.gen_pool(b, false) else {
            return if in_check { 0 } else { eval };
        };
        self.order(b, base, end, tt_move, ply);

        let orig_alpha = alpha;
        let mut best = -INF;
        let mut best_move = 0;
        let mut legal = 0;
        let mut quiets: [Move; 64] = [0; 64];
        let mut nq = 0;
        self.keys.push(b.key);
        for i in base..end {
            let (m, _) = self.pick(i, end);
            let quiet = !is_capture(m) && !is_promo(m);
            // late move pruning and futility at shallow depth
            if !pv && !in_check && quiet && best > -MATE + 200 {
                if depth <= 3 && legal >= 4 + 4 * depth * depth {
                    continue;
                }
                if depth <= 4 && eval + 100 + 90 * depth <= alpha {
                    continue;
                }
            }
            let mut nb = *b;
            if !nb.make(m) {
                continue;
            }
            legal += 1;
            self.push_acc(ply, b, m);
            let gives_check = nb.in_check();
            let mut s;
            if legal == 1 {
                s = -self.negamax(&nb, depth - 1, ply + 1, -beta, -alpha, true);
            } else {
                let mut r = 0;
                if depth >= 3 && legal > 2 && quiet && !in_check && !gives_check {
                    r = self.lmr[depth.min(63) as usize][legal.min(63) as usize] as i32;
                    if pv {
                        r -= 1;
                    }
                    if m == self.killers[ply][0] || m == self.killers[ply][1] {
                        r -= 1;
                    }
                    r = r.clamp(0, depth - 2);
                }
                s = -self.negamax(&nb, depth - 1 - r, ply + 1, -alpha - 1, -alpha, true);
                if s > alpha && r > 0 {
                    s = -self.negamax(&nb, depth - 1, ply + 1, -alpha - 1, -alpha, true);
                }
                if s > alpha && s < beta {
                    s = -self.negamax(&nb, depth - 1, ply + 1, -beta, -alpha, true);
                }
            }
            if s > best {
                best = s;
                best_move = m;
                if s > alpha {
                    alpha = s;
                    if ply == 0 {
                        self.root_best = m;
                    }
                    if s >= beta {
                        if quiet {
                            if self.killers[ply][0] != m {
                                self.killers[ply][1] = self.killers[ply][0];
                                self.killers[ply][0] = m;
                            }
                            let bonus = depth * depth;
                            let pc = b.sq[from_sq(m)] as usize;
                            let h = &mut self.history[pc][to_sq(m)];
                            *h += bonus - *h * bonus.abs() / 16384;
                            for &q in &quiets[..nq] {
                                let pq = b.sq[from_sq(q)] as usize;
                                let h = &mut self.history[pq][to_sq(q)];
                                *h += -bonus - *h * bonus.abs() / 16384;
                            }
                        }
                        break;
                    }
                }
            }
            if quiet && nq < 64 {
                quiets[nq] = m;
                nq += 1;
            }
        }
        self.keys.pop();
        self.top = base;
        if legal == 0 {
            return if in_check { -MATE + ply as i32 } else { 0 };
        }
        let bound = if best >= beta {
            B_LOWER
        } else if best > orig_alpha {
            B_EXACT
        } else {
            B_UPPER
        };
        self.tt
            .store(b.key, best_move, score_to_tt(best, ply), depth, bound);
        best
    }

    /// Four full-window iterations from fresh search state.
    pub fn go(&mut self, b: &Board) -> Move {
        self.accs[0] = crate::nnue::Acc::refresh(b);
        // a legal fallback move
        let mut list = MoveList::new();
        b.gen(&mut list, false);
        let mut fallback = 0;
        for i in 0..list.n {
            let mut nb = *b;
            if nb.make(list.m[i]) {
                fallback = list.m[i];
                break;
            }
        }
        if fallback == 0 {
            self.last_score = if b.in_check() { -MATE } else { 0 };
            return 0;
        }
        let mut best = fallback;
        let mut score = 0;
        for depth in 1..=4 {
            self.root_best = 0;
            score = self.negamax(b, depth, 0, -INF, INF, false);
            if self.root_best != 0 {
                best = self.root_best;
            }
            if score.abs() > MATE - 100 {
                break;
            }
        }
        self.last_score = score;
        best
    }
}
