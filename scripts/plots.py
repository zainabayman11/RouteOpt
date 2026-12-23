"""Draw the experiment figures from the raw CSV files.

Usage: python3 scripts/plots.py   ->  plots/*.png and plots/figures.pdf
Needs matplotlib.
"""
import csv
import statistics as st
from collections import defaultdict
from pathlib import Path

import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.backends.backend_pdf import PdfPages

ROOT = Path(__file__).resolve().parent.parent
RES, OUT = ROOT / "results", ROOT / "plots"
OUT.mkdir(exist_ok=True)

ALGS = ["bruteforce", "heldkarp", "doubletree", "nearest"]
NAME = {"bruteforce": "Brute force", "heldkarp": "Held–Karp", "doubletree": "MST double-tree", "nearest": "Nearest neighbour"}
COLOR = {"bruteforce": "#257de0", "heldkarp": "#f47230", "doubletree": "#00b894", "nearest": "#6a4ce2"}
MARK = {"bruteforce": "o", "heldkarp": "s", "doubletree": "^", "nearest": "D"}
FAMILIES = ["uniform", "clustered", "grid", "nonmetric"]
FCOLOR = {"uniform": "#257de0", "clustered": "#f47230", "grid": "#00b894", "nonmetric": "#ec4647"}
TEXT, GRID = "#191919", "#dddddd"

plt.rcParams.update({"font.size": 10, "axes.edgecolor": "#999999", "axes.labelcolor": TEXT,
                     "xtick.color": "#555555", "ytick.color": "#555555", "axes.grid": True,
                     "grid.color": GRID, "grid.linewidth": 0.6, "axes.spines.top": False,
                     "axes.spines.right": False, "lines.linewidth": 2, "lines.markersize": 6,
                     "legend.frameon": False, "figure.dpi": 150})


def read(name):
    with open(RES / name) as f:
        return list(csv.DictReader(f))


def quart(xs):
    q = st.quantiles(xs, n=4, method="inclusive") if len(xs) > 1 else [xs[0]] * 3
    return q[0], st.median(xs), q[2]


figures = []


def save(fig, name):
    fig.tight_layout()
    fig.savefig(OUT / f"{name}.png")
    figures.append(fig)


def end_label(ax, x, y, text, color):
    ax.annotate(text, (x, y), xytext=(6, 0), textcoords="offset points", va="center", fontsize=9, color=TEXT)


# --- runtime and memory vs n ------------------------------------------------
rt = [r for r in read("runtime.csv") if r["status"] == "ok"]
t, m = defaultdict(list), defaultdict(list)
for r in rt:
    t[(r["algorithm"], int(r["n"]))].append(int(r["ns_per_call"]) / 1e6)
    m[(r["algorithm"], int(r["n"]))].append(int(r["aux_bytes"]))

for data, name, ylabel, title in [(t, "runtime", "median time per call (ms, log scale)", "Runtime vs number of cities (Uniform)"),
                                  (m, "memory", "accounted auxiliary memory (bytes, log scale)", "Auxiliary memory vs number of cities (Uniform)")]:
    fig, ax = plt.subplots(figsize=(7.5, 4.6))
    for alg in ALGS:
        ns = sorted(n for a, n in data if a == alg)
        q = [quart(data[(alg, n)]) for n in ns]
        ax.plot(ns, [x[1] for x in q], marker=MARK[alg], color=COLOR[alg], label=NAME[alg])
        if name == "runtime":
            ax.fill_between(ns, [x[0] for x in q], [x[2] for x in q], color=COLOR[alg], alpha=0.18, linewidth=0)
        end_label(ax, ns[-1], q[-1][1], NAME[alg], COLOR[alg])
    ax.set_xscale("log")
    ax.set_yscale("log")
    ax.set_xlabel("number of cities n (log scale)")
    ax.set_ylabel(ylabel)
    ax.set_title(title, loc="left", color=TEXT)
    ax.set_xlim(3.5, 6000)
    if name == "runtime":
        ax.text(0.99, 0.02, "band = IQR over 10 instances × 5 repetitions; Held–Karp n = 23 unsupported (1 GiB cap)",
                transform=ax.transAxes, ha="right", fontsize=7.5, color="#666666")
    save(fig, name)

# --- exact algorithms only, linear n ------------------------------------------
fig, ax = plt.subplots(figsize=(7.5, 4.2))
for alg in ["bruteforce", "heldkarp"]:
    ns = sorted(n for a, n in t if a == alg)
    ax.plot(ns, [st.median(t[(alg, n)]) for n in ns], marker=MARK[alg], color=COLOR[alg], label=NAME[alg])
    end_label(ax, ns[-1], st.median(t[(alg, ns[-1])]), NAME[alg], COLOR[alg])
ax.set_yscale("log")
ax.set_xlabel("number of cities n")
ax.set_ylabel("median time per call (ms, log scale)")
ax.set_title("Exact algorithms: factorial vs exponential growth", loc="left", color=TEXT)
ax.set_xlim(3, 25.5)
save(fig, "runtime_exact")

# --- quality at n = 10 by family (H5) -------------------------------------------
q = read("quality.csv")
ratio = defaultdict(list)
for r in q:
    if r["algorithm"] in ("doubletree", "nearest"):
        ratio[(r["family"], int(r["n"]), r["algorithm"])].append(int(r["cost"]) / int(r["opt"]))

fig, axes = plt.subplots(1, 2, figsize=(8.5, 4), sharey=True)
for ax, alg in zip(axes, ["doubletree", "nearest"]):
    data = [ratio[(f, 10, alg)] for f in FAMILIES]
    bp = ax.boxplot(data, widths=0.5, patch_artist=True, medianprops={"color": TEXT, "linewidth": 2})
    for patch in bp["boxes"]:
        patch.set_facecolor(COLOR[alg])
        patch.set_alpha(0.35)
        patch.set_edgecolor(COLOR[alg])
    ax.set_xticks(range(1, 5))
    ax.set_xticklabels(FAMILIES)
    ax.axhline(1, color="#666666", linewidth=1, linestyle="--")
    ax.set_title(NAME[alg], loc="left", color=TEXT)
axes[0].axhline(2, color="#ec4647", linewidth=1, linestyle=":")
axes[0].text(0.55, 2.01, "2·OPT bound (metric only)", fontsize=7.5, va="bottom", ha="left", color="#666666")
axes[0].set_ylabel("cost / OPT  (1 = optimal)")
fig.suptitle("Solution quality at n = 10 by input family (10 instances each)", x=0.01, ha="left", color=TEXT)
save(fig, "quality_n10")

# --- quality vs n by family ------------------------------------------------------
fig, axes = plt.subplots(1, 2, figsize=(8.5, 4), sharey=True)
for ax, alg in zip(axes, ["doubletree", "nearest"]):
    for fam in FAMILIES:
        ns = [4, 6, 8, 10, 12]
        ax.plot(ns, [st.median(ratio[(fam, n, alg)]) for n in ns], marker="o", color=FCOLOR[fam], label=fam)
    ax.set_title(NAME[alg], loc="left", color=TEXT)
    ax.set_xlabel("number of cities n")
    ax.set_xticks([4, 6, 8, 10, 12])
axes[0].set_ylabel("median cost / OPT")
axes[1].legend(loc="upper left")
fig.suptitle("Median cost / OPT vs n, per family", x=0.01, ha="left", color=TEXT)
save(fig, "quality_vs_n")

# --- large n: cost / MST -------------------------------------------------------------
ql = read("quality_large.csv")
lr = defaultdict(list)
for r in ql:
    lr[(r["family"], int(r["n"]), r["algorithm"])].append(int(r["cost"]) / int(r["mst_weight"]))
fig, axes = plt.subplots(1, 2, figsize=(8.5, 4), sharey=True)
for ax, alg in zip(axes, ["doubletree", "nearest"]):
    for fam in ["uniform", "clustered", "grid"]:
        ns = [100, 200, 400, 800, 1600, 2000]
        ax.plot(ns, [st.median(lr[(fam, n, alg)]) for n in ns], marker="o", color=FCOLOR[fam], label=fam)
    ax.set_xscale("log")
    ax.set_title(NAME[alg], loc="left", color=TEXT)
    ax.set_xlabel("number of cities n (log scale)")
axes[0].set_ylabel("median cost / MST weight  (≥ cost / OPT)")
axes[1].legend(loc="upper right")
fig.suptitle("Large instances: cost relative to the MST lower bound", x=0.01, ha="left", color=TEXT)
save(fig, "quality_large")

# --- Held–Karp peak RSS vs accounted memory --------------------------------------------
try:
    rss = [r for r in read("rss.csv") if r["status"] == "ok"]
    by = defaultdict(list)
    for r in rss:
        by[int(r["n"])].append(r)
    ns = sorted(by)
    fig, ax = plt.subplots(figsize=(7, 4))
    ax.plot(ns, [st.median(int(r["peak_rss_bytes"]) for r in by[n]) / 2**20 for n in ns], marker="o", color=COLOR["heldkarp"], label="peak process RSS")
    ax.plot(ns, [st.median(int(r["aux_bytes"]) for r in by[n]) / 2**20 for n in ns], marker="s", color="#666666", linestyle="--", label="accounted DP + parent tables")
    ax.axhline(1024, color="#ec4647", linewidth=1, linestyle=":")
    ax.text(ns[0], 1024, " 1 GiB cap (n = 23 refused)", va="bottom", fontsize=8, color="#666666")
    ax.set_yscale("log")
    ax.set_xlabel("number of cities n")
    ax.set_ylabel("memory (MiB, log scale)")
    ax.set_title("Held–Karp memory: measured RSS vs accounted tables", loc="left", color=TEXT)
    ax.legend(loc="lower right")
    save(fig, "heldkarp_rss")
except FileNotFoundError:
    pass

with PdfPages(OUT / "figures.pdf") as pdf:
    for fig in figures:
        pdf.savefig(fig)
print("wrote", len(figures), "figures to", OUT)
