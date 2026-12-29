#set document(date: none, title: "How far should one observation travel?", author: "Corben Sorenson", description: "Multi Dimension Matrix · Paper 2 · Version 1.0.0. Transfer of a learned grouping between simulated games.", keywords: ("transfer learning", "grouping", "retention"))
#let repo = "https://github.com/corbensorenson/multidimensional-weight-generation/tree/main/paper-02"
#let ink = rgb("#142f40")
#let jade = rgb("#006359")
#let gray = rgb("#405665")
#let pale = rgb("#edf5f3")
#let mist = rgb("#f5f7fa")
#let amber = rgb("#7D321C")
#let warn = rgb("#fff1e5")
#let rule = rgb("#b1c8c7")
#let small(it) = text(font: "DejaVu Sans Mono", fill: jade, size: 8.6pt, it)
#set page(paper: "a4", margin: (x: 46pt, top: 55pt, bottom: 56pt),
  header: [#small[MULTI DIMENSION MATRIX   /   PAPER 2] #h(1fr) #small[LEARNING ACROSS GAMES   /   v1.0.0]
    #v(-5pt)#line(length: 100%, stroke: .55pt + rule)],
  footer: context [#line(length: 100%, stroke: .55pt + rule)
    #v(-5pt)#text(size: 9pt, fill: gray)[How far should one observation travel?] #h(1fr)#small[0#counter(page).display()  /  0#counter(page).final().first()]])
#set text(font: "Libertinus Serif", size: 12pt, fill: ink, lang: "en", hyphenate: false)
#set par(leading: .54em, spacing: .88em)
#show heading.where(level: 1): it => block(above: 9pt, below: 10pt)[#text(size: 25pt, weight: "bold", it.body)]
#show heading.where(level: 2): it => block(above: 13pt, below: 7pt)[#text(fill: jade, size: 15pt, weight: "bold", it.body)]
#show link: it => text(fill: jade, underline(stroke: .4pt, offset: 1.6pt, it))
#let note(it, alert:false) = block(width: 100%, fill: if alert {warn} else {pale},
 stroke: (left: 2pt + if alert {amber} else {jade}), inset: (x: 11pt, y: 9pt), above: 9pt, below: 10pt, it)
#let fine(it) = block(above: 6pt, below: 7pt)[#set text(size:10.5pt, fill:gray)
 #set par(leading: .38em)
 #it]
#let src(it) = {v(1fr); block(width: 100%, above: 6pt)[#set text(size: 9.6pt, fill: gray)
  #set par(leading: .34em)
  #text(weight: "bold", fill: jade)[Evidence]  #h(3pt) #it]}
#let data(cols, ..cells) = block(above: 9pt, below: 8pt)[
 #set text(size: 11.3pt)
 #table(columns: cols, align: (x,y) => if x==0 {left} else {right},
 stroke: none, fill: (x,y) => if y==0 {ink} else if calc.odd(y) {pale} else {mist},
 inset: (x: 7pt, y: 4.7pt), table.header(..cells.pos().slice(0,cols.len())), ..cells.pos().slice(cols.len()))]
#let hd(it) = text(fill: white, weight: "bold", it)
#let cite(p, it) = link("https://arxiv.org/"+p, it)
#let nav(target,desc) = context link(target)[#desc, p. #counter(page).at(target).first()]
#set text(size:12.3pt)
#small[01   /   TRANSFER TO A NEW GAME   ·   December 2026] #h(1fr) #text(fill:jade,weight:"bold")[Corben Sorenson]
= How far should one observation travel? <opening>
When a player learns from one outcome, which other predictions should change? We tested what a player can carry into a new game with a learned grouping of cues and no game-specific tool scores.

#note[After the same 16 choices and outcomes in a simulated orchard, the learned grouping beat grouping by marking on cues still untried in that game. Accuracy rose *50.77 percentage points* in the main population and *36.76* in a separate shifted population. Simultaneous lower limits were 50.37 and 36.43 points. *An ordinary table using the same grouping and update tied exactly.*]

#cite("pdf/2007.02933#page=7")[Zhou, Knowles and Finn (§5.1)] froze learned sharing and fit a fresh filter. #link(<references>)[Bandit and behavioral studies] also connect hidden groups to feedback on chosen actions. We vary the grouping while holding observations fixed and resetting tool scores.

== We supplied the group count
Four markings, four belts and two weather states form 32 cues. Four hidden groups of eight persist within a series. Each game randomly assigns the four tools to these groups, one per group, then changes the answer at two cues. The shifted population changes how groups form, adds an exception and makes one belt rare.

We supplied group sizes and the signed update. In each earlier game, 64 random choices narrowed the possible tools for each cue. The player swapped cues to favor agreement within groups. Only 32 membership bytes entered the new predictor. Each cue’s correct tool stayed fixed within a game.

To score two cues, count their possible tools ($a$ and $b$) and the number they share ($c$). Each earlier game contributes $12(4c - a b)$ to the pair’s score. Starting from the current grouping and seven shuffles, the player made up to 64 improving swaps per candidate grouping to raise the sum within groups. The true membership stayed hidden.

#block(inset:(x:6pt,y:9pt), width:100%,stroke:.6pt+rule)[
 #set text(size:10.8pt)
 #grid(columns:(1fr,16pt,1fr,16pt,1.54fr),align:center+horizon,
 [*Empty predictor* \ All four scores zero],[→],[*One choice* \ Hit or miss observed],[→],[*A cue not yet tried in this game* \ Its scores can already differ])
]

== Same evidence, different predictions
In games 5–8, we froze the grouping before each game. All players below saw the same 16 random choices and outcomes. We tested every cue absent from those choices. Earlier games could contain those cues. When a target later supplied evidence for another game, its 16 observations counted toward its 64. Test answers never entered the updates.

#data((1fr,75pt,75pt),
 hd[Accuracy on cues untried in this game],hd[Main],hd[Shifted],
 [Random balanced grouping],[25.05%],[25.12%],
 [Initial grouping by marking],[26.53%],[26.33%],
 [Frozen after one game],[38.74%],[35.20%],
 [Learned grouping, permuted cues],[25.13%],[25.12%],
 [*Learned grouping or ordinary equivalent*],[*77.30%*],[*63.09%*])
Within each series we divided correct answers by all eligible probes across games 5–8 and eight starts. We averaged those fractions over 3,072 series per population.

In live play the pairwise method recovered about 91% of the early gain over fixed grouping at a third of the player CPU. We did not run it in the matched comparison.
#src[Differences use unrounded accuracies. See #nav(<retention>)[live play], #nav(<decisions>)[paired limits] and #nav(<references>)[references].]
#pagebreak()
#set text(size:12pt)
#set par(leading:.52em,spacing:.84em)
#small[02   /   LIVE PLAY AND RETURN]
= What changes after one catch? <retention>
For the chosen tool a hit adds three to scores within the cue’s group and subtracts one outside it. A miss reverses the signs. Other scores stay unchanged. A known winner takes precedence. Otherwise the player chooses the highest score among tools still possible at that cue. Ties use a shared random order.

The player stores hits minus misses. A tool’s score is four times its group sum minus its total. One catch can change the preferred tool at a cue the player has yet to see.

#note[In a separate example, tool 2 caught the crop at cue 9. The initial map put cue 16 in a different group. Its score for tool 2 fell by one, and the player chose tool 3 and missed. The learned map put cues 9 and 16 together. With the same tie order, the score rose by three, the player chose tool 2 and caught the crop.]

== Each player now chooses its own actions
In separate live play, each choice can change the next evidence. Over the first 16 choices of games 5–8, learned grouping beat fixed by 38.47 and 31.34 points (simultaneous lower limits 38.18 and 31.08).

#data((1fr,75pt,75pt,83pt,83pt),
 hd[Early catches],hd[Main],hd[Shifted],hd[Main ms],hd[Shifted ms],
 [Fixed grouping],[33.332%],[34.566%],[0.460],[0.460],
 [Learned grouping],[71.800%],[65.910%],[1.616],[1.630],
 [Ordinary signed table],[71.800%],[65.910%],[1.633],[1.642],
 [Pairwise residuals],[68.195%],[63.034%],[0.559],[0.545],
 [Wide ensemble],[71.451%],[65.722%],[13.603],[13.590])
#fine[Times cover eight games of uncapped player CPU on a shared M1. We did not isolate the first action’s latency. The pairwise method weights other cues separately without imposing four groups.]

The ordinary table learns the same grouping and writes the score changes directly to each cue. It tied both at equal exposure and under a common CPU limit. *Both tests of strict superiority failed in both populations.* The table stored 9,501 bytes. Without redundant scores it could match the grouped file’s 5,405 bytes (#link(<decisions>)[Appendix A]).

== When the group assumption fails
With two true groups the four-group player reached *47.56%* early against *76.53%* for pairwise scores. With eight it reached *46.19%* against *51.45%*. Before exceptions, two groups used only two tools and eight reused four. These descriptive challenges change more than group count. With fresh groups every game the lead over fixed fell to 0.06 points (95% interval −0.08 to +0.20). Independent cue labels also erased the clear gain.

== What did the player remember?
A random badge identified each game independently of its answers. We saved maps and evidence and checked all 32 cues with fixed tie orders after each later game. All 5,025,473 and 4,633,283 initially correct probes across starts survived through eight games. Without badges this player started blank on return. First-choice success fell from 91.335% to 25.035% and from 91.014% to 25.117%.

In two 32-game challenges a 16 KiB budget kept 25 games. Seven evictions cost 16.075% and 15.466% of earlier correct answers. Keeping all versions preserved them. Even at eight games, refitting under the latest grouping broke an average of 6.94% of previously correct rare answers per series in the shifted population. After a reversal under the same badge, #link(repo + "/results/orchard")[first-choice success was 8.45%].

#src[Short studies used 3,072 series per population. Each long challenge used 256 series, with early catches in games 5–32. See #nav(<references>)[forgetting] and #nav(<test>)[the update rule].]
#pagebreak()
#set par(leading:.49em,spacing:.8em)
#small[03   /   THE NEXT CORRECTION]
= Why identical predictions can diverge <rescaling>
Two players can begin with the same prediction and learn differently from the same example. A change in how much each value moves can look like a change in what the learner shares. Here is a way to distinguish the two.

#grid(columns:(267pt,1fr),gutter:15pt,align:horizon,
 image("figures/product.svg",width:100%,alt:"In both configurations the taught weight falls by 67/256. Changes of one quarter and one sixty-fourth at the two neighboring weights exchange places."),
 block[
 == When rates suffice
 Call the stored numbers outer values. An address rule specifies which of them generate each inner weight. Multiply a row factor by a column factor. If every row factor is ½ and every column factor is 2, each weight is one. Exchange the factors and every weight stays one.

 Give the top left weight a gradient whose product with the learning rate is 1/16. Update both factors from their old values. The taught weight falls by 67/256 either way. The neighboring changes exchange places.

 Scale row factors by $c != 0$ and divide column factors by $c$. In the original coordinates this divides the row rate by $c^2$ and multiplies the column rate by $c^2$. The equivalence holds at each simultaneous plain gradient step in exact arithmetic for losses on the products.
 ])

== When a tie rules out a correction
Generate three weights from two stored values $a$ and $b$, initially both one. Compare $(a,a,b)$ with $(a,b,b)$. A unit gradient on the first weight and a unit step give $(0,1,1)$ in the second model. In the first model no write can separate the first two weights. Changing a tie opens a correction that changing rates cannot supply. Ordinary software can copy that tie too.

== A second game with a supplied relationship
In a delivery game we supplied a family of rotations between buttons. The courier inferred offsets and could borrow a prediction for a button untried in that situation. With the same planner, borrowing raised early delivery over the same player without it by *34.32 points on 104 delayed-lamp programs and 27.96 on 72 ordered-exchange programs* (adjusted lower limits 33.19 and 26.54). Ordinary counts with the same guard averaged *0.53 and 1.70 points higher*. Under tight CPU limits, borrowing lowered full lamp delivery.

#note[The orchard player transferred a grouping that an ordinary table could use too. For #link(<calibration>)[simulated instruments (p. 7)], a learned map helped with fresh fits. After service, preserving the old fit and correcting local offsets worked better.]
#src[For the algebraic examples see #nav(<test>)[the rate test], #nav(<delivery>)[delivery controls] and #nav(<references>)[prior work].]
#pagebreak()
#set par(leading:.49em,spacing:.78em)
#small[APPENDIX A   /   ORCHARD]
= All locked orchard decisions <decisions>
Each of 3,072 series per population contributes one paired result across eight starts. Entries show point differences (simultaneous lower limits). Both old-answer rows use upper limits. Breaks count initially correct answers lost by the final inspection. Each rule must hold in both populations. Early and full cover 16 and 64 choices in games 5–8. Unseen follows 16 matched choices. Return covers 64 choices in each of seven prior games.

*Map* transfers the grouping from earlier games played with random actions. For early catches the recipient then plays for itself. *Player* learns from its own actions throughout. *Capped* limits that same player’s CPU time.
#let records = read("decisions.md").trim().split("\n").slice(2).map(row=>row.split("|").slice(1,-1).map(z=>z.trim()))
#assert(records.len()==24)
#block(above:9pt,below:9pt)[
 #set text(size:10.4pt)
 #table(columns:(1fr,36pt,99pt,99pt,42pt),align:(x,y)=>if x==0{left}else{right},
 stroke:none, fill:(x,y)=>if y==0{ink}else if y==13 or y==17{warn}else if calc.odd(y){pale}else{mist},
 inset:(x:5pt,y:3.8pt),
 table.header(hd[Grouped player vs control],hd[Rule],hd[Main],hd[Shifted],hd[Both]),
 ..records.flatten().map(s=>if s=="miss" {text(fill:amber,weight:"bold",s)} else {text(s)}))
]
#fine[“First fit” freezes the grouping after one game. “Random edits” matches the extent of regrouping on the corresponding history. “Gains” rescales scores on fixed groups. Permuting cues disrupts both their relationships and their past exposure. The test cannot separate these effects.]

== What the size decision measured
*The saved files passed the half-size test.* The grouped player used 5,405 bytes against 13,597 for the wide ensemble. All three quality limits cleared −1 point. Each wide slot’s 1,024-byte table sums 12 groupings. Saving their 32 two-bit labels apiece at formation would take 96 bytes per slot. Against this alternative of *349 + 8 × 728 = 6,173 bytes*, the grouped file would be 88% as large. Reconstruction time is unknown.

#fine[The ordinary table can recover scores from each game’s saved map and sums. Omitting scores saves 4,096 bytes in eight games. Each grouped slot spends 8 bytes on the badge, 32 on membership, 512 on local counts and 80 on derived sums. Both players can reconstruct sums. Neither format is minimal. These are file sizes, separate from working memory.]
#src[Approximate one-sided 95% family limits use four paired standard errors. All-zero rows use an exact incidence allowance (tail 0.05/128). The 3.280 ms dispatch limit cost fixed, grouped and signed players no choices. #link(<opening>)[Opening].]
#pagebreak()
#set par(leading:.6em,spacing:.98em)
#small[APPENDIX B   /   THEORY]
= Can ordinary rates do the same thing? <test>
Fix an address matrix $A$ with $n$ rows and $p$ columns $a_j$. Write the inner weights as $w=A theta$ for stored outer values $theta$. Let $g=nabla_w L$. Assume the loss depends on $theta$ only through $w$. With simultaneous plain updates and a nonnegative diagonal rate matrix $D$,
$ Delta theta = -D A^top g, quad Delta w = -A D A^top g. $
A shared value receives the sum of its contributions before the write. Equal current weights alone say nothing about the next change.

== The test on the gradients we can see
Put the observed gradients in the columns of $G$. Let $T$ be the proposed response so the desired changes are $-T G$. Prescribe disjoint groups $J_k$ covering the outer coordinates. One fixed rate per group reproduces all the changes exactly if and only if
$ T G = sum_k r_k Y_k, quad Y_k = (sum_(j in J_k) a_j a_j^top) G, quad r_k >= 0. $
Expand the diagonal to see necessity. Assign each coordinate in group $k$ rate $r_k$ for sufficiency. One group tests a global rate, one per axis tests axis rates and singletons test independent rates. Zero rates simply drop terms. No inverse is needed, even for a singular address map.

Equality on these columns extends to their span. At a common start, observing the full next weights for a spanning set identifies the whole linear response. A sequence of identical choices reveals less. A controller that changes rates after feedback requires a separate comparison.

== A witness in three weights
For $(a,a,b)$ the columns are $(1,1,0)$ and $(0,0,1)$, written here as lists. With gradient $(1,0,0)$ every response has its first two components equal. Subtract the second component from the first. The result is always zero, yet it is one for $(a,b,b)$ at unit rates. On gradient $(1,0,1)$ both unit-rate responses are $(1,1,1)$.

Even mixing both outer updates cannot break a permanent tie. A full weight-space preconditioner can apply $-T g$ directly, or an ordinary implementation can copy the other sharing pattern. Neither identity sets its price.

== Why the taught weight changes by exactly 67/256
Put $s=eta g=1 slash 16$. The taught product becomes $(c-s slash c)(1 slash c-s c)$. The finite change at either scale is
$ -s(c^2+c^(-2))+s^2 = -frac(68,256)+frac(1,256) = -frac(67,256). $
Dividing the updated row factor by $c$ and multiplying the updated column factor by $c$ recovers the two ordinary rates on #link(<rescaling>)[page 3]. Path equality also requires matched gradients, other causal state, feedback and tie handling. Rounding and optimizer memory require separate checks.

#src[See #cite("abs/1506.02617")[Path-SGD] on rescaling, #nav(<rescaling>)[the worked example] and #nav(<references>)[related work].]

#pagebreak()
#set par(leading:.44em,spacing:.72em)
#small[APPENDIX C   /   DELIVERY]
= When can one button speak for another? <delivery>
We supplied a family of rotations between buttons. Couriers learned the offsets by pressing buttons. All used the same broad planner with a bonus for trying pairs. Each of 104 delayed-lamp and 72 ordered-exchange programs had 32 unrestricted trials per player. Early covers rooms 1–8, full 1–32.

#data((1fr,94pt,94pt),
 hd[Change in delivery, percentage points],hd[Lamp],hd[Exchange],
 [Signed with borrowing minus without (R − M)],[+34.32],[+27.96],
 [Pooled counts with transport minus without],[+31.04],[+27.41],
 [Guarded counts minus signed borrowing (O − R)],[+0.53],[+1.70])
#fine[For R − M, simultaneous lower limits of 33.19 and 26.54 exceeded three points (mean − 3.4 paired standard errors across programs, 58 tests). For R − O, descriptive intervals of ±2 paired standard errors were −1.02 to −0.04 and −2.32 to −1.09. The pooled contrast is descriptive. Differences precede rounding.]

== Early delivery under the same planner
#let bar(x) = grid(columns:(1fr,44pt),align:horizon,
 block(width:100%, height:7pt,fill:rgb("#e4ecee"))[#block(width:x/100*100%,height:7pt,fill:jade)],
 align(right, text(size:10pt,str(x)+"%")))
#let plot = (("Signed (M)",45.51,54.62),("Signed with borrowing (R)",79.83,82.57),("Counts without transport",49.80,57.68),("Pooled counts (P)",80.84,85.10),("Guarded counts (O)",80.36,84.28))
#block(width:100%,inset:10pt,stroke:.6pt+rule)[
 #set text(size:10.5pt)
 #grid(columns:(137pt,1fr,1fr),column-gutter:12pt,row-gutter:7pt,
 [*Player*],[*Delayed lamp*],[*Ordered exchange*],
 ..plot.map(row=>(text(row.at(0)),bar(row.at(1)),bar(row.at(2)))).flatten())
]
R borrows for an untried situation–button pair when evidence supports a rotation. M’s prediction error still drives the update. P shares even on revisits. O applies R’s guard to ordinary counts. In ten other trials per program a collector tried the least visited options. For new buttons in familiar situations with a donor, borrowing raised accuracy from 38.22% to 95.69% and 40.14% to 95.85%. O reached 99.77% and 99.88%.

O saved 6,036 bytes vs R’s 9,700. Neither file is minimal. Player CPU over 32 rooms was 1.914 vs 3.366 ms on lamp and 1.329 vs 2.083 on exchange. During a temporary reversal R delivered more but lost more old correct answers from different starting totals. O led again on return.

== When time changes the result
*R missed both early tests against P and O.* On exchange, full lower limits also missed −1 point (−1.60 and −1.56). These misses establish no adjusted win in reverse.

Both CPU schedules used the same 24 other trials per program at 92 µs per room. *R missed both joint tests.* Against M it gained early in both games but missed the −1 point margin on full lamp delivery under both limits. With time banked over eight rooms, R trailed M by 3.38 points on full lamp delivery and led by 7.99 on exchange. With a fresh allowance each room the changes were −7.11 and +4.06. Under that limit R beat P’s mean margins (early +2.26/+1.63, full +2.60/+3.18) but trailed O by 13.55/11.39 early and 22.21/9.71 overall (lamp/exchange).

== A separate test of orientation
On 104 lamp and 72 exchange programs an estimator led pooling by 9.51 and 11.37 points through eight rooms (adjusted lower limits 8.93 and 10.50) and 2.46 and 3.19 through 32 (2.30 and 2.94). The lead grew by 0.03 and 0.11 deliveries per stream. The study reported an ordinary implementation tied on all 22,528 equal-search streams (128 per program). Totals alone cannot verify each tie. With 64 streams per program at 4.534 ms each, the estimator skipped more opportunities and finished 13.22 and 11.01 points behind, missing the −1 margin.

#src[Bars run 0–100%. Skips count. Six extra trials tested a 10 ms deadline. Shared host. #link(repo + "/results/delivery")[Source tables] · #link(<rescaling>)[Main comparison].]
#pagebreak()

#set par(leading:.46em,spacing:.78em)
#small[APPENDIX D   /   CALIBRATION]
= Which readings should teach the map? <calibration>
*Fitted readings taught the better map on matched folds.* Twelve values adjust two simulated angles before a 35-term regression. Error is mean squared error divided by 0.5.

== A fixed instrument · the earlier comparison
Both maps learned from pooled readings. HZ also predicted held readings after fitting each source. Both target fits began at zero with 16 anchors and penalty 0.055. At sweep 32, HZ lowered error against pooled PZ by *0.002822 and 0.003149* on 128 main and 96 shifted instruments. Simultaneous lower bounds were 0.002294 and 0.002377. PZ itself had higher mean error than unwarped angles (0.004935 vs 0.004258 on main, 0.006004 vs 0.005215 on shifted). On #link(repo + "/results/instruments")[shifted instrument 37], HZ led at sweep eight and lost at sweep 32.

#fine[Against unwarped angles at the same penalty, HZ won on 128/128 and 95/96 instruments in the retrospective #link("https://github.com/corbensorenson/multidimensional-weight-generation/blob/main/paper-02/results/instruments/comparisons.tsv")[paired table]. Mean individual reductions were 48.96% and 43.63%. In a separate joint fit, physics led on average in both populations, clearly only on main.]

== A separate regression for every source
Each of 256 fresh targets per population had its own bank of 360 sources. At sweep 32 we scored 256 noisy queries near acquired centres per target. Arm 3 fit all 96 readings per source. Arm 4 fit 64 and predicted the other 32. Both also used direct supervision.

#data((1fr,142pt,142pt),
 hd[Error reduction],hd[Main · %],hd[Shifted · %],
 [4 held vs 3 full],[9.48 #h(3pt) \[8.47, 10.50\]],[9.75 #h(3pt) \[8.54, 10.96\]],
 [Same pair, CPU limit],[11.59 #h(3pt) \[10.39, 12.78\]],[10.71 #h(3pt) \[9.23, 12.19\]],
 [7 held vs 6 fitted, matched],[−4.23 #h(3pt) \[−5.75, −2.72\]],[−3.22 #h(3pt) \[−5.19, −1.25\]],
 [4 vs 8 physics],[−33.50 #h(3pt) \[−36.84, −30.15\]],[−12.88 #h(3pt) \[−16.94, −8.83\]],
 [6 vs 4, retrospective],[16.16 #h(3pt) \[14.41, 17.91\]],[7.02 #h(3pt) \[4.49, 9.55\]],
 [8 vs 6, retrospective],[7.34 #h(3pt) \[5.50, 9.18\]],[−1.94 #h(3pt) \[−4.73, 0.84\]])
#fine[Mean of 100 × (1 − first error / second error) per target. Trained maps use 360 updates except row two (first four-update boundary reaching 67.5 ms CPU). Physics uses no source training. Paired 97.5% t intervals target 95% joint coverage across populations per contrast. The last two comparisons were chosen after seeing results.]

For arm 4 against arm 3, both registered lower bounds exceeded 5%. On 16 development targets at the chosen rate 0.002, arm 3’s error fell from 0.00295 to 0.00270 to 0.00232 as the penalty rose. Arm 3 chose the #link(repo + "/results/calibration")[largest penalty tested]. Arm 4 chose the smallest, one 120th as large. *A larger penalty could shrink or erase the gain.*

Arms 6 and 7 shared folds and a jointly tuned setting. Arm 6 learned from fitted readings, arm 7 from held readings. Both averaged gradients from three fits per update without auxiliary loss. Arm 6 beat arm 4 at equal updates, with three fits to arm 4’s one. Physics beat arm 6 on main, with no clear difference on shift. It beat arm 4 in both populations.

#note(alert:true)[*After service, the earlier primary test failed.* On separate groups of 128 and 96 instruments, discounting old readings raised error by *55.04% and 46.29%* against local offsets. Only 7 and 13 instruments improved. Lower limits on reduction were −73.97% and −65.84% against a +5% target, and −10.79% and −7.83% against global discounting. We scored unseen affected angles after updates one and eight for two faults through sweep 64. Worst-group upper increases of 0.11395 and 0.20464 exceeded 0.05. Shifted damage to valid readings also missed (0.01117 vs 0.01 on 73 eligible instruments).]

#src[#cite("pdf/1807.08912#page=6")[ALPaCA] on learning a prior and #cite("pdf/1805.08136#page=5")[Bertinetto et al.] on differentiating through a ridge fit.]
#pagebreak()
#small[APPENDIX E   /   TWO FIXED TESTS]
= Exact edits and fixed sharing rules <fixed>
== Rook · keeping the edit available
#grid(columns:(243pt,1fr),gutter:14pt,align:horizon,
 image("figures/rook.svg",width:100%,alt:"The first study tested unguarded midpoint and greedy rewrites. The second compared the original with four guarded rewrites. Guarded search preserved 6,353 requests, added 1,698 and retained 2,990 literal instructions. The study reported a seven-byte alternative plus decoder on a verified writable expansion."),
 block[
  #set text(size:11.6pt)
  Two studies used the same chess network. In study I, greedy reached 8,085 requests, below the 8,169 required against midpoint. Study II compared the original and four guarded rewrites. Each request starts fresh. Replace one factor to move one weight by one tick either way, leaving every other output intact.

  Guarded search kept all 6,353 requests possible and added 1,698. Yet 3,363 old instructions failed. The 4.41% gain over the best guarded random path missed 5%. Keeping all literal instructions added 306 requests, missing 10% growth.

  Study I reported all 98,304 single requests handled on a verified writable expansion with *seven extra bytes plus a decoder*. Counts cannot replay edits or certify modified parents. Neither study tested play.
 ])
#line(length:100%,stroke:.55pt+rule)
== Digits · two properties rose together <layout>
Eight prespecified layouts assigned shared values in an 8 × 8 orientation mixer with 377 trained values in the full model. Overlap counts how often transforming both orientations preserves their slot across 448 checks (seven nonidentity symmetries × 64 cells). Exact symmetries preserve all 64. Their count includes identity. Layouts shared five starts and the same 5,000 previously examined MNIST validation images.

#data((1fr,52pt,72pt,93pt,133pt),
 hd[Layouts],hd[Overlap],hd[Symmetries],hd[Errors (%)],hd[95% interval (points)],
 [L1 and L2],[7/32],[1 and 1],[2.236 · 2.112],[−0.2891, +0.5371],
 [L3 and L4],[5/14],[1 and 1],[2.040 · 2.008],[−0.4602, +0.5242],
 [L5 and L6],[4/7],[2 and 4],[1.748 · 1.536],[−0.0187, +0.4427],
 [L7 and L8],[5/7],[4 and 4],[1.540 · 1.708],[−0.5929, +0.2569])
#fine[Error means follow layout order. All four unadjusted 95% paired intervals across starts (first minus second, four degrees of freedom) include zero.]
*The planned test passed.* Across eight means the slope was −1.215 error points per unit overlap (95% interval −1.710 to −0.719, six residual degrees of freedom). The interval assumes independent normal residuals of equal variance. Shared starts and images limit that interpretation.

*After seeing the results* we found overlap correlated 0.93 with log₂ symmetry count. Log count fit slightly better ($R^2 = 0.88$ vs $0.86$). L8 preserved the same four symmetries as L6 yet had higher overlap and 0.172 points more error. The trend cannot isolate overlap’s effect.
#src[The #link(repo + "/results/digits")[digit reader] reports unadjusted 95% paired intervals. These comparisons concern the eight chosen layouts.]
#pagebreak()
#set par(leading:.5em,spacing:.85em)
#set text(size:12pt)
#show heading.where(level: 2): it => block(above: 14pt, below: 7pt)[#text(fill: jade, size: 15pt, weight: "bold", it.body)]
#small[REFERENCES   /   READING GUIDE]
= What transfers between tasks? <references>
== Learning who should share evidence
*Lee et al. (2023).* #cite("pdf/2306.13053v2#page=3")[Context-Lumpable Stochastic Bandits] (NeurIPS, §2). The learner sees the reward for its chosen action. For each action, the mean reward is constant across contexts in the same hidden group. The authors bound the samples needed to learn a good policy.

*Gentile, Li and Zappella (2014).* #cite("pdf/1401.8257v3#page=4")[Online Clustering of Bandits] (ICML, Fig. 1). Their CLUB algorithm pools observations across connected users. It removes links when estimated preferences diverge beyond their uncertainty bounds.

*Collins and Frank (2013).* #link("https://pmc.ncbi.nlm.nih.gov/articles/PMC3974273/")[Cognitive Control over Learning: Creating, Clustering and Generalizing Task-Set Structure] (Psychological Review, §§7.1–7.3). People saw whether each chosen response was correct. In Experiment 1, they learned faster when a new context reused an old rule. Partial overlap produced errors consistent with reusing that rule.

*Zhou, Knowles and Finn (2021).* #cite("abs/2007.02933")[Meta-Learning Symmetries by Reparameterization] (ICLR). In the #cite("pdf/2007.02933#page=7")[MTSR ablation, §5.1], they learned one symmetry matrix across regression tasks, froze it and fit a fresh filter on a new task.

Our #link(<opening>)[matched comparison] asks what cue membership alone carries into a game with reassigned tools. We reset tool scores, replay the same 16 observations and test cues absent from that sequence. An ordinary table implementing the same update tied exactly.

== Changing a model while preserving earlier skills
*Kim (2026).* #cite("abs/2610.18085v1")[Same Function, Different Trajectory: No Standard Optimizer Is Equivariant to Transformer Reparameterization] (arXiv:2610.18085v1). Kim motivates SAGGS with a #cite("pdf/2610.18085v1#page=6")[scaling argument]. In #cite("pdf/2610.18085v1#page=50")[one GPT-2 comparison] the rescaled and rebalanced runs agreed at restart. After #cite("pdf/2610.18085v1#page=53")[200 updates] their top choices differed at 7.3% of 16,384 positions. Disagreement alone cannot measure forgetting.

*Catalan-Tatjer and Geiping (2026).* #link("https://openreview.net/attachment?id=p6MoyF2fiq&name=pdf#page=3")[SIB: Reparameterization of LLMs for Better Learning-Forgetting under SFT] (ICML workshop). The authors use earlier gradients to guide paired rescalings. Their #link("https://openreview.net/attachment?id=p6MoyF2fiq&name=pdf#page=7")[channel-rate argument] approximates Adam with negligible stabilizer. Our #link(<test>)[calculation] uses plain gradient descent. Under #link("https://openreview.net/attachment?id=p6MoyF2fiq&name=pdf#page=9")[AdamW], several Qwen and OLMo models retained more arithmetic at similar chemistry accuracy. Two Llama models benefited little.

*Lehman and Stanley (2026).* #cite("abs/2611.11020v1")[Unified Factored Representations Resist Catastrophic Forgetting]. On a butterfly image the #cite("pdf/2611.11020v1#page=6")[matching reflection] reduced forgetting. The perpendicular reflection had no clear benefit. Their #cite("pdf/2611.11020v1#page=33")[cycling experiments] allow relearning. We #link(<retention>)[inspect recall] before any reminder.

== Materials and contributions
Corben Sorenson directed this work. OpenAI Codex assisted with implementation, analysis, checks and manuscript preparation. Claude reviewed drafts and suggested corrections and checks. The companion includes evidence, figures, full citations and the offline Typst source.
#block(above:10pt, below:14pt)[#text(size:10pt)[#link(repo)[#repo]]]

#fine[*Additional methods.* #cite("abs/1506.02617")[Path-SGD] treats rescaling. #cite("abs/1807.08912")[ALPaCA] learns a prior for new regressions. #cite("abs/1805.08136")[Bertinetto et al.] differentiate through a ridge solution. Our zero-prior map comparison fixes the scalar penalty.]
#src[Appendices · #nav(<decisions>)[Orchard] · #nav(<test>)[Rates] · #nav(<delivery>)[Delivery] · #nav(<calibration>)[Calibration] · #nav(<fixed>)[Rook and digits].]
