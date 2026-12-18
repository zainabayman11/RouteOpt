# RouteOpt — CS612 Individual Project (TSP)

Exact, approximation and heuristic algorithms for the symmetric Travelling Salesman Problem.

## Layout

| Folder     | Contents |
|------------|----------|
| `src/`     | Algorithms: brute force, Held–Karp, MST double-tree, nearest neighbour; tour validator; CLI |
| `tests/`   | Automated tests (Held–Karp vs. brute-force oracle, tour validity, 2-approx check) |
| `scripts/` | Input generators, benchmark runner, plot scripts, one-command reproduction |
| `data/`    | Generated instances (fixed seeds) |
| `results/` | Raw benchmark output (CSV) |
| `plots/`   | Generated figures |
| `report/`  | Report sources and final PDF |

## Build and run

Requirements: a C++20 compiler (Apple clang / g++), `make`, Python 3 (for plots).

```sh
make test      # build and run all automated tests
make clean     # remove build/
```

## Environment

- CPU / RAM:
- OS:
- Compiler + flags: `clang++ -std=c++20 -O2`
