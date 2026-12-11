"""Compare the search speed of two BitBully versions (and a reference solver).

Builds the benchmark program (``bench/benchmark.cpp``) once for the baseline A
and once for the candidate B, using the solver sources of each version, runs
both alternately on the same seeded positions, and writes a self-contained
result folder with the raw data, a machine description, and a summary with the
keep/drop decision. The method is described in ``docs/benchmarks.md``.

The reference solver ("Ref", build letter R) is Pascal Pons' solver in
``thirdParty/connect4``; the reports and docs only call it the reference solver.

Examples:
    Screen the current working tree against the last release::

        uv run --group bench python scripts/bench_compare.py --baseline v0.1.1

    Confirm a candidate commit, or check the noise (a version against itself)::

        uv run --group bench python scripts/bench_compare.py \
            --baseline v0.1.1 --candidate my-branch --stage confirmation
        uv run --group bench python scripts/bench_compare.py --baseline HEAD --candidate HEAD

    Recompute the summary of an existing result folder::

        uv run --group bench python scripts/bench_compare.py --analyze bench-results/<folder>
"""

from __future__ import annotations

import argparse
import csv
import io
import itertools
import json
import math
import os
import platform
import re
import shutil
import statistics
import subprocess
import sys
import tarfile
import time
from dataclasses import asdict, dataclass
from datetime import UTC, datetime
from pathlib import Path

import numpy as np
from scipy.stats import wilcoxon

REPO = Path(__file__).resolve().parent.parent
WORKTREE = "worktree"  # candidate value for the current, possibly uncommitted, sources

# Decision rules (agreed 2026-12-10, see TODO/docs).
WARMUP_SECONDS = 0.2  # each benchmark process first solves throwaway positions this long
MIN_GAIN = 0.97  # overall at least 3% faster
MAX_GROUP_LOSS = 1.02  # no group more than 2% slower (upper CI bound)
PROTECTED_BELOW = 16  # no group under 16 plies significantly slower
ALPHA_OVERALL = 0.01
ALPHA_GROUP = 0.05

N_BOOT = 10_000
N_PERM = 10_000
RNG_SEED = 20261210  # fixed, so that a summary can be recomputed exactly
# Screening: promising with at least 1% fewer nodes, or at least MIN_GAIN in time
# (on few positions, noise alone puts the time ratio below 1 half the time).
MAX_SCREEN_NODES = 0.99
N_WORST = 10  # positions listed per report table
MIN_LISTED_SECONDS = 1e-4  # shorter solves are mostly timer and cache noise


@dataclass(frozen=True)
class Group:
    """Positions with the same number of stones."""

    nply: int
    count: int  # number of positions
    repeat: int  # solves per position (the median time is used)


# Every ply count from 4 to 18, odd and even: the side to move differs, and the
# search treats odd and even positions differently. Fewer than 4 stones take
# minutes per position; from about 19 stones on, positions are solved in
# microseconds, too fast to time reliably.
# Seeds: position i of the group with n stones uses first_seed + n * 10_000 + i.
STAGES: dict[str, tuple[int, list[Group]]] = {
    "screening": (
        1_000_000,
        [Group(4, 3, 1), Group(5, 5, 1)]
        + [Group(n, 10, 1) for n in range(6, 12)]
        + [Group(n, 10, 3) for n in range(12, 19)],
    ),
    "confirmation": (
        2_000_000,
        [
            Group(4, 30, 1),
            Group(5, 40, 1),
            Group(6, 60, 1),
            Group(7, 100, 1),
            Group(8, 150, 1),
            Group(9, 200, 1),
            Group(10, 300, 1),
            Group(11, 400, 1),
            Group(12, 500, 1),
            Group(13, 500, 3),
            Group(14, 500, 3),
            Group(15, 400, 3),
            Group(16, 400, 3),
            Group(17, 300, 3),
            Group(18, 300, 3),
        ],
    ),
}


@dataclass
class Build:
    """One version to benchmark."""

    role: str  # "A" (baseline) or "B" (candidate)
    ref: str
    sha: str
    dirty: bool  # uncommitted changes in the solver or benchmark sources
    src: Path | None = None
    exe: Path | None = None


# ---------------------------------------------------------------- utilities


def run(cmd: list[str], **kwargs: object) -> subprocess.CompletedProcess[str]:
    """Run a command and fail with its output if it fails.

    Args:
        cmd (list[str]): The command.
        **kwargs (object): Passed to ``subprocess.run``.

    Returns:
        subprocess.CompletedProcess[str]: The finished process.

    Raises:
        SystemExit: If the command fails; the message contains its output.
    """
    result = subprocess.run(cmd, check=False, text=True, capture_output=True, **kwargs)
    if result.returncode:
        raise SystemExit(f"Command failed ({result.returncode}): {' '.join(cmd)}\n{result.stdout}{result.stderr}")
    return result


def output(cmd: list[str]) -> str:
    """Standard output of a command, or an empty string if it fails or is missing.

    Args:
        cmd (list[str]): The command.

    Returns:
        str: Standard output.
    """
    try:
        result = subprocess.run(cmd, check=False, text=True, capture_output=True)
    except OSError:
        return ""
    return result.stdout if result.returncode == 0 else ""


def git(*args: str) -> str:
    """Run git in the repository.

    Args:
        *args (str): Arguments for git.

    Returns:
        str: Standard output without surrounding whitespace.
    """
    return run(["git", *args], cwd=REPO).stdout.strip()


def resolve(role: str, ref: str) -> Build:
    """Resolve a git reference, or the working tree, to a build.

    Args:
        role (str): "A" or "B".
        ref (str): A git reference, or ``worktree``.

    Returns:
        Build: The build, not yet prepared.
    """
    if ref == WORKTREE:
        sha = git("rev-parse", "HEAD")
        # Only src/ differs between the builds; the harness always comes from the working tree.
        dirty = bool(git("status", "--porcelain", "--", "src"))
        return Build(role, ref, sha, dirty)
    return Build(role, ref, git("rev-parse", "--verify", f"{ref}^{{commit}}"), dirty=False)


def short(build: Build) -> str:
    """Short name of a build for file names and tables.

    Args:
        build (Build): The build.

    Returns:
        str: For example ``v0.1.1-5a7c959`` or ``worktree-5a7c959-dirty``.
    """
    name = re.sub(r"[^A-Za-z0-9._-]+", "-", build.ref)
    text = f"{name}-{build.sha[:7]}" if not build.ref.startswith(build.sha[:7]) else build.sha[:7]
    return text + ("-dirty" if build.dirty else "")


# ------------------------------------------------------------------ machine


def cpu_model() -> str:
    """Best-effort CPU model name.

    Returns:
        str: The model name, or the architecture if unknown.
    """
    system = platform.system()
    try:
        if system == "Linux":
            for line in output(["lscpu"]).splitlines():
                if line.startswith("Model name:"):
                    return line.split(":", 1)[1].strip()
        elif system == "Darwin":
            return output(["sysctl", "-n", "machdep.cpu.brand_string"]).strip() or platform.machine()
        elif system == "Windows":
            import winreg

            key = winreg.OpenKey(winreg.HKEY_LOCAL_MACHINE, r"HARDWARE\DESCRIPTION\System\CentralProcessor\0")
            return str(winreg.QueryValueEx(key, "ProcessorNameString")[0]).strip()
    except OSError:
        pass
    return platform.processor() or platform.machine()


def memory_gb() -> float | None:
    """Total memory in GB, where it can be read without extra packages.

    Returns:
        float | None: Memory in GB, or ``None``.
    """
    try:
        if hasattr(os, "sysconf") and "SC_PHYS_PAGES" in os.sysconf_names:
            return round(os.sysconf("SC_PAGE_SIZE") * os.sysconf("SC_PHYS_PAGES") / 1e9, 1)
        if platform.system() == "Darwin":
            return round(int(output(["sysctl", "-n", "hw.memsize"])) / 1e9, 1)
    except (OSError, ValueError):
        pass
    return None


def load_average() -> list[float] | None:
    """System load over 1, 5, and 15 minutes (not on Windows).

    Returns:
        list[float] | None: The load averages, or ``None``.
    """
    try:
        return [round(x, 2) for x in os.getloadavg()]
    except (AttributeError, OSError):
        return None


def machine_info(label: str | None) -> dict[str, object]:
    """Describe the machine. Deliberately without the host name.

    Args:
        label (str | None): A label chosen by the user, or ``None`` for a default.

    Returns:
        dict[str, object]: The description.
    """
    cpu = cpu_model()
    governor = Path("/sys/devices/system/cpu/cpu0/cpufreq/scaling_governor")
    default_label = "-".join([platform.system(), platform.machine(), *re.findall(r"[A-Za-z0-9]+", cpu)[:4]])
    info: dict[str, object] = {
        "label": label or default_label.lower(),
        "os": platform.platform(),
        "arch": platform.machine(),
        "cpu": cpu,
        "logical_cpus": os.cpu_count(),
        "memory_gb": memory_gb(),
        "cpu_governor": governor.read_text(encoding="utf-8").strip() if governor.exists() else None,
        "python": platform.python_version(),
        "cmake": (output(["cmake", "--version"]).splitlines() or ["unknown"])[0],
        "load_before": load_average(),
    }
    if os.environ.get("GITHUB_ACTIONS"):
        info["github"] = {
            k: os.environ.get(k)
            for k in ("RUNNER_OS", "RUNNER_ARCH", "RUNNER_ENVIRONMENT", "ImageOS", "ImageVersion", "GITHUB_RUN_ID")
        }
    return info


# -------------------------------------------------------------------- build


def prepare_sources(build: Build, work: Path) -> Path:
    """Get the solver sources of a build: git archive for references.

    Args:
        build (Build): The build.
        work (Path): Folder for sources and builds.

    Returns:
        Path: The ``src`` folder to compile against.
    """
    if build.ref == WORKTREE:
        return REPO / "src"
    target = work / f"src-{build.sha}"
    if not (target / "src").is_dir():
        data = subprocess.run(
            ["git", "archive", "--format=tar", build.sha, "--", "src/*.h", "src/*.cpp"],
            cwd=REPO,
            check=True,
            capture_output=True,
        ).stdout
        with tarfile.open(fileobj=io.BytesIO(data)) as tar:
            try:
                tar.extractall(target, filter="data")
            except TypeError:  # Python < 3.11.4 has no filter; the archive is our own
                tar.extractall(target)
    return target / "src"


def compile_build(build: Build, work: Path, log: Path) -> Path:
    """Build the benchmark program against the build's solver sources.

    Args:
        build (Build): The build, with ``src`` set.
        work (Path): Folder for sources and builds.
        log (Path): File for the compiler output.

    Returns:
        Path: The benchmark executable.

    Raises:
        SystemExit: If the build fails or the executable is missing.
    """
    build_dir = work / f"build-{build.role}-{build.sha if build.ref != WORKTREE else WORKTREE}"
    commands = [
        [
            "cmake",
            "-S",
            str(REPO / "bench"),
            "-B",
            str(build_dir),
            "-DCMAKE_BUILD_TYPE=Release",
            f"-DBITBULLY_SRC={build.src}",
        ],
        ["cmake", "--build", str(build_dir), "--config", "Release", "--parallel"],
    ]
    with log.open("wb") as out:
        for cmd in commands:
            result = subprocess.run(cmd, stdout=out, stderr=subprocess.STDOUT, check=False)
            if result.returncode:
                raise SystemExit(f"Build {build.role} failed; see {log}")
    for exe in (
        build_dir / "bitbully_bench",
        build_dir / "Release" / "bitbully_bench.exe",
        build_dir / "bitbully_bench.exe",
    ):
        if exe.is_file():
            return exe
    raise SystemExit(f"Build {build.role}: executable not found in {build_dir}")


# ---------------------------------------------------------------------- run


class Server:
    """One long-lived benchmark process (``--serve``) for a build or the reference solver."""

    def __init__(self, role: str, exe: Path, solver: str, log: Path) -> None:
        """Start the process; it warms up and then waits for requests.

        Args:
            role (str): "A", "B", or "R" (the reference solver).
            exe (Path): The benchmark program.
            solver (str): "bitbully" or "reference".
            log (Path): File for the process's error output.
        """
        self.role = role
        self.log = log
        self._log_file = log.open("w", encoding="utf-8")
        cmd = [str(exe), "--serve", "--solver", solver, "--warmup", str(WARMUP_SECONDS)]
        self._proc = subprocess.Popen(
            cmd, stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=self._log_file, text=True, bufsize=1
        )

    def solve(self, nply: int, seed: int, repeat: int) -> list[list[str]]:
        """Solve one position ``repeat`` times.

        Args:
            nply (int): Stones in the position.
            seed (int): Seed of the position.
            repeat (int): Number of solves.

        Returns:
            list[list[str]]: One CSV row per solve (without the build column).

        Raises:
            SystemExit: If the process stopped (its error output is in ``self.log``).
        """
        self._proc.stdin.write(f"{nply} {seed} {repeat}\n")
        self._proc.stdin.flush()
        rows = []
        for _ in range(repeat):
            line = self._proc.stdout.readline()
            if not line:
                raise SystemExit(f"{self.role} stopped; see {self.log}")
            rows.append(line.strip().split(","))
        return rows

    def close(self) -> None:
        """Let the process finish (it stops at the end of its input)."""
        self._proc.stdin.close()
        try:
            self._proc.wait(timeout=30)
        except subprocess.TimeoutExpired:
            self._proc.kill()
        self._log_file.close()


def run_benchmark(builds: list[Build], groups: list[Group], first_seed: int, reference: bool, folder: Path) -> None:
    """Run the builds interleaved, position by position, and write the raw rows.

    Each build (and the reference solver) runs as one long-lived process. Every
    position goes to all of them in turn, in an order that rotates through all
    permutations, so they solve it moments apart: a slow phase of the machine
    affects all of them alike, and the positions are independent measurements.

    Args:
        builds (list[Build]): Baseline A and candidate B.
        groups (list[Group]): The positions.
        first_seed (int): Seed base of the stage.
        reference (bool): Also run the reference solver (from B's executable).
        folder (Path): Result folder; gets ``runs.csv`` and ``stderr-<role>.log``.
    """
    runners = [(b.role, b.exe, "bitbully") for b in builds]
    if reference:
        runners.append(("R", builds[1].exe, "reference"))
    servers: dict[str, Server] = {}
    try:
        for role, exe, solver in runners:
            servers[role] = Server(role, exe, solver, folder / f"stderr-{role}.log")
        orders = list(itertools.permutations(servers))
        start = last_report = time.monotonic()
        k = 0
        with (folder / "runs.csv").open("w", newline="", encoding="utf-8") as f:
            writer = csv.writer(f)
            writer.writerow(["build", "solver", "nply", "seed", "rep", "moves", "score", "nodes", "seconds", "slot"])
            for g in groups:
                for i in range(g.count):
                    seed = first_seed + g.nply * 10_000 + i
                    for slot, role in enumerate(orders[k % len(orders)]):
                        writer.writerows([role, *row, slot] for row in servers[role].solve(g.nply, seed, g.repeat))
                    k += 1
                    if time.monotonic() - last_report >= 60 or i == g.count - 1:
                        last_report = time.monotonic()
                        print(f"  {g.nply:2d} plies: {i + 1}/{g.count}, {last_report - start:7.0f} s", flush=True)
                f.flush()
    finally:
        for server in servers.values():
            server.close()


# ----------------------------------------------------------------- analysis


@dataclass
class Solved:
    """One position solved by one build."""

    moves: str
    score: int
    nodes: int
    seconds: float  # median over repetitions


def load_runs(runs_csv: Path) -> tuple[dict[str, dict[tuple[int, int], Solved]], list[str]]:
    """Read the raw rows and combine the repetitions of each position.

    Args:
        runs_csv (Path): The raw data.

    Returns:
        tuple[dict[str, dict[tuple[int, int], Solved]], list[str]]: Per build, the
            positions keyed by (plies, seed); and a list of problems found.
    """
    raw: dict[str, dict[tuple[int, int], list[dict[str, str]]]] = {}
    with runs_csv.open(newline="", encoding="utf-8") as f:
        for row in csv.DictReader(f):
            raw.setdefault(row["build"], {}).setdefault((int(row["nply"]), int(row["seed"])), []).append(row)
    problems: list[str] = []
    result: dict[str, dict[tuple[int, int], Solved]] = {}
    for build, positions in raw.items():
        result[build] = {}
        for key, reps in positions.items():
            if len({(r["score"], r["nodes"]) for r in reps}) > 1:
                problems.append(f"{build} {key}: repetitions differ in score or nodes")
            seconds = statistics.median(max(float(r["seconds"]), 1e-9) for r in reps)
            result[build][key] = Solved(reps[0]["moves"], int(reps[0]["score"]), int(reps[0]["nodes"]), seconds)
    return result, problems


def check_scores(data: dict[str, dict[tuple[int, int], Solved]]) -> list[str]:
    """Every build must solve the same positions with the same scores.

    Args:
        data (dict[str, dict[tuple[int, int], Solved]]): Positions per build.

    Returns:
        list[str]: The problems found (empty if all agree).
    """
    problems = []
    reference = data["A"]
    for build, positions in data.items():
        if positions.keys() != reference.keys():
            problems.append(f"{build} solved other positions than A")
            continue
        for key, s in positions.items():
            ref = reference[key]
            if s.moves != ref.moves:
                problems.append(f"{build} {key}: other position ({s.moves} vs {ref.moves})")
            elif s.score != ref.score:
                problems.append(f"{build} {key} {s.moves}: score {s.score}, A has {ref.score}")
    return problems


def holm(pvalues: list[float]) -> list[float]:
    """Holm-adjusted p-values (NaN entries stay NaN and don't count).

    Args:
        pvalues (list[float]): Raw p-values.

    Returns:
        list[float]: Adjusted p-values in the same order.
    """
    valid = sorted((p, i) for i, p in enumerate(pvalues) if not math.isnan(p))
    adjusted = list(pvalues)
    running = 0.0
    for rank, (p, i) in enumerate(valid):
        running = max(running, min(1.0, (len(valid) - rank) * p))
        adjusted[i] = running
    return adjusted


def ratio_stats(num: np.ndarray, den: np.ndarray, rng: np.random.Generator) -> dict[str, float]:
    """Paired comparison of times per position.

    Args:
        num (np.ndarray): Times of the build in the numerator (for example B).
        den (np.ndarray): Times of the reference (for example A), same positions.
        rng (np.random.Generator): For the bootstrap.

    Returns:
        dict[str, float]: Geometric-mean ratio with bootstrap 95% CI, Wilcoxon p,
            and the 95th percentile of the ratios.
    """
    log_r = np.log(num / den)
    means = log_r[rng.integers(0, len(log_r), size=(N_BOOT, len(log_r)))].mean(axis=1)
    p = float("nan")
    if len(log_r) >= 6 and np.any(log_r != 0):
        p = float(wilcoxon(log_r).pvalue)
    return {
        "geo": float(np.exp(log_r.mean())),
        "ci_low": float(np.exp(np.percentile(means, 2.5))),
        "ci_high": float(np.exp(np.percentile(means, 97.5))),
        "p": p,
        "worst5": float(np.percentile(num / den, 95)),
    }


def overall_stats(log_ratios: list[np.ndarray], rng: np.random.Generator) -> dict[str, float]:
    """Equal weight per ply group: geometric mean, stratified bootstrap CI and sign-flip test.

    Args:
        log_ratios (list[np.ndarray]): Log time ratios per group.
        rng (np.random.Generator): For bootstrap and permutations.

    Returns:
        dict[str, float]: Geometric-mean ratio, 95% CI, and two-sided p-value.
    """
    observed = float(np.mean([lr.mean() for lr in log_ratios]))
    boot = np.zeros(N_BOOT)
    perm = np.zeros(N_PERM)
    for lr in log_ratios:
        boot += lr[rng.integers(0, len(lr), size=(N_BOOT, len(lr)))].mean(axis=1)
        signs = rng.integers(0, 2, size=(N_PERM, len(lr)), dtype=np.int8) * 2 - 1
        perm += (signs * lr).mean(axis=1)
    boot /= len(log_ratios)
    perm /= len(log_ratios)
    return {
        "geo": math.exp(observed),
        "ci_low": float(np.exp(np.percentile(boot, 2.5))),
        "ci_high": float(np.exp(np.percentile(boot, 97.5))),
        "p": float((np.sum(np.abs(perm) >= abs(observed)) + 1) / (N_PERM + 1)),
    }


def group_stats(data: dict[str, dict[tuple[int, int], Solved]], rng: np.random.Generator) -> list[dict[str, object]]:
    """Statistics per ply group: B against A, and A and B against the reference solver.

    Args:
        data (dict[str, dict[tuple[int, int], Solved]]): Positions per build.
        rng (np.random.Generator): For the bootstrap.

    Returns:
        list[dict[str, object]]: One entry per group, sorted by plies.
    """
    rows = []
    for nply in sorted({k[0] for k in data["A"]}):
        keys = sorted(k for k in data["A"] if k[0] == nply)
        t = {b: np.array([data[b][k].seconds for k in keys]) for b in data}
        nodes = {b: np.array([data[b][k].nodes for k in keys], dtype=float) for b in ("A", "B")}
        row: dict[str, object] = {
            "nply": nply,
            "n": len(keys),
            "total": {b: float(t[b].sum()) for b in t},
            "median": {b: float(np.median(t[b])) for b in t},
            "nodes": {b: float(nodes[b].sum()) for b in nodes},
            "node_ratio": float(nodes["B"].sum() / nodes["A"].sum()),
            "log_ratio": np.log(t["B"] / t["A"]),
            "b_vs_a": ratio_stats(t["B"], t["A"], rng),
        }
        if "R" in t:
            row["b_vs_ref"] = ratio_stats(t["B"], t["R"], rng)
            row["a_vs_ref"] = ratio_stats(t["A"], t["R"], rng)
        rows.append(row)
    for name in ("b_vs_a", "b_vs_ref", "a_vs_ref"):
        if name in rows[0]:
            adjusted = holm([r[name]["p"] for r in rows])
            for r, p in zip(rows, adjusted, strict=True):
                r[name]["p_holm"] = p
    return rows


def worst_positions(data: dict[str, dict[tuple[int, int], Solved]]) -> dict[str, list[dict[str, object]]]:
    """The positions where B does worst, against the reference solver (time) and against A (nodes).

    Args:
        data (dict[str, dict[tuple[int, int], Solved]]): Positions per build.

    Returns:
        dict[str, list[dict[str, object]]]: Up to ``N_WORST`` positions per list,
            worst first.
    """

    def entry(key: tuple[int, int], other: str) -> dict[str, object]:
        b, o = data["B"][key], data[other][key]
        return {
            "nply": key[0],
            "seed": key[1],
            "moves": b.moves,
            "score": b.score,
            "nodes": {"B": b.nodes, other: o.nodes},
            "ms": {"B": b.seconds * 1000, other: o.seconds * 1000},
        }

    result: dict[str, list[dict[str, object]]] = {}
    if "R" in data:
        timed = [k for k, b in data["B"].items() if b.seconds >= MIN_LISTED_SECONDS]
        timed.sort(key=lambda k: data["B"][k].seconds / data["R"][k].seconds, reverse=True)
        result["vs_ref"] = [entry(k, "R") for k in timed[:N_WORST]]
    by_nodes = sorted(data["B"], key=lambda k: data["B"][k].nodes / max(data["A"][k].nodes, 1), reverse=True)
    result["vs_a"] = [entry(k, "A") for k in by_nodes[:N_WORST] if data["B"][k].nodes > data["A"][k].nodes]
    return result


def decide(
    meta: dict[str, object], groups: list[dict[str, object]], overall: dict[str, float], problems: list[str]
) -> dict[str, object]:
    """Apply the agreed decision rules.

    Args:
        meta (dict[str, object]): Stage and builds.
        groups (list[dict[str, object]]): Group statistics.
        overall (dict[str, float]): Overall statistics.
        problems (list[str]): Score or position mismatches.

    Returns:
        dict[str, object]: The rules with their results, and the verdict.
    """

    def significantly_slower(g: dict[str, object]) -> bool:
        s = g["b_vs_a"]
        return s["geo"] > 1 and s["p_holm"] < ALPHA_GROUP

    too_slow = [g["nply"] for g in groups if g["b_vs_a"]["ci_high"] > MAX_GROUP_LOSS]
    protected = [g["nply"] for g in groups if g["nply"] < PROTECTED_BELOW and significantly_slower(g)]
    rules = [
        ("Scores identical in all builds", not problems, "; ".join(problems[:5]) or "all positions agree"),
        (
            f"Overall significantly faster (p < {ALPHA_OVERALL}) and at least {1 - MIN_GAIN:.0%} faster",
            overall["p"] < ALPHA_OVERALL and overall["geo"] <= MIN_GAIN,
            f"B/A = {overall['geo']:.3f}, p = {fmt_p(overall['p'])}",
        ),
        (
            f"No ply group more than {MAX_GROUP_LOSS - 1:.0%} slower (upper 95% CI bound)",
            not too_slow,
            f"groups above the bound: {too_slow}" if too_slow else "all groups within the bound",
        ),
        (
            f"No group under {PROTECTED_BELOW} plies significantly slower",
            not protected,
            f"significantly slower: {protected}" if protected else "none",
        ),
        ("Code stays small and understandable", None, "check by hand"),
    ]
    a, b = meta["builds"]["A"], meta["builds"]["B"]
    same = a["sha"] == b["sha"] and not a["dirty"] and not b["dirty"]
    significant = [g["nply"] for g in groups if g["b_vs_a"]["p_holm"] < ALPHA_GROUP]
    if problems:
        verdict = "REJECT: the builds disagree on scores or positions"
    elif same:
        ok = not significant and overall["p"] >= ALPHA_OVERALL
        verdict = "NOISE CHECK PASSED" if ok else f"NOISE CHECK FAILED (significant: {significant or 'overall'})"
    elif meta["stage"] == "screening":
        node_ratio = math.exp(np.mean([math.log(g["node_ratio"]) for g in groups]))
        if node_ratio <= MAX_SCREEN_NODES:
            verdict = f"PROMISING: {1 - node_ratio:.1%} fewer nodes; run the confirmation stage"
        elif overall["geo"] <= MIN_GAIN:
            verdict = f"PROMISING: {1 - overall['geo']:.1%} faster; run the confirmation stage"
        else:
            verdict = (
                f"DROP: nodes B/A = {node_ratio:.3f}, time B/A = {overall['geo']:.3f} "
                f"(needs at most {MAX_SCREEN_NODES} or {MIN_GAIN})"
            )
    else:
        verdict = "KEEP" if all(r[1] for r in rules[:4]) else "REJECT"
    return {"rules": [{"rule": r[0], "passed": r[1], "detail": r[2]} for r in rules], "verdict": verdict}


def analyze(folder: Path) -> dict[str, object]:
    """Compute the summary of a result folder and write summary.json and summary.md.

    Args:
        folder (Path): The result folder (with meta.json and runs.csv).

    Returns:
        dict[str, object]: The summary.
    """
    meta = json.loads((folder / "meta.json").read_text(encoding="utf-8"))
    data, problems = load_runs(folder / "runs.csv")
    problems += check_scores(data)
    rng = np.random.default_rng(RNG_SEED)
    groups = group_stats(data, rng)
    overall = overall_stats([g.pop("log_ratio") for g in groups], rng)
    summary = {**meta, "groups": groups, "overall": overall, **decide(meta, groups, overall, problems)}
    if not problems:
        summary["worst"] = worst_positions(data)
    (folder / "summary.json").write_text(json.dumps(summary, indent=2), encoding="utf-8")
    (folder / "summary.md").write_text(to_markdown(summary), encoding="utf-8")
    return summary


# ------------------------------------------------------------------- report


def fmt_p(p: float) -> str:
    """Format a p-value.

    Args:
        p (float): The p-value.

    Returns:
        str: For example ``0.012``, ``<1e-4``, or ``n/a``.
    """
    if math.isnan(p):
        return "n/a"
    return "<1e-4" if p < 1e-4 else f"{p:.2g}"


def fmt_ratio(s: dict[str, float]) -> str:
    """Format a ratio with its confidence interval.

    Args:
        s (dict[str, float]): Ratio statistics.

    Returns:
        str: For example ``0.973 [0.951, 0.996]``.
    """
    return f"{s['geo']:.3f} [{s['ci_low']:.3f}, {s['ci_high']:.3f}]"


def to_markdown(summary: dict[str, object]) -> str:
    """Render a summary as Markdown.

    Args:
        summary (dict[str, object]): The summary.

    Returns:
        str: The report.
    """
    m, builds, groups = summary["machine"], summary["builds"], summary["groups"]
    a, b = builds["A"], builds["B"]
    ref = "b_vs_ref" in groups[0]
    lines = [
        f"# {summary['stage'].capitalize()}: A = {a['name']}, B = {b['name']}",
        "",
        f"**Verdict: {summary['verdict']}**",
        "",
        f"Machine `{m['label']}`: {m['cpu']}, {m['logical_cpus']} logical CPUs, {m['os']}, "
        f"{summary['compiler']}, load before/after {m['load_before']}/{m.get('load_after')}.",
        "",
        "Times are medians over repetitions per position; B/A and B/Ref (against the reference solver) are "
        "geometric means of the per-position "
        "ratios with bootstrap 95% CIs; p from a paired Wilcoxon test, Holm-corrected across groups. "
        "Below 1 means B is faster.",
        "",
        "| Plies | n | A total [s] | B total [s] | A median [ms] | B median [ms] | B/A [95% CI] | p (Holm) "
        "| Nodes B/A | Worst 5% B/A |" + (" B/Ref [95% CI] | Ref total [s] |" if ref else ""),
        "|---:|---:|---:|---:|---:|---:|:---|---:|---:|---:|" + (":---|---:|" if ref else ""),
    ]
    for g in groups:
        s = g["b_vs_a"]
        line = (
            f"| {g['nply']} | {g['n']} | {g['total']['A']:.3f} | {g['total']['B']:.3f} | {1e3 * g['median']['A']:.3f} "
            f"| {1e3 * g['median']['B']:.3f} | {fmt_ratio(s)} | {fmt_p(s['p_holm'])} | {g['node_ratio']:.3f} "
            f"| {s['worst5']:.3f} |"
        )
        if ref:
            line += f" {fmt_ratio(g['b_vs_ref'])} | {g['total']['R']:.3f} |"
        lines.append(line)
    o = summary["overall"]
    lines += [
        f"| **all (equal weight per group)** | | | | | | **{fmt_ratio(o)}** | {fmt_p(o['p'])} (sign-flip test) "
        "| | |" + (" | |" if ref else ""),
        "",
        "## Decision rules",
        "",
    ]
    if summary["stage"] != "confirmation":
        lines += ["The rules decide only on the confirmation set; shown here for information.", ""]
    for r in summary["rules"]:
        mark = {True: "passed", False: "**failed**", None: "by hand"}[r["passed"]]
        lines.append(f"- {r['rule']}: {mark} ({r['detail']})")
    lines += [
        "",
        f"A: `{a['sha']}`{' (dirty)' if a['dirty'] else ''}; B: `{b['sha']}`{' (dirty)' if b['dirty'] else ''}.",
    ]
    lines += worst_tables(summary.get("worst", {}))
    if "harness" in summary:
        h = summary["harness"]
        lines.append(f"Benchmark harness from `{h['sha']}`{' (with uncommitted changes)' if h['dirty'] else ''}.")
    return "\n".join(lines) + "\n"


def worst_tables(worst: dict[str, list[dict[str, object]]]) -> list[str]:
    """Markdown tables of the positions where B does worst.

    Args:
        worst (dict[str, list[dict[str, object]]]): From ``worst_positions``.

    Returns:
        list[str]: Markdown lines (empty if there is nothing to list).
    """
    lines: list[str] = []
    titles = {
        "vs_ref": (
            "R",
            "Slowest against the reference solver "
            f"(B/Ref time; solves under {MIN_LISTED_SECONDS * 1000:g} ms left out)",
        ),
        "vs_a": ("A", "Most extra nodes against A (B/A nodes)"),
    }
    for name, (other, title) in titles.items():
        rows = worst.get(name)
        if not rows:
            continue
        label = "Ref" if other == "R" else "A"
        lines += [
            "",
            f"## {title}",
            "",
            f"| Plies | Moves | Score | Ratio | B nodes | {label} nodes | B [ms] | {label} [ms] |",
            "|---:|:---|---:|---:|---:|---:|---:|---:|",
        ]
        for r in rows:
            n, ms = r["nodes"], r["ms"]
            ratio = ms["B"] / ms[other] if other == "R" else n["B"] / max(n[other], 1)
            lines.append(
                f"| {r['nply']} | `{r['moves']}` | {r['score']} | {ratio:.2f} | {n['B']:,} | {n[other]:,} "
                f"| {ms['B']:.3f} | {ms[other]:.3f} |"
            )
    if lines:
        lines.append("")
    return lines


# --------------------------------------------------------------------- main


def parse_args() -> argparse.Namespace:
    """Command-line options.

    Returns:
        argparse.Namespace: The options.
    """
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("--baseline", default="v0.1.1", help="git reference of A (default: v0.1.1)")
    parser.add_argument("--candidate", default=WORKTREE, help="git reference of B, or 'worktree' (default)")
    parser.add_argument("--stage", choices=sorted(STAGES), default="screening")
    parser.add_argument("--groups", help="only these plies, for example 8,10,12")
    parser.add_argument("--count", type=int, help="override the number of positions per group")
    parser.add_argument("--no-reference", action="store_true", help="don't run the reference solver")
    parser.add_argument("--machine-label", help="name of this machine in reports (default: from OS, CPU)")
    parser.add_argument("--output-dir", type=Path, default=REPO / "bench-results")
    parser.add_argument("--analyze", type=Path, help="only recompute the summary of this result folder")
    return parser.parse_args()


def main() -> None:
    """Build, run, analyze, and print the summary."""
    args = parse_args()
    if args.analyze:
        print(to_markdown(analyze(args.analyze)))
        return
    first_seed, groups = STAGES[args.stage]
    if args.groups:
        wanted = {int(x) for x in args.groups.split(",")}
        groups = [g for g in groups if g.nply in wanted]
        if not groups:
            sys.exit(f"--groups: no ply count of the {args.stage} stage matches {args.groups}")
    if args.count:
        groups = [Group(g.nply, args.count, g.repeat) for g in groups]
    if shutil.which("cmake") is None:
        sys.exit("cmake is required (for example: uv tool install cmake)")

    builds = [resolve("A", args.baseline), resolve("B", args.candidate)]
    machine = machine_info(args.machine_label)
    stamp = datetime.now(UTC).strftime("%Y%m%d-%H%M%S")
    folder = args.output_dir / f"{stamp}_{machine['label']}_{short(builds[0])}_vs_{short(builds[1])}_{args.stage}"
    folder.mkdir(parents=True)
    work = args.output_dir / ".work"
    work.mkdir(exist_ok=True)

    for b in builds:
        print(f"Building {b.role} = {short(b)} ...", flush=True)
        b.src = prepare_sources(b, work)
        b.exe = compile_build(b, work, folder / f"build-{b.role}.log")
    compiler = json.loads(run([str(builds[1].exe), "--info"]).stdout)

    print(f"Running {sum(g.count for g in groups)} positions per build in {folder}", flush=True)
    run_benchmark(builds, groups, first_seed, not args.no_reference, folder)
    machine["load_after"] = load_average()
    meta = {
        "stage": args.stage,
        "first_seed": first_seed,
        "warmup_seconds": WARMUP_SECONDS,
        "positions": [asdict(g) for g in groups],
        "machine": machine,
        "compiler": compiler["compiler"],
        "compiler_info": compiler,
        "builds": {b.role: {"ref": b.ref, "sha": b.sha, "dirty": b.dirty, "name": short(b)} for b in builds},
        "harness": {
            "sha": git("rev-parse", "HEAD"),
            "dirty": bool(git("status", "--porcelain", "--", "bench", "scripts", "thirdParty/connect4")),
        },
        "date": stamp,
    }
    (folder / "meta.json").write_text(json.dumps(meta, indent=2), encoding="utf-8")
    print(to_markdown(analyze(folder)))


if __name__ == "__main__":
    main()
