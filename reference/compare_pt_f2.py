#!/usr/bin/env python3
"""PT-F2 independent CSV parity. Usage: python3 reference/compare_pt_f2.py R.csv C.csv"""
import csv
import math
import sys
from pathlib import Path

KEYS = (
    "case_id", "predicted_class_id", "best_score", "margin",
    "winning_distance", "winning_radius", "score_floor", "margin_floor",
    "correct_calibration_rows", "decision", "reason",
)
INTEGER = {"case_id", "predicted_class_id", "correct_calibration_rows", "decision", "reason"}


def read_csv(path):
    with Path(path).open(newline="", encoding="utf-8-sig") as handle:
        reader = csv.DictReader(handle)
        if tuple(reader.fieldnames or ()) != KEYS:
            raise ValueError(f"Unexpected CSV schema: {path}: {reader.fieldnames}")
        return list(reader)


def compare(left, right):
    a, b = read_csv(left), read_csv(right)
    if not a or len(a) != len(b):
        raise AssertionError(f"Row count mismatch: R={len(a)} C={len(b)}")
    for rowno, (ra, rb) in enumerate(zip(a, b), 1):
        for key in KEYS:
            if key in INTEGER:
                if int(ra[key]) != int(rb[key]):
                    raise AssertionError(f"Row {rowno} {key}: R={ra[key]} C={rb[key]}")
            else:
                x, y = float(ra[key]), float(rb[key])
                if not math.isfinite(x) or not math.isfinite(y) or not math.isclose(
                    x, y, abs_tol=1e-12, rel_tol=1e-12
                ):
                    raise AssertionError(f"Row {rowno} {key}: R={x} C={y}")
    print(f"PT-F2 independent R-C23 parity PASS: rows={len(a)}, numeric_abs_rel=1e-12")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: python3 reference/compare_pt_f2.py R.csv C.csv")
    try:
        compare(sys.argv[1], sys.argv[2])
    except (AssertionError, ValueError, OSError) as exc:
        sys.exit(f"PT-F2 parity FAIL: {exc}")
