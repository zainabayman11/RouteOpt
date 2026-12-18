// RouteOpt automated tests.  Run: make test
#include <iostream>
#include "../src/tsp.h"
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

    cout << (failures == 0 ? "\nAll tests passed.\n" : "\nSome tests FAILED.\n");
    return failures == 0 ? 0 : 1;
}
