// RouteOpt — shared TSP code used by all algorithms, tests and benchmarks.
// A tour is stored WITHOUT repeating the start city: {0, 1, 3, 2} means 0 -> 1 -> 3 -> 2 -> 0.
// Functions are `inline` so this header can be included from several .cpp files.
#pragma once
#include <algorithm>
#include <climits>
#include <string>
#include <vector>

using Matrix = std::vector<std::vector<int>>;

// What every algorithm returns: the tour it found and that tour's cost.
struct TourResult {
    std::vector<int> tour;
    long long cost;   // 64-bit so long tours cannot overflow
};

// ---------------------------------------------------------------------------
// Input validation.  Returns "" if the matrix is a valid symmetric TSP input,
// otherwise a message saying what is wrong.  Time O(n^2).
// Rules: non-empty, square, zero diagonal, nonnegative, symmetric,
// distinct locations (distance > 0 between different locations).
inline std::string validateMatrix(const Matrix& dist) {

    int n = dist.size();
    if (n == 0) return "empty matrix";

    for (int i = 0; i < n; i++) {
        if ((int)dist[i].size() != n) return "row " + std::to_string(i) + " has wrong length (not square)";
    }

    for (int i = 0; i < n; i++) {
        if (dist[i][i] != 0) return "diagonal d(" + std::to_string(i) + "," + std::to_string(i) + ") is not 0";
        for (int j = 0; j < n; j++) {
            if (dist[i][j] < 0) return "negative distance d(" + std::to_string(i) + "," + std::to_string(j) + ")";
            if (dist[i][j] != dist[j][i]) return "not symmetric at d(" + std::to_string(i) + "," + std::to_string(j) + ")";
            if (i != j && dist[i][j] == 0) return "locations " + std::to_string(i) + " and " + std::to_string(j) + " are not distinct (distance 0)";
        }
    }
    return "";
}

// A tour is valid if it has n cities, starts at the depot 0,
// and visits every city exactly once.  Time O(n).
inline bool isValidTour(const std::vector<int>& tour, int n) {
    if (n <= 0 || (int)tour.size() != n || tour[0] != 0) return false;
    std::vector<bool> seen(n, false);
    for (int city : tour) {
        if (city < 0 || city >= n || seen[city]) return false;
        seen[city] = true;
    }
    return true;
}

// Total cost of a closed tour: sum of dist[tour[i]][tour[i+1]], plus the edge
// from the last city back to the first ((i + 1) % n wraps around).
// Time O(n).
inline long long calculateCost(const std::vector<int>& tour,
                               const Matrix& dist) {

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
// Expects a valid matrix (see validateMatrix).
inline TourResult bruteForce(const Matrix& dist) {

    int n = dist.size();

    std::vector<int> cities;

    // Fix city 0 as the starting city
    for (int i = 1; i < n; i++) {
        cities.push_back(i);
    }

    long long bestCost = LLONG_MAX;
    std::vector<int> bestTour;

    // Generate all possible permutations
    do {

        std::vector<int> currentTour;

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

    } while (std::next_permutation(
                 cities.begin(), cities.end()));

    return {bestTour, bestCost};
}
