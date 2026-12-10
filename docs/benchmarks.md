# Benchmarks

This page explains how to measure whether a change makes BitBully's search
faster, and how BitBully compares with a reference solver: an independent,
strong Connect-4 solver included in the repository. The benchmarks time the
C++ search directly. Python is not involved in the measurement.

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
2. It runs A, B and the reference solver (R) alternately in small blocks of
   positions (A, B, R, then R, B, A, ...), so a slow phase of the machine
   affects all of them equally.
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
| 6 | 10 | 60 |
| 8 | 10 | 150 |
| 10 | 10 | 300 |
| 12 | 10 (3 repetitions) | 500 |
| 14 | 10 (3 repetitions) | 500 (3 repetitions) |
| 16 | 10 (3 repetitions) | 500 (3 repetitions) |
| 20 | – | 300 (3 repetitions) |
| 24 | – | 300 (3 repetitions) |

The two sets use different seeds (screening from 1,000,000, confirmation from
2,000,000). Positions with few stones are the slowest and matter most; the
higher ply counts are included so that a change can't speed up the openings
at the cost of later positions.

### Statistics

- **Time per position:** the median over its repetitions.
- **B/A per ply count:** the geometric mean of the per-position time ratios,
  with a bootstrap 95% confidence interval. Below 1 means B is faster.
  Ratios are used rather than total times so that a few very slow positions
  don't dominate.
- **Significance per ply count:** a paired Wilcoxon signed-rank test on the
  log ratios, Holm-corrected across ply counts.
- **Overall:** every ply count weighted equally; stratified bootstrap
  confidence interval and a stratified sign-flip permutation test.
- **Nodes B/A:** node counts don't depend on the machine or its load, so they
  show whether the search itself changed.
- **B/Ref:** the same ratio against the reference solver, to track the goal
  of being faster than it at every ply count.

Each report also lists the positions where B does worst: the ten slowest
against the reference solver (by time ratio, leaving out solves under 0.1 ms,
whose times are mostly timer and cache noise) and the ten with the most extra
nodes against A. These are the places to look for the next improvement.

### Decision rules

A candidate is kept only if all of these hold on the confirmation set:

1. All builds return the same score for every position.
2. It is faster overall: significant (p < 0.01) and at least 3% faster.
3. No ply count is more than 2% slower (upper bound of the 95% confidence
   interval of B/A at most 1.02).
4. No ply count under 16 is significantly slower.
5. The code stays small and understandable (checked by hand).

On the screening set, a candidate is **promising** if it reduces nodes or time
overall; only then is it worth running the confirmation stage. A noise check
(A and B are the same commit) **passes** if nothing comes out significant.

## Result folders

Every run writes a folder `bench-results/<UTC time>_<machine>_<A>_vs_<B>_<stage>/`
(ignored by git) with everything needed to check or recompute the result:

| File | Content |
|---|---|
| `meta.json` | stage, positions, seeds, builds (commit, uncommitted changes), compiler, machine description |
| `runs.csv` | one row per solve: build, solver, plies, seed, repetition, moves, score, nodes, seconds |
| `summary.json`, `summary.md` | statistics, decision rules and verdict |
| `build-A.log`, `build-B.log` | compiler output |

The machine description contains the operating system, CPU model, number of
logical CPUs, memory, CPU frequency governor (Linux) and the system load before
and after the run, but not the host name. `--machine-label` sets the name used
in reports; it defaults to the operating system, architecture and CPU.

To recompute the summary of a folder, for example after changing the
statistics:

```bash
uv run --group bench python scripts/bench_compare.py --analyze bench-results/<folder>
```

## Collecting results from several machines

Results differ between CPUs, compilers and operating systems, so a change
should be checked on more than one machine. Timings from different machines
are never mixed: each comparison of A and B is made within one run on one
machine, and the results of several machines are only shown side by side.

1. Run the same command on every machine, for example
   `bench_compare.py --baseline v0.1.1 --candidate my-branch --stage confirmation --machine-label my-laptop`.
2. Copy the result folders (or zip files of them) into one place.
3. Combine them:

   ```bash
   uv run --group bench python scripts/bench_aggregate.py results/ --output report.md
   ```

`bench_aggregate.py` accepts folders and zip files and searches them
recursively. It writes one table for B/A and one for B/Ref per comparison,
with one column per machine, plus a table of the verdicts.

### Measuring on your own machine

- Plug in the power supply and close other programs; don't build or run tests
  at the same time.
- On Linux, the `performance` CPU frequency governor gives steadier timings.
- Run the noise check once on a new machine. If it fails, the machine is too
  noisy for timing; node counts are still valid.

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
| `--output F` | CSV file (default: standard output) |
| `--info` | print compiler information as JSON and exit |

The README's comparison with the reference solver was made with an earlier
version of this program, which wrote one CSV file per ply count;
[`notebooks/c4_analyze_runtimes.ipynb`](https://github.com/MarkusThill/BitBully/blob/master/notebooks/c4_analyze_runtimes.ipynb)
reads that older format.
