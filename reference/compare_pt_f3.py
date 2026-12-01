#!/usr/bin/env python3
"""Independent PT-F3-F1 R-refit vs incremental C23 CSV comparator."""
import csv
import math
import sys
from pathlib import Path

FIELDS = (
    "step", "class_id", "n", "mu_1", "mu_2", "query_id", "distance",
    "score", "normalized_score", "predicted_class_id", "tie", "revision",
    "calibration_state",
)
INTEGERS = {"step", "class_id", "n", "query_id", "predicted_class_id",
            "tie", "revision", "calibration_state"}


def load(path):
    with Path(path).open(newline="", encoding="utf-8-sig") as stream:
        reader = csv.DictReader(stream)
        if tuple(reader.fieldnames or ()) != FIELDS:
            raise ValueError(f"unexpected columns in {path}: {reader.fieldnames}")
        return list(reader)


def compare(reference, incremental):
    a, b = load(reference), load(incremental)
    if not a or len(a) != len(b):
        raise AssertionError(f"row count R={len(a)} C={len(b)}")
    for row, (x, y) in enumerate(zip(a, b), 1):
        for key in FIELDS:
            if key in INTEGERS:
                if int(x[key]) != int(y[key]):
                    raise AssertionError(f"row={row} {key} R={x[key]} C={y[key]}")
            else:
                vx, vy = float(x[key]), float(y[key])
                if not (math.isfinite(vx) and math.isfinite(vy) and
                        math.isclose(vx, vy, abs_tol=1e-12, rel_tol=1e-12)):
                    raise AssertionError(f"row={row} {key} R={vx} C={vy}")
    print(f"PT-F3-F1 independent R-refit C23-incremental parity PASS: rows={len(a)}, abs_rel=1e-12")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: python3 reference/compare_pt_f3.py R.csv C.csv")
    try:
        compare(sys.argv[1], sys.argv[2])
    except (ValueError, AssertionError, OSError) as exc:
        sys.exit(f"PT-F3-F1 parity FAIL: {exc}")
