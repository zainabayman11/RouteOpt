// RouteOpt automated tests.  Run: make test
#include <climits>
#include <iostream>
#include "../src/tsp.h"
#include "../src/generators.h"
using namespace std;

int failures = 0;

void check(bool ok, const string& name) {
    cout << (ok ? "[PASS] " : "[FAIL] ") << name << "\n";
    if (!ok) failures++;
}

int main() {
    // 4-city example (A=0, B=1, C=2, D=3)
    vector<vector<int>> dist = {
        {0, 10, 15, 20},
        {10, 0, 35, 25},
        {15, 35, 0, 30},
        {20, 25, 30, 0}
    };

    // --- validateMatrix: accepts valid input, rejects every broken rule
    check(validateMatrix(dist) == "", "validate: 4-city example is valid");
    check(validateMatrix({}) != "", "validate: empty matrix rejected");
    check(validateMatrix({{0, 1}, {1}}) != "", "validate: non-square matrix rejected");
    check(validateMatrix({{5, 1}, {1, 0}}) != "", "validate: nonzero diagonal rejected");
    check(validateMatrix({{0, -1}, {-1, 0}}) != "", "validate: negative distance rejected");
    check(validateMatrix({{0, 1}, {2, 0}}) != "", "validate: asymmetric matrix rejected");
    check(validateMatrix({{0, 0}, {0, 0}}) != "", "validate: duplicate location (distance 0) rejected");

    // --- isValidTour: catches broken tours
    check(isValidTour({0, 1, 3, 2}, 4), "tour check: valid tour accepted");
    check(!isValidTour({0, 1, 1, 2}, 4), "tour check: repeated city rejected");
    check(!isValidTour({1, 0, 2, 3}, 4), "tour check: not starting at depot rejected");
    check(!isValidTour({0, 1, 2}, 4), "tour check: missing city rejected");

    // --- calculateCost
    check(calculateCost({0, 1, 2, 3}, dist) == 95, "cost A-B-C-D-A = 10+35+30+20 = 95");
    check(calculateCost({0, 1, 3, 2}, dist) == 80, "cost A-B-D-C-A = 10+25+30+15 = 80");
    check(calculateCost({0, 2, 3, 1}, dist) == 80, "reversed tour has the same cost (symmetric)");
    check(calculateCost({0}, dist) == 0, "single city: cost 0");
    check(calculateCost({0, 1}, {{0, 2000000000}, {2000000000, 0}}) == 4000000000LL,
          "cost above int range (4e9) is computed exactly (long long)");

    // --- bruteForce
    TourResult bf = bruteForce(dist);
    check(bf.cost == 80, "brute force: optimum of the 4-city example is 80");
    check(isValidTour(bf.tour, 4), "brute force: returned tour is valid");
    check(calculateCost(bf.tour, dist) == bf.cost, "brute force: recomputed cost matches reported cost");

    check(bruteForce({{0}}).cost == 0, "brute force: 1 city -> cost 0");
    check(bruteForce({{0, 7}, {7, 0}}).cost == 14, "brute force: 2 cities -> go and return = 14");
    check(bruteForce({{0, 1, 2}, {1, 0, 3}, {2, 3, 0}}).cost == 6, "brute force: 3 cities -> only one tour, 1+3+2 = 6");


    // --- heldKarp on the 4-city example and edge cases
    TourResult hk = heldKarp(dist);
    check(hk.cost == 80, "held-karp: optimum of the 4-city example is 80");
    check(isValidTour(hk.tour, 4), "held-karp: returned tour is valid");
    check(calculateCost(hk.tour, dist) == hk.cost, "held-karp: recomputed cost matches reported cost");
    check(heldKarp({{0}}).cost == 0, "held-karp: 1 city -> cost 0");
    check(heldKarp({{0, 7}, {7, 0}}).cost == 14, "held-karp: 2 cities -> 14");
    check(heldKarp({{0, 1, 2}, {1, 0, 3}, {2, 3, 0}}).cost == 6, "held-karp: 3 cities -> 6");
    check(heldKarp({{0, 2000000000}, {2000000000, 0}}).cost == 4000000000LL, "held-karp: cost above int range is exact");

    // --- heldKarp rejects what it cannot solve
    bool threwEmpty = false;
    try { heldKarp({}); } catch (const std::invalid_argument&) { threwEmpty = true; }
    check(threwEmpty, "held-karp: empty matrix rejected");
    bool threwMemory = false;
    try { heldKarp(Matrix(23, std::vector<int>(23, 1))); } catch (const std::length_error&) { threwMemory = true; }
    check(threwMemory, "held-karp: n = 23 rejected before allocating (> 1 GiB)");
    bool threwSize = false;
    try { heldKarp(Matrix(24, std::vector<int>(24, 1))); } catch (const std::length_error&) { threwSize = true; }
    check(threwSize, "held-karp: n = 24 rejected (unsupported size)");

    // --- MST double-tree on the 4-city example.
    // MST from A: A-B 10, A-C 15, A-D 20 -> weight 45.  Preorder A,B,C,D -> cost 95.
    // 95 > 2 * 45 = 90: allowed, because this example is NOT metric (35 > 10 + 15).
    check(primMST(dist).weight == 45, "mst: weight of the 4-city example = 10+15+20 = 45");
    TourResult dt = mstDoubleTree(dist);
    check(dt.tour == vector<int>({0, 1, 2, 3}) && dt.cost == 95, "double-tree: preorder A-B-C-D, cost 95");
    check(dt.cost > 2 * primMST(dist).weight, "double-tree: 95 > 2*MST on this NON-metric example (no guarantee)");
    check(dt.cost <= 2 * 80, "double-tree: still <= 2*OPT here (95 <= 160)");
    check(mstDoubleTree({{0}}).cost == 0, "double-tree: 1 city -> cost 0");
    {   // distances equal to INT_MAX must not break Prim (no "infinity" sentinel)
        Matrix big = {{0, INT_MAX, 1}, {INT_MAX, 0, INT_MAX}, {1, INT_MAX, 0}};
        MST t = primMST(big);
        TourResult r = mstDoubleTree(big);
        check(t.weight == 1LL + INT_MAX && t.parent[1] == 0 && isValidTour(r.tour, 3)
              && r.cost == calculateCost(r.tour, big),
              "mst: distances equal to INT_MAX handled (weight 1 + INT_MAX, valid tour)");
    }
    check(mstDoubleTree({{0, 7}, {7, 0}}).cost == 14, "double-tree: 2 cities -> 14");

    // --- Nearest neighbour on the 4-city example: A->B(10)->D(25)->C(30)->A(15) = 80
    TourResult nn = nearestNeighbor(dist);
    check(nn.tour == vector<int>({0, 1, 3, 2}) && nn.cost == 80, "nearest neighbour: A-B-D-C, cost 80");
    check(nearestNeighbor({{0}}).cost == 0, "nearest neighbour: 1 city -> cost 0");
    check(nearestNeighbor({{0, 7}, {7, 0}}).cost == 14, "nearest neighbour: 2 cities -> 14");
    // a case where greedy is bad: cheap steps 0->1->2->3 force the expensive return 3->0 (100)
    Matrix trap = {{0, 1, 2, 100}, {1, 0, 1, 50}, {2, 1, 0, 1}, {100, 50, 1, 0}};
    check(nearestNeighbor(trap).cost == 1 + 1 + 1 + 100 && heldKarp(trap).cost == 1 + 50 + 1 + 2,
          "nearest neighbour: greedy trap gives 103, optimum 0-1-3-2-0 is 54");

    // --- every algorithm rejects an empty matrix
    int rejected = 0;
    try { bruteForce({}); } catch (const std::invalid_argument&) { rejected++; }
    try { mstDoubleTree({}); } catch (const std::invalid_argument&) { rejected++; }
    try { nearestNeighbor({}); } catch (const std::invalid_argument&) { rejected++; }
    check(rejected == 3, "brute force, double-tree, nearest neighbour reject an empty matrix");

    // --- generators: deterministic, valid, metric families metric, non-metric family not
    check(generateInstance("uniform", 8, 612) == generateInstance("uniform", 8, 612), "generator: same seed -> same matrix");
    check(generateInstance("uniform", 8, 612) != generateInstance("uniform", 8, 613), "generator: different seed -> different matrix");
    {
        int made = 0, metricOk = 0, nonMetricOk = 0;
        for (const string& fam : FAMILIES)
            for (int n = 3; n <= 30; n++)
                for (unsigned seed = 612; seed <= 621; seed++) {
                    Matrix d = generateInstance(fam, n, seed);   // throws if invalid
                    made++;
                    if (fam == "nonmetric") nonMetricOk += !isMetric(d);
                    else metricOk += isMetric(d);
                }
        check(made == 4 * 28 * 10, "generator: 1120 valid matrices (4 families, n = 3..30, 10 seeds)");
        check(metricOk == 3 * 28 * 10, "generator: every uniform/clustered/grid matrix is metric");
        check(nonMetricOk == 28 * 10, "generator: every non-metric matrix breaks the triangle inequality");
    }

    // --- H1 (full protocol) + H4, on the four families.
    // n = 2..10 (non-metric: 3..10), seeds 612..621.  Brute force is the oracle.
    for (const string& fam : FAMILIES) {
        int first = (fam == "nonmetric") ? 3 : 2;
        int instances = 0, agree = 0, valid = 0, mstBelowOpt = 0, within2 = 0, nnAboveOpt = 0;
        for (int n = first; n <= 10; n++) {
            for (unsigned seed = 612; seed <= 621; seed++) {
                Matrix d = generateInstance(fam, n, seed);
                instances++;
                TourResult a = bruteForce(d), b = heldKarp(d), c = mstDoubleTree(d), e = nearestNeighbor(d);
                if (a.cost == b.cost) agree++;
                bool allValid = true;
                for (const TourResult* t : {&a, &b, &c, &e})
                    if (!isValidTour(t->tour, n) || calculateCost(t->tour, d) != t->cost) allValid = false;
                valid += allValid;
                mstBelowOpt += (primMST(d).weight <= a.cost);
                within2 += (c.cost <= 2 * a.cost);
                nnAboveOpt += (e.cost >= a.cost && c.cost >= a.cost);
            }
        }
        string tag = "[" + fam + "] ";
        check(agree == instances, "H1 " + tag + "held-karp cost == brute-force cost on all " + to_string(instances));
        check(valid == instances, "H1 " + tag + "all 4 algorithms: valid tours, recomputed cost matches");
        check(nnAboveOpt == instances, tag + "double-tree and NN never beat the optimum");
        if (fam != "nonmetric") {
            check(mstBelowOpt == instances, "H4 " + tag + "MST weight <= OPT on all " + to_string(instances));
            check(within2 == instances, "H4 " + tag + "double-tree cost <= 2*OPT on all " + to_string(instances));
        } else {
            cout << "       (info) non-metric: double-tree <= 2*OPT on " << within2 << " of " << instances
                 << " - no guarantee is claimed here\n";
        }
    }

    // --- the O(n^2) algorithms also work on large inputs
    {
        Matrix big = generateInstance("uniform", 2000, 612);
        TourResult c = mstDoubleTree(big), e = nearestNeighbor(big);
        check(isValidTour(c.tour, 2000) && isValidTour(e.tour, 2000), "n = 2000: double-tree and NN tours are valid");
        check(c.cost <= 2 * primMST(big).weight, "n = 2000 (metric): double-tree cost <= 2*MST");
    }

    cout << (failures == 0 ? "\nAll tests passed.\n" : "\nSome tests FAILED.\n");
    return failures == 0 ? 0 : 1;
}
