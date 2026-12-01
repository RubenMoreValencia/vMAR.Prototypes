"""Compara las salidas CSV independientes de R y C23, sin crear un oráculo."""
import csv
import math
import sys
from pathlib import Path


def rows(path):
    with Path(path).open(newline="", encoding="utf-8-sig") as stream:
        return list(csv.DictReader(stream))


def main():
    if len(sys.argv) != 3:
        raise SystemExit("Uso: python reference/compare_pt_f1.py R.csv C.csv")
    ra, cb = rows(sys.argv[1]), rows(sys.argv[2])
    if len(ra) != len(cb) or not ra:
        raise AssertionError(f"Diferente numero de filas: R={len(ra)} C={len(cb)}")
    discrete = ["class_id", "n", "predicted_class_id", "tie"]
    numeric = ["mu_1", "mu_2", "distance", "score", "normalized_score"]
    for i, (r, c) in enumerate(zip(ra, cb), 1):
        for name in discrete:
            if int(r[name]) != int(c[name]):
                raise AssertionError(f"Fila {i}: {name} R={r[name]} C={c[name]}")
        for name in numeric:
            rv, cv = float(r[name]), float(c[name])
            if not math.isfinite(rv) or not math.isfinite(cv):
                raise AssertionError(f"Fila {i}: {name} no finito")
            if not math.isclose(rv, cv, rel_tol=1e-12, abs_tol=1e-12):
                raise AssertionError(f"Fila {i}: {name} R={rv} C={cv}")
    print(f"PT-F1 independent R-C23 parity PASS: rows={len(ra)}, numeric_abs_rel=1e-12")


if __name__ == "__main__":
    main()
