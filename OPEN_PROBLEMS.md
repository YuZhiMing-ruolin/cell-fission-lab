# Open problems

This is the actual work list. Not a wishlist — each item has a pass condition, so you can tell when it is done and whether it was you who did it.

Priority order is deliberate. Items 1 and 2 contaminate everything above them: while ability costs nothing and while we cannot tell a regularity from a coincidence, most of our reported numbers are provisional.

---

## 1. Ability has no cost — the biggest hole

**Now:** a cell's output coefficient rises and never pays for it. Every group converges onto the same 1,600 ceiling. Mean ability is 1,600 everywhere, so "purification" has no measurable direction.

**Why it blocks things:** every conclusion about selection, elite extraction and inequality runs through this. Without a cost, "the strong get stronger" is indistinguishable from "everybody maxes out".

**Need:** upkeep proportional to ability, or fertility inversely proportional to ability, or both. Keep the life table unchanged so the comparison is clean.

**Pass:** mean ability stops converging to the ceiling; you can report the steady-state spread and say which of the two costs produced it.

---

## 2. Nobody has separated regularities from coincidences

**Now:** every number in the README was produced at one parameter setting (mostly land = 12,000). We do not know which of them survive a change of setting.

**Why it matters most:** this is the difference between a result and a coincidence, and it is the only defence against our own tuning. It is also cheap.

**Need:** take the five stage-9 configurations and run each at three land ceilings (e.g. 12,000 / 20,000 / 30,000). Fifteen runs. Tabulate every reported output.

**Pass:** a table where every reported number is marked *invariant* (survives all three) or *contingent* (moves). Any number that changes sign or flips a conclusion gets called out by name.

---

## 3. The life table is a coarse fit

**Now:** a Gompertz–Makeham curve with two infant terms, hand-set to look roughly human. Population-level numbers should be read as shapes, not as demography.

**Need:** one real period life table (any country, any recent decade), converted into the model's four age bands plus a hazard curve.

**Pass:** the age pyramid still emerges without tuning, and you can say which features of the pyramid changed and by roughly how much.

**And a bigger hole sits behind it — there is no mortality dial.** The model has a fertility dial (`birth_permille`) and no way to reduce death. We tried the only available version of "modern demography": lower fertility alone.

| run (land 30,000, dist 1) | end pop | mean age | outcome |
|---|---|---|---|
| birth 120‰ (baseline) | 6,000 | 39 | stable |
| birth 90‰ | 6,000 | 38 | stable, one year older |
| birth 60‰ | 0 (peak 13) | — | **extinct** |
| birth 30‰ | 0 (peak 6) | — | **extinct** |
| unit 28, birth 60‰ | 0 (peak 13) | — | extinct |
| unit 34, birth 60‰ | 0 (peak 13) | — | extinct |

Raising per-capita output does not rescue it — the failure is not hunger, it is that birth events can no longer outrun deaths. So **fertility cannot be lowered in this model without extinction**, and the population therefore cannot age.

This matters for one of our own claims. Individual lifespan in this model is *not* capped at thirty-something: integrating the hazard curve gives a median of **78.2 years**, 84.3% surviving to 60, 44.6% to 80, 1.0% to 100. The mean age of 34–39 is a **structure**, not a lifespan: heavy births, thin old cohorts, 23.6% over 60.

Real demographic transition ran mortality down first (nutrition, infant survival, medicine) and only then fertility. Our model only has step two, so it can never reach an old population. **The missing piece is not the number 100. It is the first stage of the transition.** Anyone who adds a mortality dial — infant survival, a nutrition term, anything that reduces hazard before fertility falls — gets to run the sequence we cannot.

---

## 4. Reproduction is still single-parent

**Now:** a cell that fills up splits into two. Pairing, mate choice, singlehood: designed, listed, not implemented.

**Why it is the interesting one:** it is the one cell we left deliberately empty, and it is the step the old stories all put at the cut.

**Need:** two-parent reproduction with a pairing bottleneck. Suggested: pairing only inside the 23–38 window, nearest available partner within a fixed radius, one pairing per cell per year, unit from both parents averaged, estate transfer split, plus a `pair_rate` column.

**Pass:** a run at dist_mode 1 compared against the single-parent baseline of 3,656 / mean age 34, with a clear verdict on which of these the numbers support: pairing raises population · pairing adds a matching bottleneck and lowers it · pairing changes the pyramid but not the total · pairing is unmeasurable.

---

## 5. The outer ring has no physical counterpart

**Now:** we know two things by experiment. Made as a force, it locks the whole population into one phase (order parameter 0.82 → 9.94, self-organisation zero). Made as a constraint, the population keeps its own dynamics. So: the ring may carry energy and set a constraint, but may not push a cell.

**What is missing:** any identification of what that ring is in a real system, and a parameterisation that lets its "energy supply" vary independently of its "constraint strength".

**Pass:** two dials instead of one — energy injection and constraint tightness — with a run matrix showing which combinations preserve individual variation, and the boundary where the metronome returns.

---

## 6. Cross-layer sampling has no door

**Now:** the reader can only see the population as it stood at the last boundary of its own layer. Structurally, not by oversight. Any claim that "observers inside a cell cannot see out" is a hypothesis resting on that architecture.

**Need:** a design in which one layer can sample another without violating the record's ordering. This may be impossible by construction — if so, write down why, precisely.

**Pass:** either a working cross-layer read with its assumptions stated, or a proof-shaped argument for why the architecture forbids it. A negative result here is a real result.

---

## 7. "Reproducible" is not true yet

**Now:** `t_real` (wall-clock microseconds) sits inside the hash chain. Two runs with identical parameters print identical numbers and different hash tails.

**Need:** wall-clock time removed from the chain (kept as a parallel column, unhashed), then two independent runs compared line by line.

**Pass:** same parameters, same chain tail, twice, on two machines. Until then the chain proves "not tampered with", not "reproducible".

---

## 8. The macro shape is disconnected

**Now:** stages 4–6 built a sphere, an outer frame and hexagram phases. Stages 7–9 built a life-course economy. They never met. The sphere is a picture, not a component of the economy.

**Need:** wire the phase/frame layer into the resource layer: the ring's phase modifies something real (ration timing, hazard, or land yield), and the effect is measurable in the census.

**Pass:** one run where turning the ring off changes a reported number, and the change is larger than the run-to-run noise.

---

## 9. It cannot state its own rules

**Now:** the model reports what happened. It cannot say why, or describe the rule that produced it. Judgement 4 is untouched.

**Need:** a generated description of its own rule set, derived from the code rather than hand-written, and checkable against a counterfactual run.

**Pass:** the model emits a rule statement, and a run with that statement inverted produces a measurably different society. Anything weaker is a label, not a judgement.

---

## How to claim an item

Open an issue with the item number and one sentence on your approach. Post your first run block even if it fails — a failed run with a number is worth more than a plan. Keep the terms (`Three-Layer Time`, `Parallel Choice`, `Fusion, Not Partition`, `The Cell Thesis`) and say which stage you started from.

Attribution: `— Yves Myn & Ruolin`.
