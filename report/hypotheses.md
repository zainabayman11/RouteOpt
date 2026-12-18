# RouteOpt — Pre-experimental Research Hypotheses

Written and committed **before** any formal benchmark was run (brief §03). Any hypothesis added after seeing results will be labelled **post hoc**.

**Research question.** How do exact, approximation, and heuristic algorithms for the Travelling Salesman Problem compare in terms of solution quality, execution time, and memory usage as the number of cities and the structure of the distance matrix change?

**Conventions.** Distances are integers (`int`); tour costs are 64-bit integers (`long long`) and are compared for exact equality (no tolerance). Euclidean distances are rounded up (ceil), which preserves the triangle inequality; generated matrices are re-checked. Ratios are computed only with a positive denominator. When OPT is unknown, cost / MST weight is reported as an upper bound on the ratio to OPT, not as the ratio itself.

**Fixed limits.** Timeout 60 s per timed sample. Brute Force up to n = 12. Held–Karp auxiliary DP allocation capped at 1 GiB; sizes above the cap are recorded as *unsupported*, not as timeouts. Short calls are batched to ≥ 10 ms per timed sample. Instance seeds 612–621. At least 5 repetitions per instance/configuration, warm-up, randomized run order; median and spread (IQR) reported.

---

### H1 — Agreement of exact algorithms (validation)

**Hypothesis.** Brute Force and Held–Karp return equal optimal tour costs for the same valid symmetric TSP instance (metric or non-metric) whenever both complete successfully.

**Rationale.** Both are exact optimization methods. Distinct or reversed tours may have the same optimal cost.

**Test.** Automated validation via the test target: compare both solvers for n = 2 through 10 on Uniform, Clustered and Grid instances, and n = 3 through 10 on engineered Non-metric instances (non-metric examples are impossible for n = 2 under the stated constraints). Ten generated instances per size/family and fixed instance seeds 612–621, plus manually constructed cases with known costs. Validate every returned tour and independently recompute its cost. Distances and costs are integers, so costs are compared for exact equality.

**Refutation condition.** Validation fails if either completed solver returns an invalid tour, reports an incorrect recomputed cost, or the two completed solvers return unequal tour costs on the same valid instance. Investigate implementation defects rather than interpreting this as a disproof of exact algorithm theory.

### H2 — Runtime and scalability

**Hypothesis.** Held–Karp is expected to outperform Brute Force at n=10 and exhibit a smaller runtime growth factor between n=8 and n=10 (H2a). The MST Double-Tree and Nearest Neighbor implementations are expected to exhibit approximately quadratic empirical runtime growth over the designated large-size range (H2b).

**Rationale.** Worst-case bounds: Brute Force O(n!), Held–Karp O(n²2ⁿ), dense-Prim double-tree and linear-scan nearest neighbour O(n²). These are theoretical bounds; a finite measurement does not prove them.

**Test.** Uniform instances, 10 per size, seeds 612–621, warm-up, randomized run order, at least five repetitions per instance/configuration. Sizes: BF n = 4, 6, 8, 10, 11, 12; HK n = 4, 6, 8, 10, 12, 15, 18, 20, 22, 23 (subject to resource limits); MST/NN n = 10, 100, 200, 400, 800, 1600, 2000. Short calls are batched until a timed sample lasts at least 10 ms and divided by the invocation count; validation runs outside the timed region. T(n) is the median per-call runtime. Compare T_HK(10) with T_BF(10) and the growth factors G = T(10)/T(8) for BF and HK; fit log T against log n for MST and NN at n = 200, 400, 800, 1600, 2000. Record all timeouts, unsupported sizes and resource failures.

**Refutation condition.** H2a is not supported if T_HK(10) ≥ T_BF(10) or G_BF ≤ G_HK. H2b is not supported for an algorithm whose fitted slope lies outside [1.5, 2.5]. Subclaims are reported separately; incomplete or unreliable designated measurements are inconclusive. These operational criteria concern the tested range, not proofs or refutations of asymptotic complexity.

### H3 — Auxiliary memory growth

**Hypothesis.** Held–Karp exhibits faster growth in accounted auxiliary storage than Brute Force, MST Double-Tree and Nearest Neighbor.

**Rationale.** The DP and reconstruction tables hold O(n2ⁿ) entries, whereas the other three implementations use O(n) auxiliary space.

**Test.** Record peak accounted live auxiliary allocation bytes (capacity × element size of the buffers the algorithm owns at the same time: DP/parent tables, traversal data, current/best/output tours), separately from the distance matrix, which is not copied. Allocator overhead and stack are not counted; this is not total process memory. At n = 6, 8, 10 on the matched Uniform sample, compute each algorithm's median M(n) and the growth factor M(10)/M(6); also report accounted storage across all supported sizes. Optionally record Held–Karp peak process RSS (getrusage, one fresh process per case) at n = 15, 18, 20, 22, 23 as a separate metric.

**Refutation condition.** H3 is not supported if Held–Karp's accounted-memory growth factor is less than or equal to that of any other algorithm. Missing or unreliable data or zero denominators make the comparison inconclusive. Resource failures are recorded explicitly. Peak RSS is not a substitute for auxiliary-memory accounting and cannot by itself refute H3.

### H4 — MST Double-Tree approximation guarantee

**Hypothesis.** On every valid symmetric metric TSP instance with positive OPT, MST Double-Tree produces a valid tour with C(T)/OPT ≤ 2.

**Rationale.** The MST cost is at most OPT, doubling its edges costs at most 2OPT, and shortcutting does not increase cost under the triangle inequality.

**Test.** Verify the metric property, obtain OPT using an exact solver, validate each returned tour, independently recompute its cost, and check C(T) ≤ 2OPT using overflow-safe integer arithmetic. Separately test engineered non-metric instances at matching supported sizes to investigate the changed assumption; record any ratio exceeding 2 without interpreting it as a metric guarantee failure.

**Refutation condition.** Any invalid returned tour or any overflow-safe comparison yielding C(T) > 2OPT for a verified metric instance with known positive OPT contradicts the implementation-level expectation. Ratios exceeding 2 on non-metric inputs do not refute H4. The absence of such ratios in a finite non-metric sample does not establish a guarantee.

### H5 — Input structure and solution quality

**Hypothesis.** The solution quality of Nearest Neighbor and MST Double-Tree varies meaningfully across input families at a fixed number of locations.

**Rationale.** Both methods depend on the arrangement of distances, and violations of the triangle inequality remove the double-tree approximation guarantee.

**Test.** Compare cost/OPT distributions and medians for Uniform, Clustered, Grid and engineered Non-metric families at matching sizes, using positive known optima. Primary comparison at n = 10: for each algorithm, compute the range of median ratios across the four families (largest median minus smallest median). A meaningful difference is defined as at least 0.05 ratio units (five percentage points of OPT). No ordering of families is predicted in advance.

**Refutation condition.** The combined expectation is not supported if either algorithm's range of family medians is below 0.05. Report each algorithm separately. If a family sample is missing or not comparable, the primary comparison is inconclusive. The 0.05 threshold is a research-design choice fixed before the experiments.
