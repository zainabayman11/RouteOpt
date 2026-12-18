// RouteOpt automated tests.  Run: make test
#include <cmath>
#include <iostream>
#include <random>
#include "../src/tsp.h"
using namespace std;

int failures = 0;

void check(bool ok, const string& name) {
    cout << (ok ? "[PASS] " : "[FAIL] ") << name << "\n";
    if (!ok) failures++;
}

// Random test matrices with a fixed seed (reproducible).
// metric = true : random points in a 1000x1000 square, distance = ceil(Euclidean) -> satisfies the triangle inequality
// metric = false: random symmetric integers 1..100 -> usually breaks the triangle inequality
Matrix randomMatrix(int n, unsigned seed, bool metric) {
    std::mt19937 rng(seed);
    Matrix d(n, std::vector<int>(n, 0));
    if (metric) {
        std::uniform_real_distribution<double> U(0.0, 1000.0);
        std::vector<double> x(n), y(n);
        for (int i = 0; i < n; i++) { x[i] = U(rng); y[i] = U(rng); }
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                d[i][j] = d[j][i] = (int)std::ceil(std::hypot(x[i] - x[j], y[i] - y[j]));
    } else {
        std::uniform_int_distribution<int> W(1, 100);
        for (int i = 0; i < n; i++)
            for (int j = i + 1; j < n; j++)
                d[i][j] = d[j][i] = W(rng);
    }
    return d;
}

bool isMetric(const Matrix& d) {
    int n = d.size();
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++)
            for (int k = 0; k < n; k++)
                if (d[i][k] > d[i][j] + d[j][k]) return false;
    return true;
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

    // --- H1: Held-Karp must give exactly the brute-force optimum
    // n = 2..10, 5 instances per size, metric and non-metric, fixed seeds 612..616
    for (int kind = 0; kind < 2; kind++) {
        bool metric = (kind == 0);
        int instances = 0, agree = 0, valid = 0, nonMetric = 0;
        for (int n = 2; n <= 10; n++) {
            for (unsigned seed = 612; seed <= 616; seed++) {
                Matrix d = randomMatrix(n, seed + 100 * n, metric);
                if (validateMatrix(d) != "") continue;
                instances++;
                if (!isMetric(d)) nonMetric++;
                TourResult a = bruteForce(d), b = heldKarp(d);
                if (a.cost == b.cost) agree++;
                if (isValidTour(b.tour, n) && calculateCost(b.tour, d) == b.cost) valid++;
            }
        }
        string name = metric ? "metric" : "non-metric";
        check(instances == 45, "H1 " + name + ": 45 valid instances generated (n = 2..10, 5 each)");
        check(agree == instances, "H1 " + name + ": held-karp cost == brute-force cost on all " + to_string(instances));
        check(valid == instances, "H1 " + name + ": every held-karp tour valid, recomputed cost matches");
        if (metric) check(nonMetric == 0, "H1 metric: all metric instances satisfy the triangle inequality");
        else        check(nonMetric > 0, "H1 non-metric: " + to_string(nonMetric) + " instances break the triangle inequality");
    }

    cout << (failures == 0 ? "\nAll tests passed.\n" : "\nSome tests FAILED.\n");
    return failures == 0 ? 0 : 1;
}
