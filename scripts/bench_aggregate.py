"""Merge benchmark results from several machines into one Markdown report.

Reads the ``summary.json`` of every result folder written by
``scripts/bench_compare.py``: folders, zip files, or folders that contain them
(for example the output of ``gh run download <run-id>``). Results are grouped by
comparison (stage, A, B); each machine gets its own column. Ratios are always
computed within one machine and run, never across machines.

Example::

    uv run python scripts/bench_aggregate.py bench-results/ downloaded-artifacts/ laptop-results.zip
"""

from __future__ import annotations

import argparse
import json
import math
import zipfile
from pathlib import Path

# Machines shown in the report, but not used to decide whether a change is kept:
# the macOS runner is too noisy to see a slowdown of 2% per ply count.
INFO_ONLY = {"gh-macos-15-arm64"}

# Verdicts of bench_compare.py (without their details), worst first.
VERDICTS = (
    "REJECT",
    "NOISE CHECK FAILED",
    "NO VERDICT",
    "DROP",
    "PROMISING",
    "KEEP",
    "NOISE CHECK PASSED",
)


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


def combined_verdict(runs: list[dict[str, object]]) -> str:
    """The worst verdict of all deciding machines: a change must pass on every one of them.

    Args:
        runs (list[dict[str, object]]): Summaries of the same comparison.

    Returns:
        str: For example ``REJECT (gh-windows-x64)``, naming the machines with that verdict.
    """
    deciding = [r for r in runs if r["machine"]["label"] not in INFO_ONLY]
    for verdict in VERDICTS:
        labels = [r["machine"]["label"] for r in deciding if r["verdict"].startswith(verdict)]
        if labels:
            return verdict if len(labels) == len(deciding) else f"{verdict} ({', '.join(labels)})"
    return "none (no deciding machine)"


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
    lines = [f"## {first['stage'].capitalize()}: A = {a['name']}, B = {b['name']}", ""]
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
        "### Verdicts",
        "",
        f"**Combined: {combined_verdict(runs)}**",
        "",
        "| Machine | CPU | Compiler | Decides | Verdict |",
        "|:---|:---|:---|:---|:---|",
    ]
    lines += [
        f"| {lab} | {r['machine']['cpu']} | {r['compiler']} "
        f"| {'no' if r['machine']['label'] in INFO_ONLY else 'yes'} | {r['verdict']} |"
        for lab, r in zip(labels, runs, strict=True)
    ]
    return [*lines, ""]


def main() -> None:
    """Print (or write) the merged report."""
    parser = argparse.ArgumentParser(description=__doc__.split("\n", 1)[0])
    parser.add_argument("paths", nargs="+", type=Path)
    parser.add_argument("--output", type=Path, help="write the report to this file instead of printing it")
    args = parser.parse_args()

    comparisons: dict[tuple[str, str, str], list[dict[str, object]]] = {}
    for s in find_summaries(args.paths):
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
