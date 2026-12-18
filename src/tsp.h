// RouteOpt — shared TSP code used by all algorithms, tests and benchmarks.
// A tour is stored WITHOUT repeating the start city: {0, 1, 3, 2} means 0 -> 1 -> 3 -> 2 -> 0.
#pragma once
#include <vector>
#include <algorithm>
#include <climits>
using namespace std;

// What every algorithm returns: the tour it found and that tour's cost.
struct TourResult {
    vector<int> tour;
    long long cost;   // 64-bit so long tours cannot overflow
};

// Total cost of a closed tour: sum of dist[tour[i]][tour[i+1]], plus the edge
// from the last city back to the first ((i + 1) % n wraps around).
// Time O(n).
long long calculateCost(const vector<int>& tour,
                  const vector<vector<int>>& dist) {

    long long totalCost = 0;
    int n = tour.size();

    for (int i = 0; i < n; i++) {

        int from = tour[i];

        int to = tour[(i + 1) % n];

        totalCost += dist[from][to];
    }

    return totalCost;
}

// ---------------------------------------------------------------------------
// Algorithm 1: Brute-force enumeration (exact).
// Fix city 0 as the start and try all (n-1)! orders of the other cities.
// Time O(n!) = (n-1)! permutations x O(n) cost each.  Extra space O(n).
TourResult bruteForce(const vector<vector<int>>& dist) {

    int n = dist.size();

    vector<int> cities;

    // Fix city 0 as the starting city
    for (int i = 1; i < n; i++) {
        cities.push_back(i);
    }

    long long bestCost = LLONG_MAX;
    vector<int> bestTour;

    // Generate all possible permutations
    do {

        vector<int> currentTour;

        currentTour.push_back(0);

        for (int city : cities) {
            currentTour.push_back(city);
        }

        long long currentCost =
            calculateCost(currentTour, dist);

        if (currentCost < bestCost) {

            bestCost = currentCost;
            bestTour = currentTour;
        }

    } while (next_permutation(
                 cities.begin(), cities.end()));

    return {bestTour, bestCost};
}
