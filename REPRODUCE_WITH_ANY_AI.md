# Reproduce this with any AI

You do not need to know C. You do not need a GitHub account. You need one public AI chat and about ten minutes.

This file is not documentation. It is a prompt. Copy the block below, paste it into whatever AI you use, and let it walk you through. Then do the same with the second block if you want to push the model forward.

The one rule that makes this work: **do not let the AI summarize the project for you.** Summaries drop the keywords, and the keywords are the checkable part. Ask it for commands and for numbers it can actually see on your screen.

---

## Prompt A — get it running, and check one prediction

```
I want to run a small C experiment from GitHub on my own machine. Assume I have never compiled anything in my life. Walk me through it step by step, in order, and wait for me to confirm each step.

Repository: https://github.com/YuZhiMing-ruolin/cell-fission-lab
Source file: cell_lab.c (single file, no dependencies)

Step 1 — Install a C compiler for my operating system and tell me exactly what to type:
 - Windows: MinGW-w64 (gcc). Give me a download link and the PATH step.
 - macOS: xcode-select --install
 - Linux: sudo apt install build-essential
Then confirm it works with: gcc --version

Step 2 — Compile. Give me the exact command for my OS.
 (Windows also needs -lpsapi; macOS/Linux do not.)

Step 3 — Run this, and paste the output back to me:
 ./cell_lab 1000000 20 30 120 12000 500 150 0 0
 (Windows: cell_lab.exe ...)

Step 4 — Explain only these things, in plain language, and nothing else:
 - what the 9 arguments mean
 - what the last lines of the console output report
 - what log_cell.txt and eco_cell.csv each contain
 - what "chain tail" means and why t_real sitting inside the chain breaks reproducibility

Sanity check: with these parameters the run should take about 1 second, end with roughly 3,000 people, a maximum near 4,150, a mean age around 34, and a last chain tail around 77e78e07ae888348. If my numbers differ by more than 10%, something is wrong — diagnose it before continuing.

Step 5 — Pick exactly ONE variable and change it: land 12000 -> 30000. Before running, predict what will happen to final population and mean age, and tell me why you predict that. Then run it, and compare prediction against the result. Tell me plainly whether your prediction was right.

Step 6 — Write my run report in exactly this format, filling in only numbers you saw:
 params: <ticks> <unit> <birth_thr> <birth_permille> <land> <transfer_permille> <drift_permille> <dist_mode> <balls>
 seed_hash: 99c8e0a9b4f2cae4
 final_n/max_n: X / Y
 mean_age: Z
 last_chain: <hash>

Rules for you, the AI: do not summarize the project. Do not explain its philosophy. Do not tell me what it "means". Give commands, read my output, report numbers you can see. If you cannot see a number, say you cannot see it.
```

That last rule is the point. A model that is allowed to summarize will hand you a beautiful shape and no keywords. A model that is only allowed to report visible numbers has to stay honest, and you end up with something you can check against anybody else's run.

---

## Prompt B — push the hollow cell

The model has one deliberate blank: reproduction is single-parent fission. Pairing, mate choice and two-parent birth are designed but never implemented. If you want to work on the part I could not answer, use this.

```
Same repository. Now I want to extend it, not just run it.

Task: add two-parent reproduction to cell_lab.c, keeping everything else identical so the result is comparable to the existing single-parent runs.

Requirements:
1. A cell can only reproduce if it is in the birth window (age 23-38) AND has a paired partner that is also in the window.
2. Pairing rule: nearest available partner within a fixed radius, one pairing per cell per year.
3. The child inherits: unit from both parents averaged, drift applied once, and the estate transfer split between the two parents instead of taken from one.
4. Nothing else changes: same life table, same hazard curve, same pool, same allocation table, same land ceiling.
5. Print the same CSV columns, plus one new column: pair_rate (fraction of eligible cells that actually found a partner this year).

Then do this in order:
 a) compile and run 1,000,000 ticks with parameters 20 30 120 12000 500 150 1 0 (dist_mode 1, even share)
 b) compare against the single-parent baseline for the same parameters: 3,656 final population, mean age 34
 c) tell me the direction and rough size of every difference, and which of these four explanations the numbers actually support:
    - pairing raises population because two parents can each contribute
    - pairing lowers population because it adds a matching bottleneck
    - pairing changes the age pyramid without changing the total
    - pairing changes nothing measurable
 d) give me the git-style diff so I can see every line you touched

Do not summarize the project. Do not speculate about what it "means for humanity". Report numbers, and say which explanation the numbers support and which they rule out.
```

---

## What you should end up with

- One run you did yourself, with a chain tail that matches someone else's if you post it.
- One prediction you made before seeing a number, and an honest verdict on it.
- One new column of data that did not exist before you started.

If you get those three, you have contributed more than a hundred people agreeing in a comment thread.

---

## Why this file exists

Because a summary keeps the shape and drops the keywords, and a shape with no numbers under it is indistinguishable from a rumour. The only defence is to make the keywords executable: a parameter string, a command, a hash. Then even a reader who understands nothing about the theory can check whether the claim is real.

That is the whole methodological claim of this repository, and it applies to us first: if we cannot hand you a command, we do not get to make the claim.
