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
    int cost;
};

// Total cost of a closed tour: sum of dist[tour[i]][tour[i+1]], plus the edge
// from the last city back to the first ((i + 1) % n wraps around).
// Time O(n).
int calculateCost(const vector<int>& tour,
                  const vector<vector<int>>& dist) {

    int totalCost = 0;
    int n = tour.size();

    for (int i = 0; i < n; i++) {

        int from = tour[i];

        int to = tour[(i + 1) % n];

        totalCost += dist[from][to];
    }

    return totalCost;
}
