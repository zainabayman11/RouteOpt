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

    // --- calculateCost
    check(calculateCost({0, 1, 2, 3}, dist) == 95, "cost A-B-C-D-A = 10+35+30+20 = 95");
    check(calculateCost({0, 1, 3, 2}, dist) == 80, "cost A-B-D-C-A = 10+25+30+15 = 80");
    check(calculateCost({0, 2, 3, 1}, dist) == 80, "reversed tour has the same cost (symmetric)");
    check(calculateCost({0}, dist) == 0, "single city: cost 0");


    cout << (failures == 0 ? "\nAll tests passed.\n" : "\nSome tests FAILED.\n");
    return failures == 0 ? 0 : 1;
}
