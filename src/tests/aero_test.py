import csv
import math
import pathlib
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory(prefix="kin-aero-") as root:
    datasets = []
    for speed in [20, 40]:
        out = pathlib.Path(root) / str(speed)
        subprocess.run([sys.argv[1], "--aero", str(out), str(speed), "2", "101325", "20"], check=True)
        with (out / "aero.csv").open() as f:
            rows = {int(r["angle_deg"]): r for r in csv.DictReader(f)}
        assert len(rows) == 61
        for row in rows.values():
            assert all(math.isfinite(float(x)) for x in row.values())
            assert float(row["drag_N"]) >= 0
            rho = float(row["density_kg_m3"])
            q = .5 * rho * speed**2 * 2
            assert abs(float(row["lift_N"]) - q * float(row["cl"])) < max(.02, q*.00002)
        datasets.append(rows)
    for angle in [-20, 0, 10, 25]:
        a, b = [float(rows[angle]["drag_N"]) for rows in datasets]
        assert abs(b - 4*a) < max(.02, b*.0001), (angle, a, b)
