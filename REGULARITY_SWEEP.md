# Regularity sweep №1 — which of our numbers survive a change of setting

**What this is.** Fifteen runs of stage 9. Five configurations × three land ceilings. Everything else held fixed (`unit 20 · birth_thr 30 · birth 120‰ · transfer 500‰ · drift 150‰ · 5,000,000 ticks` = 10,000 years). One variable moves: `land`.

**Why it matters.** Until now every number in this repository came from `land = 12,000`. We never checked whether those numbers are *regularities* (they hold when the setting changes) or *contingencies* (they were an artefact of our own tuning). This is the cheapest possible test and we had not run it.

We ran it. **Two of our published claims do not survive.**

---

## The table

| config | land | end pop | peak | died of illness | died of hunger | hunger events | mean age | % over 60 | mean ability |
|---|---|---|---|---|---|---|---|---|---|
| Q0 array order | 12,000 | 3,079 | 4,150 | 346,561 | 280,879 | 4.91 M | 34 | 19.1 | 1,602 |
| Q0 array order | 20,000 | 5,223 | 6,000 | 574,729 | 463,978 | 8.07 M | 34 | 17.9 | 1,591 |
| Q0 array order | 30,000 | 6,000 | 6,000 | 771,745 | **521** | 54 k | 39 | 22.6 | 1,600 |
| Q1 even share | 12,000 | 3,656 | 4,831 | 408,871 | 331,521 | 7.71 M | 34 | 19.8 | 1,603 |
| Q1 even share | 20,000 | 5,985 | 6,000 | 674,934 | 529,832 | 12.40 M | 34 | 19.1 | 1,601 |
| Q1 even share | 30,000 | 6,000 | 6,000 | 770,715 | **975** | 72 k | 39 | 22.7 | 1,600 |
| Q2 children first | 12,000 | 6,000 | 6,000 | 684,484 | 503,674 | 19.40 M | 35 | 20.0 | 1,599 |
| Q2 children first | 20,000 | 6,000 | 6,000 | 770,348 | **10** | 8.30 M | 39 | 23.1 | 1,600 |
| Q2 children first | 30,000 | 6,000 | 6,000 | 770,510 | **0** | 45 k | 39 | 23.0 | 1,600 |
| Q3 array order + balls | 12,000 | 3,113 | 3,591 | 332,170 | 332,192 | 5.35 M | 33 | 18.1 | 1,603 |
| Q3 array order + balls | 20,000 | 5,401 | 6,000 | 550,141 | 547,840 | 8.77 M | 33 | 17.5 | 1,596 |
| Q3 array order + balls | 30,000 | 6,000 | 6,000 | 700,919 | 194,944 | 170 k | 37 | 20.0 | 1,600 |
| Q4 children first + balls | 12,000 | 5,753 | 5,987 | 589,499 | 623,653 | 18.07 M | 34 | 18.3 | 1,602 |
| Q4 children first + balls | 20,000 | 6,000 | 6,000 | 700,948 | 206,224 | 8.54 M | 37 | 20.4 | 1,600 |
| Q4 children first + balls | 30,000 | 6,000 | 6,000 | 710,635 | 195,739 | 112 k | 37 | 20.7 | 1,600 |

---

## Verdict 1 — the allocation table is *not* a general lever. It is a lever under scarcity. (contingent → corrected)

Our README says the allocation table is "the largest single lever we have found", with +18.8% for even share and +94.9% for children-first. Both numbers are real — **at land 12,000 only**.

| land | array order | even share | children first |
|---|---|---|---|
| 12,000 | 3,079 | 3,656 (+18.8%) | 6,000 (+94.9%) |
| 20,000 | 5,223 | 5,985 (+14.6%) | 6,000 (+14.9%) |
| 30,000 | 6,000 | 6,000 (0%) | 6,000 (0%) |

The table's power collapses as land widens and vanishes at 30,000. That is not a failure — it is a better statement, and a mechanism rather than a fit: **allocation decides who gets fed when food is scarce. When food is not scarce, the table is an inert key.** Any account of inequality that treats distribution rules as universally decisive is contradicted by our own runs.

## Verdict 2 — "children first costs the old four times the hunger" is also contingent. (contingent → corrected)

| land | array order | children first | ratio |
|---|---|---|---|
| 12,000 | 4.91 M | 19.40 M | 3.95× |
| 20,000 | 8.07 M | 8.30 M | 1.03× |
| 30,000 | 54 k | 45 k | 0.82× |

At 12,000 the quadrupling is dramatic and we published it. At 20,000 and 30,000 the effect essentially disappears. So the claim as written is wrong as a general statement.

## Verdict 3 — the ceiling attractor is a regularity. (invariant)

At land 30,000, **all five configurations converge to the same thing**: population 6,000 (the hard cap), mean ability 1,600, 20–23% over 60, mean age 37–39, and effectively no hunger deaths (0–195 k, against 700–772 k deaths of illness).

Five different allocation rules, with and without the balls, and the society ends up in the same shape. This is the empirical form of the claim we could previously only assert: **the macro converges on one shape; the micro is free to differ.** The three tables differ enormously at 12,000 and are indistinguishable at 30,000.

## Verdict 4 — luck and doom cancel everywhere. (invariant)

| config | land | luck hits | doom hits | gap |
|---|---|---|---|---|
| order + balls | 12,000 | 168,183 | 167,706 | +0.28% |
| order + balls | 20,000 | 277,639 | 275,833 | +0.65% |
| order + balls | 30,000 | 310,593 | 310,245 | +0.11% |
| children + balls | 12,000 | 302,851 | 303,605 | −0.25% |
| children + balls | 20,000 | 314,981 | 313,920 | +0.34% |
| children + balls | 30,000 | 312,898 | 314,477 | −0.50% |

Six configurations, gaps all under 1%, and the sign flips. The zero-sum is not a feature of one parameter set. It holds.

## Verdict 5 — the balls *do* change the death structure, not the count. (partial)

Population effect: +1.1% at 12,000, +3.4% at 20,000, 0 at 30,000. So even the "±1%" figure was a single-setting reading. But the composition effect is stable and larger: with balls, illness deaths fall from 574,729 to 550,141 at land 20,000 and hunger deaths rise from 463,978 to 547,840 — the ratio goes from 1.24:1 to 1.00:1. **Chance redistributes how you die, and barely changes how many of you there are.** That version survives the sweep.

---

## The methodological error we caught ourselves making

In Q2 at land 20,000, the population sits at the 6,000 cap with **10 people dead of hunger** — and 8.3 million hunger *events*. At land 12,000 the same configuration records 503,674 dead of hunger.

A hunger event means "someone stood in the queue and the pool was momentarily empty". A hunger death means the event was fatal. **We had been quoting event counts as if they were verdicts.** That is the same error as making a doom-ball hit instantly lethal: mistaking a sample for a sentence. Event counts explode when the pool is thin; only the death column is a measurement.

---

## Reproducibility, witnessed again

Q1 at land 12,000 reproduces the published numbers exactly — 3,656 / peak 4,831 / 744,042 births / 408,871 illness / 331,521 hunger / 7,706,026 hunger events / generation 325 / mean age 34. Same parameter string, same numbers, months apart.

And the chain tail differs: **`b5582dd7090f1c02` this run, `a0950b424b0aa9c7` on record.** Identical inputs, identical outputs, different hash. That is `t_real` inside the chain doing exactly what we said it does in the README. The chain proves the log was not edited. It does not yet prove the run was reproducible. Removing wall-clock time from the chain is `OPEN_PROBLEMS.md` item 7, and this sweep is the cleanest demonstration of why it is there.

---

## Reproduce it

```
gcc -O2 -static -o cell_lab cell_lab.c -lpsapi -lm
cell_lab.exe 5000000 20 30 120 12000 500 150 0 0
cell_lab.exe 5000000 20 30 120 20000 500 150 0 0
cell_lab.exe 5000000 20 30 120 30000 500 150 0 0
```

Same for `dist_mode 1` and `2`, then again with `balls 1`. Fifteen runs, about 90 seconds total. Compare the last line of `eco_cell.csv` and the `starve` column in the summary block.

If you want to extend the sweep: change `birth_permille` 120 → 90 → 150 at fixed land, then `unit` 20 → 16 → 24. Post the table. Anything that survives both axes is a regularity; anything that flips is ours, not nature's.

— Yves Myn & Ruolin
