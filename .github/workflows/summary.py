"""Render Catch2 and LLVM results as GitHub job summaries."""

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


if __name__ == "__main__":
    tests(sys.argv[1])
    if Path("coverage.txt").exists():
        coverage()
