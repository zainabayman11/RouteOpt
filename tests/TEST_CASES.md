# RouteOpt — Test cases

All cases are automated in `tests/test_tsp.cpp` and run with `make test` (69 checks, about 4 s).
Expected output: one `[PASS]` line per check and `All tests passed.` (exit code 0).

## 1. Hand-computed example (4 cities, A=0, B=1, C=2, D=3)

```
      A   B   C   D
A     0  10  15  20
B    10   0  35  25
C    15  35   0  30
D    20  25  30   0
```
This matrix is **not metric**: d(B,C) = 35 > d(B,A) + d(A,C) = 25.

| Check | Expected |
|---|---|
| cost(A-B-C-D-A) | 10+35+30+20 = 95 |
| cost(A-B-D-C-A) | 10+25+30+15 = 80 |
| reversed tour A-C-D-B-A | 80 (symmetric) |
| brute force | optimum 80, valid tour, recomputed cost = 80 |
| Held–Karp | 80, valid, recomputed cost = 80 |
| Prim MST weight | A-B 10 + A-C 15 + A-D 20 = 45 |
| MST double-tree | preorder A-B-C-D, cost 95 (> 2·MST = 90, allowed because not metric; ≤ 2·OPT = 160) |
| nearest neighbour | A→B(10)→D(25)→C(30)→A(15) = 80 |

## 2. Edge cases

| Input | Expected |
|---|---|
| 1 city `{{0}}` | every algorithm: cost 0 |
| 2 cities, d = 7 | cost 14 (go and return) |
| 3 cities `{{0,1,2},{1,0,3},{2,3,0}}` | cost 6 (only one tour) |
| 2 cities, d = 2·10⁹ | cost 4·10⁹ exactly (64-bit cost, no int overflow) |
| greedy trap `{{0,1,2,100},{1,0,1,50},{2,1,0,1},{100,50,1,0}}` | nearest neighbour 103, optimum 54 |
| distances equal to `INT_MAX` `{{0,M,1},{M,0,M},{1,M,0}}`, M = 2147483647 | Prim MST weight 1 + M, city 1 attached to the depot, valid double-tree tour |

## 3. Invalid inputs (must be rejected)

| Input | Rejected by |
|---|---|
| empty matrix | `validateMatrix`; every algorithm throws `invalid_argument` |
| non-square | `validateMatrix` |
| nonzero diagonal | `validateMatrix` |
| negative distance | `validateMatrix` |
| asymmetric | `validateMatrix` |
| two locations at distance 0 | `validateMatrix` (locations must be distinct) |
| Held–Karp n = 23 | `length_error` before allocating (tables > 1 GiB) |
| Held–Karp n = 24 | `length_error` (unsupported size) |
| tour with repeated / missing city, or not starting at 0 | `isValidTour` returns false |

## 4. Generators

| Check | Expected |
|---|---|
| same (family, n, seed) twice | identical matrix |
| different seed | different matrix |
| 4 families × n = 3…30 × seeds 612–621 | 1120 valid matrices |
| uniform / clustered / grid | every matrix satisfies the triangle inequality |
| nonmetric | every matrix violates the triangle inequality |

## 5. Generated-instance validation (H1, H4)

Families Uniform, Clustered, Grid with n = 2…10 and Non-metric with n = 3…10, seeds 612–621 (350 instances).
Brute force is the oracle.

| Check | Expected |
|---|---|
| Held–Karp cost = brute-force cost | on all 350 (H1) |
| all four algorithms return valid tours, recomputed cost = reported cost | on all 350 |
| double-tree and nearest neighbour never below OPT | on all 350 |
| MST weight ≤ OPT (metric families) | on all 270 (H4) |
| double-tree cost ≤ 2·OPT (metric families) | on all 270 (H4) |
| double-tree ≤ 2·OPT on non-metric | reported for information only (77 of 80) |

## 6. Large input

| Check | Expected |
|---|---|
| n = 2000 uniform: double-tree and nearest neighbour | valid tours |
| n = 2000 uniform: double-tree cost ≤ 2·MST | true |

## Command-line checks (manual)

```sh
./build/routeopt run heldkarp uniform 23 612      # {"error": "Held-Karp memory limit exceeded"}
echo "2 0 5 6 0" | ./build/routeopt solve nearest -   # {"error": "invalid matrix: not symmetric at d(0,1)"}
./build/routeopt run nearest uniform 2000 612     # valid: true
```
