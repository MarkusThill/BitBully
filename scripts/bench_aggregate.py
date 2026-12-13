"""Merge benchmark results from several machines into one Markdown report.

Reads the ``summary.json`` of every result folder written by
``scripts/bench_compare.py``: folders, zip files, or folders that contain them
(for example the output of ``gh run download <run-id>``). Results are grouped by
comparison (stage, A, B); each machine gets its own column. Ratios are always
computed within one machine and run, never across machines.

The decision is made on the pooled machines: for every position, the B/A ratios
of all deciding machines are averaged (geometric mean), and the decision rules of
``bench_compare.py`` are applied to these averages. Disturbances on one machine
shrink that way, while a real slowdown, which shows on all of them, stays.

Example::

    uv run --group bench python scripts/bench_aggregate.py bench-results/ downloaded-artifacts/ laptop-results.zip
"""

from __future__ import annotations

import argparse
import json
import math
import sys
import zipfile
from pathlib import Path

import numpy as np
from bench_compare import (
    RNG_SEED,
    decide,
    holm,
    overall_stats,
    ratio_stats,
    significant_plies,
    slower_plies,
)

# Machines shown in the report, but not used to decide whether a change is kept:
# the macOS runner is too noisy to see a slowdown of 2% per ply count.
INFO_ONLY = {"gh-macos-15-arm64"}


def find_summaries(paths: list[Path]) -> list[dict[str, object]]:
    """Load every summary.json below the given paths (zip files included).

    Args:
        paths (list[Path]): Result folders, zip files, or folders containing them.

    Returns:
        list[dict[str, object]]: The summaries.
    """
    summaries = []
    for path in paths:
        files = [path] if path.is_file() else sorted(path.rglob("*"))
        for f in files:
            if f.name == "summary.json":
                summaries.append(json.loads(f.read_text(encoding="utf-8")))
            elif f.suffix == ".zip":
                with zipfile.ZipFile(f) as z:
                    summaries += [json.loads(z.read(n)) for n in z.namelist() if n.endswith("summary.json")]
    return summaries


def cell(stats: dict[str, float] | None, p_key: str = "p_holm", alpha: float = 0.05) -> str:
    """One table cell: ratio, CI, and a star if significant.

    Args:
        stats (dict[str, float] | None): Ratio statistics, or ``None`` if missing.
        p_key (str): Which p-value decides the star.
        alpha (float): Significance level for the star.

    Returns:
        str: For example ``0.973 [0.951, 0.996]*``.
    """
    if stats is None or math.isnan(stats["geo"]):
        return "n/a"
    p = stats.get(p_key, float("nan"))
    star = "*" if not math.isnan(p) and p < alpha else ""
    return f"{stats['geo']:.3f} [{stats['ci_low']:.3f}, {stats['ci_high']:.3f}]{star}"


def time_cell(group: dict[str, object] | None, key: str, scale: float) -> str:
    """One table cell with the times of A, B and (if measured) the reference solver.

    Args:
        group (dict[str, object] | None): Results of one ply group, or ``None`` if missing.
        key (str): ``median`` or ``total``.
        scale (float): Factor from seconds to the unit of the table.

    Returns:
        str: For example ``29.764 / 29.879 / 35.998``.
    """
    if group is None:
        return "n/a"
    return " / ".join(f"{scale * group[key][x]:.3f}" for x in "ABR" if x in group[key])


def pool(runs: list[dict[str, object]]) -> dict[str, object]:
    """Average the B/A ratios of every position over the runs and apply the decision rules.

    Args:
        runs (list[dict[str, object]]): Summaries of the same comparison, from the deciding machines.

    Returns:
        dict[str, object]: ``groups``, ``overall``, ``rules`` and ``verdict``, as in a
            summary of ``bench_compare.py``, but without times.
    """
    rng = np.random.default_rng(RNG_SEED)
    groups, log_ratios = [], []
    for nply in sorted({g["nply"] for r in runs for g in r["groups"]}):
        same_ply = [g for r in runs for g in r["groups"] if g["nply"] == nply]
        seeds = sorted({seed for g in same_ply for seed in g["log_ratio"]})
        # A position near the limit for very quick ones may be missing on some machines.
        means = [np.mean([g["log_ratio"][seed] for g in same_ply if seed in g["log_ratio"]]) for seed in seeds]
        log_ratios.append(np.array(means))
        # Node counts are the same on every machine.
        node_ratio = same_ply[0]["node_ratio"]
        groups.append({"nply": nply, "node_ratio": node_ratio, "b_vs_a": ratio_stats(log_ratios[-1], rng)})
    for g, p in zip(groups, holm([g["b_vs_a"]["p"] for g in groups]), strict=True):
        g["b_vs_a"]["p_holm"] = p
    overall = overall_stats(log_ratios, rng)
    problems = [f"see {r['machine']['label']}" for r in runs if not r["rules"][0]["passed"]]
    return {"groups": groups, "overall": overall, **decide(runs[0], groups, overall, problems)}


def veto(run: dict[str, object]) -> str:
    """Why a single machine rejects the change, whatever the pooled result says.

    Args:
        run (dict[str, object]): Summary of one deciding machine.

    Returns:
        str: The reason, or an empty string.
    """
    if not run["rules"][0]["passed"]:
        return "scores or positions differ"
    if run["verdict"].startswith("NOISE CHECK"):
        plies = significant_plies(run["groups"])
        return f"significant difference at {plies} plies" if plies else ""
    plies = slower_plies(run["groups"]) if run["stage"] == "confirmation" else []
    return f"significantly slower at {plies} plies" if plies else ""


def final_verdict(pooled: dict[str, object], runs: list[dict[str, object]]) -> str:
    """The pooled verdict, unless a machine vetoes it.

    Args:
        pooled (dict[str, object]): Result of ``pool``.
        runs (list[dict[str, object]]): Summaries of the deciding machines.

    Returns:
        str: The verdict, with the vetoes if there are any.
    """
    vetoes = [f"{r['machine']['label']}: {reason}" for r in runs if (reason := veto(r))]
    if not vetoes:
        return pooled["verdict"]
    failed = "NOISE CHECK FAILED" if pooled["verdict"].startswith("NOISE CHECK") else "REJECT"
    return f"{failed} (veto by {'; '.join(vetoes)})"


def decision(pooled: dict[str, object], runs: list[dict[str, object]]) -> list[str]:
    """The verdict of the pooled machines, with the pooled ratios and rules behind it.

    Args:
        pooled (dict[str, object]): Result of ``pool``.
        runs (list[dict[str, object]]): Summaries of the deciding machines.

    Returns:
        list[str]: Markdown lines.
    """
    lines = [
        f"**Verdict: {final_verdict(pooled, runs)}**",
        "",
        f"Pooled over {len(runs)} runs ({', '.join(r['machine']['label'] for r in runs)}): the B/A ratio of every "
        "position is averaged over the machines.",
        "",
        "| Plies | Pooled B/A | Nodes B/A |",
        "|---:|:---|---:|",
    ]
    lines += [f"| {g['nply']} | {cell(g['b_vs_a'])} | {g['node_ratio']:.3f} |" for g in pooled["groups"]]
    lines += [f"| **all** | {cell(pooled['overall'], 'p_margin', 0.01)} | |", ""]
    if runs[0]["stage"] != "confirmation":
        lines += ["The rules decide only on the confirmation set; shown here for information.", ""]
    for r in pooled["rules"]:
        mark = {True: "passed", False: "**failed**", None: "by hand"}[r["passed"]]
        lines.append(f"- {r['rule']}: {mark} ({r['detail']})")
    return [*lines, ""]


def comparison_report(runs: list[dict[str, object]]) -> list[str]:
    """Tables for one comparison: B/A, B/Ref and times per ply group and machine.

    Args:
        runs (list[dict[str, object]]): Summaries of the same comparison.

    Returns:
        list[str]: Markdown lines.
    """
    first = runs[0]
    a, b = first["builds"]["A"], first["builds"]["B"]
    labels = [f"`{r['machine']['label']}` ({r['date']})" for r in runs]
    plies = sorted({g["nply"] for r in runs for g in r["groups"]})
    by_ply = [{g["nply"]: g for g in r["groups"]} for r in runs]
    header = "| Plies | " + " | ".join(labels) + " |"
    rule = "|---:|" + ":---|" * len(runs)
    deciding = [r for r in runs if r["machine"]["label"] not in INFO_ONLY]
    pooled = pool(deciding) if deciding else None
    lines = [f"## {first['stage'].capitalize()}: A = {a['name']}, B = {b['name']}", ""]
    lines += decision(pooled, deciding) if pooled else ["**No verdict: no deciding machine.**", ""]
    for title, key in (
        ("B/A (below 1: B faster)", "b_vs_a"),
        ("B/Ref (below 1: B faster than the reference solver)", "b_vs_ref"),
    ):
        if not any(key in g for r in runs for g in r["groups"]):
            continue
        lines += [f"### {title}", "", header, rule]
        lines += [f"| {n} | " + " | ".join(cell(m.get(n, {}).get(key)) for m in by_ply) + " |" for n in plies]
        if key == "b_vs_a":
            lines.append("| **all** | " + " | ".join(cell(r["overall"], "p_margin", 0.01) for r in runs) + " |")
        lines.append("")
    names = "A / B / reference solver" if any("R" in g["median"] for r in runs for g in r["groups"]) else "A / B"
    for title, key, scale in (
        ("Median time per position [ms]", "median", 1e3),
        ("Total time of all positions [s]", "total", 1.0),
    ):
        lines += [f"### {title}: {names}", "", header, rule]
        lines += [f"| {n} | " + " | ".join(time_cell(m.get(n), key, scale) for m in by_ply) + " |" for n in plies]
        lines.append("")
    lines += [
        "### Machines",
        "",
        "| Machine | CPU | Compiler | Pooled | Veto | Verdict on its own |",
        "|:---|:---|:---|:---|:---|:---|",
    ]
    for label, r in zip(labels, runs, strict=True):
        decides = r["machine"]["label"] not in INFO_ONLY
        lines.append(
            f"| {label} | {r['machine']['cpu']} | {r['compiler']} | {'yes' if decides else 'no, information only'} "
            f"| {(veto(r) or 'none') if decides else 'n/a'} | {r['verdict']} |"
        )
    return [*lines, ""]


def main() -> None:
    """Print (or write) the merged report."""
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("paths", nargs="+", type=Path)
    parser.add_argument("--output", type=Path, help="write the report to this file instead of printing it")
    args = parser.parse_args()

    comparisons: dict[tuple[str, str, str], list[dict[str, object]]] = {}
    for s in find_summaries(args.paths):
        if "log_ratio" not in s["groups"][0]:
            sys.exit(
                f"The results of {s['machine']['label']} ({s['date']}) are from an older version: "
                "update the folder with bench_compare.py --analyze first."
            )
        key = (s["stage"], s["builds"]["A"]["name"], s["builds"]["B"]["name"])
        comparisons.setdefault(key, []).append(s)
    lines = [
        "# Benchmark results",
        "",
        "Geometric means of per-position time ratios with bootstrap 95% CIs; * = significantly more than "
        "1% apart (Holm-corrected Wilcoxon p < 0.05 per group; sign-flip test p < 0.01 for **all**).",
        "",
    ]
    for runs in comparisons.values():
        lines += comparison_report(sorted(runs, key=lambda r: r["machine"]["label"]))
    if not comparisons:
        lines.append("No results found.")
    report = "\n".join(lines)
    if args.output:
        args.output.write_text(report, encoding="utf-8")
    else:
        print(report)


if __name__ == "__main__":
    main()
