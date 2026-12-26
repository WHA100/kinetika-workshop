import csv
import math
import pathlib
import subprocess
import sys
import tempfile

with tempfile.TemporaryDirectory(prefix="kin-rig-") as root:
    for height, mass in [(1, 1), (10, 10), (120, 100)]:
        out = pathlib.Path(root) / str(height)
        subprocess.run([sys.argv[1], "--rig", str(out), str(height), str(mass)], check=True)
        with (out / "rig-result.csv").open() as f:
            row = next(csv.DictReader(f))
        observed = float(row["impact_s"])
        ideal = math.sqrt(2 * height / 9.81)
        assert abs(observed - ideal) < .025, (height, observed, ideal)
        assert int(row["pass"]) == 1
        with (out / "rig.csv").open() as f:
            samples = list(csv.DictReader(f))
        assert len(samples) > 2
        assert float(samples[-1]["height_m"]) <= .0011
        assert float(samples[1]["velocity_mps"]) < 0
