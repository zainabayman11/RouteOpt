"""Peak process memory (RSS) of Held-Karp, one fresh process per case (H3, separate metric).

Usage: python3 scripts/rss.py   ->  results/rss.csv
"""
import csv
import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SIZES = [15, 18, 20, 22, 23]
SEEDS = range(612, 622)

with open(ROOT / "results" / "rss.csv", "w", newline="") as f:
    w = csv.writer(f)
    w.writerow(["algorithm", "family", "n", "seed", "peak_rss_bytes", "aux_bytes", "status"])
    for n in SIZES:
        for seed in SEEDS:
            out = subprocess.run([str(ROOT / "build" / "routeopt"), "run", "heldkarp", "uniform", str(n), str(seed)],
                                 capture_output=True, text=True).stdout
            r = json.loads(out)
            if "error" in r:
                w.writerow(["heldkarp", "uniform", n, seed, "", "", "unsupported"])
            else:
                w.writerow(["heldkarp", "uniform", n, seed, r["peak_rss_bytes"], r["aux_bytes"], "ok"])
        print("rss n =", n, "done")
