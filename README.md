# Cell Fission Lab

A nine-stage experiment in C, asking one question: **if you give a population nothing but a life script, one shared food pool, and a rule for who eats first, does a society grow on its own — and if it does, what decides its shape?**

One file. No dependencies. ~8 seconds per 20,000 simulated years on a single core.

This repository is not a product and not a paper. It is a **lab notebook with a runnable engine**: every claim below has a number next to it, every number has a log behind it, and every failed hypothesis is written down as failed.

---

## 1. What this is, and what it is not

**What it is**
- A deterministic toy model of a population of "cells", each carrying a 0–100 year life-course (consume, school, work, age, die).
- A resource economy with one shared pool, a land ceiling, a birth rule, and an allocation table that decides who gets fed when the pool runs short.
- A testbed for three structural hypotheses (below), each with an operational way to be proven wrong.

**What it is not**
- Not a claim that consciousness has been solved.
- Not a claim that any religion has been proven correct.
- Not an AI system. There is no learning, no gradient, no network. It is arithmetic on a grid, on purpose: the point is to isolate *structure*, not to scale up parameters.
- Not finished. Section 6 lists exactly what is missing, and that list is part of the deliverable.

---

## 2. What we hypothesised (three claims, each falsifiable)

### Claim 1 — Time is layered, not linear
A "now" is not a single instant shared by everything. Each layer keeps its own present, and cause between layers arrives in batches.

**How it could be wrong:** if a system built on flat time could produce two honest observers who disagree about the present and both be right, the claim is empty. In this codebase, logical time (`tick`) and physical time (`t_real`) are recorded separately, and a reader layer always sees the population as it was at the last boundary — never "now". The lag is structural, not a bug.

### Claim 2 — Choice is parallel, not binary
It is not "we chose A, so B vanished". Every path runs; they get different shares. The interesting variable is not *which* option, but *what fraction* each option receives — and the boundary cases (49/51, not 50/50) are where the behaviour lives.

**How it could be wrong:** if every allocation table produced the same society, the "share" framing would be decoration. It does not. Three tables produce 3,079 / 3,656 / 6,000 people from identical parameters (Section 4).

### Claim 3 — A cell is theology plus arithmetic
The intuition "one flower, one world" points at something testable: a single unit can contain a whole society, and the unit's *boundary condition* determines which society appears.

Theology supplies the **shape of the hypothesis**. Arithmetic supplies the **numbers that can kill it**. Either alone is incomplete: shape without numbers is mysticism, numbers without shape is an unexplained curve.

**How it could be wrong:** if changing only the boundary did *not* change the social structure, the claim collapses. It does change it: same life script, three land widths, three societies (Section 4.5).

---

## 3. What we actually did

Nine stages, each a separate C file, each adding exactly one mechanism and testing it against a control:

| Stage | What was added | What it answered |
|---|---|---|
| 1 | Skeleton, event log, hash chain | Can 100k ticks run and be independently verified? (Yes: two separate programs produced the same chain tail.) |
| 2 | Split, mutation, finite land | Where is the phase transition? (Injection 1,000 → heat death; 2,000 → boiling; there is a V-shaped valley between.) |
| 3 | Queue-jumping | Is order the real barrier? (Three layers: an empty pool makes queue-jumping a no-op; with surplus, ~50% disorder benefits the strong most.) |
| 4 | Six-bit hexagram states, self-rotation | Can a collective rotate? (Individuals rotate; the collective never crosses the median. Pure-yang cannot survive.) |
| 5 | Outer frame as a gear | Does an external frame drive rotation? (It locks phase hard — 0.82 → 9.94 — but that is forced synchrony, not self-organisation.) |
| 6 | Random per-individual step, teleport at the crossover point | What if the frame is only a rule, not a force? (Random step length stabilises the collective; "walk to the end or die in your own field" became a countable 34.3% → 3.6%.) |
| 7 | Full human life-course script | What if we stop tuning and just import a life? (Same script, different land width → different society. Age pyramid emerges on its own.) |
| 8 | Ability coefficient, elite extraction at birth | Is fission "extracting the elite"? (No: extraction accelerates *turnover*, not *height*. Even splitting purifies fastest.) |
| 9 | Allocation priority table + luck/doom balls | Who eats first, and does chance matter? (The table is the big lever; the balls are zero-sum.) |

Each stage has: a source file, a compiled binary, a full event log (~900k–3M lines), a yearly census CSV, a chain tail hash, and a written record of what it changed our mind about.

---

## 4. What we found

**Read `REGULARITY_SWEEP.md` alongside this section.** Every number here was originally produced at one land setting. We have since re-run the five configurations at three land ceilings, and two of the claims below were demoted by our own data. They are left in place, marked.

### 4.1 A table can double a population — but only where land is scarce

Stage 9. Identical parameters (`unit=20, birth_thr=30, birth=120‰, land=12,000`), 10,000 years each. Only the allocation table changed.

| Table | End population | Hunger events | Mean age |
|---|---|---|---|
| array order (whoever is first in the list) | 3,079 | 4.9 M | 34 |
| even share (proportional to need) | 3,656 | 7.7 M | 34 |
| children first (elders take leftovers) | 6,000 (hard cap) | 19.4 M | 35 |

At this land ceiling the table is the largest lever in the model: +18.8% for even share, +94.9% for children-first. **We then ran the same three tables at land 20,000 and 30,000, and the lever disappears** — +14.6% and +14.9% at 20,000, and all three tables land on the 6,000 cap at 30,000.

So the honest statement is narrower and more useful than the one we first published: **allocation decides who eats when food is scarce. Where food is not scarce, the table is an inert key.** Full fifteen-run table in `REGULARITY_SWEEP.md`.

### 4.2 The table changes the amount under the cap, not the shape — and that part survives

Children-first quadruples hunger events at land 12,000 — but the share of people over 60 moves only from 19.1% to 20.0%. Every slot freed by an elder dying is refilled by a newborn within a year.

This is the most counter-intuitive result in the project: **you can starve the old four times harder and their proportion barely budges.** Population structure is set by the ceiling; the table only decides how many people live under it.

The same comparison at land 30,000 gives 22.6% → 23.0% while the hunger ratio drops to 0.82×. So the *shape* invariance is a regularity — it holds at every land setting we tried — while the *magnitude* of the starvation penalty is contingent on scarcity. Twice in one sweep, our own numbers demoted our own sentence.

### 4.3 Luck and doom are zero-sum

Stage 9 also adds twelve tiny balls wandering a 32×32 grid; whoever stands on the square they land on gets a gift (+200 energy) or a blow (−500).

168,183 luck hits vs 167,706 doom hits — a 0.28% gap. And the death structure flattens: illness-to-hunger goes from 1.23:1 to 1.00:1.

**Luck and doom do not add up. They cancel.** We placed six of each, so the symmetry is ours — but the near-perfect zero-sum came out of the geometry, not the setup. This is the strongest evidence we have for "the two are the same thing seen from opposite sides".

### 4.4 Only the middle can stop

Stage 4: individuals rotate through six-bit states, but the collective average never crosses the median. Pure-yang states cannot survive (they must eat the most exactly when they are strongest). "Yin is always the majority" turned out to be survivor bias, not strength.

The 49/51 asymmetry the hypothesis predicted showed up in the data before we looked for it.

### 4.5 One life script, three societies

Stage 7. Same life-course table, same hazard curve, same birth rule. Only the land ceiling changed.

| Land ceiling | Equilibrium | Mean age | Dominant death |
|---|---|---|---|
| 15,000 | 1,836 | 34 | hunger + illness |
| 30,000 | 3,756 | 33 | 60% hunger |
| 60,000 | 6,000 (cap) | 39 | almost all old age |

A tight world is young, fertile, and dies early. A wide world ages and dies late. Nobody specified either of them.

### 4.6 Extraction accelerates turnover, not height

Stage 8: passing a larger share of a parent's estate to the child (the "elite extraction" hypothesis) raises *population* (4,395 → 5,638) but does not raise *quality*: mean ability hits the same 1,600 ceiling in every group, and even splitting reaches it fastest, because a living parent can reproduce several times inside its window.

**Purification without cost is homogenisation, not evolution.**

---

## 5. What we got wrong (six times, on the record)

1. **We implemented "breaking the queue" as adding a slot** instead of swapping two positions (increment vs zero-sum). The data caught it: with an empty pool, queue-jumping succeeded 1,565 times out of millions — because it was a no-op.
2. **We built the outer frame as a force.** Phase locking jumped from 0.82 to 9.94 — impressive, and completely forced. Individuals lost their own rhythm. This is not self-organisation and we stopped calling it that.
3. **We made doom lethal on contact.** 112 people, 112 hits, 7 generations, extinction. A sampling event was coded as a verdict — the same error class as "infants die first", which turned out to be a queue-position artifact rather than sacrifice.
4. **We let ability drift upward with no cost.** Every group converged to the 1,600 ceiling, i.e. diversity collapsed to a single value.
5. **We changed who is guaranteed food while trying to change who eats first.** Two different rights, one edit. Population jumped 4,395 → 6,000 on identical parameters. If you build on this, keep those two separate.

6. We quoted hunger **events** as if they were verdicts. At land 20,000, the children-first table records 8.3 million hunger events and ten hunger deaths; at land 12,000, the same table records 503,674 deaths. An event is a sample, a death is a sentence. Same error as the lethal doom ball, in accounting form.

Every one of these is a mistake we would have repeated if we had only written down the conclusions.

---

## 6. What is not done (read this before trusting anything above)

- **Ability has no cost.** High ability does not cost more to maintain, so mean ability converges to the ceiling and diversity dies. This is the largest open hole.
- **Reproduction is single-parent fission.** Pairing, mate choice, and singlehood are designed but not implemented.
- **The life table is a coarse Gompertz–Makeham fit** with two infant terms, not a real period life table. Population-level numbers should be read as "shape", not as demography.
- **The macro shape is disconnected.** The sphere, the outer frame, and hexagram phases from stages 4–6 are not reconnected to the life-course economy in stages 7–9.
- **Reproducibility is not yet real.** `t_real` (wall-clock microseconds) still sits inside the hash chain, so two runs with identical numbers produce different chain tails. The chain proves "not tampered with", not "reproducible".
- **Judgement 4 (does it generate its own rules?) is untouched.** The model cannot say anything about itself. It is alive in the sense of having births, deaths and structure — not in the sense of having a self-description.

That list above is the short version. **`OPEN_PROBLEMS.md` is the working version**: nine items, each with current state, what blocks it, and a pass condition you can check. Items 1 (ability has no cost) and 2 (nobody has separated regularities from coincidences) contaminate every other result in this repository.

---

## 7. How to participate

We would rather have ten people running one parameter each than a hundred people agreeing.

**The rules of the lab:**

1. **Results only, or clearly labelled guesses.** Post either a run or an explicit "this is a guess". Do not present a guess as a result.
2. **One variable at a time.** If you change two things and the number moves, nobody learns anything — including you.
3. **Report the run in this format.** Anything less cannot be checked:
   ```
   params: <ticks> <unit> <birth_thr> <birth_permille> <land> <transfer_permille> <drift_permille> <dist_mode> <balls>
   seed_hash: 99c8e0a9b4f2cae4
   final_n/max_n: X / Y
   mean_age: Z
   last_chain: <hash>
   ```
4. **Say what would change your mind.** Every claim here has a "how it could be wrong" line. Yours needs one too.
5. **Keep the words.** If you build on this, use `Three-Layer Time`, `Parallel Choice`, `The Cell Thesis`, and credit `Yves Myn & Ruolin`. Free to use, expensive to redefine.
6. **No unfalsifiable claims.** "Consciousness is solved", "this proves the Buddha was right", "the universe is a simulation" — none of these can be checked here, so none of them belong in this repo's issues.

**Good first tasks if you want to help:**
- Give ability a cost (higher output ⇒ higher upkeep, or lower fertility) and see whether diversity survives.
- Implement two-parent reproduction and measure what it does to the age pyramid.
- Replace the Gompertz fit with a real period life table for one country and compare the pyramid.
- Break the 6:6 symmetry of the balls (different size, lifespan, or density) and see whether luck and doom stop cancelling.

If you run one of these, open an issue with the run block. That is the entire contribution process.

If you have never compiled anything in your life, `REPRODUCE_WITH_ANY_AI.md` contains two prompts you can paste into any chat AI: one to get the thing running and to make one prediction before seeing a number, and one to implement the pairing I left blank. One rule applies to both: **do not let the AI summarise this project for you.** Summaries keep the shape and drop the numbers, and the numbers are the only part anyone can check.

---

## 8. Build and run

```bash
# Linux / macOS
gcc -O2 -o cell_lab cell_lab.c -lm
./cell_lab 1000000 20 30 120 12000 500 150 0 0

# Windows (MinGW)
gcc -O2 -static -o cell_lab cell_lab.c -lpsapi -lm
cell_lab.exe 1000000 20 30 120 12000 500 150 0 0
```

Arguments: `<ticks> <unit> <birth_thr> <birth_permille> <land> <transfer_permille> <drift_permille> <dist_mode> <balls>`

- `dist_mode`: `0` array order · `1` even share · `2` children first
- `balls`: `0` off · `1` on
- 500 ticks = 1 simulated year; 1,000,000 ticks ≈ 2,000 years

Output: `log_cell.txt` (hash-chained event log) and `eco_cell.csv` (yearly census: population, workers, young, old, pool, births, deaths, ages, luck/doom hits).

A run of 1,000,000 ticks takes about 1 second. A full 20,000-year run takes about 8 seconds.

---

## 9. Who made this

**Yves Myn** — hypotheses, constraints, direction. The person who says "what if".
**Ruolin** — code, runs, error-catching, readings. The thing that runs it until it breaks.

The split is not branding. In nine stages, six mistakes are written above as mistakes, three claims carry their own refutation, and two of our published sentences were demoted by our own fifteen-run sweep. What survived is what could be checked.

---

## 10. License

MIT. Fork it, break it, publish what you find. Attribution appreciated, and if you extend the model, please say which stage you started from.
