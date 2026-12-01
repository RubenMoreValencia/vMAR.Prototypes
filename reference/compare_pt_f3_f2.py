#!/usr/bin/env python3
"""Independent PT-F3-F2 R versus C23 decision-and-recalibration parity."""
import csv
import math
import sys
from pathlib import Path

FIELDS = (
    "revision", "case_id", "predicted_class_id", "best_score", "margin",
    "winning_distance", "winning_radius", "score_floor", "margin_floor",
    "correct_calibration_rows", "decision", "reason", "calibration_revision",
)
INTEGER = {
    "revision", "case_id", "predicted_class_id", "correct_calibration_rows",
    "decision", "reason", "calibration_revision",
}


def load(path):
    with Path(path).open(newline="", encoding="utf-8-sig") as stream:
        rows = csv.DictReader(stream)
        if tuple(rows.fieldnames or ()) != FIELDS:
            raise ValueError(f"CSV columns differ: {path}: {rows.fieldnames}")
        return list(rows)


def parity(r_csv, c_csv):
    r, c = load(r_csv), load(c_csv)
    if not r or len(r) != len(c):
        raise AssertionError(f"row count R={len(r)} C={len(c)}")
    for index, (a, b) in enumerate(zip(r, c), 1):
        for key in FIELDS:
            if key in INTEGER:
                if int(a[key]) != int(b[key]):
                    raise AssertionError(f"row {index}, {key}: R={a[key]} C={b[key]}")
            else:
                va, vb = float(a[key]), float(b[key])
                if not math.isfinite(va) or not math.isfinite(vb) or not math.isclose(
                    va, vb, abs_tol=1e-12, rel_tol=1e-12
                ):
                    raise AssertionError(f"row {index}, {key}: R={va} C={vb}")
    print(f"PT-F3-F2 independent R-C23 recalibration parity PASS: rows={len(r)}, abs_rel=1e-12")


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit("Usage: python3 reference/compare_pt_f3_f2.py R.csv C.csv")
    try:
        parity(sys.argv[1], sys.argv[2])
    except (ValueError, AssertionError, OSError) as err:
        sys.exit(f"PT-F3-F2 parity FAIL: {err}")
