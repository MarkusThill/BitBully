# Benchmarks

This page explains how to measure whether a change makes BitBully's search
faster, and how BitBully compares with a reference solver: an independent,
strong Connect-4 solver included in the repository. The benchmarks time the
C++ search directly. Python is not involved in the measurement.
What past changes gained is listed under [Results](#results).

## What gets measured

The benchmark program [`bench/benchmark.cpp`](https://github.com/MarkusThill/BitBully/blob/master/bench/benchmark.cpp)
solves positions with a given number of stones (plies) exactly:

- **BitBully:** `BitBully::mtdf` with first guess 0, without opening books.
- **Reference solver:** the solver in `thirdParty/connect4` (strong solve,
  no opening book).

The transposition table and the node counter are cleared before every solve,
outside the timed part, so every position starts from the same state. For each
solve it records the score, the number of searched nodes and the time. The two
solvers must agree on every score, otherwise the program stops with an error.

Positions come from `Board::randomBoard(nply, true, seed)`. A seed always gives
the same position, so different builds and different machines solve exactly
the same positions.

## Comparing two versions

[`scripts/bench_compare.py`](https://github.com/MarkusThill/BitBully/blob/master/scripts/bench_compare.py)
compares a baseline **A** with a candidate **B**:

1. It builds the benchmark program twice, from the solver sources (`src/*.h`,
   `src/*.cpp`) of A and of B. Everything else, the benchmark program and
   the reference solver included, comes from your working tree, so only the solver
   differs between the two builds.
2. It starts one process each for A, B and the reference solver (R). Each
   first solves throwaway positions for 0.2 seconds (warm-up), so that the
   first measured position doesn't run on a CPU that is still clocked down.
   Then every position goes to all three in turn, in an order that rotates
   through all six permutations (A, B, R; A, R, B; ...). They solve each
   position moments apart, so a slow phase of the machine affects them alike,
   and the positions are independent measurements, as the statistics assume.
   (An earlier version ran blocks of up to 50 positions per process; a slow
   phase then hit a whole block, and noise checks of a version against
   itself came out "significant".)
3. It checks that all scores agree, computes the statistics below and prints
   the decision.

You need CMake, a C++17 compiler and [uv](https://docs.astral.sh/uv/). The
statistics need `numpy` and `scipy` from the `bench` dependency group, which
`uv run --group bench` installs. They are not needed to use or develop
BitBully otherwise.

```bash
# Screening: your working tree against the last release (a few minutes)
uv run --group bench python scripts/bench_compare.py --baseline v0.1.1

# Confirmation: a branch or commit against the last release (hours)
uv run --group bench python scripts/bench_compare.py \
    --baseline v0.1.1 --candidate my-branch --stage confirmation

# Noise check: a version against itself; nothing should come out significant
uv run --group bench python scripts/bench_compare.py --baseline HEAD --candidate HEAD

# A quick look at a few ply counts only, without the reference solver
uv run --group bench python scripts/bench_compare.py --groups 8,10,12 --count 4 --no-reference
```

`--baseline` and `--candidate` accept any git reference (tag, branch, commit).
`--candidate` defaults to `worktree`, your working tree including uncommitted
changes in `src/`.

### Stages

A change is first tried on a small **screening** set. Only if it looks
promising, it is confirmed on a much larger, separate **confirmation** set, so
the final decision is not made on the positions the change was tuned on.

| Plies | Screening positions | Confirmation positions |
|---:|---:|---:|
| 4 | 3 | 30 |
| 5 | 5 | 40 |
| 6 | 10 | 60 |
| 7 | 10 | 100 |
| 8 | 10 | 150 |
| 9 | 10 | 200 |
| 10 | 10 | 300 |
| 11 | 10 | 400 |
| 12 | 10 (3 repetitions) | 500 |
| 13, 14 | 10 each (3 repetitions) | 500 each (3 repetitions) |
| 15, 16 | 10 each (3 repetitions) | 400 each (3 repetitions) |
| 17, 18 | 10 each (3 repetitions) | 300 each (3 repetitions) |

Every ply count from 4 to 18 is included, odd and even: the side to move
differs, and the search treats odd and even positions differently (for
example, the transposition table stores only one of them), so a change can
help one and hurt the other. Fewer than 4 stones take minutes per position;
from about 19 stones on, positions are solved in microseconds, too fast to
time reliably.

The two sets use different seeds (screening from 1,000,000, confirmation from
2,000,000). Positions with few stones are the slowest and matter most; the
higher ply counts are included so that a change can't speed up the openings
at the cost of later positions. With repetitions, the median time counts.

On a 2-core Codespace the screening (138 positions) takes about 10 minutes
and the confirmation (4,180 positions) about 2 hours; GitHub's runners are
about twice as fast.

### Statistics

- **Time per position:** the median over its repetitions.
- **Very quick positions are left out:** if A, B and the reference solver all
  need less than 0.3 ms for a position, it doesn't count in any time or ratio.
  Such times are mostly timer and cache noise. Their scores and nodes are
  still compared.
- **B/A per ply count:** the geometric mean of the per-position time ratios,
  with a bootstrap 95% confidence interval. Below 1 means B is faster.
  Ratios are used rather than total times so that a few very slow positions
  don't dominate. 0.1 ms is added to both times of a ratio (a *shifted*
  geometric mean), so that a few microseconds don't look like a large
  relative difference.
- **Significance per ply count:** a paired Wilcoxon signed-rank test on the
  log ratios, Holm-corrected across ply counts. It tests for a difference
  larger than **1%**: even two identical builds can differ by a few tenths of
  a percent for a whole run, and with hundreds of positions such a
  difference would count as significant. Slowdowns below 1% therefore go
  unnoticed.
- **Overall:** every ply count weighted equally; stratified bootstrap
  confidence interval and a stratified sign-flip permutation test.
- **Nodes B/A:** node counts don't depend on the machine or its load, so they
  show whether the search itself changed. They cover all positions.
- **B/Ref:** the same ratio against the reference solver, to track the goal
  of being faster than it at every ply count.

Each report also lists the positions where B does worst: the ten slowest
against the reference solver (by time ratio, leaving out solves under 0.3 ms)
and the ten with the most extra
nodes against A. These are the places to look for the next improvement.

### Decision rules

A candidate is kept only if all of these hold on the confirmation set:

1. All builds return the same score for every position.
2. It is faster overall: significant (p < 0.01) and at least 3% faster.
3. No ply count is more than 2% slower (upper bound of the 95% confidence
   interval of B/A at most 1.02).
4. No ply count under 16 is significantly more than 1% slower.
5. The code stays small and understandable (checked by hand).

With results from several machines, the rules are applied to the
[pooled machines](#pooling-the-machines), not to each machine on its own.

On the screening set, a candidate is **promising** if it needs at least 1%
fewer nodes or is at least 3% faster overall (a smaller time difference is
often just noise on so few positions); only then is it worth running the
confirmation stage.

A **noise check** (A and B are the same commit) passes if nothing comes out
significant and, on the confirmation set, the confidence interval of every ply
count stays within 2% of 1 in both directions (which of two identical builds
is called A is arbitrary). Otherwise rule 3 could reject a change that does
nothing.

## Result folders

Every run writes a folder `bench-results/<UTC time>_<machine>_<A>_vs_<B>_<stage>/`
(ignored by git) with everything needed to check or recompute the result:

| File | Content |
|---|---|
| `meta.json` | stage, positions, seeds, builds (commit, uncommitted changes), compiler, machine description |
| `runs.csv` | one row per solve: build, solver, plies, seed, repetition, moves, score, nodes, seconds, slot (0-2: first, second or third to solve the position) |
| `summary.json`, `summary.md` | statistics, decision rules and verdict |
| `build-A.log`, `build-B.log` | compiler output |
| `stderr-A.log`, `stderr-B.log`, `stderr-R.log` | error output of the three processes (empty if all went well) |

The machine description contains the operating system, CPU model, number of
logical CPUs, memory, CPU frequency governor (Linux) and the system load before
and after the run, but not the host name. `--machine-label` sets the name used
in reports; it defaults to the operating system, architecture and CPU.

To recompute the summary of a folder, for example after changing the
statistics, or for a folder downloaded from GitHub:

```bash
uv run --group bench python scripts/bench_compare.py --analyze bench-results/<folder>
```

## Reading a report

Every run prints its summary (also in `summary.md`). An example row: v0.1.1
compared with itself on GitHub's `ubuntu-24.04` runner (confirmation stage):

| Plies | Timed | A total [s] | B total [s] | Ref total [s] | A median [ms] | B median [ms] | Ref median [ms] | B/A [95% CI] | p (>1%) | Nodes B/A | Worst 5% B/A | B/Ref [95% CI] |
|---:|---:|---:|---:|---:|---:|---:|---:|:---|---:|---:|---:|:---|
| 12 | 417 of 500 | 25.450 | 25.479 | 42.612 | 40.163 | 39.452 | 52.685 | 1.001 [0.997, 1.005] | 1 | 1.000 | 1.059 | 0.982 [0.892, 1.083] |

| Column | Meaning |
|---|---|
| Plies, Timed | stones per position, and how many positions count for the times (the others took every solver less than 0.3 ms) |
| A, B, Ref total | time for all timed positions of the group (median over repetitions per position); Ref is the reference solver |
| A, B, Ref median | time of the middle position |
| **B/A [95% CI]** | the typical change: geometric mean of the per-position time ratios B/A, with a 95% confidence interval. 0.95 means B takes 5% less time on a typical position. If the interval contains 1, the data can't tell the two apart |
| p (>1%) | how likely the measured ratios are if the true difference is at most 1% (Wilcoxon signed-rank test on the per-position ratios, corrected for testing several groups). Below 0.05 counts as significant |
| Nodes B/A | total searched nodes of B divided by A's. Node counts don't depend on the machine: exactly 1.000 means the search itself is unchanged, and only the speed per node can differ |
| Worst 5% B/A | 95th percentile of the per-position ratios: how much slower B gets on its worst positions |
| B/Ref | the same as B/A, for B against the reference solver |

The row **all (equal weight per group)** combines the groups, each counting
equally; its p-value comes from a sign-flip permutation test.

**Typical position vs total time.** B/A describes a typical position, while
the totals are dominated by the slowest positions. Both matter, and they can
disagree: in the run above, v0.1.1 needs less total time than the reference
solver at every ply count (25.5 s against 42.6 s at 12 plies), but from 14
plies on it is 7 to 21% slower on a typical position, because the reference
solver is faster on many of the quick ones.

How far B is from the reference solver also depends on the CPU, and GitHub
assigns different ones from run to run. Compare B/Ref only within one run.

**Verdicts:**

| Verdict | Meaning, and what to do |
|---|---|
| NOISE CHECK PASSED | A and B are the same commit and no difference was found: the machine measures fairly |
| NOISE CHECK FAILED | a version differs from itself. *Significant difference*: don't trust time-based verdicts from this machine. *Confidence interval beyond 2%*: the machine is too noisy to apply rule 3 to the listed ply counts. Node counts are still valid in both cases |
| NO VERDICT | no position took 0.3 ms or longer, so there is nothing to time |
| PROMISING | screening: at least 1% fewer nodes or 3% less time. Run the confirmation stage |
| DROP | screening: neither; the idea is not worth confirming as it is |
| KEEP | confirmation: all decision rules passed |
| REJECT | confirmation: at least one rule failed (see the list below the table) |

The two tables below the rules list the positions where B does worst: against
the reference solver (by time) and against A (by nodes). They show what to
look at next, for example the moves of a position to replay it.

### Pooling the machines

With several machines (`bench_aggregate.py`), the report starts with one
verdict for all of them. Every machine solves the same positions, so for each
position the B/A ratios of the machines are averaged (geometric mean), and the
statistics and decision rules are applied to these averages. For example:

| One position, B and A equally fast | B/A |
|---|---:|
| machine 1, disturbed by another job during B's solve | 1.20 |
| machine 2 | 1.00 |
| machine 3 | 0.99 |
| **pooled** | **1.06** |

Shared machines are disturbed for minutes at a time, but rarely all at once, so
averaging shrinks such errors. A real slowdown comes from the code, shows on
all machines, and stays. Times are never mixed: each ratio comes from one run
on one machine. Two runs on the same machine count like two machines.

**Veto:** a single machine can still reject a change, so that the average can't
hide a problem on one platform: if scores differ there, or if a ply count under
16 is significantly more than 1% slower there. For a noise check, any
significant difference on one machine is a veto.

GitHub's macOS runner is shown for information, but neither pooled nor able to
veto, because it is much noisier than the others (`INFO_ONLY` in
`bench_aggregate.py`).

Below the verdict, each machine has its own column in the tables; `*` marks
results that are significantly more than 1% apart. "Verdict on its own" in the
table of machines is what the rules would say for that machine alone.

## Collecting results from several machines

Results differ between CPUs, compilers and operating systems, so a change
should be checked on more than one machine. Timings from different machines
are never mixed: each comparison of A and B is made within one run on one
machine. Only the resulting ratios are combined (see
[Pooling the machines](#pooling-the-machines)).

1. Run the same command on every machine, for example
   `bench_compare.py --baseline v0.1.1 --candidate my-branch --stage confirmation --machine-label my-laptop`,
   or let GitHub do it (see [Running on GitHub](#running-on-github)).
2. Copy the result folders (or zip files of them) into one place.
3. Combine them:

   ```bash
   uv run --group bench python scripts/bench_aggregate.py results/ --output report.md
   ```

`bench_aggregate.py` accepts folders and zip files and searches them
recursively. For each comparison it writes the pooled verdict, tables for B/A,
B/Ref, and the median and total times (A / B / reference solver) with one
column per machine, and a table of the machines. It uses the stored summaries:
after a change of the statistics, update older folders with `--analyze` first.

### Measuring on your own machine

- Plug in the power supply and close other programs; don't build or run tests
  at the same time.
- On Linux, the `performance` CPU frequency governor gives steadier timings.
- If other programs must keep running, give the benchmark a higher priority on
  Linux: run `sudo renice -n -10 -p $$` in the terminal before starting it.
  This only helps against programs on the same system, not against other
  virtual machines on the same hardware, so it makes no difference on GitHub's
  runners.
- Run the noise check once on a new machine. If it fails, the machine is too
  noisy for timing; node counts are still valid.

## Running on GitHub

The workflow [`benchmark.yml`](https://github.com/MarkusThill/BitBully/blob/master/.github/workflows/benchmark.yml)
runs `bench_compare.py` on four GitHub-hosted machines at once:

| Machine label | Runner |
|---|---|
| `gh-ubuntu-24.04-x64` | `ubuntu-24.04` |
| `gh-ubuntu-24.04-arm64` | `ubuntu-24.04-arm` |
| `gh-windows-x64` | `windows-latest` |
| `gh-macos-15-arm64` | `macos-15` |

Optionally it also runs on a self-hosted runner (see below). A final job
combines the results with `bench_aggregate.py`.

Start it from the **Actions** tab (workflow **Benchmark**, **Run workflow**) or
with the GitHub CLI:

```bash
# Screening of a branch against the last release
gh workflow run benchmark.yml --ref my-branch

# Confirmation, also on the self-hosted runner
gh workflow run benchmark.yml --ref my-branch \
    -f stage=confirmation -f self_hosted=true

# A noise check of the hosted runners
gh workflow run benchmark.yml --ref master -f baseline=master
```

`--ref` selects the commit whose benchmark tools run; it is also the candidate
unless `-f candidate=<git reference>` is given. The other inputs are
`baseline`, `stage`, `groups`, `count` and `reference` (`false` skips the
reference solver), as in `bench_compare.py`.

In a GitHub Codespace, `gh workflow run` fails with HTTP 403 ("Resource not
accessible by integration"): there `gh` uses the Codespace's own token, which
can't start workflows. Use the Actions tab, or log in once with your own
account and hide the Codespace token for these commands:

```bash
env -u GITHUB_TOKEN gh auth login --web
env -u GITHUB_TOKEN gh workflow run benchmark.yml --ref my-branch
```

### Getting the results of a run

Every machine adds its summary to the run's page (scroll down on the run's
**Summary**), and the last job adds the combined report of all machines. For
the details, download the result folders:

- **On the web:** at the bottom of the run's page, under **Artifacts**:
  `bench-<machine label>` (one per machine, the full result folder) and
  `benchmark-report` (the combined report).
- **With the GitHub CLI** (downloading also works in a Codespace): the run id
  is the number at the end of the run's address,
  `https://github.com/<owner>/BitBully/actions/runs/<run id>`.

  ```bash
  gh run download <run id> --dir results/<run id>
  ```

  This gives `results/<run id>/bench-<machine label>/<result folder>/` per
  machine, and `results/<run id>/benchmark-report/report.md`.

Then, on your own machine:

```bash
# Recompute one machine's summary (for example with newer statistics)
uv run --group bench python scripts/bench_compare.py --analyze results/<run id>/bench-gh-ubuntu-24.04-x64/<result folder>

# Combine the machines of the run, together with your own results
uv run --group bench python scripts/bench_aggregate.py results/<run id> bench-results/ --output report.md
```

GitHub deletes artifacts after 90 days. Keep the result folders of runs that
decided something (for example in a zip file attached to the pull request).

A GitHub-hosted job may run for at most 6 hours. If the confirmation stage
needs longer on a machine, split it with `groups` (for example one run with
`4,6` and one with the rest).

Pull requests that change the benchmark tools (`bench/`, `scripts/bench_*.py`,
the workflow) run a short smoke test (11 and 12 plies, 4 positions each,
against the pull request's target branch) on the hosted machines, to check that
the tools still work on every platform. Its timings are not meant for
decisions.

### A self-hosted runner

A machine of your own can join the GitHub runs as a self-hosted runner. It
only runs this workflow when it is started by hand with `self_hosted=true`;
pull requests never use it.

The repository is public, and GitHub advises against self-hosted runners for
public repositories: a pull request from a fork could change a workflow so that
it runs on your machine. To keep the risk small:

- In the repository settings (**Settings**, **Actions**, **General**), require
  approval before workflows from fork pull requests run, for all external
  contributors.
- Start the runner only for a benchmark run and stop it afterwards; don't
  install it as a service.
- Run it as a normal user without access to anything else of value, for
  example inside WSL on Windows, with no credentials stored in that account.

Setup on Linux or WSL:

1. Install the build tools: `sudo apt install build-essential cmake git curl`.
2. On GitHub, open **Settings**, **Actions**, **Runners**, **New self-hosted
   runner**, choose Linux and follow the download and `./config.sh` steps.
   When `config.sh` asks for additional labels, enter `bitbully-bench`.
3. For each benchmark run: start the runner with `./run.sh`, start the
   workflow with `self_hosted=true`, and stop the runner with Ctrl+C when its
   job has finished. The job may take a long time on a slow machine (the
   limit is 48 hours).

The measurement advice above applies here too: power supply, no other work on
the machine during the run.

## Results

Changes to the search and what they gained, newest first. All numbers come from
confirmation runs on GitHub and are averaged over the three machines that
decide (Ubuntu x64, Ubuntu ARM, Windows; see
[Pooling the machines](#pooling-the-machines)).

### Baseline: v0.1.1 against the reference solver

Three runs, on whatever CPUs GitHub assigned. Below 1 means v0.1.1 is faster.

| Machine | Total time, all positions | Typical position |
|:---|:---|:---|
| Ubuntu x64 | 0.63 to 0.86 | 0.88 to 1.21 |
| Windows x64 | 0.67 to 0.79 | 0.89 to 1.02 |
| Ubuntu ARM | 0.69 to 0.72 | 1.05 |
| macOS ARM (information only) | 0.97 to 0.99 | 1.33 to 1.39 |

On a typical position, v0.1.1 was faster than the reference solver at 5 to 9
plies in every run, and slower from 14 plies on.

### Fast wins and losses first

`mtdf` finds a score by asking the search a series of yes/no questions: "is the
score at least X?". The further X is from 0, the cheaper the question. With 12
stones on the board, "at least 11?" means "can I win within 9 moves?", so the
search can drop every line that takes longer. "At least 0?" ("do I get at least
a draw?") often has to be followed to the end of the game.

`mtdf` used to start with "at least 0?" and then work its way up or down. Now
it first asks for a fast win and then for a fast loss (the outer third of the
possible scores), and continues as before only if the answer is no to both.
For example `621620004215`, a win in 5 moves (score 13):

| | Questions and answers | Nodes |
|:---|:---|---:|
| Before | at least 0? yes; 2? yes; 3? yes; 4? yes, even 13; 14? no | 102,862 |
| Now | at least 11? yes, even 13; 14? no | 69 |

In a balanced position the two extra questions are wasted, but they cost
little: 699 of 99,040 nodes for `354403430454` (a draw).

Run [49048638866](https://github.com/MarkusThill/BitBully/actions/runs/49048638866),
v0.1.1 against commit `37a3180`: **KEEP**, 9.8% less time on a typical position
(B/A 0.902, 95% CI 0.883 to 0.919, p < 0.0001). All 4,180 scores are identical.
The last two columns compare with the reference solver in the same run (typical
position, below 1 is faster).

| Plies | B/A [95% CI] | v0.1.1 / reference solver | With the change / reference solver |
|---:|:---|---:|---:|
| 4 | 1.001 [0.997, 1.007] | 1.06 | 1.06 |
| 5 | 0.999 [0.993, 1.004] | 0.74 | 0.74 |
| 6 | 0.912 [0.757, 1.002] | 0.73 | 0.67 |
| 7 | 0.963 [0.893, 1.001] | 0.80 | 0.77 |
| 8 | 0.955 [0.903, 0.996] | 0.82 | 0.79 |
| 9 | 0.964 [0.912, 0.997] | 0.85 | 0.82 |
| 10 | 0.847 [0.777, 0.913] | 1.07 | 0.91 |
| 11 | 0.901 [0.840, 0.957] | 0.96 | 0.86 |
| 12 | 0.830 [0.767, 0.889] | 1.16 | 0.96 |
| 13 | 0.820 [0.753, 0.884] | 1.16 | 0.95 |
| 14 | 0.799 [0.732, 0.863] | 1.36 | 1.09 |
| 15 | 0.875 [0.809, 0.938] | 1.29 | 1.13 |
| 16 | 0.846 [0.774, 0.916] | 1.35 | 1.15 |
| 17 | 0.886 [0.813, 0.953] | 1.47 | 1.30 |
| 18 | 0.968 [0.916, 1.009] | 1.33 | 1.29 |
| **all** | **0.902 [0.883, 0.919]** | **1.05** | **0.95** |

- **Where it helps:** only in fast wins and losses, about 5.5% of the timed
  positions. Their median time on Ubuntu x64 fell from 2.5 ms to 0.1 ms. The
  largest gain was 171 ms to 1.2 ms (3,652,462 to 6,270 nodes).
- **Where it doesn't:** all other positions take as long as before (B/A 1.001).
  They are also the slow ones, so the total time is unchanged (0.2% fewer
  nodes over all positions).
- **Cost:** 124 of the 4,180 positions need over 5% more nodes, at most 3,337
  more. That costs less than 0.6 ms.

## Running the benchmark program directly

The benchmark program is a standalone CMake project in `bench/`. It is also
built as the target `bitbully_bench` by the main CMake project.

```bash
cmake -S bench -B build-bench -DCMAKE_BUILD_TYPE=Release
cmake --build build-bench --config Release
build-bench/bitbully_bench --nply 12 --count 10 --seed 0 --output times.csv
```

| Option | Meaning |
|---|---|
| `--nply N` | stones per position (default 8) |
| `--count N` | number of positions (default 10) |
| `--seed S` | seed of the first position; the others use S+1, S+2, ... (default 0) |
| `--solver X` | `bitbully`, `reference` or `both` (default `both`; stops if the scores differ) |
| `--repeat R` | solve each position R times (default 1) |
| `--warmup S` | first solve throwaway positions for S seconds, not written (default 0.2) |
| `--output F` | CSV file (default: standard output) |
| `--serve` | instead of `--nply`, `--count`, `--seed`: read one request `nply seed repeat` per line from standard input and answer with one CSV row per solve (used by `bench_compare.py`) |
| `--info` | print compiler information as JSON and exit |

The README's comparison with the reference solver was made with an earlier
version of this program, which wrote one CSV file per ply count;
[`notebooks/c4_analyze_runtimes.ipynb`](https://github.com/MarkusThill/BitBully/blob/master/notebooks/c4_analyze_runtimes.ipynb)
reads that older format.
