"""Render Catch2, LLVM and Mull results as GitHub job summaries."""

from collections import Counter
import json
import os
from pathlib import Path
import sys
import xml.etree.ElementTree as ET


def tests(job):
    print(f"### Tests · {job}")
    print("| Suite | Passed | Failed | Skipped | Assertions |")
    print("|:------|-------:|-------:|--------:|-----------:|")
    for suite in ("unit", "properties"):
        report = Path(f"{suite}.xml")
        if not report.exists():
            continue
        root = ET.parse(report).getroot()
        cases = root.find("OverallResultsCases").attrib
        checks = root.find("OverallResults").attrib
        assertions = sum(int(checks[key]) for key in ("successes", "failures", "expectedFailures"))
        print(f"| {suite} | {cases['successes']} | {cases['failures']} | "
              f"{cases['skips']} | {assertions:,} |")

    if job != "coverage":
        print(f"\nReplay property inputs with `--seed {os.environ['SEED']} --iterations 1024`.")


def coverage():
    print("\n### LLVM coverage")
    print("| Source | Regions | Functions | Instantiations | Lines | Branches | MC/DC |")
    print("|:-------|--------:|----------:|---------------:|------:|---------:|------:|")
    for line in Path("coverage.txt").read_text().splitlines():
        # llvm-cov report lists total, missed and percent for each metric.
        columns = line.split()
        if columns and (columns[0].endswith(".cpp") or columns[0] == "TOTAL"):
            print("|", Path(columns[0]).name, "|", " | ".join(columns[3::3]), "|")


def mutations():
    report, = Path("reports").glob("*.json")
    files = json.loads(report.read_text(encoding="utf-8"))["files"]
    total = Counter()
    print("### Mull · 90% minimum")
    print("| Source | Killed | Survived | Timeout | Total | Score |")
    print("|:-------|-------:|---------:|--------:|------:|------:|")

    def row(name, counts):
        size = sum(counts.values())
        detected = counts["Killed"] + counts["Timeout"]
        score = f"{detected / size:.2%}" if size else "—"
        print(f"| {name} | {counts['Killed']} | {counts['Survived']} | "
              f"{counts['Timeout']} | {size} | {score} |")

    for path, data in sorted(files.items()):
        counts = Counter(m["status"] for m in data["mutants"])
        total.update(counts)
        row(Path(path).name, counts)
    row("TOTAL", total)


if __name__ == "__main__":
    job = sys.argv[1]
    if job == "mutations":
        mutations()
    else:
        tests(job)
        if Path("coverage.txt").exists():
            coverage()
