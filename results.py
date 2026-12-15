"""Recompute the summary tables with Python 3.9+ and its standard library."""
from collections import defaultdict
import csv
from pathlib import Path
from statistics import mean, median

ROOT = Path(__file__).resolve().parent


def rows(filename):
    with (ROOT / filename).open(encoding="utf-8", newline="") as stream:
        return list(csv.DictReader(stream))


def capacitance():
    groups = defaultdict(list)
    for row in rows("sensing/measurements.csv"):
        groups[float(row["reference_pf"])].append(float(row["reading_pf"]))
    print("Reference (pF)   n   Mean (pF)   Relative bias")
    for reference, readings in sorted(groups.items()):
        average = mean(readings)
        bias = (average - reference) / reference
        print(f"{reference:14.2f} {len(readings):3d} {average:11.3f} {bias:+14.2%}")


def latency():
    tests = rows("dispatch/latency.csv")
    baseline = [int(test["before_ms"]) for test in tests]
    revised = [int(test["after_ms"]) for test in tests]
    improvement = 1 - median(revised) / median(baseline)
    print(f"Median latency: {median(baseline)} ms to {median(revised)} ms ({improvement:.1%} reduction)")
    for name, times in [("Before", baseline), ("After", revised)]:
        passed = sum(ms <= 1000 for ms in times)
        print(f"{name}: {passed}/{len(times)} within 1 second, max {max(times)} ms")


if __name__ == "__main__":
    capacitance()
    latency()
