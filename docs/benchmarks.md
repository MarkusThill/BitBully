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
   affects all of them equally. Each block is a new process, which first
   solves throwaway positions for 0.2 seconds (warm-up), so that the first
   measured position doesn't run on a CPU that is still clocked down.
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

On the screening set, a candidate is **promising** if it needs at least 1%
fewer nodes or is at least 3% faster overall (a smaller time difference is
often just noise on so few positions); only then is it worth running the
confirmation stage. A noise check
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
   `bench_compare.py --baseline v0.1.1 --candidate my-branch --stage confirmation --machine-label my-laptop`,
   or let GitHub do it (see [Running on GitHub](#running-on-github)).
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

Every machine adds its summary to the run's page and uploads its result folder
as the artifact `bench-<machine label>`; the combined report is the artifact
`benchmark-report` and appears on the run's page as well. To combine the
results of a run with results from your own machines:

```bash
gh run download <run id> --dir results/   # all artifacts of the run
uv run --group bench python scripts/bench_aggregate.py results/ bench-results/
```

A GitHub-hosted job may run for at most 6 hours. If the confirmation stage
needs longer on a machine, split it with `groups` (for example one run with
`4,6` and one with the rest).

Pull requests that change the benchmark tools (`bench/`, `scripts/bench_*.py`,
the workflow) run a short smoke test (10 and 12 plies, 4 positions each,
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
| `--info` | print compiler information as JSON and exit |

The README's comparison with the reference solver was made with an earlier
version of this program, which wrote one CSV file per ply count;
[`notebooks/c4_analyze_runtimes.ipynb`](https://github.com/MarkusThill/BitBully/blob/master/notebooks/c4_analyze_runtimes.ipynb)
reads that older format.
