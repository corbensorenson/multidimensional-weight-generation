#let name = "Multidimensional Weight Generation"
#set document(title: name + " — One Address Rule for Storing, Training and Decoding Neural Network Weights", author: "Corben Sorenson", keywords: ("multidimensional representation", "weight generation", "on-demand computation", "caching", "neural networks"))
#let navy = rgb("#142f42")
#let teal = rgb("#006b64")
#let grey = rgb("#405762")
#let tint = rgb("#edf6f4")
#let rule = rgb("#b7cecd")
#let sans = "Libertinus Serif"
#let labeltext(body) = text(font: sans, size: 9pt, fill: teal, weight: "bold", body)
#set page(paper: "us-letter", margin: (x: 0.98in, top: 0.86in, bottom: 0.88in),
  header: context if counter(page).get().first() > 1 [
    #labeltext[MULTIDIMENSIONAL WEIGHT GENERATION] #h(1fr) #text(font: sans, size: 9pt, fill: grey)[Corben Sorenson]
    #v(-4pt)#line(length: 100%, stroke: .55pt + rule)
  ],
  footer: context [
    #line(length: 100%, stroke: .55pt + rule)
    #v(-3pt)#text(font: sans, size: 8.8pt, fill: grey)[Multi Dimension Matrix #h(1fr) #counter(page).display("1")]
  ])
#set text(font: "Libertinus Serif", size: 11pt, fill: navy, lang: "en")
#set par(justify: true, leading: .57em, spacing: .79em)
#set heading(numbering: "1.1")
#show heading: set text(font: sans, fill: navy)
#show heading.where(level: 1): set text(size: 17pt)
#show heading.where(level: 2): set text(size: 13.5pt, fill: teal)
#show heading: set block(above: 1.12em, below: .64em)
#show link: set text(fill: teal)
#set table(stroke: none, inset: (x: 5pt, y: 4.3pt), fill: (_, y) => if y == 0 { navy } else if calc.even(y) { tint })
#show table: set par(justify: false)
#show table: set text(font: sans, size: 9.6pt)
#set figure(gap: 7pt, placement: none)
#show figure: set block(above: 13pt, below: 13pt)
#show figure.caption: set text(size: 9.7pt, fill: grey)
#show figure.caption: set align(left)
#show figure.where(kind: table): set figure.caption(position: top)
#let hd(..cells) = table.header(..cells.pos().map(x => text(fill: white, weight: "bold", x)))
#let note(body) = block(width: 100%, fill: tint, stroke: (left: 2.2pt + teal), inset: 10pt, radius: 1pt, body)
#let minor(body) = block(width: 100%, text(size: 9.6pt, fill: grey, body))
#let tsv(file) = csv("../results/" + file + ".tsv", delimiter: "\t").slice(1)


#let tt(body) = block(above:7pt,below:4pt,width:100%,text(size:10.4pt,weight:"bold",fill:teal,body))

#labeltext[MULTI DIMENSION MATRIX      /      PAPER 1]
#v(6pt)
#text(size:25pt, weight:"bold")[Multidimensional Weight Generation] \
#text(size:16.2pt, fill:teal)[One Address Rule for Storing, Training and Decoding \
Neural Network Weights]
#v(5pt)
#text(size:13pt, weight:"bold")[Corben Sorenson]
#v(3pt)
#line(length:100%,stroke:1pt + teal)
#set par(leading:.49em,spacing:.64em)
*Abstract.* Give each connection an address and generate its weight from a small set of trained values. One rule specifies what to store, which weights learn together and what a reader can compute on demand. We test the learning and decoding consequences on different models. On 50,000 previously examined QMNIST digits, models with 377 trained values made 25.0% fewer errors with relative orientation sharing (as in group convolution) than with fixed scrambled sharing and 19.7% fewer than with cyclic sharing. Ten paired starts held width, reuse and spatial transformations fixed. In chess, 7,168 factors define 49,152 weights. For each of six trained networks, 14,740 bytes reproduced the complete 98,700-byte integer export exactly. Across six games with one of these networks, an 80-group cache used 27.0% less charged work (weighted instructions including a memory surcharge) than a lossless sparse table of similar size. Against the packed table it retained 41.8% fewer bytes but used 3.3% more charged work and 12.3% more CPU. Fill counts predict the cost gap between cache sizes and estimate when generation would break even.

= One rule, three consequences

A neural network usually stores every weight separately. Suppose instead that each weight has an address, and a short rule computes it from a few shared numbers. That choice fixes what must be stored, which weights learn together and what can be computed only when needed.

The idea began as a compression scheme. Eight lists of four numbers can define 65,536 sums. On that synthetic sequence the additive corner rule took 68 bytes on the original grid and needed 58,975 corrections on sixteen binary axes. A sliding window worked better on our Wikipedia archive. We missed both targets, but the scheme raised a better question. Which connections should a network update together?

*From storage to an update.* For an address $a$, a rule $W_a = G(theta,a)$ generates the *inner weight* from trainable *outer values* $theta$. Zhou’s Universal Hypernetwork @zhou2026uhn generates each scalar from its layer, parameter type and position. Our reader’s cost depends on which requests repeat, what it keeps and how the hardware performs the work.

Two pawns on the same file can share a file value across ranks. A gradient from one position can then change how the other is scored. At inference the engine can request one piece’s weights without building the whole board table.

#note[*What we test* \
*Storage.* Count how many weights depend on each trained value. \
*Learning.* Change only the assignment of equally reused values in a digit classifier. \
*Decoding.* Keep the integer network fixed and vary how much a chess engine retains.]

*Training scope.* Our optimizers update the compact parameters. Our chess, digit and recurrent trainers expanded weights for computation. These counts establish no reduction in peak training memory.

#minor[*Code and results* #h(5pt) #link("https://github.com/corbensorenson/multidimensional-weight-generation")[https://github.com/corbensorenson/multidimensional-weight-generation]]

#v(1fr)
#minor[*Use of AI.* Under Corben Sorenson’s direction, Anthropic’s Claude and OpenAI’s Codex helped implement experiments, analyze results, draft this paper and check its claims. Nobody outside the project has reproduced the results. The author is responsible for the manuscript.]
#pagebreak()

#set par(leading:.48em,spacing:.63em)
== How much does one value control?

Take three lists $A,B,C$, each with three numbers. The address $(i,j,k)$ selects one entry per list. With $W_(i j k)=A_i+B_j+C_k$, nine trained values define a three-dimensional hypercube of 27 weights. Changing $A_2$ changes nine weights. A decoder asked for one cell needs only three numbers. With $n$ lists of length $k$, the counts become $n k$ and $k^n$.

*Count the links twice.* Draw a link from each outer value to each weight that depends on it. Count a repeated use within a weight once. For $M$ inner weights, $P$ distinct outer values and $E$ links, the average number of inputs per weight is $r=E/M$. Counting the same links from the other end gives
$ "mean weights per outer value" = E/P = r times M/P. $
A dependency need not produce a change. Derivatives can vanish and gradients can cancel. A decoder can reuse a fetch. The ratio $M/P$ counts coefficients within one component.

#tt[Table 1. Dependency counts for four components]
#table(columns:(1.65fr,auto,auto,auto,auto,auto),align:(left,right,right,right,right,right),
 hd([Component],[$M$],[$P$],[Inputs $r$],[$M/P$],[Mean reuse]),
 [Additive hypercube],[27],[9],[3],[3],[9],
 [Four digit mixers],[1,152],[144],[1],[8],[8],
 [Chess input layer],[49,152],[7,168],[12],[6.857],[82.3],
 [Recurrent input matrix],[32,768],[12,288],[64],[2.667],[170.7])
#minor[Only the mixing weights count for digits. The recurrent example sums 32 products of two entries in a 512 × 64 matrix (Appendix D.4). The chess count excludes padding and repeated use by reflected partners.]

== What sharing keeps of a gradient

At a smooth point with no separate outer regularizer, suppose every weight belongs to one group of $m$ exact copies. Let $g$ be the gradient with respect to the individual weights. Replace each group’s entries by their mean to obtain the projection $Pi g$. The trained value receives the *sum*, so a plain gradient step of size $eta$ gives $Delta W = -eta m Pi g$. The first-order loss decrease is $eta m norm(Pi g)^2$.

For a fixed nonzero gradient with mean zero over $M>1$ positions, draw a uniform partition into groups of $m$ independently of the gradient, with $m$ dividing $M$. The expected fraction retained is
$ frac(bb(E) norm(Pi g)^2, norm(g)^2) = (M-m)/(m(M-1)) approx 1/m quad (M >> m). $
Gradients $+2$ and $-2$ cancel if tied, whereas $+2$ and $+2$ survive intact. The constant component always survives. Appendix D.7 derives the fraction for the centered remainder.

GPart @mandica2026gpart fixes random groups across layers for fine-tuning. Within a group it adds the same learned increment, scaled by the inverse square root of group size, to potentially different pretrained weights.

*Beyond exact copies.* Hold the address map fixed. For a smooth generator, let $J_(a r) = frac(partial W_a, partial theta_r)$. If the loss depends on $theta$ only through the weights, a small plain gradient step gives, to first order,
$ Delta W = -eta J J^top g + o(eta). $
For an additive hypercube with separate lists, each entry of $J J^top$ counts the list entries two addresses share. For a product of separate lists it is zero for disjoint inputs. Shared entries can contribute with either sign or vanish.

*Scope.* A differentiable loss and weights invariant under permutations acting transitively within each group preserve all the gradient energy (Appendix D.7). The calculation excludes hard rounding and Adam. It cannot explain a win over a narrower network.

#pagebreak()
#set text(size:11pt)
#set par(leading:.46em,spacing:.56em)


= How a chess evaluator reads the board <sec-chess>

*Address.* Rook considers a white pawn on a3. The unit, colored piece, rank and file identify a weight. It sums one row per piece, squares a clipped rectifier and uses a linear output. Stockfish’s trainer can #link("https://github.com/official-stockfish/nnue-pytorch/blob/master/docs/nnue.md#virtual-feature-coalescing")[merge virtual features] at export @nnuepytorch. Its #link("https://github.com/official-stockfish/nnue-pytorch/blob/master/docs/nnue.md#halfkav2_hm-feature-set")[HalfKAv2\_hm] mirrors files by king position. We retain factors and pair units by reflection. Lombardo @lombardo2024 studied rank and file indicators.


#figure(
 image("opening.svg", width:85%, alt:"Rook uses 7,168 factors to define 49,152 first-layer weights. Another 193 biases and output weights bring the total to 7,361 values. In one depth-four opening search of 943 nodes, Rook chose d2 to d4 at +25 centipawns. Request 34 considered a white pawn on a3. Four products of piece, rank and file factors sum to minus 368,210,903,315. Dividing by two to the power 34 and rounding gives minus 21 for unit one. Separately, over 140 target moves in two games capped at depth six, each fill generated 256 weights. The columns give retained bytes, total fills, total weights generated and mean charged work in millions of units per move. No cache — 14,740 bytes, 1,843,613 fills, 471,964,928 weights, 405.454 million units per move. 48 groups — 41,004 bytes, 74,492 fills, 19,069,952 weights, 99.267 million units per move. 80 groups — 57,484 bytes, 7,237 fills, 1,852,672 weights, 87.627 million units per move. Full table — 98,700 bytes, 0 fills, 0 weights, 87.285 million units per move."),
 caption:[*One weight and the cost of reuse.* In the opening, multiply each row’s three integers, sum the four products, divide by $2^34$ and round once to obtain −21. Below, two separate development games show the cost of repeated generation. A 48-group cache needed 74,492 fills versus 7,237 for 80 groups. Fills and weights built are totals. Work per move averages arena instruction counts weighted by a memory charge. Bytes include the model and reserved cache. The full table starts precomputed.]) <fig-rook>


*Rule.* Before integer export, one weight for piece $p$, rank $i$ and file $j$ reads twelve factors. Each of 64 units has four triples of lists, a CP factorization @lebedev2014cp.
$ W[p,i,j] = sum_(r=1)^4 A_r[p] K_r[i] F_r[j]. $
This gives $64 times 4(12+8+8)=7","168$ factors and 193 biases and output values, or *7,361 trained values*.

*Learning.* An update $delta$ to one a-file entry changes the pawn’s weight by $delta A_r[p] K_r[3]$. All 96 piece–rank combinations on that file can change in either direction. Their gradients add at the shared entry. Training builds all 49,152 first-layer weights plus a padding row.


*Validation.* Without an export penalty the four-term model averaged 0.007632 mean squared error over three starts, 5.2% below the stronger, narrower dense run (24,673 values, one start). At equal width all three piece × rank × file fits beat all three piece × square fits. Their mean error was 1.9% lower. Piece × square averaged 0.007778 and used 2.67× as many trained values.

#pagebreak()
#set text(size:11pt)
#set par(leading:.47em,spacing:.6em)


== The price of decoding during search

*The exported network.* On the same reported split, a separate series trained with a soft export penalty averaged 0.007653. Its seed 0 supplied the 98,700-byte integer network. After balancing and rounding its factors, one pass of integer corrections produced a 14,740-byte file that exactly recovers every weight (Appendix A.12).

*Charged work* counts weighted WebAssembly instructions including the arena’s memory surcharge. The 48- and 80-group readers use second-chance eviction. Each fill generates 256 weights. Sparse stores signed bytes with 2,947 corrections. Packed keeps all weights at 16 bits. Chess #link("https://github.com/official-stockfish/Stockfish/blob/master/src/nnue/nnue_accumulator.h#L44-L62")[accumulator refresh tables] store partial sums. Ours stores generated weight rows.

#tt[Table 2. Running the same evaluator over six games]
#table(columns:(1.6fr,auto,auto,auto,auto),align:(left,right,right,right,right),
 hd([Reader],[Retained bytes],[Work per move],[CPU s],[Peak bytes]),
 [Packed table],[98,700],[80.151],[1.0463],[2,400,256],
 [Sparse table],[56,980],[113.532],[1.5043],[2,383,872],
 [48 groups],[41,004],[99.209],[1.3248],[2,392,064],
 [80 groups],[57,484],[82.825],[1.1747],[2,416,640])
#minor[Work in millions of charged units per move across 541 moves. Retained bytes cover model and cache. CPU sums the median of three native trials per game. Peak memory is a separate process measurement.]

*At nearly equal size*, the 80-group cache retained 504 more bytes than the lossless sparse table. Across all six games it used 27.0% less charged work and 21.9% less CPU. Against the packed table it saved 41.76% of retained bytes but used 3.34% more charged work and 12.27% more CPU. Without the memory surcharge the work gap was 4.36%. The cache missed the 3% pooled work limit carried forward into the six-game plan. Peak process memory rose slightly.

== When would generation break even?

The 80-group reader needed *51.7 fills per move* across the two games in Figure 1. We estimate it could afford 37.6 to match packed storage. Across six other games the corresponding numbers were *144.8 observed* and *34.5 for parity*. Both thresholds are extrapolations.

*Why count fills?* For a fixed search the arena counts weighted instructions deterministically. Each miss repeats the same generation routine. We therefore expect work $U$ to rise approximately linearly with fills $F$. For base cost $b$, marginal cost $c$ and $T$ target moves,
$ hat(U) = b + c F, quad "fills per move at parity" = (U_"packed" - b)/(c T). $
These estimates hold the search, base and marginal cost fixed. A larger cache could change the memory surcharge and thus the base.

*Two games.* Fit the line separately per game using the uncached and 80-group readers. Given the measured 48-group fills, both predictions were within 0.01% of the corresponding reader’s total work. We pooled the two games and refit the line for the parity estimate. Uncached generation cost 4.65× the packed reader’s work across 140 moves.

*Six other games.* Fix the slope at 24,230 charged units per extra fill. There were 444,706 fills with 48 groups and 78,347 with 80. Multiplying the difference by the slope estimated the pooled work gap within 0.15% of the observed gap. Even the largest individual error was within 0.21% of that game’s gap. We anchored the base to the 80-group reader’s measured work for the second parity estimate.

#note[*Why the baseline matters.* Fills cost an estimated 3.51 million units per move across these six games. The cached reader’s lower base offsets part of that cost, leaving a 2.67 million unit gap to packed storage. The fill model compares caches retrospectively using measured misses.]

#pagebreak()
#set text(size:11pt)
#set par(leading:.49em,spacing:.68em)


#set text(size:11pt)
= Which digit detectors should learn together? <sec-sharing>

#set par(leading:.47em,spacing:.60em)
When two strokes turn together, should the connections between their detectors share a weight? We compared five designs with *377 trained values* on ten paired starts.

*Hold width and reuse fixed.* Each mixer value appears eight times. Aligned (A) shares by relative orientation. Scrambled (P) relabels the orientations and cyclic (Z) treats them as steps around a circle. All three still rotate and reflect the filters. They start with identical outer values. Only the mixer assignment changes.

*Change width as well.* Ordinary convolution (N) has narrower layers and no orientation copies. All five designs saw the same 8,192 batches within a start. Long ordinary (L) used a longer learning rate cycle from the outset and continued to 20,032.
#figure(
 image("sharing377.svg",width:94%,alt:"All four contrasts favored the left design in ten of ten pairs. Aligned gained 0.6554 points over scrambled and 0.4834 over cyclic."),
 caption:[*What alignment adds at 377 trained values.* The same 50,000 previously examined QMNIST digits gave 98.0294% accuracy for aligned and 96.7980% for ordinary. Circles compare architectures. Diamonds isolate mixer assignment. Bars are marginal 95% paired t intervals across starts. Holm adjustment applies to the four tests.]) <fig-sharing>

*What did alignment add?* On QMNIST it added 0.6554 percentage points over scrambled and 0.4834 over cyclic. Scrambled and cyclic also beat ordinary at equal updates. All four contrasts won 10/10 pairs and passed two-sided Holm tests (Appendix C).

#note[*How much remained?* Aligned made 6,157 more correct decisions than ordinary across the ten starts. Scrambled retained 2,880 of that difference (46.78%) and cyclic retained 3,740 (60.74%). These descriptive ratios of mean gains compare complete designs. They cannot allocate the gain to width, spatial transformations or sharing separately.]

*Training cost.* Ordinary used 350.09 CPU seconds against 817.84 for aligned. A separate ordinary schedule of 20,032 updates used 860.90 seconds and reached 97.2178%, yet lost all ten pairs to aligned by 0.8116 points on average. This comparison was outside the four planned tests.
#pagebreak()

== Count the errors as well as the gains

Earlier models had been evaluated on these same 50,000 QMNIST digits. We fixed all five designs before fitting on the first 55,000 MNIST training examples. We scored all final models after all 50 fits were complete. No QMNIST score was used to tune or select among these fits.

Each design made 500,000 decisions across ten starts. Aligned made 9,853 errors. We divide errors avoided by the other design’s error count. Appendix C tests accuracy differences by start.

#tt[Table 3. Aligned sharing versus four alternatives at 377 trained values]
#table(columns:(1.35fr,auto,auto,auto,auto),align:(left,right,right,right,right),
 hd([Alternative],[Errors],[Aligned gain],[Fewer errors],[Fit CPU s]),
 [Scrambled],[13,130],[+0.6554 pp],[*25.0%*],[818.31],
 [Cyclic],[12,270],[+0.4834 pp],[*19.7%*],[818.49],
 [Ordinary],[16,010],[+1.2314 pp],[38.5%],[350.09],
 [Ordinary long],[13,911],[+0.8116 pp],[29.2%],[860.90])
#minor[The last two contrasts with aligned are descriptive. The first two change only the mixer assignment. CPU sums all ten fits per design, compared with 817.84 seconds for aligned.]

== What changes in the mixer?

The aligned mixer is standard group correlation for the square’s symmetries @cohen2016gcnn. Our control changes only which connections share. Trained count, width, reuse and filter copies stay fixed.

Index the eight orientations by a quarter-turn count $k$ and a reflection bit $f$. In the symmetry group of a square, write $h=R^k F^f$ with counterclockwise rotation $R$ and left–right reflection $F$. For input family $c$ and output family $o$, the aligned mixer reads
$ W[(o,h),(c,g)] = w[o,c,h^(-1) g]. $ <eq-tie>
Moving both orientations by $t$ leaves the relative orientation unchanged because $(t h)^(-1)t g=h^(-1) g$. Eight learned entries fill an $8 times 8$ block. Scrambling relabels the orientations in the mixer alone. Cyclic sharing subtracts their indices modulo eight. Both alternatives preserve the reuse count and keep the transformed spatial filters. At output orientation 1, for instance, slot 1 connects to input 2 under alignment and input 4 under scrambling (Appendix D.1). Learned filters can adapt to either assignment during refitting.

*What overlaps?* Within one $8 times 8$ orientation block, average over uniformly distributed unit gradients that the aligned rule can express and whose entries sum to zero. Cyclic sharing preserves 46.4% of this squared norm, scrambled sharing 33.9% and a uniform random equal partition 11.1% in expectation (Appendix D.7). The layouts stayed fixed across starts. This overlap describes the mixer alone. It predicts neither Adam updates nor accuracy.

#note[*Does cyclic beat scrambled?* Cyclic won eight of ten pairs, but the exploratory difference of +0.172 points had a 95% interval from −0.016 to +0.360. The ranking remains unresolved (Appendix A.6).]

*A separate accuracy target.* Direct training at 511 values missed all three MNIST requirements over ten starts despite 12,932.87 CPU seconds of training, excluding schedule search (Appendix A.5).

#pagebreak()
#set text(size:11pt)
#set par(leading:.49em,spacing:.68em)


#set par(leading:.46em,spacing:.63em)
= Does a mismatched rule help elsewhere?
#set text(size:11pt)
A mismatched rule retained part of the gain over ordinary convolution on digits. In a separate historical chess comparison, random pairing raised error relative to using no partner.

== Pair squares by reflection or at random

In a separate chess experiment, a hidden unit and its partner read the same row of weights. The partner reflected the file before the lookup. A knight on b3 therefore used the weight the first unit assigned to a knight on g3. The control paired the 64 squares at random without self-pairs, using one fixed pairing per seed. Each tied model used 32 stored rows to supply 64 units per view. An unpaired model with the same parameter count supplied 32. All shared weights across viewpoints.

#tt[Table 4. Pairing board squares in a separate chess study]
#table(columns:(1.35fr,auto,auto,auto,auto),align:(left,right,right,right,right),
 hd([24,673 trained values],[Seed 0],[Seed 1],[Seed 2],[Mean MSE]),
 [File reflection],[0.008835],[0.008870],[0.008906],[*0.008870*],
 [No partner],[0.009097],[0.009189],[0.009092],[0.009126],
 [Random square pairs],[0.009535],[0.009462],[0.009572],[0.009523])
#minor[Lower is better. Each fit used 15 passes through 1,303,389 positions and the same 67,106 validation positions. These fits used the first 18,000 of the 34,000 games in Appendix A.12. The scaled hand-written reference scored 0.008786.]

Against no partner, reflection lowered error by 2.80% and random pairing raised it by 4.35%. At equal width and trained count, reflection beat random pairing on all three starts (6.85% lower mean error). The hand-written evaluator, scaled on validation, beat every fit.

== Split a matrix index between two factors

We trained a feedforward predictor to read eight bytes of enwik8 and predict the next. Each of its three matrices is one Kronecker product. The matrices use 2,688 factor values for 458,752 inner weights. Embeddings and biases bring the trained count to 8,064. Reordering the index bits changes which factor supplies a shared value.

#note[*Two adjacent rows.* Hold the column fixed. Rows 0 and 1 differ only in bit 0. In the first matrix, the default assigns bits 8, 7, 6, 5, 4 to factor $A$. The rows share their $A$ entry. The layout selected for seed 0 assigns bits 3, 0, 1, 7, 6 to $A$. The rows now differ in $A$ and share their $B$ entry.]

To select bits, each seed used a 464,128-parameter dense predictor trained for 200 batches of 256. For each matrix we tried swapping bits between the two factors, keeping swaps that let a single product explain more of the dense matrix’s squared norm. Each final model started from scratch. The recorded times exclude the dense fit and the singular-value search.

#tt[Table 5. Predicting the next byte under three index layouts]
#table(columns:(1.35fr,auto,auto,auto,auto),align:(left,right,right,right,right),
 hd([Bit assignment],[Seed 0],[Seed 1],[Seed 2],[Mean bits/byte]),
 [Contiguous],[3.6374],[3.6268],[3.6277],[3.6306],
 [Random],[3.5125],[*3.5196*],[3.5697],[3.5339],
 [Selected by a dense probe],[*3.4868*],[3.5212],[*3.5258*],[*3.5113*])
#minor[Each final fit used 1,500 batches of 256 and the same 60,000 validation targets. Scores were saved to four decimal places.]

Random layouts saved 0.09670 bits per byte over contiguous grouping. Selection saved 0.11937. The ratio of aggregate reductions is $2901/3581 = 81.01%$ using the recorded precision. Random beat selection at seed 1. Contiguous grouping came last on all three starts. Even a plausible address rule needs a scrambled control. Training built the full matrices.
#pagebreak()

= How much should a reader keep?

Changing the representation and changing the cache answer different questions. To measure the cost of a reader, keep the trained outer values fixed. Compare identical requests and check agreement before interpreting the timings.

== Repeated use favors keeping generated projections

We changed how six feedforward projections in a byte predictor were applied. The full reader kept each generated matrix. The second kept only sixteen $8 times 8$ factor blocks per projection and combined them with larger factors at each step. The third rebuilt those small blocks as needed. Each used the same width-256 checkpoint.
#tt[Table 6. Retained memory and measured throughput at width 256]
#table(columns:(1.38fr,auto,auto,auto,auto),align:(left,right,right,right,right),
  hd([Width 256],[Generated B],[Tensor B, 1 stream],[1 stream],[8 streams]),
  [Full matrices],[4,718,592],[9,310,184],[841],[2,417],
  [Factor blocks],[24,576],[4,616,168],[487],[1,537],
  [Rebuild blocks],[0],[4,591,592],[445],[1,543])
#minor[Timed readers kept the factors. Generated bytes count cached results. Totals include parameters, buffers and state. Rates are aggregate input bytes per second. Workspace and allocator overhead are excluded.]

*Estimated deployment storage.* Releasing 1,187,328 bytes of factors after expansion would leave Full at 8,122,856 bytes with one stream. Blocks kept the factors plus 24,576 bytes of blocks. Full would use 3.89× the projection storage (4,718,592 versus 1,211,904 bytes) and 1.76× the persistent tensor bytes of Blocks with one stream (8,122,856 versus 4,616,168), or 1.48× with eight. Blocks achieved 57.9% of the original Full throughput with one stream. We never timed reduced Full.

Both direct readers matched the highest-scoring byte at all 2,304 development positions per width. Floating-point scores differed slightly.

The CPU benchmark used one thread on arm64 macOS. Each policy warmed up once. We tried all six orders, timing a reset and 96 input bytes per stream, and used the median elapsed time. Loading, construction and sampling were excluded. Other work ran concurrently. Full matrices kept the lowest median time at all three widths with one and eight streams when we omitted any one timing. At width 256 with eight streams, rebuilding blocks led caching them by 1.91 ms per pass. Omitting one timing reversed that lead in 6 of 12 cases.


== What a speed comparison can hide

In a separate experiment, an 87,488-value factored text model beat a roughly equal-size dense predictor on 72 of 80 streams. A dense model of the same width beat it on all 80. The factored predictor took 359.97 CPU seconds to train against 212.41 for the smaller dense model. The training procedure expanded the gate matrices. Appendix D.4 gives the five panels and a smaller-budget reversal.

#note[*Choose a policy for the requests.* A fully expanded matrix can be faster for a long stream. A sparse search may need only a few rows. A classifier can sometimes apply factors directly without writing the expanded weight matrix (Appendix D.3). Measure the cost on the target hardware.]

#pagebreak()
#set text(size:11pt)
#set par(leading:.43em,spacing:.48em)


= What the evidence establishes

== How this relates to earlier work

HyperNEAT @stanley2009hyperneat and HyperNetworks @ha2016hyper generate weights. Task gradients pass through Zhou’s generator @zhou2026uhn. NeRN @ashkenazi2023nern uses layer, filter and channel coordinates to reconstruct trained kernels by weight matching and distillation, without direct task loss. HashedNets @chen2015hashed sums gradients at shared entries. ArbNets @chang2023arb varies the balance and randomness of assignments to a shared table. Balanced, deterministic assignments helped. We fix reuse and vary only which orientations are paired. Tensor decompositions @novikov2015tensor and group convolution @cohen2016gcnn supply structured rules.

Deep Hash Embedding @kang2021dhe generates rows from hashed IDs. MP-Rec @hsia2023mprec caches final rows for frequent IDs. A hit skips both encoder and decoder. Encoding and equal-count network tests are separate. HyperTinyPW @shaalan2026hypertinypw stores the first pointwise kernel in INT8 and generates the rest at startup or first use. Bicameral @gu2026bicameral generates projections from codes, compares layouts at equal stored counts and measures memory and throughput under different schedules. IntBMoE @cheng2026intbmoe compares cached and uncached composition of expert weights. In its single-image ImageNet-1K sweep, caching reduced peak inference memory at 16, 32, 64 and 128 bases per internal layer. Appendix F compares 34 approaches including ours.

*What we test together.* Earlier work contains both kinds of comparison. We add a controlled test of each. Ten paired starts isolate the assignment of digit connections at fixed width, reuse and spatial action. We refit the filters for each rule. In chess we vary cache capacity on one byte-identical integer network. The evidence spans two models.

== How to evaluate a proposed rule

#note[*Start with the relationship.* List the coordinates that identify a connection. Name a transformation that should preserve the relationship between two connections. Share values across connections related by that transformation. Give exceptions private values where the assumption fails. Finally, record which weights the workload requests and cache those it repeats. Appendix D.5 works through a ring of sensors.]

*Change the layout first.* Build a mismatched rule with the same multiplicities and operation count. Give both designs the same inputs and initial outer values. A narrower conventional model tests a different question about spending the same number of parameters. Include a longer schedule if one design trains more cheaply.

*Choose the unit of comparison.* A new seed changes training while keeping the images fixed. A cache change can keep every prediction fixed while changing memory and latency. A match between two engine builds also includes search decisions. These observations answer different questions.

*Check the delivered model.* Count the trained scalars, export bytes and decoder separately. Measure work, latency and peak memory with the intended request sequence. A compressed representation can be useful even when it is too slow to generate every request afresh.

*Respect the evidence boundary.* The digit starts reuse familiar images. The internal chess comparisons cover specific builds. Neither demonstrates a universal gain from assigning more dimensions. A planned chess confirmation did not complete and supports no claim. Our experiments supplied the main layouts. Appendix B.3 examines learned choices within a supplied set.

= Conclusion

One address rule connects what we store, which weights learn together and which work a reader can avoid. The digit models gained accuracy by pairing orientations. Reusing generated weights cut the chess predictor’s retained bytes by 41.8%. It still cost more work and CPU than the packed table, and peak process memory rose slightly. For a new layer, ask which dependencies help prediction and which weights the workload will need twice.

This is the first paper in a planned series on multidimensional weight generation. Later work will study how to choose an address rule and where else the approach helps.

#pagebreak()
#set text(size:11pt)
#set par(leading:.49em,spacing:.68em)
#counter(heading).update(0)
#set heading(numbering:"A.1",supplement:[Appendix])
= Evidence and reproduction details <sec-app>
== Image classification across the full search

The controlled comparison in Section 3 asks which connections should share. A broader search asked how small a model could still classify handwritten digits. Test accuracy was visible during development. The plot describes that search and cannot isolate a cause.

#figure(kind: "history", supplement: [Figure], numbering: n => [A#n],
 image("figure1.svg",width:100%,alt:"Final test accuracy by trained size. At most 700 parameters, 15 of 55 runs with symmetry sharing reached 99% and none of 84 others did."),
 caption: [All 157 surviving final evaluations. At 700 trained parameters or fewer, 15 of 55 runs with rotation or reflection sharing reached 99%, versus 0 of 84 others. Training and architecture varied. Scales change between panels and at 92% and 97%. Small offsets separate overlapping points.])

*Search coverage.* The 157 records include 155 search runs, one timing probe and a teacher. At 700 parameters or fewer and at least 60 epochs, 11 of 25 sharing models and 0 of 45 others reached 99% test accuracy.

*Comparable sizes.* At 30 epochs, peak rate 0.03 and seed 0, three C4 models with 676 to 695 parameters reached 98.98% to 99.06% on validation. One 683-parameter ordinary model reached 98.28% with the same training settings. No pair in this search matched exact size and all controls. Appendix A.6 gives a separate 377-value comparison.

We also found 12 partial logs. Five list at most 700 parameters, of which only three have recoverable ordinary-network queue settings. Five other names have only a start record. Two repeat starts share names with finished runs but have no independently attributable result. We could not establish stop reasons. None of these records contributes an inferred score.

*Expansion alone.* Earlier hypercube mixers with 382 to 680 trained values scored 93.06% to 97.61% on MNIST after 30 epochs, one start each. These runs used different architectures and training budgets. Their large generated layers did not by themselves yield the accuracy of the later classifiers.

*Other size objectives.* Rohrer’s public 99% MNIST leaderboard @rohrerBoard lists 910 and 1,398 parameters without specifying a common evaluation protocol. JoshWarn’s 697-slot design @warn697 has a checkpoint labeled 99.03%. Its training code uses test data for validation. NeuralGolfing reports 575 nonzeros at 98.00% after test-guided pruning @golfboard @hexgolf. Its driver configures 820 slots. The pruned file’s training history remains unverified. Philleo @philleo993 reports 99.25% with 25 shifts per image. The 993-byte gzip includes prediction code, 986 integer codes and seven scales. It requires an external runtime. MIRACLE @havasi2018miracle reports 0.96% error at a model coding cost of 1.52 kB under shared decoding assumptions.
#pagebreak()

== Architecture and historical training

A padded $3 times 3$ correlation feeds a LeakyReLU and a $2 times 2$ max pool. Four blocks each apply a valid depthwise $3 times 3$ filter, a channel mixer and a LeakyReLU (slope 0.2). A fifth depthwise filter, a spatial mean and an untied linear layer produce ten digit scores. All depthwise filters draw on the same four learned basis filters. The 578 model’s base widths of 3, 2, 2, 3 and 3 yield 24, 16, 16, 24 and 24 channels.

The tied runs in Table 7 used AdamW @loshchilov2017adamw with a one-cycle schedule @smith2017super peaking at 0.03, batches of 256 and exponential weight averaging. The intended split uses the first 55,000 MNIST training images and reserves the last 5,000 for validation. Samples come from originals and eight cached affine views. We score the final averaged weights with one view per test image. Appendix A.7 describes the cache evidence.

#tt[Table 7. Historical MNIST results]
#table(columns: (1.45fr, auto, auto, auto, auto, 1.24fr), align: (left,right,right,right,right,left), inset: (x:4pt,y:4pt),
    hd([Model], [Trained], [Epochs], [Val. %], [Test %], [Test % by seed]),
    [697 design, our recipe], [697], [60], [98.41], [98.35], [98.22, 98.57, 98.25],
    [Untied, shared basis], [693], [60], [98.82], [98.71], [98.79, 98.58, 98.76],
    [C4], [689], [60], [99.07], [*99.13*], [99.12, 99.18, 99.09],
    [D4], [676], [60], [99.12], [*99.05*], [99.00, 99.07, 99.07],
    [D4], [578], [60], [99.12], [98.95], [99.03, 98.83, 99.00],
    [D4], [*578*], [120], [99.09], [*99.09*], [99.18, 99.02, 99.07],
    [D4], [533], [120], [98.97], [98.86], [98.86, 98.88, 98.84],
    [D4], [*499*], [120], [98.99], [*98.81*], [98.90, 98.79, 98.73])
#minor[Historical MNIST means over seeds 0, 1 and 2. Each start used the same 10,000 test images. The 697 author’s 99.03% checkpoint label @warn697 is separate from our 98.35% retraining.]


#note[The recipe is sensitive. One 240-epoch run became unstable and ended at 98.71%, and one run at a higher learning rate collapsed to 9.80%. We report all three seeds of the 120-epoch recipe.]

Among the three-start configurations in our 34-fit comparison, 578 was the smallest trained count to average at least 99% and 499 the smallest to average at least 98%. The latter averaged 98.79% at 60 epochs and 98.81% at 120. Smaller individual runs crossed 98% (Appendix A.1).

At 60 epochs, C4 averaged 87 errors per 10,000 against 129 for the untied control, a 32.6% reduction. Their parameter counts differ by four. C4 gained 33, 60 and 33 correct answers at matched seed numbers. Widths and classifier heads also differed, and equal seed numbers do not guarantee identical draws. This contrast cannot isolate sharing. The 578 model uses 119 fewer parameters than the 697 design (17.1%). Both 60-epoch rows use our training procedure. The public 697 training script selects using test feedback. We did not score its author’s checkpoint or match the two search budgets.

*How firm is 99%?* On validation the 60-epoch recipe led by five decisions (14,868 versus 14,863), but on test the 120-epoch recipe led by 41 (29,727 versus 29,686). A fixed classifier near 99.09% has a binomial standard error of about 0.095 percentage points on 10,000 images, excluding training and selection uncertainty. Test scores informed development and the first 120-epoch start was exploratory, so the mean describes those fits on those images.
#pagebreak()
#set text(size:11pt)
== Reconstructing a classifier from 511 values <sec-redundant>

A fitted network can need fewer coordinates for storage than it used in training. For each fitted 578 model we chose a standard basis, absorbed filter scales into later weights, recovered biases from weight norms, and set the last class score to zero by subtracting it from all scores. These steps remove $16 + 13 + 13 + 25 = 67$ coordinates. Appendix A.8 gives the conditions for each change.

#tt[Table 8. From trained values to reconstruction coordinates]
#table(columns: (1.2fr,auto,auto,1.7fr),align:(left,right,right,left),
 hd([Component],[Trained],[Stored],[Decoder rule]),
 [Stem weights],[27],[27],[Generate orientations],
 [Spatial basis],[36],[20],[Fix four columns to the identity],
 [Filter coefficients],[52],[39],[Fix the first coefficient in each row],
 [Mixer weights],[200],[200],[Use relative orientation],
 [Hidden biases],[13],[0],[Recover from incoming rows],
 [Class scores],[250],[225],[Subtract the last row and bias],
 [*Total*],[*578*],[*511*],[2,044 bytes at 32 bits per value])
#minor[One classifier with a shared decoder. The 3,106 expanded weights and biases include all oriented copies. No per-fit sign table is needed.]


A separate C++ implementation evaluated both FP32 versions of each network on the same 10,000 images. All *30,000 paired classifications* agreed, with no ties at the top. The counts of 9,918, 9,902 and 9,907 matched historical totals. Only totals were available for comparison with the original training backend.

A common shift can change raw scores substantially without changing their order. After centering the ten scores for each image, the largest absolute difference was below $1.786 times 10^(-5)$. Class probabilities differed by less than $2.577 times 10^(-6)$. The algebra is exact in real arithmetic under the stated conditions. This FP32 check covers the evaluated inputs.

*How many independent changes remain?* We differentiated the nine score differences from class 9 with respect to every original coefficient. On 512 fixed, unlabeled training images, all three fitted 578 models gave numerical rank *511*. Two independently initialized, untrained examples of the 697 architecture gave *620*. The 67 and 77 independent invariant directions account for these observed deficits. The last columns show singular values relative to the largest, just above and below the cutoff.

#tt[Table 9. Local rank of the score differences]
#align(center,table(columns:(1fr,auto,auto,auto,auto),align:(left,right,right,right,right),inset:(x:5pt,y:3pt),
hd([Network and seed],[Columns],[Rank $r$],[$sigma_r \/ sigma_1$],[$sigma_(r+1) \/ sigma_1$]),
[Trained D4, 0],[578],[511],[$2.94 times 10^(-4)$],[$4.29 times 10^(-16)$],
[Trained D4, 1],[578],[511],[$3.94 times 10^(-4)$],[$3.89 times 10^(-16)$],
[Trained D4, 2],[578],[511],[$3.38 times 10^(-4)$],[$4.33 times 10^(-16)$],
[Generated, 75001],[697],[620],[$6.03 times 10^(-6)$],[$4.88 times 10^(-16)$],
[Generated, 75002],[697],[620],[$9.51 times 10^(-6)$],[$4.57 times 10^(-16)$]))

At a relative cutoff of $10^(-10)$ the reduced matrices had full column rank. A smooth local representation of the same map needs at least as many coordinates as its true derivative rank. These measurements support local tightness at the sampled points. They establish neither global minimality nor the rank of a trained rival file. Appendix A.8 reports sensitivity to scale and cutoff.

== Training 511 coordinates directly

Seven schedules shared one initialization and the same draws through their common duration. The predeclared ranking rule favored correct count, then lower loss. The 120-epoch schedule with peak 0.03 gave 4,962 of 5,000 correct (99.24%), nine more correct classifications than the nearest alternatives. Peak 0.01 at 120 epochs gave the lowest loss. Both later continuations raised loss and added errors. This was a validation search with one shared initialization. Appendix A.10 lists every schedule and its cost.
#pagebreak()
#set text(size:11.45pt)

== Repeatability of direct training

How reliably can we train the reduced coordinates directly? We fixed the rules before scoring. #link(<table-s>)[Table 11] reports all twenty starts. #link(<table-o>)[Table 12] compares two widths under Direct’s recipe.

*Outcome.* Direct 511 missed all three requirements. It averaged 99.056%, six starts reached 99% and the lower limit was 98.970%. Direct beat ordinary convolution by 0.607 points over ten pairs at 1.92× the training CPU. Only Direct had a schedule search. Raw 377 averaged 98.511% over ten starts at 32,768 updates. All ten cleared 98.30%.

#note[*Unit of replication.* Each recipe had ten fixed starts and one endpoint per start. We retained all starts, including ties for the minimum. The rules barred replacements, extra training after a miss and width selection from test results.]

*Training.* We drew examples from the first 55,000 rows of the original MNIST training set and reserved the last 5,000 for development. Both recipes used the aligned mixer, binary32 weights and cross-entropy with one learning-rate cycle peaking at 0.03. Neither used a teacher or weight decay.

#v(3pt)
#tt[Table 10. Training schedules for the two direct recipes]
#table(columns: (1.05fr,1.3fr,1.3fr),align: left,
 hd([Per start],[Direct 511],[Raw 377]),
 [Base widths],[3, 2, 2, 3, 3],[3, 2, 2, 2, 2],
 [Expanded slots],[3,106],[2,418],
 [Updates × batch],[25,680 × 256],[32,768 × 64],
 [Presentations],[6,574,080],[2,097,152],
 [Input order],[Replacement across nine views],[Reshuffle originals each epoch],
 [Gradient norm],[Clip at 1],[No clipping],
 [Endpoint],[Final exponential average],[Final unaveraged weights])

*Scoring.* Each designated file was evaluated once on the same 10,000 previously exposed MNIST test images in order, with one untransformed view and no adaptation. The lowest digit won ties for the largest finite score. We required all ten completions for a series estimate or pass. Loss is mean negative log probability in nats.

*Direct 511.* Three conditions had to hold together. The mean had to reach 99.10% (99,100 correct in 100,000 decisions), at least nine starts had to reach 9,900 correct, and the lower 95% interval endpoint had to exceed 99.00%. The mean target is ten decisions per start above 99% and one above the historical 578 mean. One initialization reached 99.24% on validation. The other two conditions guard against a mean that hides weak starts.

*Raw 377.* Every start had to reach 9,830 correct, a 30-image margin above 98% for the weakest start. An earlier three-start validation comparison at 32,768 updates averaged 98.77% with a minimum of 98.62%. These earlier results motivate the margins without estimating the probability of a pass.

*Uncertainty.* For ten accuracies in percentage points we used $overline(x) plus.minus 2.2621571628540993 s / sqrt(10)$ with sample standard deviation $s$ and nine degrees of freedom. Both endpoints equal the mean at zero spread. Decisions used unrounded values. The intervals describe variation across starts on shared images. Only the direct 511 rule uses the lower endpoint.

*Timing and review.* On 28 December 2026 (UTC), training for Direct 511 ended at 10:04:09. We verified a single-use timestamp at 10:05:57, after training and before scoring. Preparation ended at 10:07:53. Scoring ran from 10:08:55 to 10:09:14. The timestamp alone cannot establish when the rules were chosen. Local AI agents checked the arithmetic. Independent human review and replication remain open.
#pagebreak()

#block(width: 100%, breakable: false)[
  #set text(top-edge: .85em, bottom-edge: .22em)
  #set par(justify: false, leading: .5em, spacing: .7em, linebreaks: "optimized")
  #tt[Table 11. All twenty starts by training recipe]
  #v(2pt)
  #note[
    #set text(size: 10pt)
    #grid(columns: (1fr, 1fr), column-gutter: 18pt,
      [*D01 to D10 · Direct 511* \ Final exponential moving average (EMA).],
      [*V01 to V10 · Raw 377* \ Final unaveraged weights (MASTER).],
    )
  ]
  #v(3pt)
#block(breakable: false, width: 100%)[
#set text(size: 9pt)
#set par(justify: false, leading: 0.42em, spacing: 0.88em)
#let ink = rgb("#194967")
#let warm = rgb("#954116")
#text(fill: warm, weight: "bold", size: 10.5pt)[MNIST · Ten starts per recipe]

All twenty starts completed on the same 10,000 previously exposed MNIST test images. Lowest marks every tie for minimum accuracy in a series. Loss is the mean in nats per image.

#table(
  columns: (0.8fr,1.55fr,1.35fr,1.2fr,0.9fr,1.0fr,1.28fr,1.5fr),
  align: (left,right,left,left,right,right,right,right),
  stroke: none, inset: (x: 4pt, y: 3.95pt),
  fill: (_, y) => if y == 0 { ink } else if calc.even(y) { rgb("#eff4f7") },
  table.header(..("Slot","Seed","Role","Status","Hits","Errors","Accuracy","Nats/image").map(x => text(fill: white, weight: "bold", x))),
  [D01], [2879481451], [EMA], [Scored], [9897], [103], [98.97%], [0.030577],
  [D02], [1395859525], [EMA], [Scored], [9918], [82], [99.18%], [0.025163],
  [D03], [2307127841], [EMA], [Scored], [9912], [88], [99.12%], [0.028013],
  [D04], [3315051824], [EMA], [Scored], [9891], [109], [98.91%], [0.034685],
  [D05], [2347850080], [EMA], [Scored], [9918], [82], [99.18%], [0.027951],
  [D06], [2859885228], [EMA], [Lowest], [9889], [111], [98.89%], [0.033585],
  [D07], [3370857502], [EMA], [Scored], [9902], [98], [99.02%], [0.033196],
  [D08], [2778082370], [EMA], [Scored], [9915], [85], [99.15%], [0.028265],
  [D09], [424200633], [EMA], [Scored], [9919], [81], [99.19%], [0.026754],
  [D10], [2346934650], [EMA], [Scored], [9895], [105], [98.95%], [0.032059],
  table.hline(stroke: 0.65pt + ink),
  [V01], [3388982163], [MASTER], [Scored], [9853], [147], [98.53%], [0.043894],
  [V02], [2910935237], [MASTER], [Lowest], [9839], [161], [98.39%], [0.052545],
  [V03], [4029645971], [MASTER], [Scored], [9858], [142], [98.58%], [0.041649],
  [V04], [126095895], [MASTER], [Scored], [9857], [143], [98.57%], [0.043452],
  [V05], [54228759], [MASTER], [Scored], [9862], [138], [98.62%], [0.045181],
  [V06], [3733898506], [MASTER], [Scored], [9847], [153], [98.47%], [0.046952],
  [V07], [2776224344], [MASTER], [Scored], [9844], [156], [98.44%], [0.051767],
  [V08], [4104099893], [MASTER], [Scored], [9863], [137], [98.63%], [0.045421],
  [V09], [2678274413], [MASTER], [Scored], [9849], [151], [98.49%], [0.048930],
  [V10], [2534082335], [MASTER], [Lowest], [9839], [161], [98.39%], [0.054067],
)

#set text(size: 10pt)
#block(fill:rgb("#fcf4ec"),inset:6pt,width:100%,stroke:(left:1.6pt + warm))[
  #text(weight:"bold",fill:warm)[D · Direct 511 · Missed all three accuracy requirements] \
  The mean was 99.056% (99,056 correct), below the 99.10% target. Only 6 of 10 starts reached 99.00%. The rule required 9. D06 was lowest at 98.89%. \
The 95% interval was *98.969879% to 99.142121%*. The lower endpoint had to exceed 99.00%.
]
#block(fill:rgb("#edf6f4"),inset:6pt,width:100%,stroke:(left:1.6pt + ink))[
  #text(weight:"bold",fill:ink)[V · Raw 377 · Passed the per-start rule] \
  All ten starts reached 98.30%. V02 and V10 tied for lowest at 98.39%. The mean was 98.511% (98,511 correct). \
The 95% interval of *98.447422% to 98.574578%* is descriptive only.
]
#set text(size:8.5pt)

#line(length: 100%, stroke: 0.45pt + ink)
These hashes identify four unreleased records.
#grid(columns: (auto, 1fr), column-gutter: 6pt, row-gutter: 3pt,
  [SHA-256 · Report], [#text(size: 8.4pt)[`4879add2fe982e25c2ab2c21e4d2f6353d9723f0805bfcebe5affc6db37774b9`]],
  [SHA-256 · Manifest], [#text(size: 8.4pt)[`c754737f332f62c565af0413642b2eea6c894e4194b297ed7732e45c7d2ee696`]],
  [SHA-256 · Seeds], [#text(size: 8.4pt)[`9be38ece98d9fd02ad8c50d67bd9ca898b0f0beae8034b55806d0504b0d37de3`]],
  [SHA-256 · Scores], [#text(size: 8.4pt)[`1fb7787d5760df2969842e18c4045ede482e82a4624cd616a63f5babcbbd24ac`]],
)
]
] <table-s>
#pagebreak()

#[
#let paired = {
  let teal = rgb("#065f62")
  let fixed(x, n, sign: false) = {
    let scale = calc.pow(10, n)
    let num = int(calc.round(calc.abs(x)*scale))
    let whole = str(calc.quo(num, scale))
    let fraction = str(calc.rem(num, scale))
    let prefix = if num == 0 { "" } else if x < 0 { "−" } else if sign { "+" } else { "" }
    prefix + whole + if n == 0 { "" } else { "." + "0" * (n - fraction.len()) + fraction }
  }
  // Work in hundredths of a second so a half tenth always rounds up.
  let cents(x) = {
    assert(x.match(regex("^[0-9]+[.][0-9]{2}$")) != none)
    int(x.replace(".", ""))
  }
  let seconds(n) = fixed(calc.quo(n+5, 10)/10, 1)
  let d = tsv("confirmation/starts").filter(r => r.at(0) == "direct511")
  let o = tsv("confirmation/ordinary")
  assert(d.len() == 10 and o.len() == 10)
  let changes = ()
  let seeds = ()
  let dtime = 0
  let otime = 0
  let cells = ()
  for (i, r) in o.enumerate() {
    let a = d.at(i)
    let id = if i == 9 { "10" } else { "0"+str(i+1) }
    assert(a.at(1) == "D"+id and r.at(0) == "O"+id and a.at(2) == r.at(1))
    assert(a.at(2) not in seeds and a.at(13) == (if id == "06" { "Lowest" } else { "Scored" }) and r.at(2) == "SCORED")
    seeds.push(a.at(2))
    assert(a.at(8) == "10000" and r.at(4) == "10000")
    assert(a.at(6) == r.at(8) and a.at(11) == r.at(9))
    let dc = cents(a.at(11))
    let oc = cents(r.at(6))
    let dh = int(a.at(6))
    let oh = int(r.at(3))
    let diff = dh - oh
    assert(diff > 0 and dh <= 10000 and oh >= 0 and dc > 0 and oc > 0)
    dtime += dc
    otime += oc
    changes.push(diff)
    cells += (a.at(1)+"/"+r.at(0),a.at(2),str(dh),fixed(dh/100,2),str(oh),fixed(oh/100,2),
      fixed(diff,0,sign:true),fixed(diff/100,2,sign:true),seconds(dc),seconds(oc))
  }
  let avg = changes.sum()/10
  let sd = calc.sqrt(changes.map(x => (x - avg)*(x - avg)).sum()/9)/100
  let m = avg/100
  let hw = 2.2621571628540993*sd/calc.sqrt(10)
  assert(d.map(r => int(r.at(6))).sum() == 99056 and changes.sum() == 607)
  assert(dtime == 1293287 and otime == 673241 and m - hw > 0)
  let result = [*10/10 complete pairs. Favors Direct under Direct’s recipe.* \
    Mean difference #fixed(m,3,sign:true) pp, sample SD #fixed(sd,4) pp. 95% interval from #fixed(m - hw,4,sign:true) to #fixed(m + hw,4,sign:true) pp.]
  block(width: 100%, breakable: false)[
    #set text(size: 10.35pt, fill: navy, top-edge: .78em, bottom-edge: .18em)
    #set par(justify:false, leading:.47em, spacing:.78em, linebreaks:"optimized")
    #tt[Table 12. Two ways to allocate 511 trained values]
    *Under Direct’s recipe, Direct won all ten pairs, averaging 99.056% against 98.449%.* We reused the recorded D counts from Table 11.
    *D* uses square symmetries. *O* uses ordinary convolution without orientation tying. Both train 511 values. Pairs share a seed. Hits count correct answers on 10,000 previously exposed MNIST test images. The difference in percentage points (pp) is (D hits − O hits) / 100.

    #table(
      columns: (1.22fr,1.34fr,1fr,.93fr,1fr,.93fr,.86fr,.9fr,1fr,1fr),
      align: (left, ..(right,)*9),
      inset: (x:2pt, y:4pt),
      stroke: none, fill: (_,y) => if y==0 {navy} else if calc.even(y) {tint},
      table.header(..("Pair","Seed","D hits","D %","O hits","O %","Δ hits","Δ pp","D CPU","O CPU").map(x => text(fill:white,weight:"bold",x))),
      ..cells,
    )
    #block(width:100%, fill:tint, stroke:(left:2pt+teal), inset:7pt)[#result]

    *How to read the interval.* With ten pairs, use the mean difference ± 2.2621571628540993 times the sample SD divided by √10. This paired 95% t interval measures variation across starts. It favors D only if wholly positive and O only if wholly negative. No failed start is replaced. The original MNIST rules and decisions stand.

    *Fixed recipe.* Both trainers specify 25,680 updates of 256 examples, or 6,574,080 ordered draws with replacement from 55,000 rows and nine views. Both use FP32, the same clipped Adam schedule, reload boundaries and terminal exponential average. Separate readers take one raw view in the same order. The lowest digit wins ties.

#tt[Table 13. Architecture and operations per image]
    #table(
      columns:(1.84fr,1.4fr,1.4fr),align:(left,right,right),inset:(x:4pt,y:3.5pt),
      stroke:none,fill:(_,y)=>if y==0 {navy} else if calc.even(y) {tint},
      table.header(..("Model and work per image","Direct 511","Ordinary 511").map(x=>text(fill:white,weight:"bold",x))),
      [Channels by stage],[24 / 16 / 16 / 24 / 24],[7 / 7 / 8 / 8 / 8],
      [Expanded entries in use],[3,106],[757],
      [Forward MACs, nine class rows],[361,720],[92,244],
      [Forward MACs in the trainer],[361,744],[92,244],
      [Forward and reverse MACs],[915,888],[227,340],
    )
    #text(size:9.4pt)[One MAC accumulates one product. The common forward count includes padding and gives D 3.92 times the work of O. Both fix digit 9 at zero. D stores the extra 25 entries and evaluates 24 extra products. O sets the score directly. Reverse counts use the trainers’ loops. Dot products exclude expansion, memory traffic and optimizer work.]

    *Training cost.* D used #seconds(dtime) CPU seconds against #seconds(otime) for O (about 1.92×). We summed user and system time across fits, excluding tuning and scoring. O ran in two lanes with gzip input and temporary checkpoints. D used prepared inputs and kept checkpoints. Timing overlapped other jobs.

    *Widths.* We searched widths 2 to 12 for an exact 511-value match, minimizing the range, then the sum of squared pairwise width differences, then taking the lexicographically first tuple. The ordinary count is $63 + 20 + 114 + 233 + 81 = 511$.

    *Limits.* Each packet uses 2,076 bytes. Both models share four basis filters across layers and derive biases from weights. The first three filters start alike before D generates rotations and reflections. Later shapes and initial weights differ. We tried seven schedules for D and none separately for O. Width and sharing change together.
  ]
}
#paired
] <table-o>
#pagebreak()

#block(width: 100%, breakable: false)[
  #set text(size: 10.7pt, top-edge: .8em, bottom-edge: .2em)
  #set par(justify: false, leading: .48em, spacing: .8em, linebreaks: "optimized")
  #tt[Table 14. Accuracy on 50,000 additional QMNIST digits]
  All 26 starts completed. The 499 and 377 models reached 98% on every start. At the 99% target, only the first 578 model succeeded. A family passed only if *every* start met its error limit. These four decisions leave the MNIST results in #link(<table-s>)[Table 11] unchanged.

  #let result(value) = text(fill: if value == "Pass" { teal } else { rgb("#924319") }, weight: "bold", value)
  #let head(..args) = table.header(..args.pos().map(x => text(fill: white, weight:"bold", x)))
  #table(
    columns: (1.58fr, .88fr, .98fr, 1.21fr, 1fr, .91fr, .81fr),
    align: (left,right,right,right,right,right,right),
    inset: (x: 4pt, y: 5.2pt),
    head("Family", "Cap", "Met cap", "Mean", "Minimum", "Worst", "Verdict"),
    [Full 578], [500], [1/3], [98.907333%], [98.832%], [584], result("Miss"),
    [Direct 511 (D)], [500], [0/10], [98.842800%], [98.682%], [659], result("Miss"),
    [Original 499], [1,000], [3/3], [98.516667%], [98.502%], [749], result("Pass"),
    [Raw 377 (V)], [1,000], [10/10], [98.277200%], [98.136%], [932], result("Pass"),
  )
  #text(size: 9.4pt, fill: grey)[Cap and worst are errors per start. The mean and minimum summarize accuracy across starts. The two groups had different targets, so a pass alone cannot rank the models.]

  #let starts(label, color, ..rows) = block[
    #block(width:100%, fill:color, inset:5pt)[#text(fill:white,weight:"bold",size:10pt)[#label]]
    #v(-.8em)
    #table(
      columns: (1.08fr,1.08fr,1fr,1.26fr,.96fr),
      align: (left,right,right,right,right),
      inset: (x:3pt, y:4.5pt),
      stroke: (_, y) => if y == 4 { (top: .65pt + color) },
      head("Start", "Correct", "Errors", "Accuracy", "Result"),
      ..rows.pos(),
    )
  ]
  #v(2pt)
  #grid(columns: (1fr,1fr),column-gutter:12pt,
    starts("Table 15 · 99% target · 500 errors at most", navy,
      [578-0], [49511], [489], [99.022%], result("Pass"),
      [578-1], [49416], [584], [98.832%], result("Miss"),
      [578-2], [49434], [566], [98.868%], result("Miss"),
      [D01], [49414], [586], [98.828%], result("Miss"),
      [D02], [49450], [550], [98.900%], result("Miss"),
      [D03], [49454], [546], [98.908%], result("Miss"),
      [D04], [49341], [659], [98.682%], result("Miss"),
      [D05], [49412], [588], [98.824%], result("Miss"),
      [D06], [49420], [580], [98.840%], result("Miss"),
      [D07], [49443], [557], [98.886%], result("Miss"),
      [D08], [49441], [559], [98.882%], result("Miss"),
      [D09], [49473], [527], [98.946%], result("Miss"),
      [D10], [49366], [634], [98.732%], result("Miss"),
    ),
    starts("Table 16 · 98% target · 1,000 errors at most", teal,
      [499-0], [49251], [749], [98.502%], result("Pass"),
      [499-1], [49270], [730], [98.540%], result("Pass"),
      [499-2], [49254], [746], [98.508%], result("Pass"),
      [V01], [49211], [789], [98.422%], result("Pass"),
      [V02], [49110], [890], [98.220%], result("Pass"),
      [V03], [49190], [810], [98.380%], result("Pass"),
      [V04], [49148], [852], [98.296%], result("Pass"),
      [V05], [49205], [795], [98.410%], result("Pass"),
      [V06], [49122], [878], [98.244%], result("Pass"),
      [V07], [49076], [924], [98.152%], result("Pass"),
      [V08], [49135], [865], [98.270%], result("Pass"),
      [V09], [49121], [879], [98.242%], result("Pass"),
      [V10], [49068], [932], [98.136%], result("Pass"),
    ),
  )

  #v(3pt)
  *Which weights?* The suffixes 0, 1 and 2 are the historical seeds. Both the 578 and 499 models used their original 120-epoch exponential moving averages. The 578 models retained all 578 FP32 weights without conversion to 511. We kept every start in Table 11, using D’s final moving average and V’s final unaveraged weights regardless of MNIST performance.

  *Which digits?* We excluded the first 10,000 aligned images in the #link("https://github.com/facebookresearch/qmnist#21-using-the-qmnist-extended-testing-set")[QMNIST test set] and used all 50,000 remaining images in order (zero-based positions 10,000–59,999). Each model saw one unaltered view per image with pixel values divided by 255 in FP32. We used label column zero and chose the lowest digit on a tie. We neither tuned nor selected models on these images. We used no adaptation or ensembles.

  #note[*Scope.* #link("https://arxiv.org/abs/1905.10498")[Yadav and Bottou’s reconstruction] draws on the same source as MNIST. We cannot assume independent writers or rule out near duplicates. These local, AI-assisted checks cannot establish independent human replication or a matched advantage for a training method.]
]
#pagebreak()
#set par(leading:.44em,spacing:.55em)
== Controls and limits of the comparisons

*Symmetry.* Sharing can enforce equivariance @ravanbakhsh2017sharing. Separable group networks split spatial filtering from channel mixing @lengyel2021learned @knigge2021separable. Layers can share filter bases @kang2021deeply. Adly @adly2026exchange compared aligned and misaligned rotation pooling at equal parameter count, orbit size and compute on a synthetic task. That model pools outputs from one shared network. In a simulated tic-tac-toe quantum circuit, Baumann et al. @baumann2026symmetry found that symmetry sharing beat random sharing at equal parameter count. They do not report whether reuse matched. Vadgama et al. @vadgamaProbing studied breaking equivariance through input features. We vary sharing inside a hidden mixer with the spatial action fixed. One control retains the same group under a different labeling.

*Counting.* A rank factorization permits a change of basis @mishra2014fixed. Positive homogeneity permits changes of scale @grigsby2023hidden. A common score shift leaves class probabilities unchanged @friedman2010regularization. We combine these operations across tied channels. Grigsby et al. @grigsbyDimension distinguish the rank on a finite set of inputs from functional dimension. Grillo and Montúfar @grilloIdentifiable give identifiability results for fully connected ReLU networks under width conditions. Our tied networks require a separate analysis.

#note[*Can we rank the two mismatches?* On QMNIST, cyclic beat scrambled in eight of ten starts. Its mean advantage was 0.172 percentage points. The exploratory paired 95% interval ran from −0.016 to +0.360 points (two-sided unadjusted $p = 0.068$). The ranking remains unresolved. This comparison was outside the four planned tests.]

*More training can destabilize the recipe.* The 240-epoch run in Appendix A.2 fell from 99.08% validation accuracy at epoch 80 to 10.60% at epoch 81 and later recovered to 98.80%. The 30-epoch run with peak rate 0.05 logged nonfinite losses from epoch 6 onward. Its test accuracy fell from 98.58% to 9.80% and stayed there. These are two observed trajectories. They cannot determine a failure rate.

*What does orientation sharing buy at 377 learned values?* We removed orientation tying and used 7, 5, 5, 6 and 7 independent channels. Both classifiers retained a four-filter basis. With identical batches and optimizer schedules, D4 achieved higher validation accuracy but used over twice the training CPU. We then gave the narrower network more updates to match the training time.

#tt[Table 17. Narrow and shared networks at two budgets]
#table(columns:(auto,auto,auto,1fr,auto,auto,auto),align:(left,right,right,right,right,right,right),
 hd([Matched],[D4 steps],[Narrow steps],[CPU s, D4 / narrow],[D4],[Narrow],[Gain]),
 [Updates],[4,096],[4,096],[42.82 / 17.56],[98.480%],[96.880%],[+1.600],
 [Updates],[8,192],[8,192],[83.07 / 35.07],[98.587%],[97.300%],[+1.287],
 [CPU],[8,192],[20,032],[83.07 / 87.10],[98.587%],[97.420%],[+1.167],
 [CPU],[32,768],[76,896],[363.14 / 359.62],[98.773%],[98.113%],[+0.660])
#minor[Narrow denotes the conventional network. Means over three starts on the same 5,000 familiar validation images. Gains in percentage points. Rows two and three reuse the exploratory aligned fits from Appendix D.1.]

The longest comparison saved 99 errors across 15,000 decisions (184 vs 283). D4 inference used 2.35 times the CPU. Quantizing both to 453 bytes preserved the ordering (189 vs 286 errors). The extra width made possible by sharing also changes the computation. Section 3 isolates the choice of which channels share.

*The chess penalty has a cost.* Removing the four-term model’s export penalty reduced mean validation error from 0.007653 to 0.007632. With eight terms all three penalized runs diverged. All three unpenalized four-term networks reproduced their integer exports exactly. Safe 16-bit accumulation remains unproved for one (Appendix A.12).

#v(1fr)
#note[*Scope of the evidence.* The tables support arithmetic checks on historical summaries, paired counts, costs and conversions. Recreating predictions requires weights, inputs and code. Independent retraining, a matched test of the 697 author’s recipe and a new writer population remain open.]
#pagebreak()
#set text(size:10.5pt)

== Historical training and counting conventions

Seeds 0, 1 and 2 identify the three 120-epoch fits of the 578 model. Each epoch used 214 full batches and each fit used 6,574,080 draws with replacement. The historical implementation used mixed precision on the Apple GPU, a rate peak after 15% of training, no clipping and zero weight decay. The exponential average used decay $min(0.999,(1+n)/(10+n))$ for update index $n$.

We checked the three 578 and three 499 runs at 120 epochs. The surviving cache contains nine ordered views of the 60,000 MNIST training records. The untransformed view matches the training images byte for byte, and all 540,000 source indices and labels agree with that order. The recorded settings and fitting code restrict sampling to the first 55,000 source records, leaving 495,000 eligible rows, as logged in all six runs. The code also evaluated on the official test set during training. The historical logs do not bind the exact cache bytes used by each run, and we could not independently reconstruct the eight augmented views. The cache includes teacher outputs. All six configurations disable their contribution to the loss and specify no online teacher.

*Parameter count.* For base widths $w_0, ..., w_4$, group order $g$ and basis size 4, the count is

$ underbrace(10 w_0, "first layer") + underbrace(36, "basis") + underbrace(4 sum_(l=0)^4 w_l, "coefficients") + underbrace(sum_(l=1)^4 (g w_(l-1) w_l + w_l), "mixers") + underbrace(10 (g w_4 + 1), "final layer"). $

With $g = 8$ and widths 3, 2, 2, 3, 3 this is $30 + 36 + 52 + 210 + 250 = 578$.

At widths 4, 2, 2, 3 and 2 the same formula gives $40+36+52+201+170=499$. The smaller direct network uses widths 3, 2, 2, 2 and 2. Of its 432 original parameters the same conventions retain $27+20+33+144+153=377$.

== Algebra for reconstruction

*Fixing the basis and filter scales.* Let $B in RR^(4 times 9)$ be the spatial basis and $C$ the coefficients. Use the first four columns of $B$ as $A$. If $A$ is invertible, $C B = (C A)(A^(-1) B)$. The first four columns of the new basis form an identity block. Divide each transformed coefficient row by its signed first entry $p$. Multiply the corresponding input slice of the next linear map by $p$. This requires $p != 0$. The signed multiplier passes through linear filtering and spatial averaging only.

*Recovering the biases.* For a hidden row with weights $w$ and bias $b$, set $s = sqrt(norm(w)^2 + b^2) + b$. When $s > 0$, $v = w/s$ gives stereographic coordinates of the unit direction of $(-b,w)$ @zhou2019continuity. Expanding $(s-b)^2$ gives $b/s = (1 - norm(v)^2)/2$. Thus the decoder recovers a positive multiple of the original row, including its bias. LeakyReLU and max pooling commute with positive scaling. Apply the same scale to all tied copies and multiply the next input slices by $s$ to compensate. Work from input to output, accounting for incoming factors at each step. These pivots and scales were valid on all three models.

*Fixing the score origin.* Subtract the last class row, including its bias, from every row. This changes all scores by the same image-dependent offset. In real arithmetic both softmax probabilities and class rankings are invariant. The FP32 residuals in @sec-redundant quantify the numerical change.

In the 697 architecture an analogous calculation fixes 30 basis entries, 38 scale or bias coordinates and nine score entries. The count is conditional on the representation. 

*Local dimension.* We used raw pixels divided by 255 from zero-based training indices $(751 + 7919i) mod 55000$ for $i=0,…,511$. The FP64 Jacobian has 4,608 rows. In Appendix A.3 the ratios bracket rank $r$ for the original unscaled matrices. We count singular values or absolute diagonal entries of the pivoted QR factor above a given fraction of the largest in each set. SVD and column-pivoted QR agreed at $10^(-10)$ with and without column normalization, including in reduced coordinates. The original unscaled SVD ranks held at all five cutoffs from $10^(-6)$ to $10^(-14)$. Both unscaled reduced controls gave 617 at $10^(-8)$ and 620 at $10^(-10)$.
#pagebreak()
#set text(size:11pt)

== Which symmetries reach the class scores? <sec-action>

*From pixels to channels.* Use zero-based coordinates, $x$ rightward and $y$ downward. About the grid center, $R(x,y)=(y,-x)$ and $F(x,y)=(-x,y)$. Write $t_n$ for the action on an $n times n$ grid. A pixel at $p$ moves to $t_n p$. An equivariant layer also moves orientation $g$ to $t g$ within each family.

The filter at orientation $h$ reads base tap $h^(-1) u$ at displacement $u$. Transforming the sampling point and displacement reindexes the correlation sum since $(t h)^(-1) t u=h^(-1)u$. Zero padding and concentric valid crops respect this action, as do shared biases and pointwise activations. Stride-two pooling maps whole windows to whole windows because $t_(28)(2p+r)=2t_(14)(p)+t_2(r)$ for $r in {0,1}^2$. Ties preserve the maximum value, though a raster-first backward choice can break the symmetry. Five valid filters reduce the side from 14 to 4. The spatial mean removes position and retains orientation.

*Which mixers commute?* Write $L(h,g)$ for the slot selected in a family pair. For arbitrary slot values the test is $L(t h,t g)=L(h,g)$ for every $h,g$. Reindexing the sum proves sufficiency. A single active input and distinct slot values prove necessity. The guaranteed actions through the spatial mean are as follows.

- *Aligned (eight).* The factors $t$ cancel in $(t h)^(-1)t g$. This covers the aligned 377 and 511 layouts.
- *Scrambled (two).* Since $pi(0)=0$, the test reduces to $pi(t g)=pi(t) pi(g)$. Identity and $R^3 F$ pass. The latter sends index $g$ to $7-g$ and becomes left multiplication by $F$ after relabeling. Input $g=1$ rules out indices 1 through 6.
- *Cyclic (one).* Left multiplication must translate all indices by the same amount modulo eight. Nontrivial rotations wrap within blocks of four and reflections reverse their order. Only identity works.

*From features to scores.* For a guaranteed action $t$, let $P_t$ send orientation $g$ to $t g$ in each family. The spatial mean vector $v$ becomes $P_t v$. With class rows $w_i$, the change in score $i$ relative to class 9 is $(w_i-w_9)(P_t-I)v$. To preserve all differences for arbitrary $v$, each row difference must be constant along the cycles of this permutation. For a fixed network the test need only hold on reachable features. A common score shift preserves probabilities and the winning class.

#block(breakable: false)[
*An untied head can change the winner.* In either layout give every stem filter only the middle-left tap and every depthwise filter only the top-left tap, each of weight one before orientation. Each mixer row takes slot zero of the first input family with weight one. Set all other weights in these layers to zero. The incoming norms are one, so the generated biases vanish. All three rules now route each orientation to itself.

Set pixel $(0,7)$ to one and all others to zero. In orientation zero the response at $(1,7)$ pools to $(0,3)$ and survives every crop. The other orientation with that corner, $R F$, gives a response at $(0,8)$, which pools to $(0,4)$ outside the surviving rows. Other corners sample the far end of at least one axis. Only orientation zero has nonzero mean, $1/16$ per family. Under action $t$ the active orientation moves to $t$. Set score 0 to the first family's orientation-zero mean minus $1/32$, scores 1 to 8 to $-1$, and score 9 to zero. Every nonidentity action changes the winner from 0 to 9.
]

*Why no other action is guaranteed.* Keep this construction and let the last mixer select slot $d$. For output $h$ let $g$ satisfy $L(h,g)=d$. Let $j_g$ be the oriented corner index pair in the $3 times 3$ grid and $a_g$ the oriented leftward unit displacement. Tracing the four earlier filters, final filter and pool backwards gives the support of this mean for a single bright pixel. Intersect the image with $2(4j_g+j_h)+a_g+{0,...,7}^2$. For fixed $h$, distinct corners differ by 16 along an axis before the stem shift. The two orientations at a corner shift along different axes, giving distinct rectangles even after clipping. A failed slot test therefore admits a pixel in exactly one of the expected and actual supports. Particular weights can have extra symmetries. The proof assumes real arithmetic. Rounding can change a close decision.
#pagebreak()

== Direct validation schedules and follow-ups

All seven options used seed 38051127, identical initial values and the same draws over their common duration. Inputs were sampled uniformly with replacement from 55,000 originals and eight deterministic affine variants each. The optimizer used binary32 weights and gradients, AdamW without weight decay, gradient clipping at norm 1, a 15% rise to peak rate and exponential averaging capped at 0.999. We evaluated the final average once per schedule.

#tt[Table 18. Seven schedules with a shared initialization]
#table(columns: (auto,auto,auto,auto,auto,auto,auto,auto),align: right, inset: (x:5pt,y:3pt),
 hd([Option],[Epochs],[Peak],[Correct],[Errors],[Accuracy],[Mean nats],[Job CPU (s)]),
 ..tsv("digits/schedules").flatten())
#minor[One shared initialization, seven schedules. Each row uses the same 5,000 validation images. Training time varies substantially across options.]

The seven job times sum to 11,591.41 CPU seconds at the printed precision. The 256,800 updates used 65,740,800 draws. This subtotal excludes setup outside the jobs and subsequent tests. Four options tied at 4,953 correct. The printed losses resolve all ties before the later criteria of training CPU time and option order.

Two continuations started separately from option 0’s final average, used the same eight batches of 256 and both paid for curvature. The gradient continuation gave 4,960 correct at 0.034368 nats per image and the generalized Gauss–Newton continuation gave 4,955 at 0.036624. We retained the original average. All nine passes reuse one split.

== Equal storage after quantization

Each full model contains 377 learned scalars. The 453-byte file holds 377 signed byte codes, twelve 32-bit scales, a 24-byte header and four checksum bytes. Eleven blocks contain 32 values and the last contains 25. The forward pass uses FP32 after decoding.

#tt[Table 19. Equal storage at 453 bytes]
#table(columns: (1fr,auto,auto,auto,auto,auto), align:(left,right,right,right,right,right),
 hd([Model],[Seed],[Updates],[CPU (s)],[FP32 hits],[8-bit hits]),
 ..tsv("digits/quantization").map(r => (r.at(0), r.at(1),r.at(2),r.at(3),r.at(5),r.at(6))).flatten())

D4 used 32,768 updates, the conventional model 76,896. Both used batches of 64. The D4 fit did better at all three paired starts with either storage format. CPU here covers the training loop. These weights come from a different experiment than the exploratory comparison in Appendix D.1.
#pagebreak()

== Chess training and integer regeneration
#set text(size:10.25pt)
#set par(leading:.48em, spacing:.65em)

#tt[Table 20. Historical chess fits with and without export regularization]
#table(inset:(x:4pt,y:2.8pt),columns:(1fr,auto,auto,auto),align:(left,right,right,right),
 hd([Historical validation],[Trained values],[Starts],[Mean squared error]),
 [Four terms, no penalty],[*7,361*],[3],[0.007632],
 [Four terms, export penalty],[*7,361*],[3],[0.007653],
 [Eight terms, no penalty],[14,529],[3],[0.007616],
 [Piece × square, four terms],[19,649],[3],[0.007778],
 [Dense, 32 stored rows],[24,673],[1],[0.008051],
 [Dense, 64 stored rows],[49,345],[1],[0.008376])

The four- and eight-term board models factor piece, rank and file. For $H$ stored rows, biases and output weights add $3H+1$ values (193 at 64 and 97 at 32). Piece × square uses four products of two lookups, $4(12+64)=304$ factors per unit. The penalized series lowered error by 4.95% versus dense 32 and 8.64% versus dense 64. The two dense models use 3.35× and 6.70× the four-term board count. Only dense 64 matches its 128 units per view.

These mirror-tied fits report the same split of 34,000 games, 2,465,850 training positions and 129,281 validation positions from 1,693 games. Identical draws cannot be verified. Main fits used batches of 8,192 for 15 epochs, peak rate 0.01 and a factored second moment without momentum @shazeer2018adafactor. The target for search score $x$ and result $r in {-1,0,1}$ was $0.75 sigma(x/400)+0.25 (r+1)/2$, where $sigma$ denotes the sigmoid. The penalty used for export was $0.001 sum max(abs(W)-4,0)^2$.

At equal instruction budgets the board engine scored 346 wins, 305 draws and 249 losses against piece × square (+37.6 Elo, approximate 95% interval +19.2 to +56.2). Export penalties differed. A later distilled build won 567, drew 24 and lost 9 against our hand-written engine. Search, time management and speed also changed. These internal results measure the builds as a whole.

*Elo intervals.* Let $s$ be mean game score (win 1, draw 0.5, loss 0). Transform $s plus.minus 1.96$ estimated standard errors of the game mean through $400 log_10 (s \/ (1 - s))$. The 900-game match balanced colors without replaying paired openings. The intervals ignore clustering, training variability and model selection.

*Six integer exports.* For penalized seed 0, after balancing the lists and rounding each factor to signed 16-bit integers, the decoder accumulates signed 64-bit sums and rounds to nearest with ties to even.
$ W[p,i,j] = "round"(2^(-34) sum_(r=1)^4 A_r[p] K_r[i] F_r[j]). $
For that model the mismatch count fell from 293 at shift 30 to 146 after balancing at shift 34. One pass adjusting individual entries by at most four steps eliminated all remaining differences. The model stores 7,168 factors in 14,336 bytes, plus 388 ordinary bytes and 16 bytes for the header and checksum. 

Each of six 14,740-byte packets regenerated its complete 98,700-byte integer export byte for byte. Five used shifts 34 or 35 and have signed 16-bit bounds on position sums under the chess inventory assumptions. Unpenalized seed 2 required a separate shift-32 check and lacks that proof. Only penalized seed 0 supplied the search measurements.

#tt[Table 21. Integer readers in the same chess search]
#table(columns:(1fr,auto,auto,auto,auto,auto),align:(left,right,right,right,right,right),
 hd([Reader],[Retained B],[Normal B],[Depth 6 B],[2 games],[6 games]),
 [Packed],[98,700],[250,169],[245,796],[87.285],[80.151],
 [Sparse],[56,980],[218,324],[213,951],[125.203],[113.532],
 [Uncached],[14,740],[184,954],[180,581],[405.454],[—],
 [48 groups],[41,004],[148,774],[144,401],[99.267],[99.209],
 [80 groups],[57,484],[148,783],[144,410],[87.627],[82.825])
#minor[Retained model plus cache and two WASI build sizes in bytes. Depth-six work is in millions of charged units per move, including memory rent, for 140 and 541 moves respectively.]

Each cache miss generates $4 times 64$ weights. Across six games, caching 80 groups saved 41.76% of retained bytes relative to packed storage. Charged work rose 3.34%, missing the 3% allowance. Native CPU rose 12.27%. Median peak memory rose from 2,400,256 to 2,416,640 bytes. The uncached version has no six-game measurement. Searches agreed within each reported comparison.

#minor[*Measurement conditions.* The chess timings used Apple M1 hardware. Concurrent jobs could affect timings. Retained bytes, build sizes and peak process memory measure different costs.]
#pagebreak()

#set text(size:11pt)
#set par(leading:.57em, spacing:.79em)
= Additional tests of the representation
== How a spatial rule becomes a classifier

The twelve constructions in Appendix E.4 first define a field of nine coefficients at each site. To test them in a neural model, we scaled each coefficient column to unit root mean square. Each of 28 selected terms chose a column and a channel sign pattern. For class $c$, channel $h$ and site $p$ the readout was
$ W(c,h,p)=frac(1,64) sum_(j=1)^28 u_(c j) s_j(h) a_j(p). $
Here $s_j(h)$ flips sign when the chosen channel mask shares an odd number of set bits with $h$. The 280 learned amplitudes and 28 identifiers define $10 times 32 times 64=20","480$ inner weights. Including the extractor and biases gives 497 real values and 28 identifiers. The spatial rule generates coefficients, while the common channel transform also uses signs.

*Screen.* Each rule used three starts on each task, 96 batches of 64 images and 2,048 tuning images. The first four batches informed term selection before any optimizer step, leaving 92 steps. Signed ranks reduced loss relative to unsigned ranks by 0.378 and 0.139 bits per image on digits and clothing, respectively. This contrast was identified after inspection. None of the eleven alternatives cleared the 0.02-bit margin over the basic hypercube on both tasks.

== Compare equal training exposure on a separate local split

Each mean covers four starts per task. Each start used 192 batches of 64 images. The spatial models took 188 optimizer steps and the separable control took 192. We evaluated on 3,072 images held apart from this study’s fitting and development draws. Earlier work may have seen them. Packet sizes include framing and scales and exclude the common decoder.

#tt[Table 22. Spatial layouts at equal training exposure]
#table(columns:(1.25fr,auto,auto,auto,auto),align:(left,right,right,right,right),
  hd([Spatial rule or control],[Entries],[Bytes],[Digits, % / bits],[Clothing, % / bits]),
  [Basic hypercube],[525],[564],[93.94 / 0.2958],[79.09 / 0.8427],
  [Signed permutation],[525],[564],[94.60 / 0.2577],[79.35 / 0.8293],
  [Signed, shuffled],[525],[564],[89.70 / 0.5054],[78.79 / 0.8599],
  [Eleven families],[525],[574],[94.65 / 0.2542],[79.06 / 0.8252],
  [Nine Walsh columns],[525],[564],[94.60 / 0.2594],[79.89 / 0.7867],
  [Conventional separable],[756],[800],[91.51 / 0.4101],[76.86 / 0.9104])

The signed model saved 0.03810 and 0.01340 bits per image relative to the basic hypercube. Both paired intervals included zero. Selecting from eleven families instead of using signed permutations gained just 0.00355 and 0.00405 bits. We shuffled sites and refitted each model using identifiers selected on the original layout. On clothing, the original signed layout beat its shuffle on loss in two of four starts. The mixed layout beat its own shuffle in all four.

Nine Walsh columns tied signed digit accuracy at the reported precision and led by 0.55 points on clothing. The signed model gained 3.08 and 2.49 percentage points over the separable control using 29.5% fewer packet bytes. Its mean training CPU was 3.105 and 3.016 seconds against 1.493 and 1.424. Equal exposure cost different amounts of time, and the architectures differed. The direct execution check in Appendix D.3 used the mixed model.
#pagebreak()
#set text(size:11pt)
== Learning part of the representation

The designer can supply the address rule, learn a discrete assignment, train continuous coordinates, or combine these choices. A model can also generate a correction to an existing matrix. In that case the cost includes the base. Here is how we implemented one such system for a recurrent network.

=== Build a multidimensional update from two row moves

Group rows into blocks of 16. For one row $i$ of a base matrix $H$, let $D$ and $E$ move to other rows by changing address bits. Take coefficients $a$ and $b$ from learned outer lists at this row’s position within its block. Two binary axes with lists $(1,a)$ and $(1,b)$ generate four multipliers. Applying them gives
$ W_i = H_i + a H_(D(i)) + b H_(E(i)) + a b H_(E(D(i))). $

The product term comes from taking both moves. In one fitted group the same number $t$ served both axes. The moves flipped the bits of values 4 and 8. Starting at row 0, these two axes contribute $H_0 + t H_4 + t H_8 + t^2 H_12$. Holding $H$ fixed, the derivative of these four terms alone is $H_4 + H_8 + 2t H_12$. The third axis advances 16 rows. Holding its coefficient $c$ fixed adds $c(H_(20) + H_(24) + 2t H_(28))$ to that derivative. This identity is symbolic, independent of which entries survive rounding.

=== Choose and reuse lists during training

In the compact version we supplied 621 possible moves across 105 groups. For each candidate, a trial coefficient at each of the 16 row positions measures how changing that row would affect prediction loss. We averaged its 16-component gradient separately over two halves of a fitting sample. The dot product of the two gradient vectors ranked moves by the size and agreement of their proposed updates.

Subject to coverage and per-group limits, the algorithm chose 40 moves. It merged similar directions into 12 lists, allowing a sign change for opposing directions. Training adjusted the lists and base parameters. The list used twice in the example appeared eight times across input, recurrent and output layers. Three of its 16 entries remained nonzero after rounding. The assignments froze for inference. The resulting system retained the base parameters as well as the selected directions, signs and lists.

=== Distinguish dependence from an advantage in training

Shuffling assignments in the fitted model raised neural loss by 0.022157 bits per byte on 98,304 familiar targets. This establishes that the solution used the assignments. A separate matched comparison on an earlier design shuffled the assignments *before* refitting. The selected assignment won only 32 of 80 streams. The shuffled control saved 0.001990 bits per byte on average.

#note[*Charge the whole predictor.* The compact version defined 158,208 neural matrix entries. With its reader, it used 36,064 learned entries and 22,250 saved bytes including restart state. It met the storage target and trailed both reference predictors. Appendices B.5 and B.6 give the controls and a separate test of which connections deserve private values.]
#pagebreak()
== Selecting directions on a binary address space

Give each feature a nine-bit address $x$ formed from a channel and two spatial coordinates. A mask $m$ defines a sign $s_m(x)$ equal to $-1$ if the bits shared by $m$ and $x$ contain an odd number of ones, and $+1$ otherwise. We offered 511 nonzero masks. A classifier used 32 chosen signs shared across classes and learned an amplitude for each class and sign.
$ W(c,x) = frac(1,32)sum_(t=1)^32 a_(c t) s_(m_t)(x). $

Each of ten classes has 512 sites, including 120 padding sites before normalization. This defines 5,120 inner entries. The model paid for 320 amplitudes, 142 other real values and 32 masks of nine bits each. At batches 4, 20, 36 and 52, a selector added eight masks using the four latest batches. It rewarded association with class errors after removing the contributions of previous choices. A control used response variance instead. A second control applied an invertible change of address bits to the selected masks, preserving their binary relationships, then refit from the original initialization.

#tt[Table 23. Choices on binary addresses]
#table(columns:(1.5fr,1fr,1fr,1fr),align:(left,right,right,right),
  hd([Control],[Task],[Bits saved/image],[Loss wins]),
  [Moved and refitted],[Digits],[0.12516],[5 / 5],
  [Moved and refitted],[Clothing],[0.09206],[5 / 5],
  [Variance],[Digits],[0.06848],[4 / 5],
  [Variance],[Clothing],[0.02042],[3 / 5])

Each start used the same 192 batches of 64 across controls and the same 6,000 local assessment images per task. Earlier work may have seen them. The moved control needed the original selection before its own fit. The broader criterion required at least 0.02 bits and four of five loss wins against each control on both tasks. On clothing the paired interval against variance ran from −0.0163 to +0.0572 bits per image. Three loss wins fell short despite four accuracy wins.

== What the learned lists cost

The compact recurrent model in Appendix B.3 used 35,152 tensor values. Its counts also include 152 assignments, 120 routing fields, 196 grid steps, nine centers and 435 reader entries. The saved total includes a 14,798-byte neural packet, 495 reader bytes and up to 6,957 bytes of restart state.

#tt[Table 24. The cost of changing a learned assignment]
#table(columns:(1.12fr,auto,auto,auto,auto,auto),align:(left,right,right,right,right,right),
 hd([Model],[Entries],[Bytes],[Shuffle cost],[vs Extra16],[vs Soft52]),
 [Joint16],[36,064],[22,250],[+0.022157],[−0.011528],[−0.002412],
 [Peak16],[36,120],[25,352],[+0.048370],[+0.002079],[+0.011196])

Shuffle cost measures extra neural loss on one reused panel with no refit. The final columns show gains in bits per byte for the complete predictor against a structured and a dense reference, averaging five reused panels equally. Training exposure differed. Peak16 cleared the paired criteria on three panels against Extra16 and all five against Soft52. It exceeded the 22,314-byte limit by 3,038 bytes. Joint16 met the cap and missed both quality comparisons.
#pagebreak()
== Can training tell us which weights to separate?

Suppose a designer has assigned multiple weights to a single outer value. The update in Appendix E.2 suggests a way to find candidates for independent weights. Look for connections whose gradients are poorly served by the group.

=== What a split buys on one batch

Consider $n > 1$ weights tied to one scalar. For signed copies, multiply each gradient by its fixed sign first. Denote the resulting gradients by $g_1, ..., g_n$. The closest tied gradient in squared distance replaces them by their mean $overline(g)$. Giving connection $i$ a private value lets us keep $g_i$ and use the remaining mean $overline(g)_(-i)$ elsewhere. Squared approximation error falls by
$ sum_j (g_j - overline(g))^2 - sum_(j != i) (g_j - overline(g)_(-i))^2 = n/(n-1) (g_i - overline(g))^2. $


For gradients $(2,2,-1)$ the mean is 1. Separating the last weight eliminates all six units of squared error. This is a statement about projecting a gradient in weight space. The actual shared parameter receives a *sum* of gradients. Neither calculation predicts by itself what will generalize after many updates.

=== Test an assignment against a matched alternative

In a separate two-block byte predictor, 1,024 numbers supplied 16,384 first-layer query weights through signed lookups. We allocated 896 shared and 128 private values. Before the fit, we ranked recipients by the absolute value of their mean gradient over four fitting batches. This differs from measuring disagreement within a group. Each private value started as a copy of the shared value it replaced.

A random control picked the same number of recipients from each original slot and sign. Its initial weights and first predictions matched the targeted version. Both fits paid 224 bytes to encode the 128 locations at 14 bits each. We compared eight-bit exports after decoding. Each of 24 paired draws used 128 updates.

#tt[Table 25. Interventions at a fixed budget]
#table(columns:(1.6fr,auto,auto,auto),align:(left,right,right,right),
  hd([Alternative to targeting],[File bytes],[Targeting gain, bits/byte],[Wins]),
  [Ordinary sharing],[52,000],[+0.002304],[11 / 24],
  [Larger ordinary model],[52,224],[+0.001044],[14 / 24],
  [Matched random placement],[52,224],[+0.000194],[17 / 24])

The first two gains also have negative lower bounds (−0.003275 and −0.004244 bits per byte). All three ranges span zero. Only the lower bounds carry a one-sided error allowance. The matched gain shrank when the control preserved which slots gave up connections. It missed the 0.003 target, with an approximate lower bound of $-0.000129$. The choice of slots remains open. Short restarts and a second temporary set of values also missed their criteria.

#note[*Design lesson.* If a better assignment also changes initial predictions, storage or the number of times a value is used, give the control those same advantages before crediting the assignment.]
#pagebreak()
= Ten paired starts at 377 values <sec-share-details>
#set text(size:10.4pt)
#set par(leading:.46em, spacing:.57em)
#set table(inset:(x:4pt,y:3pt))

*Protocol.* We locked the code, analysis and ten seeds locally before training. The seeds and shuffle states were screened against recorded exclusions. Unrecorded past starts cannot be ruled out. We used one terminal fit per seed and design. All 50 completed without replacement. After training and checking the full set, we scored each model once on both sets with one raw view and lowest-index tie breaking. The study used no original MNIST test images.

Ordinary widths were 7, 5, 5, 6, 7. The shared designs used 24, 16, 16, 16, 16 channels. P and Z each used one fixed alternative table. Even with identical outer values the generated mixers could differ immediately. Ordinary kept a learned filter basis but used a different initialization. All used binary32, an Adam cycle, shuffled batches of 64 from the first 55,000 MNIST training rows and final weights. No augmentation, averaging or tuning. Training expanded the weights. The assignment was fixed by design. N, P, Z and A saw 524,288 draws each. L saw 1,282,048 with a longer cycle.

#tt[Table 26. Fit cost and mean accuracy by design]
#table(columns:(1.4fr,auto,auto,auto,auto),align:(left,right,right,right,right),
 hd([Design],[Updates],[QMNIST],[Validation],[Fit CPU s]),
 [N · Ordinary],[8,192],[96.7980%],[97.458%],[350.09],
 [L · Ordinary long],[20,032],[97.2178%],[97.828%],[860.90],
 [P · Scrambled],[8,192],[97.3740%],[98.020%],[818.31],
 [Z · Cyclic],[8,192],[97.5460%],[98.144%],[818.49],
 [A · Aligned],[8,192],[*98.0294%*],[*98.480%*],[817.84])
#minor[Mean accuracy and total process CPU over ten fits per row. The same previously examined 50,000 additional QMNIST digits served every start. MNIST validation results are descriptive.]

#let shared = tsv("sharing377/by-start")
#assert(shared.len() == 50)
#let pairs = range(10).map(i => {
  let group = shared.slice(5*i, 5*i+5)
  let seed = group.first().at(1)
  assert(group.all(r => r.at(1)==seed))
  assert(group.map(r => r.first().first()).join("") == "NLPZA")
  (seed, ..group.map(r => r.at(6)), ..group.map(r => r.at(8)))
}).flatten()

#tt[Table 27. Correct decisions at each of the ten seeds]
#table(columns:(1.65fr,..(1fr,)*10), align:(left,..(right,)*10),inset:(x:2pt,y:2.9pt),
 table.header([], table.cell(colspan:5,align:center,text(white,weight:"bold")[QMNIST · 50,000 per start]), table.cell(colspan:5,align:center,text(white,weight:"bold")[Validation · 5,000 per start]),
    [*Seed*], [*N*], [*L*], [*P*], [*Z*], [*A*], [*N*], [*L*], [*P*], [*Z*], [*A*]),
 ..pairs)
#minor[Correct predictions on zero-based QMNIST rows 10,000–59,999 and MNIST training rows 55,000–59,999. Both sets were previously examined. Each column uses the design letter above.]

#tt[Table 28. Four planned comparisons on the same 50,000 digits]
#table(columns:(1fr,auto,auto,auto,auto,auto),align:(left,right,right,right,right,right),
 hd([QMNIST],[Mean pp],[Sample SD],[Marginal 95% interval],[Wins],[Holm p]),
 [P − N],[+0.5760],[0.1166],[+0.4926 to +0.6594],[10/10],[$3.174 times 10^(-7)$],
 [Z − N],[+0.7480],[0.2641],[+0.5591 to +0.9369],[10/10],[$2.665 times 10^(-5)$],
 [A − P],[+0.6554],[0.2512],[+0.4757 to +0.8351],[10/10],[$3.453 times 10^(-5)$],
 [A − Z],[+0.4834],[0.2534],[+0.3021 to +0.6647],[10/10],[$1.947 times 10^(-4)$])

*Decision.* Use percentage-point differences within each seed. The paired t intervals use nine degrees of freedom and describe variation across starts on fixed images. Only these four two-sided tests enter Holm’s correction. Each required a positive mean and adjusted p below 0.05. All passed. The intervals are unadjusted. Repeating images gives no estimate of variation across new writers.

*Costs and limits.* Summed fit process CPU was 3,665.63 s across two concurrent lanes. Scoring used another 135.16 s. Fit CPU varied by less than 0.1% among the three shared designs. Comparisons with L, retained fractions and validation results are descriptive. The reader supplies individual times, losses, seeds, unadjusted p-values and arithmetic. Comparing P or Z with N also changes width, head, initialization, reuse and work. L changes exposure and schedule. We measured no inference or memory advantage here.

#pagebreak()
#set text(size:11pt)
#set par(leading:.49em,spacing:.68em)


= Historical comparisons and design examples

== Earlier exploratory comparison

Turn two strokes together and their relative angle stays fixed. A hidden layer can exploit this even if the output must distinguish upright and rotated digits.

*Generate a filter, then connect its copies.*

In the square’s symmetry group D4 write $h = R^k F^f$, where $R$ is a counterclockwise quarter turn and $F$ a left-right reflection. Number the orientations $k + 4 f$. The rotations form C4. For a family $c$, mix four learned $3 times 3$ filters $B_b$ using coefficients $C_(c b)$. Read the mixture in orientation $h$ at offset $u$.
$ K_(c,h)(u) = sum_(b=1)^4 C_(c b) B_b(h^(-1) u). $

The historical 578 model uses $36+52$ values to supply $13 times 8 times 9 = 936$ coefficients in 13 families across five layers. The mixer uses group correlation @cohen2016gcnn.
$ W[(o,h),(c,g)] = w[o,c,h^(-1) g]. $
Simultaneously moving the two orientations by $t$ leaves this entry unchanged because $(t h)^(-1)t g = h^(-1) g$. Eight values fill an $8 times 8$ block. The untied readout retains absolute orientation (Appendix A.9).

*Three ways to connect orientations.*

We trained three 377-parameter digit classifiers on MNIST. Each mixer number appears eight times in all three. *Aligned* uses the physical rule above. *Cyclic* subtracts the indices modulo eight. *Scrambled* applies $pi=(0,3,1,6,2,7,5,4)$ to both indices, uses the D4 rule, then undoes the permutation on the slot. It preserves the group table up to relabeling while leaving the spatial filters’ transformation rule fixed. At output 1, slot 1 reads input 2 when aligned and input 4 when scrambled.

*Separate starts.* In this earlier three-start validation study the three rules shared initial values and 8,192 batches of 64. All learned filters with rotated and reflected copies. The ordinary 377 control saw the same batches in narrower layers without these copies (Appendix A.6).

#tt[Table 29. Three exploratory starts on 5,000 validation images]
#align(center,table(columns: (1fr,auto,auto,auto,auto,auto),align:(left,right,right,right,right,right),
 hd([Start],[Aligned hits],[Cyclic hits],[Scrambled hits],[Gain vs cyclic],[Gain vs scrambled]),
 [37711],[4,939],[4,915],[4,906],[+24],[+33],
 [37712],[4,923],[4,911],[4,902],[+12],[+21],
 [37713],[4,926],[4,916],[4,915],[+10],[+11],
 [*Total*],[*14,788*],[14,742],[14,723],[*+46*],[*+65*],
 [Accuracy],[98.587%],[98.280%],[98.153%],[+0.307 pp],[+0.433 pp],
 [Bits/image],[0.0761],[0.0888],[0.0955],[0.0126 saved],[0.0194 saved]))
#minor[Each start uses the same 5,000 validation images. Gains use unrounded ratios in percentage points (pp).]
*Exploratory fractions.* The ordinary model got 14,595 right. Scrambling retained 128 of the 193 extra correct decisions (66.32%). Cyclic sharing retained 147 (76.17%). Width, computation and spatial transformations also differed from ordinary.

Alignment won all six pairs on both metrics. The accuracy criterion required 0.30 points (45 hits). Alignment cleared it by one hit against cyclic. Mean fit CPU was 83.07, 96.72 and 97.48 seconds in table order. Three wins give two-sided $p=0.25$ under independent fair signs. At 20,032 updates ordinary reached 14,613. Scrambled and cyclic used 11.91% and 11.05% more fit CPU than this longer run.

#minor[Resampling images 20,000 times with all starts and rules gave 95% gain intervals of 0.100–0.520 points over cyclic and 0.220–0.653 over scrambled. They ignore retraining and writer dependence.

Alignment repaired 37 shared errors but lost 68 shared successes. On disagreements it gained 77 over cyclic and 96 over scrambled, giving net gains of 46 and 65.]

#pagebreak()
#set text(size:11pt)
#set par(leading:.49em,spacing:.68em)


== Work through a signed permutation

Read the nine anchors from left to right, top to bottom. Rank them by increasing distance from the request, resolving ties by anchor number. Assign magnitudes 9 down to 1, then flip the sign wherever squared distance exceeds $5/4$ in units of anchor spacing. For site (3, 3) using zero-based grid coordinates, the coefficients in anchor order are
$ (-6,8,-3,7,9,-5,-2,-4,-1). $
For $u=(1,2,...,9)$ this gives a raw weight of $-11$. Removing the signs gives $189$. For the same incoming gradient, the six negative coefficients reverse the corresponding contributions to the outer weights while preserving their magnitudes.

This rule visits 64 coefficient rows. Its linear map from nine numbers has rank at most nine. In a three-start screen it beat unsigned ranks on loss in all six comparisons. That contrast was exploratory.

#note[*A simpler control.* Nine Walsh columns tied signed permutations on digit accuracy (94.60% at the reported precision) and led on clothing (79.89% versus 79.35%). Signed permutations had slightly lower digit loss. Both used 564 bytes. See Appendix B.1–B.2.]

== Direct contraction in a classifier head

A classifier with 32 channels, 64 sites and 10 outputs defines 20,480 final weights. A sweep over all 20,480 addresses per task inspected 28 identifiers per weight and read 16.625 and 15.797 class amplitudes on average. For prediction, a direct implementation instead reduced the input to 28 intermediate responses and combined those directly with 280 class amplitudes. This needed no expanded classifier matrix.

On the first mixed-representation model for digits and for clothing, direct contraction took 4.20 and 4.49 µs of median CPU time per head evaluation, respectively. A simple expanded loop took 28.86 and 28.51 µs. All 1,024 top classes matched a common reference. The direct path still used a 25,344-byte spatial table, a 574-byte model and 8,416 bytes of local scratch.

#note[*Choose for the workload.* A cold request, a long stream and a full matrix product can favor different implementations. These timings cover different operators. The classifier comparison covers only the head and leaves an optimized dense library comparison open.]

#pagebreak()
#set text(size:11pt)
#set par(leading:.49em,spacing:.68em)


== Spending a parameter budget on recurrent width

A recurrent predictor reads a sequence one byte at a time. For a fixed number of learned parameters, can we keep a wider hidden state by sharing parts of the matrices that update it? Here the coordinates are a design choice inside the network. A byte has no physical rank and file.

=== Split both ends of a connection

We index an output by a block $i$ and a position $u$ within it, and an input by $(j,v)$. Each term pairs a matrix across blocks with a matrix within blocks. Their contribution is a Kronecker product @zhou2015kron @thakker2019iot.
$ W_((i,u),(j,v)) = sum_(r=1)^32 A_r[i,j] B_r[u,v]. $

For the first input matrix, the row axes have sizes 32 and 16, and the column axes 8 and 8. One term uses $32 times 8 + 16 times 8 = 384$ numbers. With 32 terms, 12,288 numbers supply a $512 times 64$ matrix. Three more matrices have column axes 8 and 16. Across the two LSTM layers, *61,440 gate parameters supply 229,376 weights*. The predictor learns 87,488 parameters in total.

Training expanded the gate matrices. The same formula gives a second execution strategy. Apply $B_r$ within each input block first. Then use $A_r$ to combine those intermediate responses across blocks and sum over terms. This computes the same linear map in real arithmetic without requiring a dense weight array.

=== Compare at equal width and at similar learned size

We compared one fit per design on 80 streams of code and prose, grouped into five panels. All three predictors used the same training draws (9,289,728 targets), six-bit weights, 48-byte neural context and online correction rule. The factor learning rate was 0.75 times the base rate. Each stream supplied its first byte. We scored each subsequent byte before updating the reader with it.

#tt[Table 30. Recurrent predictors across five development panels]
#table(columns:(1.2fr,auto,auto,auto,auto,auto,auto),align:(left,right,right,right,right,right,right),
  hd([Model / width],[Learned],[Report],[Later],[Transfer],[Confirm],[Fresh]),
  [Dense / 64],[86,912],[1.73159],[1.70833],[2.39609],[1.70644],[2.34015],
  [Factored / 128],[87,488],[1.71697],[1.69075],[2.37345],[1.68451],[2.31941],
  [Dense / 128],[255,424],[1.62263],[1.60549],[2.29724],[1.59788],[2.22724])
#minor[Mean bits per byte, lower is better. The panel names are historical. We repeatedly used all five panels for development. The 294,912 scored bytes provide no fresh test of generalization.]

At roughly equal learned size, the wider factored network won 72 of 80 streams and saved 0.0146 to 0.0226 bits per byte on each panel. It paid for 576 more parameters and 732 more file bytes including maximum restart state. Training took 359.97 versus 212.41 CPU seconds. At equal width, the dense network won all 80 streams with 2.92 times the parameters. The advantage depends on what the alternative can afford.

At a smaller budget the ranking changed again. A tuned dense network of width 52 beat a factored version of width 96 on 73 of 80 streams after matched training exposure. Dense 52 was 316 bytes smaller despite training 8,244 more values. The two fits each used 13,271,040 training targets. Precision and optimizer treatment differed.

#pagebreak()
#set text(size:11pt)
#set par(leading:.49em,spacing:.68em)


== A worked design for a new domain

Consider forecasting from 12 sensors arranged in a ring, using four time lags. A layer predicts one value per sensor from every sensor at each lag. Its dense weights have indices for output sensor $i$, input sensor $j$ and lag $ell$, giving $12 times 12 times 4=576$ entries before biases.

If the sensors are interchangeable under a rotation of the ring, try
$ W[i,j,ell] = a[(j-i) mod 12,ell]. $
There are 48 learned numbers, each used 12 times. The rule allows clockwise and counterclockwise signals to differ. It forces a sensor facing a permanent heat source to use the same response as one in the shade. If that assumption is poor, one option is a learned gain per output, raising the count to 60.

#note[*Proposed test. No sensor experiment was run.* Scramble the ring order only in the lookup. Keep the measurements, output labels, initial numbers and lag structure fixed. If physical distance matters, the original order should predict new time periods better. Compare both with a compact dense model and an unrestricted one. Report the cost of any sensor-specific corrections.]


== How to make the comparison informative

*Separate the questions.* At fixed reuse, a permutation tests which connections share. At fixed learned size, compare against a smaller dense model. At fixed width, measure what flexibility the generator sacrifices. A deployment claim also needs a matched byte budget, a timing trace and a policy for retaining or regenerating weights.

*Count consistently.* Count each scalar the optimizer can change once. Report nonzeros in the trained file, coordinates sufficient for reconstruction, and total bytes with any fixed base, selectors, scales and program separately. At width 256, factor blocks saved an estimated 43% of persistent tensor bytes with one stream and 32% with eight relative to full matrices with their factors released.

== Projection under equal sharing

*How much of a gradient can exact sharing express?* Here $M$ counts inner positions, $m$ divides $M$, and $Pi$ denotes a projection. Let $S$ have one indicator column per group of $m$ positions, so $W=S theta$ and $S^top S=m I$. The projector is $Pi=S S^top\/m$. The shared gradient $S^top g$ sums within groups. Rescaling the step in Section 1.2 to $eta\/m$ therefore gives $Delta W=-eta Pi g$, with first-order loss decrease $eta norm(Pi g)^2$.

Hold $g$ fixed and draw a uniform equal partition independently of it. For $M > 1$ each diagonal entry of $Pi$ is $1\/m$. Two distinct positions share a group with probability $(m-1)\/(M-1)$, so the mean off-diagonal entry is $(m-1)\/(m (M-1))$. When $sum_i g_i=0$, the cross terms sum to $-norm(g)^2$. Hence
$ "mean of " norm(Pi g)^2 = frac(M-m,m (M-1)) norm(g)^2. $
The constant part of any gradient always survives. The factor above applies to the centered remainder. A permutation preserving the loss fixes the gradient at a differentiable point it fixes, by the chain rule. If these permutations act transitively within each group, then $Pi g=g$. This requires symmetry of the loss at issue. Symmetric filters alone give no such guarantee.

*Overlap of the mixer layouts.* Let $S_X$ be the $64 times 8$ indicator matrix for layout $X$, $Pi_X = S_X S_X^top\/8$ and $O = S_A^top S_X\/8$. For aligned layout $A$, the trace of $Pi_A Pi_X$ is $norm(O)_F^2$. The common constant direction contributes one. Averaging over the seven remaining aligned directions gives $(norm(O)_F^2 - 1)\/7$. Counting aligned and control group intersections gives squared count sums of 272 for cyclic and 216 for scrambled, hence $(272\/64 - 1)\/7 = 13\/28$ and $(216\/64 - 1)\/7 = 19\/56$. The independent uniform partition formula above gives $(64-8)\/(8 (64-1)) = 1\/9$.

#pagebreak()
#set text(size:11pt)
#set par(leading:.49em,spacing:.68em)


= Worked examples of generation and learning

== Follow one weight from storage to an update

Take three lists of outer weights. Each inner address $(i,j,k)$ selects one number from each list. For a first example, add the selected numbers. The nine outer values below define a three-dimensional hypercube of 27 inner weights. We can ask for any one of them before computing the others.

#let amber = rgb("#f4dfb5")
#let axis(label,values,choice) = align(center)[
  #text(size:10pt,weight:"bold",fill:grey)[#label]
  #v(4pt)
  #grid(columns:3,gutter:1.5pt,..values.enumerate().map(((i,v)) =>
    block(width:34pt,height:18pt,fill:if i==choice {teal} else {rgb("#e6edf1")},radius:1pt,
      align(center+horizon,text(size:11pt,weight:"bold",fill:if i==choice {white} else {navy},str(v))))))
]
#let plane(k) = align(center)[
  #text(size:9.5pt,fill:grey)[Slice #k]
  #v(3pt)
  #grid(columns:3,gutter:1.5pt,..range(9).map(t => {
    let i = calc.quo(t,3)+1
    let j = calc.rem(t,3)+1
    let picked = (i,j,k)==(2,3,1)
    block(width:34pt,height:16pt,fill:if picked {teal} else if i==2 {amber} else {tint},radius:1pt,
      align(center+horizon,text(size:10pt,weight:if i==2 {"bold"} else {"regular"},fill:if picked {white} else {navy},str(100*k+10*j+i))))
  }))
]
#block(width:100%,inset:(y:8pt),stroke:(top:.55pt+rule,bottom:.55pt+rule))[
  #grid(columns:(1fr,1fr,1fr),axis([A · row],(1,2,3),1),axis([B · column],(10,20,30),2),axis([C · slice],(100,200,300),0))
  #v(3pt)
  #align(center)[#text(fill:teal,size:12pt,weight:"bold")[W(2, 3, 1) = 2 + 30 + 100 = 132]]
  #v(2pt)
  #grid(columns:(1fr,1fr,1fr),plane(1),plane(2),plane(3))
  #v(4pt)
  #align(center)[#text(fill:grey,size:9.5pt)[Each middle row uses the second entry of A. Changing that one outer weight changes nine inner weights.]]
]

We show all 27 entries to make the dependencies visible. A program requesting only the dark cell reads three outer values, performs two additions and returns *132*. It can discard that result immediately. It can also save it for the next request. Both programs train the same nine outer weights.

#note[*Change the layout.* Use the same lists to define products. A single request still reads three numbers. The difference shows up when those numbers change. Addition gives every affected connection the same increment. Multiplication lets the other two lists scale each increment separately.]

*Training and memory.* The chess trainer expanded its first layer. The historical symmetry network and the digit trainers for Tables 11 and 12 built the spatial and mixing weights before applying them. The recurrent text model built its gate matrices. The byte predictor in Section 5 expanded all six projections. These implementations reduce trained counts. Their inference tests cannot establish lower peak training memory.

*Scope.* The board axes, spatial transformations and allowable matrix layouts came from the designer. Training can choose among supplied alternatives. Appendix B.3 distinguishes a model’s reliance on its assignments from the result of fitting a shuffled control on an earlier design.
#pagebreak()

#set text(size:11.45pt)
== Training the outer weights

=== Specify what the coordinates mean

Let $a=(i_1,...,i_n)$ be an inner address and $theta$ the collection of trainable outer values. A layer assigns an address to each connection and evaluates a rule $W_a = G(theta,a)$. If each dimension has its own list of length $k_d$, each address selects one number from each list. For distinct trainable entries on a full grid,
$ "outer values" = sum_(d=1)^n k_d, quad "inner positions" = product_(d=1)^n k_d. $

For equal length $k$ these become $n k$ and $k^n$. For example, five lists of length three define 243 positions with 15 numbers. With tied lists count each trainable value once and exclude fixed anchors. The product still counts addresses, including those that generate equal weights.

=== Choose how the selected numbers interact

Addition gives $W_(i j k) = A_i + B_j + C_k$. A change to $A_i$ moves row $i$ of every slice by the same amount. This additive example has exactly seven independent directions. It takes one baseline sum and two differences per list to recover the whole array. Conversely, the array reveals that baseline and all six differences by varying one index at a time.

Multiplication gives $W_(i j k) = A_i B_j C_k$. A change of $delta$ to $A_i$ now moves each affected weight by $delta B_j C_k$. Two weights can even move in opposite directions. Summing several such products adds flexibility. The model pays for each additional list. The coordinates specify *which* weights interact, and the rule specifies *how*.

=== Accumulate gradients at the outer values

Hold the discrete layout fixed and let the loss depend on the outer values through $W$. Sum all uses of address $a$ in $q_a = frac(partial L,partial W_a)$, zero for unused addresses. The Jacobian $J_(a r) = frac(partial W_a,partial theta_r)$ has one row per address and one column per distinct free scalar, including all its uses.
$ frac(partial L, partial theta_r) = sum_a q_a J_(a r), quad Delta W approx -eta J J^top q. $
The second expression is the first-order change under a plain gradient step of size $eta$ at a smooth point. The dot product of two rows of $J$ tells us how a gradient at one address affects the other. A cache hit still contributes. Hard rounding has zero derivative between jumps. The quantized fit in Appendix B.3 uses a straight-through approximation.

#note[*One update by hand.* Give the highlighted entry a target of 135 and use half the squared error. At 132 the derivative is $-3$. Addition passes $-3$ to each selected outer weight. For this step update only $A_2$ with step size one, holding $B$ and $C$ fixed. Then $A_2$ changes from 2 to 5. The request now returns 135, and eight other weights change even though only the highlighted one enters the loss. Updating all three selected entries at that rate would overshoot to 141.]

*Implementation.* Generate a block, apply it, then release it. Recompute it from the same outer values in the backward pass if needed. Accumulate contributions across all blocks before stepping the optimizer.
#pagebreak()

#set text(size:11.45pt)
== Generating inner weights just in time

A layer can expose a request for a coefficient, a row or a block. The request specifies the addresses. The generator decides how to compute them. The cache decides which results survive the request. The trained outer values are the same for all three policies below.

=== Follow one row through a cache

Request row 2 of slice 1. Five distinct outer values suffice. Read $A_2 = 2$ and $C_1 = 100$ once, then add each of the three entries in $B$. The result is $[112,122,132]$. Repeat the request, take the coordinate step from Appendix E.2 and request the row once more.

#tt[Table 31. Weights computed and retained by each cache]
#table(columns:(1.6fr,auto,auto,auto,auto),align:(left,right,right,right,right),
  hd([Policy],[First read],[Repeat],[After update],[Kept after read]),
  [Generate and discard],[3],[3],[3],[0],
  [Cache the last row],[3],[0],[3],[3],
  [Expand and retain all],[27],[0],[27],[27])
#minor[Numbers of inner weights computed per request and retained between requests. All policies define 27. The full cache rebuilds on the first read after a change. A selective refresh could regenerate only nine.]

All three policies must return $[115,125,135]$ after the update. One safe implementation increments a version number whenever the outer values, address map or generation rule changes. A cached row is usable only if its version matches. At fixed weights, the same row can serve many inputs. During training, a backward pass must use the version that produced the forward result.

In the companion code the full expansion calls the same row routine nine times. Across the three requests, the uncached, one-row and full policies compute 9, 6 and 54 inner weights, using 15, 10 and 90 logical reads of outer values. These counts reflect this loop order. An implementation could stage all nine outer values once per expansion.

=== Bound memory without changing the function

If the next operation touches only a few rows, on-demand generation can avoid most of the work. If it touches every weight, generating one block at a time can reduce temporary memory while computing just as many coefficients. For a product rule a third possibility is to apply the factors directly. For example, $W_(i j)=A_i B_j$ gives
$ y_i = sum_j W_(i j)x_j = A_i (sum_j B_j x_j). $
Compute the parenthesized scalar once. No entry of $W$ has to be written to memory. A larger factorization can keep reusable intermediate blocks and still avoid the full array.

#note[*What to measure.* Count the outer values read, the inner weights defined, the weights actually computed and the ones retained. Add indices, cache tags, work buffers, model state and any base weights separately. Time the first request and repeated requests. Check outputs after eviction and after an update. Different floating-point summation orders can change a near tie.]
#pagebreak()

#set text(size:11pt)
== Beyond the hypercube

A tuple of indices is one way to address a weight. A location can also select a subset, produce a ranking, or trace a path. To compare these choices, take nine outer values $u_i$ and let a site $p$ determine a row of coefficients $a_i(p)$. The weight and its backward rule are
$ W(p) = sum_(i=1)^9 a_i(p) u_i, quad frac(partial L,partial u_i)=sum_p a_i(p) frac(partial L,partial W(p)). $
The outer list can stay the same while the address rule changes. Table 32 shows twelve constructions we implemented. For the spatial comparison we placed nine anchors at the centers of a $3 times 3$ grid and evaluated each construction at all 64 sites of an $8 times 8$ grid.

#tt[Table 32. Twelve spatial rules at 64 sites]
#table(columns:(1.22fr,2.18fr,auto),align:(left,left,right),inset:(x:4pt,y:3.4pt),
  hd([Representation],[How a site selects coefficients],[Used]),
  [Additive hypercube],[Row, column and radius bands],[21],
  [Pair],[Two nearest anchors],[12],
  [Triple],[Three nearest anchors],[20],
  [Pairs or triples],[Include the third within one spacing],[24],
  [Subset],[All anchors within a fixed radius],[32],
  [Ternary selection],[Two nested radii give 0, 1 or 2 votes],[48],
  [Set partition],[Size of each anchor’s distance group],[34],
  [Multiset],[Nine offset queries vote with repeats],[36],
  [Permutation],[Distance ranks, nearest first],[44],
  [Partial permutation],[Drop distant ranked entries],[44],
  [Three-state walk],[Seven ranked edges and six links],[44],
  [Signed permutation],[Negate the distant ranked entries],[64])
#minor[The last column counts distinct coefficient rows on this grid before channel signs. Several sites may select the same row.]

*How to read this comparison.* A rule can distinguish every site while still mapping all of them into a space with at most nine independent directions. The signed permutation in Appendix D.2 gives a numerical example. Appendix B.2 compares trained classifiers with a simpler Walsh control. Distinct addresses alone do not settle which rule helps classification.


#pagebreak()
#set text(size:11pt)
#set par(leading:.49em,spacing:.68em)


= What earlier methods combine
#set text(size:10.3pt)
#set par(leading:.45em,spacing:.66em)

HyperNEAT maps connection coordinates to weights. HashedNets accumulates gradients in shared values. We ask two questions. Which assignments work better at a fixed number of learned values? After training, how much work do we save by keeping more weights?


#tt[Table 33. Reported evidence by method]

#block[
  #set text(size: 9.2pt)
  #set par(leading: .25em)
  #table(columns: (1fr, 54pt, 42pt, 46pt, 49pt, 58pt, 45pt),
    align: (left, center, center, center, center, center, center),
    inset: (x: 2pt, y: 1.55pt),
    hd([Method], [Address], [Rule], [Learn], [Decode], [Geometry], [Policy]),
    [HyperNEAT @stanley2009hyperneat], [Yes], [Yes], [Partly], [No], [Partly], [No],
    [Compressed evolution @koutnik2010compressed], [Yes], [Yes], [Partly], [No], [No], [No],
    [Parameter prediction @denil2013predict], [Yes], [Yes], [Yes], [Partly], [Yes], [No],
    [HyperNetworks @ha2016hyper], [Yes], [Yes], [Yes], [Partly], [No], [No],
    [HashedNets @chen2015hashed], [Yes], [Yes], [Yes], [Yes], [Partly], [No],
    [ArbNets @chang2023arb], [Yes], [Yes], [Yes], [Yes], [Partly], [No],
    [ROBE @desai2022robe], [Yes], [Yes], [Yes], [Yes], [Yes], [No],
    [Structured multi-hash @eban2019structured], [Yes], [Yes], [Yes], [Partly], [Yes], [No],
    [ROAST @desai2023roast], [Yes], [Yes], [Yes], [Yes], [Yes], [No],
    [CP convolution @lebedev2014cp], [Yes], [Yes], [Yes], [Partly], [No], [No],
    [Tensor train @novikov2015tensor], [Yes], [Yes], [Yes], [Partly], [Partly], [No],
    [Kronecker layers @zhou2015kron], [Yes], [Yes], [Yes], [Partly], [Partly], [No],
    [Doped Kronecker @thakker2020doped], [Yes], [Yes], [Yes], [No], [Partly], [No],
    [COMPACTER @mahabadi2021compacter], [Yes], [Yes], [Yes], [No], [Partly], [No],
    [Monarch @dao2022monarch], [Yes], [Yes], [Yes], [Partly], [No], [No],
    [Equivariant tying @ravanbakhsh2017sharing], [Yes], [Yes], [Partly], [No], [No], [No],
    [Group convolution @cohen2016gcnn], [Yes], [Yes], [Yes], [Partly], [Yes], [No],
    [E(2) steerable kernels @weiler2019e2], [Yes], [Yes], [Yes], [Partly], [Partly], [Partly],
    [Separable groups @knigge2021separable], [Yes], [Yes], [Yes], [Yes], [Yes], [No],
    [Misaligned pooling @adly2026exchange], [Partly], [Partly], [Yes], [No], [Yes], [No],
    [Mapping Networks @senMapping], [Yes], [Yes], [Yes], [No], [Yes], [No],
    [Kilobyte Models @dhayalkar2026kilobyte], [Yes], [Yes], [Yes], [Partly], [Yes], [Partly],
    [PRANC @nooralinejad2022pranc], [Yes], [Yes], [Yes], [Partly], [Partly], [Partly],
    [unzipFPGA @venieris2021unzip], [Yes], [Yes], [Yes], [Yes], [Partly], [No],
    [Extended unzipFPGA @venieris2023memory], [Yes], [Yes], [Yes], [Yes], [Yes], [No],
    [ADNTNs @cichocki2026adntns], [Yes], [Yes], [Yes], [Partly], [Partly], [Partly],
    [HyperTinyPW @shaalan2026hypertinypw], [Yes], [Yes], [Yes], [Yes], [No], [Partly],
    [Bicameral @gu2026bicameral], [Yes], [Yes], [Yes], [Yes], [Yes], [Partly],
    [UHN @zhou2026uhn], [Yes], [Yes], [Yes], [No], [Partly], [No],
    [NeRN @ashkenazi2023nern], [Yes], [Yes], [Partly], [No], [Yes], [No],
    [Orbit-tied gates @baumann2026symmetry], [Yes], [Yes], [Yes], [No], [Yes], [No],
    [IntBMoE @cheng2026intbmoe], [Yes], [Yes], [Yes], [Yes], [Partly], [Yes],
    [DHE + MP-Rec @kang2021dhe @hsia2023mprec], [Yes], [Yes], [Yes], [Yes], [Yes†], [Yes†],
    [*This work (cross-task)*], [*Yes*], [*Yes*], [*Yes*], [*Yes*], [*Yes†*], [*Yes†*])
]

*How to read the table.* Address identifies a weight. A rule derives it from a smaller set of values. Learning sends task gradients into those values. Decoding retrieves or generates selected weights during use. Geometry compares encodings or layouts at fixed trained size. Policy measures storage and work when one fitted model retains different amounts of decoded weights. “Partly” includes implicit computation, proposals and approximate controls. “No” means the cited paper does not document that mechanism or test.

ArbNets varies balance and randomness. ROAST fetches tiles and tests local versus global sharing. Extended unzipFPGA compares bases at a common size and generates tiles. PRANC describes discarding filters after use. Kilobyte Models checks cached and regenerated bases for agreement. The ADNTN paper discusses caching and fused generation but times only caching in preliminary tests. Bicameral measures training reuse and switches inference kernels with prompt length, leaving retention alone unresolved. IntBMoE measures peak memory and FLOPs with and without caching at each pool size.

† The last two rows combine studies. Deep Hash Embedding generates rows from IDs. Kang et al. compare fixed encodings and separately match counts across generator layouts. MP-Rec’s frequent-ID cache skips both stages on a hit. Reported speedups over full generation are 1.57× at 2 KB and 1.92× at 2 MB, excluding the approximate centroid decoder. MP-Rec reports no bitwise check.

*Our contribution across tasks.* We isolate orientation pairing at fixed reuse on digits. In chess we measure storage and work under four retention policies with identical integer weights. The evidence spans tasks.


#pagebreak()
#set text(size:11pt)
#set par(leading:.57em,spacing:.79em)
#show bibliography: set text(size: 9.5pt)
#show bibliography: set par(leading: .45em, spacing: .58em)
#bibliography("refs.bib", style: "ieee", title: "References")
