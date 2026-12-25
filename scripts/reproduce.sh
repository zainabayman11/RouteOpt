#!/bin/sh
# One command that rebuilds everything from source: tests, benchmark, analysis, plots.
#   sh scripts/reproduce.sh          (or: make reproduce), about 4 minutes
set -e
cd "$(dirname "$0")/.."
PY=python3
[ -x .venv/bin/python ] && PY=.venv/bin/python

make test
make build
mkdir -p results plots data

# environment record (commit read first: writing the file would mark the tree dirty)
COMMIT=$(git describe --always --dirty 2>/dev/null || echo unknown)
{
  echo "date: $(date)"
  echo "os: $(uname -srm)"
  if [ "$(uname)" = "Darwin" ]; then
    echo "cpu: $(sysctl -n machdep.cpu.brand_string)"
    echo "ram_bytes: $(sysctl -n hw.memsize)"
  else
    echo "cpu: $(grep -m1 'model name' /proc/cpuinfo | cut -d: -f2)"
    echo "ram: $(grep MemTotal /proc/meminfo)"
  fi
  echo "compiler: $(clang++ --version | head -1)"
  echo "flags: -std=c++20 -O2"
  echo "commit: $COMMIT"
} > results/environment.txt

# sample instances (all small benchmark instances, as text matrices)
for fam in uniform clustered grid nonmetric; do
  for n in 4 6 8 10 12; do
    for seed in 612 613 614 615 616 617 618 619 620 621; do
      ./build/routeopt generate $fam $n $seed > data/${fam}_n${n}_s${seed}.txt
    done
  done
done

./build/benchmark results
$PY scripts/rss.py
$PY scripts/analyze.py > /dev/null
$PY scripts/plots.py
echo "Done: results/summary.md, results/*.csv, plots/*.png"
