"""Contraste analitico independiente; NO es prueba de paridad R ejecutada."""
import csv
import math
from pathlib import Path

rows = list(csv.DictReader(Path("build/pt_f1_c.csv").open(newline="")))
assert len(rows) == 2
mu = [(2.0, 1.0), (7.0, 5.0)]
d = [math.dist((2.5, 1.5), center) for center in mu]
weights = [math.exp(-v) for v in d]
for i, row in enumerate(rows):
    assert int(row["class_id"]) == (11, 22)[i]
    assert int(row["n"]) == 2
    for name, expected in (("mu_1", mu[i][0]), ("mu_2", mu[i][1]),
                           ("distance", d[i]), ("score", -d[i]),
                           ("normalized_score", weights[i] / sum(weights))):
        assert math.isclose(float(row[name]), expected, abs_tol=1e-12,
                            rel_tol=1e-12), (name, row[name], expected)
    assert int(row["predicted_class_id"]) == 11
    assert int(row["tie"]) == 0
print("PT-F1 independent analytic check PASS: rows=2, abs_rel=1e-12")
